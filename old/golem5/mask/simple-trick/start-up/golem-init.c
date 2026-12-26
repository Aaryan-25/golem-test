/*
 * golem-init: the first program Golem runs (after /init has set up the saves).
 * Part of Mask -> Simple Trick -> Ascended Mask (our own replacements for outside pieces).
 * It takes the place of BusyBox's init. It reads the same /etc/inittab, so nothing else had to change.
 *
 * ============================================================================================
 * THE IDEA, IN PLAIN WORDS (read this first; the rest of the file follows it step by step)
 * ============================================================================================
 * The kernel starts exactly one program and calls it "process 1". Everything else on the computer is
 * started by process 1, or by something it started. Process 1 must never end: if it does, the kernel
 * stops the whole computer ("kernel panic"). So golem-init is one long loop that never returns.
 *
 * Its jobs, in the order they happen:
 *   1. Get ready: set a few settings every program inherits (PATH, HOME …), and ask the kernel to tell
 *      us about Ctrl+Alt+Del instead of rebooting at once.
 *   2. Read the to-do list, /etc/inittab. Each line says: on which screen, when, and what to run.
 *   3. Run the "sysinit" lines one after another, waiting for each to finish (start, net-up, hardware).
 *   4. Start the "once" lines and don't wait for them (the GitHub test).
 *   5. Start the "respawn" and "askfirst" lines (logs, scheduled jobs, lid, screens, shells), and from
 *      then on, forever:
 *        - when one of them ends, start it again;
 *        - when any program ends, collect what is left of it (see "zombies" below);
 *        - when someone types reboot / poweroff / halt, or presses Ctrl+Alt+Del, act on it.
 *   6. Switching off: run the "shutdown" lines, ask every program to stop, then force the rest,
 *      save everything to disk, and tell the kernel to reboot or power off.
 *
 * Words used below:
 *   - "signal": a tiny message the kernel delivers to a program, like a doorbell with a number.
 *     The ones we use: SIGCHLD (one of your programs ended), SIGTERM (reboot, sent by the reboot command),
 *     SIGUSR1 (halt), SIGUSR2 (poweroff), SIGINT (Ctrl+Alt+Del). These are the same doorbells BusyBox's
 *     init used, so BusyBox's reboot / poweroff / halt commands keep working unchanged.
 *   - "zombie": when a program ends, the kernel keeps a small note about it until its parent reads it.
 *     If nobody reads it, notes pile up. A program whose parent ended is handed to process 1, so we
 *     must read ("reap") every ending note, not just our own.
 *   - "fork" makes a copy of this program; "exec" replaces that copy with another program. Starting
 *     anything = fork, then (in the copy) prepare the screen and exec the command.
 *
 * How the waiting works (the main loop): we "block" all our doorbells, so they are never handled in the
 * middle of something else. Instead the loop asks the kernel "wait up to one second for any doorbell"
 * (sigtimedwait). Either a doorbell rang and we handle it, or a second passed and we check whether a
 * respawn line is due to be started again. Doing one thing at a time keeps the logic simple and safe.
 *
 * MAP OF THIS FILE (top to bottom):
 *   settings and the to-do list's shape  -> say(), the inittab reader  -> starting one line
 *   -> reaping  -> waiting for one kind  -> switching off  -> main() (the loop)
 */

#define _GNU_SOURCE           /* lets us use sigtimedwait and a few other Linux calls by name */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* ------------------------------------------------------------------------------------------
 * Settings
 * ------------------------------------------------------------------------------------------ */
#define INITTAB      "/etc/inittab"     /* the to-do list (the same file BusyBox's init read) */
#define CONSOLE      "/dev/console"     /* where messages go, and where lines with no screen run */
#define MAX_LINES    64                 /* at most this many lines in inittab (Golem has about 15) */
#define MAX_ARGS     32                 /* at most this many words in one command */
#define QUICK_DEATH  2                  /* a respawn line that ends within 2 seconds of starting … */
#define COOL_DOWN    5                  /* … waits 5 seconds before it is started again (stops a broken
                                           line, like a missing program, from restarting thousands of times) */

