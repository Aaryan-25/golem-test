/* commands.c: the only place that runs other programs.
 * A row's command runs in its own thread with a time limit, so the screen never freezes;
 * when it finishes, its result waits in a queue until the next frame picks it up (take_events). */
/* HOW THIS FILE FITS: every other file that wants to run a shell command calls job() (in the background)
 * or run_cmd() (wait for it). The answer arrives later in main.c's tick() via take_events(),
 * which hands it to panel.c (got_value, applied, got_rows, got_details), effects.c, picture.c or the corners.
 * Why threads: a slow command (e.g. a network scan) must never freeze the sand animation. */
#include "state.h"
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* evq: the waiting list (queue) of finished commands. Threads add to it; the main loop empties it each frame. */
static Ev *evq;

/* ------------------------------------------------------------------ finished commands: a queue the next frame takes from */
/* a job finished: put its result in the queue and wake the main loop */
/* post(): add one result to the END of the queue (so results come out in the order they finished).
 * The lock (mutex) makes sure two threads never change the queue at the same moment.
 * Then it sends SDL a "wake up" event, so a hidden, sleeping menu notices at once. */
static void post(int kind, int idx, int gen, bool ok, char *out) {
    Ev *e = calloc(1, sizeof *e); e->kind = kind; e->idx = idx; e->gen = gen; e->ok = ok; e->out = out;
    pthread_mutex_lock(&S.lock);
    Ev **p = &evq; while (*p) p = &(*p)->next; *p = e;
    pthread_mutex_unlock(&S.lock);
    SDL_Event wake = { .type = SDL_EVENT_USER }; SDL_PushEvent(&wake);
}

/* post_command(): words from another lantern-menu (daemon.c) are queued like a result, so they are
 * handled on the main loop, never in the listening thread. gen -1 means "never too old". */
void post_command(char *words) { post(E_CMD, 0, -1, true, words); }

/* the main loop takes every result that came in since last time */
/* take_events(): grab the whole queue at once and leave it empty; main.c walks through what it got. */
Ev *take_events(void) {
    pthread_mutex_lock(&S.lock); Ev *q = evq; evq = NULL; pthread_mutex_unlock(&S.lock);
    return q;
}

/* ------------------------------------------------------------------ admin rows: through lantern-admin when approved */
/* Admin commands: when they've been approved (lantern-admin --approve), they go through lantern-admin, which runs
   only approved commands, with no password. Otherwise through sudo -n / doas -n, which works only where no
   password is asked. Gives the helper's path (in HELPER), or false when nothing is approved. */
/* admin_helper(): reads the FIRST line of /etc/lantern-menu/admin.conf, which looks like "# helper PATH".
 * That file only exists after approving (lantern-admin --approve). No file or no such line -> false. */
static bool admin_helper(char *helper, size_t n) {
    FILE *f = fopen("/etc/lantern-menu/admin.conf", "r"); if (!f) return false;
    char line[600] = "", fmt[32]; snprintf(fmt, sizeof fmt, "# helper %%%zus", n - 1);
    bool ok = fgets(line, sizeof line, f) && sscanf(line, fmt, helper) == 1;
    fclose(f);
    return ok;
}
/* is this command (by its hash) one of the approved ones? */
/* approved(): each other line of admin.conf starts with a command's 16-digit hash and a space.
 * The command is approved only if its hash is listed. Any change to the command text changes the hash,
 * so a changed admin row is NOT approved until approved again. */
static bool approved(unsigned long long h) {
    FILE *f = fopen("/etc/lantern-menu/admin.conf", "r"); if (!f) return false;
    char line[4096], want[20]; snprintf(want, sizeof want, "%016llx ", h);
    bool yes = false;
    while (!yes && fgets(line, sizeof line, f)) if (!strncmp(line, want, 17)) yes = true;
    fclose(f);
    return yes;
}

/* ------------------------------------------------------------------ running one command */
/* run sh -c CMD, with VALUE put in place of {value} (as plain text; or as "$FATE_VALUE" when secret or admin), with a
   time limit; as the system when admin (see above). Returns what it printed.
   It runs in its own process group: on the time limit, it and everything it started are stopped. Once sh itself
   has finished, what it printed is taken and anything it left running in the background is left alone. */