/* The kinds of line ("when" in inittab). The names are BusyBox's, so the file reads the same. */
enum kind { SYSINIT, WAIT, ONCE, RESPAWN, ASKFIRST, CTRLALTDEL, SHUTDOWN, UNKNOWN };
static const char *kind_names[] = { "sysinit", "wait", "once", "respawn", "askfirst", "ctrlaltdel", "shutdown" };

/* One line of inittab, plus what we know about the program it started. */
struct line {
    char screen[32];        /* e.g. "tty1" (screen 1) or "ttyS0" (serial line); empty = the console */
    enum kind kind;         /* when to run it */
    char command[256];      /* what to run, exactly as written */
    pid_t pid;              /* the running program's number; 0 = not running */
    time_t started;         /* when it was last started (seconds) */
    time_t not_before;      /* respawn lines: don't start again before this time (the cool-down) */
};

static struct line lines[MAX_LINES];
static int line_count = 0;

/* ------------------------------------------------------------------------------------------
 * say(): print a message on the console, starting with "golem-init: ". Works like printf.
 * We open the console fresh each time, so it works even if our own outputs were closed.
 * ------------------------------------------------------------------------------------------ */
static void say(const char *format, ...)
{
    char text[512];
    va_list rest;
    int n = snprintf(text, sizeof text, "golem-init: ");
    va_start(rest, format);
    vsnprintf(text + n, sizeof text - n - 1, format, rest);
    va_end(rest);
    strcat(text, "\n");
    int fd = open(CONSOLE, O_WRONLY | O_NOCTTY);
    if (fd >= 0) { (void)!write(fd, text, strlen(text)); close(fd); }
}

/* ------------------------------------------------------------------------------------------
 * Reading /etc/inittab
 * Each useful line looks like   SCREEN::WHEN:COMMAND   for example   tty2::askfirst:-/bin/sh
 *   SCREEN  = which screen it runs on (empty = the console)
 *   (the empty part between the two colons was "runlevels" in old systems; nobody uses it, we skip it)
 *   WHEN    = one of the kind names above
 *   COMMAND = everything after the third colon (it may contain more colons; that's fine)
 * Lines starting with # are notes, and empty lines are skipped.
 * ------------------------------------------------------------------------------------------ */

/* Turn a WHEN word into its kind. Anything not in the list is UNKNOWN (reported and skipped). */
static enum kind kind_from_name(const char *name)
{
    for (int k = 0; k < UNKNOWN; k++)
        if (strcmp(name, kind_names[k]) == 0) return (enum kind)k;
    return UNKNOWN;
}

/* Add one line to the list (used by the reader, and by the safety net when there is no inittab). */
static void add_line(const char *screen, enum kind kind, const char *command)
{
    if (line_count >= MAX_LINES) { say("inittab has too many lines; skipping: %s", command); return; }
    struct line *l = &lines[line_count++];
    memset(l, 0, sizeof *l);
    snprintf(l->screen, sizeof l->screen, "%s", screen);
    l->kind = kind;
    snprintf(l->command, sizeof l->command, "%s", command);
}

static void read_inittab(void)
{
    FILE *f = fopen(INITTAB, "r");
    if (!f) {
        /* Safety net: no to-do list means nothing would start and you'd be locked out.
           So we offer a shell on the console ("press Enter"), the same thing BusyBox did. */
        say("can't read %s; offering a shell on the console instead", INITTAB);
        add_line("", ASKFIRST, "-/bin/sh");
        return;
    }
    char text[512];
    while (fgets(text, sizeof text, f)) {
        text[strcspn(text, "\r\n")] = 0;                    /* drop the end-of-line mark */
        char *p = text;
        while (*p == ' ' || *p == '\t') p++;                 /* skip spaces at the start */
        if (*p == '#' || *p == 0) continue;                  /* a note or an empty line */

        /* Cut the line at its first three colons: screen, (runlevels), when; the rest is the command. */
        char *screen = p;
        char *runlevels = strchr(screen, ':');    if (!runlevels) goto bad; *runlevels++ = 0;
        char *when = strchr(runlevels, ':');      if (!when) goto bad;      *when++ = 0;
        char *command = strchr(when, ':');        if (!command) goto bad;   *command++ = 0;
        enum kind kind = kind_from_name(when);
        if (kind == UNKNOWN) { say("inittab: don't know \"%s\"; skipping that line", when); continue; }
        if (strncmp(screen, "/dev/", 5) == 0) screen += 5;   /* "/dev/tty1" and "tty1" mean the same */
        add_line(screen, kind, command);
        continue;
    bad:
        say("inittab: a line without three colons; skipping it");
    }
    fclose(f);
}

/* ------------------------------------------------------------------------------------------
 * Starting one line's program
 * ------------------------------------------------------------------------------------------ */

/* Split the command into words for exec.
 * Rule (the same as BusyBox's): if the command uses any shell sign (quotes, >, |, $, ; …), we can't split
 * it ourselves, so we hand the whole thing to the shell:  /bin/sh -c "exec COMMAND".  Otherwise we split
 * it at spaces and run it directly (faster, and no extra shell left sitting in memory).
 * A command starting with "-" (like -/bin/sh) means "a login shell": the program is /bin/sh, but its own
 * name is given as "-/bin/sh", which tells the shell to read /etc/profile. */
static void split_command(char *command, char **words, char **program)
{
    static char with_exec[300];
    static char *login_name;
    int n = 0;
    if (strpbrk(command, "~`!$^&*()=|\\{}[];\"'<>?")) {
        snprintf(with_exec, sizeof with_exec, "exec %s", command);
        words[n++] = "sh"; words[n++] = "-c"; words[n++] = with_exec;
        *program = "/bin/sh";
    } else {
        for (char *w = strtok(command, " \t"); w && n < MAX_ARGS - 1; w = strtok(NULL, " \t")) words[n++] = w;
        login_name = words[0];
        *program = (words[0][0] == '-') ? words[0] + 1 : words[0];   /* -/bin/sh -> run /bin/sh */
        words[0] = login_name;                                        /* but keep "-/bin/sh" as its name */
    }
    words[n] = NULL;
}

/* What happens inside the copy (after fork), before it becomes the line's program.
 * This never returns: it either becomes the program, or gives up with exit code 127 ("couldn't run"). */
static void become_program(struct line *l)
{
    /* 1. Undo our doorbell blocking: the new program should get its doorbells normally. */
    sigset_t none;
    sigemptyset(&none);
    sigprocmask(SIG_SETMASK, &none, NULL);

    /* 2. A new "session": the program gets its own group, so Ctrl+C on its screen reaches it, not us. */
    setsid();

    /* 3. Connect its keyboard and screen (inputs 0, outputs 1 and 2) to its screen, or the console. */
    char path[64];
    if (l->screen[0]) snprintf(path, sizeof path, "/dev/%s", l->screen);
    else snprintf(path, sizeof path, "%s", CONSOLE);
    int fd = open(path, O_RDWR | O_NOCTTY);
    if (fd < 0) { say("can't open %s for: %s", path, l->command); _exit(127); }
    /* Shells and the desktop need the screen as their "own" (controlling) screen, for Ctrl+C and job
       control. Other lines don't care; if this fails it does no harm. */
    if (l->kind == RESPAWN || l->kind == ASKFIRST) ioctl(fd, TIOCSCTTY, 0);
    dup2(fd, 0); dup2(fd, 1); dup2(fd, 2);
    if (fd > 2) close(fd);

    /* 4. TERM tells programs what kind of screen they're talking to. Same choice as BusyBox:
          "linux" for the laptop's screens, "vt102" for the serial line (ttyS…). */
    if (!getenv("TERM")) setenv("TERM", "linux", 1);
    if (strncmp(l->screen, "ttyS", 4) == 0 && strcmp(getenv("TERM"), "linux") == 0) setenv("TERM", "vt102", 1);

    /* 5. askfirst lines wait for Enter before starting (so unused screens don't hold a shell in memory). */
    if (l->kind == ASKFIRST) {
        static const char ask[] = "\nPlease press Enter to activate this console. ";
        (void)!write(1, ask, sizeof ask - 1);
        char c;
        do { if (read(0, &c, 1) <= 0) _exit(1); } while (c != '\n');
    }

    /* 6. Become the program. exec only comes back if it failed (e.g. the program doesn't exist). */
    char command[256], *words[MAX_ARGS], *program;
    snprintf(command, sizeof command, "%s", l->command);
    split_command(command, words, &program);
    execv(program, words);
    say("couldn't run %s (%s)", program, strerror(errno));
    _exit(127);
}