/* run_cmd(): runs ONE command and waits for it (at most TIMEOUT seconds). Steps:
 * 1. nothing to run -> fail with a message
 * 2. admin? use lantern-admin if approval exists (and refuse if this exact command isn't approved)
 * 3. put the value into the command safely (fill() in conf.c)
 * 4. make two pipes: one to read what it prints (fd), one to give it the value (in)
 * 5. fork: the child becomes "sh -c COMMAND" (or sudo/doas/lantern-admin for admin rows)
 * 6. the parent reads the output until the command ends, the pipe closes, or time runs out
 * 7. success = exit code 0; on failure only the LAST line of output is kept (usually the error message)
 * OUT always gets a text the caller must free. */
bool run_cmd(const char *cmd, bool admin, bool secret, int timeout, const char *value, char **out) {
    if (!cmd || !*cmd) { *out = strdup("this row has nothing to run (see PROBLEMS)"); return false; }
    char helper[512] = "";
    bool use_helper = admin && geteuid() != 0 && admin_helper(helper, sizeof helper);
    unsigned long long h = cmd_hash(cmd);
    if (use_helper && !approved(h)) { *out = strdup("this admin row changed since it was approved: approve again in Settings → APPEARANCE → Startup"); return false; }
    char *full = fill(cmd, value ? value : "", secret || admin);
    int fd[2], in[2];
    if (pipe2(fd, O_CLOEXEC) < 0) { free(full); *out = strdup("can't start it"); return false; }
    if (pipe2(in, O_CLOEXEC) < 0) { close(fd[0]); close(fd[1]); free(full); *out = strdup("can't start it"); return false; }
    pid_t p = fork();
    /* In the child (p == 0): this code runs as the new process. */
    if (p == 0) {
        setpgid(0, 0);                                          /* its own group, so a time limit stops all of it */
        /* Its normal output AND its error output both go into the same pipe, so the menu sees errors too. */
        dup2(fd[1], 1); dup2(fd[1], 2); dup2(in[0], 0);        /* (dup2's copies stay open in the program) */
        /* The value is also given as environment variables FATE_VALUE and LANTERN_VALUE (the safe way for secrets). */
        setenv("FATE_VALUE", value ? value : "", 1); setenv("LANTERN_VALUE", value ? value : "", 1);
        signal(SIGPIPE, SIG_DFL);
        /* Which way to run it, in order:
         * 1. approved admin -> sudo -n lantern-admin run HASH (lantern-admin finds the command by its hash)
         * 2. admin, not approved -> doas -n or sudo -n (works only if no password is needed; -n = never ask)
         * 3. otherwise (or if those couldn't start) -> plain /bin/sh
         * execlp only returns if starting failed, which is why the next line is a fallback. */
        if (use_helper) {
            char hs[20]; snprintf(hs, sizeof hs, "%016llx", h);
            execlp("sudo", "sudo", "-n", helper, "run", hs, (char *) NULL);
        } else if (admin && geteuid() != 0) {
            if (access("/usr/bin/doas", X_OK) == 0 || access("/usr/local/bin/doas", X_OK) == 0)
                execlp("doas", "doas", "-n", "sh", "-c", full, (char *) NULL);
            execlp("sudo", "sudo", "-n", "--preserve-env=FATE_VALUE,LANTERN_VALUE", "sh", "-c", full, (char *) NULL);
        }
        execl("/bin/sh", "sh", "-c", full, (char *) NULL);
        _exit(127);
    }
    free(full);
    close(fd[1]); close(in[0]);
    if (p < 0) { close(fd[0]); close(in[1]); *out = strdup("can't start it"); return false; }
    /* For the helper, the value is written into its input pipe (it reads it there, not from the command line). */
    if (use_helper && value) { ssize_t w = write(in[1], value, strlen(value)); (void) w; }   /* the helper reads the value here */
    close(in[1]);
    size_t cap = 4096, len = 0; char *buf = malloc(cap);
    double end = now() + timeout; bool timed = false, done = false; int st = 0;
    /* Read loop: wait up to 100 ms at a time for output.
     *   - time is up -> stop (it will be killed below)
     *   - output came -> add it to buf (buf doubles in size when needed); stop at 1 MB to protect memory
     *   - read gave 0 -> everyone closed the pipe: the command is done
     *   - no output, but sh itself has ended -> read what's left without waiting, then stop
     *     (a program it started in the background may keep the pipe open forever; we don't wait for it) */
    while (!done) {
        struct pollfd pf = { fd[0], POLLIN, 0 };
        int left = (int) ((end - now()) * 1000);
        if (left <= 0) { timed = true; break; }
        int r = poll(&pf, 1, left < 100 ? left : 100);
        if (r > 0) {
            if (len + 1024 > cap) buf = realloc(buf, cap *= 2);
            ssize_t n = read(fd[0], buf + len, 1024);
            if (n <= 0) break;                                  /* everyone closed it: finished */
            len += n;
            if (len > 1 << 20) break;
        } else if (waitpid(p, &st, WNOHANG) == p) {             /* sh finished; something it left running may hold the pipe */
            done = true;
            fcntl(fd[0], F_SETFL, O_NONBLOCK);
            for (;;) { if (len + 1024 > cap) buf = realloc(buf, cap *= 2); ssize_t n = read(fd[0], buf + len, 1024); if (n <= 0) break; len += n; }
        }
    }
    close(fd[0]);
    buf[len] = 0;
    /* Too slow: kill the whole process group (minus sign = the group), so programs it started die too. */
    if (timed) {
        kill(-p, SIGKILL); waitpid(p, &st, 0); free(buf);
        char m[96]; snprintf(m, sizeof m, "it took longer than %d seconds, so it was stopped", timeout); *out = strdup(m); return false;
    }
    /* The pipe closed but sh may still be exiting: wait at most 2 more seconds, then kill it. */
    if (!done) {                                                /* the pipe closed: sh is ending; wait for it, but not forever */
        double until = now() + 2;
        while (waitpid(p, &st, WNOHANG) != p) { if (now() > until) { kill(-p, SIGKILL); waitpid(p, &st, 0); break; } usleep(10000); }
    }
    bool ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
    if (!ok) {                                                  /* the last line of what it said */
        char *e = buf + len; while (e > buf && (e[-1] == '\n' || e[-1] == ' ')) *--e = 0;
        char *l = strrchr(buf, '\n');
        char m[300]; snprintf(m, sizeof m, "%s", l ? l + 1 : (*buf ? buf : "it didn't work"));
        free(buf); *out = strdup(m); return false;
    }
    *out = buf;
    return true;
}