/* Start one line: make a copy of ourselves, and let the copy become the program. We (the original) just
 * remember the copy's number, so we know later which line it was when it ends. */
static void start_line(struct line *l)
{
    pid_t pid = fork();
    if (pid < 0) { say("couldn't start %s (%s)", l->command, strerror(errno)); return; }
    if (pid == 0) become_program(l);       /* the copy: never comes back from here */
    l->pid = pid;
    l->started = time(NULL);
}

/* Start every line of one kind, without waiting (once, ctrlaltdel). */
static void start_kind(enum kind kind)
{
    for (int i = 0; i < line_count; i++)
        if (lines[i].kind == kind) start_line(&lines[i]);
}

/* ------------------------------------------------------------------------------------------
 * Reaping: reading the "ending notes" of programs that ended (see "zombie" at the top)
 * ------------------------------------------------------------------------------------------ */

/* A program with this number ended: if it was one of our lines, mark that line as not running, and for
 * respawn/askfirst lines decide when it may start again (at once, or after the cool-down if it ended
 * almost as soon as it started). Programs that aren't ours (orphans handed to us) need nothing more. */
static void program_ended(pid_t pid)
{
    for (int i = 0; i < line_count; i++) {
        struct line *l = &lines[i];
        if (l->pid != pid) continue;
        l->pid = 0;
        time_t now = time(NULL);
        l->not_before = (now - l->started < QUICK_DEATH) ? now + COOL_DOWN : now;
        return;
    }
}

/* Read every ending note that is waiting, without stopping if there are none (WNOHANG = "don't wait"). */
static void reap_all(void)
{
    pid_t pid;
    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0) program_ended(pid);
}

/* ------------------------------------------------------------------------------------------
 * Running every line of one kind, one after another, waiting for each (sysinit, wait, shutdown).
 * While waiting for one program, other programs may end too (for example an orphan); we read their
 * notes as well, so nothing piles up. We keep waiting until our own program's note arrives.
 * ------------------------------------------------------------------------------------------ */
static void run_kind_and_wait(enum kind kind)
{
    for (int i = 0; i < line_count; i++) {
        struct line *l = &lines[i];
        if (l->kind != kind) continue;
        start_line(l);
        while (l->pid) {
            pid_t pid = waitpid(-1, NULL, 0);                 /* wait for any program to end */
            if (pid > 0) program_ended(pid);
            else if (errno == ECHILD) l->pid = 0;             /* nothing left to wait for at all */
        }
    }
}

/* ------------------------------------------------------------------------------------------
 * Switching off. how = RB_AUTOBOOT (reboot), RB_POWER_OFF (power off) or RB_HALT_SYSTEM (halt).
 * The same steps, in the same order, as BusyBox's init, so switching off behaves as before:
 *   1. run the shutdown lines and wait for them (Golem's: unmount everything, or make it read-only)
 *   2. ask every program to stop (SIGTERM to all at once: kill(-1) means "everyone except process 1")
 *   3. write everything still in memory to the disks (sync), give programs a second to finish
 *   4. stop whatever is left by force (SIGKILL cannot be ignored), sync again
 *   5. tell the kernel to reboot / power off / halt
 * This never returns: if the kernel refuses (step 5), we just wait forever, because process 1 must
 * never end.
 * ------------------------------------------------------------------------------------------ */