/* Job: everything a background thread needs to run one command (its own copies of the texts). */
typedef struct { int idx, kind, gen; char *cmd; bool admin, secret; int timeout; char *value; } Job;

/* ------------------------------------------------------------------ jobs: a command in its own thread */
/* the thread: run it, then post the result */
/* job_main(): what the thread does: run the command, queue the result, free its copies, end. */
static void *job_main(void *a) {
    Job *j = a; char *out = NULL;
    bool ok = run_cmd(j->cmd, j->admin, j->secret, j->timeout, j->value, &out);
    post(j->kind, j->idx, j->gen, ok, out);
    free(j->cmd); free(j->value); free(j);
    return NULL;
}

/* start a command in the background; its result comes back as an event of KIND for row/line IDX */
/* job(): start a command in a new background thread. "Detached" means nobody waits for the thread;
 * it cleans up after itself. gen remembers which reading of lantern.conf the job belongs to,
 * so tick() can drop answers meant for rows that no longer exist.
 * Note: an empty command does nothing at all and posts NO result. */
void job(int kind, int idx, const char *cmd, bool admin, bool secret, int timeout, const char *value) {
    if (!cmd || !*cmd) return;                                  /* nothing to run (PROBLEMS says so) */
    Job *j = calloc(1, sizeof *j);
    j->kind = kind; j->idx = idx; j->gen = S.gen; j->cmd = strdup(cmd); j->admin = admin; j->secret = secret; j->timeout = timeout; j->value = value ? strdup(value) : NULL;
    pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&t, &at, job_main, j)) { free(j->cmd); free(j->value); free(j); }
    pthread_attr_destroy(&at);
}

/* ------------------------------------------------------------------ starting a program and forgetting it */
/* start it and forget it. Two forks: the middle one exits at once and is collected here, so the program that
   runs belongs to the system, not to us, and never lingers as a "zombie" when it ends */
/* launch(): for menu words like "run firefox": start a program and don't wait or read its output.
 * setsid() gives it its own session, so it keeps running even when the menu closes. */
void launch(const char *cmd) {
    pid_t p = fork();
    if (p == 0) {
        if (fork() == 0) { setsid(); signal(SIGPIPE, SIG_DFL); execl("/bin/sh", "sh", "-c", cmd, (char *) NULL); _exit(127); }
        _exit(0);
    }
    if (p > 0) waitpid(p, NULL, 0);
}