static void switch_off(int how)
{
    const char *what = how == RB_AUTOBOOT ? "restarting" : how == RB_POWER_OFF ? "switching off" : "halting";
    say("%s: running the shutdown lines", what);
    run_kind_and_wait(SHUTDOWN);
    say("%s now: asking every program to stop", what);
    kill(-1, SIGTERM);
    sync();
    sleep(1);
    reap_all();
    kill(-1, SIGKILL);
    sync();
    sleep(1);
    reap_all();
    reboot(how);
    say("the kernel refused to %s (%s)", what, strerror(errno));
    for (;;) pause();
}

/* ------------------------------------------------------------------------------------------
 * main: steps 1 to 5 from the top of the file
 * ------------------------------------------------------------------------------------------ */
int main(void)
{
    /* Only the kernel may start us as process 1. Typed by hand, we'd do damage, so we refuse. */
    if (getpid() != 1) {
        fprintf(stderr, "golem-init: I only run as the first program (the kernel starts me)\n");
        return 1;
    }

    /* Step 1: get ready. These settings are inherited by everything we start. The PATH is the same one
       BusyBox's init gave; login shells then put /rooms first (in /etc/profile). */
    setenv("PATH", "/sbin:/usr/sbin:/bin:/usr/bin", 1);
    setenv("HOME", "/", 1);
    setenv("SHELL", "/bin/sh", 1);
    setenv("USER", "root", 1);
    (void)!chdir("/");
    umask(022);                       /* new files: owner may write, others may only read */
    reboot(RB_DISABLE_CAD);           /* Ctrl+Alt+Del: send us SIGINT, don't reboot at once */

    /* Block our doorbells: from now on they wait until the loop asks for them (see the top). */
    sigset_t bells;
    sigemptyset(&bells);
    int ours[] = { SIGCHLD, SIGINT, SIGTERM, SIGUSR1, SIGUSR2, SIGHUP, SIGQUIT, SIGTSTP, SIGTTIN, SIGTTOU };
    for (unsigned i = 0; i < sizeof ours / sizeof ours[0]; i++) sigaddset(&bells, ours[i]);
    sigprocmask(SIG_BLOCK, &bells, NULL);

    /* Step 2: the to-do list. */
    read_inittab();
    say("started; %d lines in %s", line_count, INITTAB);

    /* Steps 3 and 4: the start-up lines (waited for, in order), then the once lines (not waited for). */
    run_kind_and_wait(SYSINIT);
    run_kind_and_wait(WAIT);
    start_kind(ONCE);

    /* Step 5: the loop that never ends. */
    for (;;) {
        /* (a) Start every respawn / askfirst line that isn't running and whose cool-down is over. */
        time_t now = time(NULL);
        for (int i = 0; i < line_count; i++) {
            struct line *l = &lines[i];
            if ((l->kind == RESPAWN || l->kind == ASKFIRST) && l->pid == 0 && now >= l->not_before)
                start_line(l);
        }

        /* (b) Wait up to one second for a doorbell. */
        struct timespec one_second = { 1, 0 };
        int bell = sigtimedwait(&bells, NULL, &one_second);

        /* (c) Handle it. No doorbell (the second passed) just goes round the loop again. */
        switch (bell) {
        case SIGCHLD: reap_all(); break;                      /* programs ended */
        case SIGINT:  start_kind(CTRLALTDEL); break;          /* Ctrl+Alt+Del: Golem's line runs reboot */
        case SIGTERM: switch_off(RB_AUTOBOOT); break;         /* the reboot command */
        case SIGUSR2: switch_off(RB_POWER_OFF); break;        /* the poweroff command */
        case SIGUSR1: switch_off(RB_HALT_SYSTEM); break;      /* the halt command */
        default: break;                                       /* SIGHUP, SIGQUIT, keyboard stops: ignored */
        }
        reap_all();     /* also read notes here, in case several programs ended at the same moment */
    }
}
