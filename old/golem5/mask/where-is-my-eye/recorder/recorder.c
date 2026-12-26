/* recorder.c: writes down what the watcher (watch.bpf.c) sees. It runs as a service from start-up on.
 *
 * WHAT IT WRITES, in the record's folder (/record):
 *   asks/2026-12-22_14.tsv            one line per ask, a new file every hour. Columns (TAB between them):
 *                                     time, number of the program, its parent's number, program, what it did, to what,
 *                                     the answer, and the file its contents are in (- if none)
 *   contents/2026-12-22_14/123-curl/0007-reads-hosts     the full contents: one file per stream, i.e. everything one
 *                                     program read from (or wrote to) one open file or connection, in order
 * A stream gets a line when it begins; when it ends, a "done" line says how many bytes went by.
 *
 * NOT TAKEN, because they'd say nothing new: contents of files in /nix/store (they never change: the file itself is the
 * copy) and of the record itself. Passwords typed at a password question are left out too (see watch.bpf.c).
 *
 * The cleaner (clean) keeps the record within its limits. It runs every hour, and the recorder also starts it itself each
 * time a quarter of the limit has been written, so a program that moves a lot at once can't fill the disk.
 *
 *   RECORD_CLEAN=command RECORD_MB=limit recorder FOLDER [PROGRAM...]
 *        PROGRAM: names whose contents aren't taken (their asks are) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <bpf/libbpf.h>
#include "events.h"
#include "watch.skel.h"

static const char *folder;
static volatile sig_atomic_t stop;
static void on_stop(int s) { (void)s; stop = 1; }

/* ---- The hour's files ------------------------------------------------------------------------------------------------ */
static FILE *asks;
static char hour[32];                                    /* e.g. 2026-12-22_14 */
static long long boot;                                   /* the clock when the PC started, to turn event times into real ones */

static time_t clock_of(const struct event *e) { return (boot + (long long)e->time) / 1000000000; }

/* ---- Streams: one per (program, file number, reading or writing) ------------------------------------------------------ */
struct stream {
    struct stream *next;
    unsigned pid; int fd, writing;
    unsigned long long file;                             /* which open file this number stood for when the stream began */
    unsigned long long bytes;
    char name[16], target[512], contents[600];           /* contents: its file inside the record, or "-" */
    int out;                                             /* that file, open; -1 = not open now */
};
#define ROWS 4096
static struct stream *streams[ROWS];
static int open_files;
static unsigned long long written;                       /* contents written since the cleaner last ran */
static struct stream **row(unsigned pid) { return &streams[pid % ROWS]; }

/* Paths told by "open", kept until the first read or write on that number: short-lived programs are often gone before we
 * could ask what their file number stood for. */
struct path { struct path *next; unsigned pid; int fd; char text[512]; };
static struct path *paths[ROWS];

/* line: one line in asks/. Tabs and line breaks inside a text would break the columns, so they become spaces. */
static void line(const struct event *e, const char *what, const char *to, const char *contents, const char *answer, ...) {
    char when[32], a[128], t[1200]; time_t c = clock_of(e); va_list v;
    strftime(when, sizeof when, "%H:%M:%S", localtime(&c));
    va_start(v, answer); vsnprintf(a, sizeof a, answer, v); va_end(v);
    snprintf(t, sizeof t, "%s", to);
    for (char *p = t; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
    char n[17] = {0}; memcpy(n, e->name, 16);
    for (char *p = n; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
    fprintf(asks, "%s\t%u\t%u\t%s\t%s\t%s\t%s\t%s\n", when, e->pid, e->parent, n, what, t, a, contents);
}
/* The answer in words: allowed, or why not. */
static const char *answer(long long a) {
    if (a >= 0) return "ok";
    if (a == -EACCES || a == -EPERM) return "REFUSED";
    if (a == -ENOENT) return "not there";
    if (a == -EINPROGRESS) return "ok (on its way)";
    return strerror((int)-a);
}

static void finish(struct stream **at, const struct event *e) {
    struct stream *s = *at;
    struct event x = *e; x.pid = s->pid; memcpy(x.name, s->name, 16);
    line(&x, "done", s->target, s->contents, "%s %llu bytes", s->writing ? "wrote" : "read", s->bytes);
    if (s->out >= 0) { close(s->out); open_files--; }
    *at = s->next; free(s);
}
static void forget_path(unsigned pid, int fd) {          /* fd -1: all of this program's */
    for (struct path **p = &paths[pid % ROWS]; *p; )
        if ((*p)->pid == pid && (fd < 0 || (*p)->fd == fd)) { struct path *q = *p; *p = q->next; free(q); } else p = &(*p)->next;
}
static void finish_all(unsigned pid, int fd, const struct event *e) {     /* fd -1: all of them */
    for (struct stream **s = row(pid); *s; )
        if ((*s)->pid == pid && (fd < 0 || (*s)->fd == fd)) finish(s, e); else s = &(*s)->next;
}

/* The first event of a new hour starts new files. Streams that go on get a new contents file there too. */
static void new_hour(const struct event *e) {
    char h[32], p[700]; time_t c = clock_of(e);
    strftime(h, sizeof h, "%Y-%m-%d_%H", localtime(&c));
    if (!strcmp(h, hour)) return;
    if (asks) { for (int i = 0; i < ROWS; i++) while (streams[i]) finish(&streams[i], e); fclose(asks); }
    strcpy(hour, h);
    snprintf(p, sizeof p, "%s/asks/%s.tsv", folder, hour);
    asks = fopen(p, "a");
    if (!asks) { perror(p); exit(1); }
    snprintf(p, sizeof p, "%s/contents/%s", folder, hour); mkdir(p, 0700);
}

/* target: what a file number stands for, in words. Sockets say who is on the other side; for files, the path told by
 * "open" is used, else the system is asked (/proc/PID/fd/N). */
static void target(const struct event *e, char *out, size_t size) {
    char p[64], a[64]; ssize_t n;
    if (e->family == 2 || e->family == 10) {
        inet_ntop(e->family == 2 ? AF_INET : AF_INET6, e->addr, a, sizeof a);
        snprintf(out, size, "internet %s port %u", a, e->port); return;
    }
    if (e->family == 1 && e->peer) {
        snprintf(p, sizeof p, "/proc/%u/comm", e->peer); strcpy(a, "?");
        FILE *f = fopen(p, "r"); if (f) { if (fgets(a, sizeof a, f)) a[strcspn(a, "\n")] = 0; fclose(f); }
        snprintf(out, size, "program %u %s", e->peer, a); return;
    }
    for (struct path *q = paths[e->pid % ROWS]; q && !e->family; q = q->next)
        if (q->pid == e->pid && q->fd == e->fd) { snprintf(out, size, "%s", q->text); return; }
    snprintf(p, sizeof p, "/proc/%u/fd/%d", e->pid, e->fd);
    n = readlink(p, out, size - 1);
    if (n > 0) out[n] = 0;                               /* a file's path, or pipe:[123] / socket:[123]: a pipe has the same number in both programs */
    else snprintf(out, size, "number %d (gone before it could be asked)", e->fd);
}

static struct stream *stream_for(const struct event *e) {
    int writing = e->kind == EV_WRITE; struct stream *s;
    for (s = *row(e->pid); s; s = s->next) if (s->pid == e->pid && s->fd == e->fd && s->writing == writing) break;
    if (s && s->file != e->file) { finish_all(e->pid, e->fd, e); s = NULL; }   /* the number stands for another file now */
    if (s) return s;
    s = calloc(1, sizeof *s); if (!s) return NULL;
    s->pid = e->pid; s->fd = e->fd; s->writing = writing; s->file = e->file; s->out = -1; memcpy(s->name, e->name, 16); s->name[15] = 0;
    target(e, s->target, sizeof s->target);
    /* Everything but these gets its contents kept. */
    size_t f = strlen(folder);
    if (!strncmp(s->target, "/nix/store/", 11) || !strncmp(s->target, folder, f) || e->hidden || !e->len) strcpy(s->contents, "-");
    else {
        static unsigned count; char last[80], prog[16]; const char *b = strrchr(s->target, '/');
        snprintf(last, sizeof last, "%.79s", b && b[1] ? b + 1 : s->target);
        for (char *p = last; *p; p++) if (*p == ' ' || *p == ':' || (unsigned char)*p < 32) *p = '_';
        memcpy(prog, s->name, 16); for (char *p = prog; *p; p++) if (*p == '/' || *p == ' ' || (unsigned char)*p < 32) *p = '_';
        /* What the system only makes up when it's read (/proc, /sys, /dev) is marked useless: the cleaner takes it first. */
        int useless = !strncmp(s->target, "/proc/", 6) || !strncmp(s->target, "/sys/", 5) || !strncmp(s->target, "/dev/", 5);
        snprintf(s->contents, sizeof s->contents, "contents/%s/%u-%s/%04u-%s-%s%s", hour, s->pid, prog, ++count, writing ? "writes" : "reads", last, useless ? ".useless" : "");
    }
    s->next = *row(e->pid); *row(e->pid) = s;
    line(e, writing ? "writes" : "reads", s->target, s->contents, "%s", e->hidden ? "hidden: a password question" : answer(e->answer));
    return s;
}
/* keep: adds a piece to its stream's contents file. Files are opened when needed; if too many are open, all are closed
 * and opened again as they're needed. */
static void keep(struct stream *s, const struct event *e) {
    if (s->contents[0] == '-' || !e->len) return;
    if (s->out < 0) {
        char p[1400];
        if (open_files > 800) for (int i = 0; i < ROWS; i++) for (struct stream *t = streams[i]; t; t = t->next) if (t->out >= 0) { close(t->out); t->out = -1; open_files--; }
        snprintf(p, sizeof p, "%s/%s", folder, s->contents);
        char *b = strrchr(p, '/'); *b = 0; mkdir(p, 0700); *b = '/';
        s->out = open(p, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
        if (s->out < 0) return;
        open_files++;
    }
    written += e->len;
    if (write(s->out, e->data, e->len) < 0) { /* the disk is full: the cleaner makes room; this piece is gone */ }
}

/* ---- One event ------------------------------------------------------------------------------------------------------------ */
static int on_event(void *ctx, void *data, size_t size) {
    struct event *e = data; char t[1024], t2[600]; struct stream *s; (void)ctx; (void)size;
    new_hour(e);
    switch (e->kind) {
    case EV_START: {                                     /* the command: its words are separated by zeros */
        unsigned n = e->len < sizeof t ? e->len : sizeof t - 1;
        memcpy(t, e->data, n); t[n] = 0;                 /* (a copy: the shared buffer itself may only be read) */
        for (unsigned i = 0; i + 1 < n; i++) if (!t[i]) t[i] = ' ';
        finish_all(e->pid, -1, e);                       /* the same number, now another program */
        line(e, "starts", t, "-", "ok"); break;
    }
    case EV_END: finish_all(e->pid, -1, e); forget_path(e->pid, -1); line(e, "ends", "-", "-", "ok"); break;
    case EV_OPEN:
        snprintf(t2, sizeof t2, "%.*s", (int)(e->len ? e->len - 1 : 0), e->data);
        if (t2[0] == '/' || !t2[0]) snprintf(t, sizeof t, "%s", t2);
        else {                                           /* a path that starts from the folder the program is in */
            char p[64], d[400]; ssize_t n;
            if (e->fd2 == AT_FDCWD) snprintf(p, sizeof p, "/proc/%u/cwd", e->pid); else snprintf(p, sizeof p, "/proc/%u/fd/%d", e->pid, e->fd2);
            n = readlink(p, d, sizeof d - 1); d[n > 0 ? n : 0] = 0; snprintf(t, sizeof t, "%s/%s", d, t2);
        }
        if (e->answer >= 0) {
            finish_all(e->pid, e->fd, e); forget_path(e->pid, e->fd);
            struct path *p = calloc(1, sizeof *p);
            if (p) { p->pid = e->pid; p->fd = e->fd; snprintf(p->text, sizeof p->text, "%.511s", t); p->next = paths[e->pid % ROWS]; paths[e->pid % ROWS] = p; }
        } else if (e->answer == -ENOENT && !strncmp(t, "/nix/store/", 11)) break;    /* looking for libraries: hundreds of lines that say nothing */
        line(e, "opens", t, "-", "%s", answer(e->answer)); break;
    case EV_READ: case EV_WRITE:
        if (!(s = stream_for(e))) break;
        if (e->answer < 0) line(e, e->kind == EV_WRITE ? "writes" : "reads", s->target, "-", "%s", answer(e->answer));
        else if (e->at == 0) s->bytes += e->total;
        keep(s, e); break;
    case EV_CONNECT: case EV_ACCEPT:
        finish_all(e->pid, e->fd, e); forget_path(e->pid, e->fd); target(e, t, sizeof t);
        line(e, e->kind == EV_CONNECT ? "calls" : "answers", t, "-", "%s", answer(e->answer)); break;
    case EV_COPY:
        target(e, t2, sizeof t2); { struct event o = *e; char x[400]; o.fd = e->fd2; target(&o, x, sizeof x); snprintf(t, sizeof t, "%s -> %s", t2, x); }
        if (e->answer < 0) line(e, "copies", t, "-", "%s", answer(e->answer)); else line(e, "copies", t, "-", "ok %lld bytes", e->answer);
        break;
    case EV_RING: line(e, "warns", "uses io_uring: what it moves through that can't be seen", "-", "%s", answer(e->answer)); break;
    }
    return 0;
}

int main(int count, char **word) {
    if (count < 2) { fprintf(stderr, "recorder FOLDER [PROGRAM...]\n"); return 1; }
    folder = word[1];
    char p[700]; umask(077);
    snprintf(p, sizeof p, "%s/asks", folder); mkdir(p, 0700);
    snprintf(p, sizeof p, "%s/contents", folder); mkdir(p, 0700);
    struct timespec now, up; clock_gettime(CLOCK_REALTIME, &now); clock_gettime(CLOCK_BOOTTIME, &up);
    boot = (now.tv_sec - up.tv_sec) * 1000000000LL + now.tv_nsec - up.tv_nsec;

    /* Load the watcher into the kernel, tell it who we are and whose contents to leave, and hang it on its events. */
    struct watch_bpf *w = watch_bpf__open();
    if (!w) { perror("recorder: opening the watcher"); return 1; }
    w->rodata->self = getpid();
    if (watch_bpf__load(w)) { fprintf(stderr, "recorder: the kernel didn't take the watcher\n"); return 1; }
    for (int i = 2; i < count; i++) {
        char name[16] = {0}, one = 1; memcpy(name, word[i], strnlen(word[i], 15));      /* the kernel knows a program by 15 letters */
        bpf_map__update_elem(w->maps.quiet, name, 16, &one, 1, BPF_ANY);
    }
    if (watch_bpf__attach(w)) { fprintf(stderr, "recorder: the watcher couldn't be hung on its events\n"); return 1; }
    struct ring_buffer *ring = ring_buffer__new(bpf_map__fd(w->maps.ring), on_event, NULL, NULL);
    if (!ring) { perror("recorder: the shared buffer"); return 1; }
    signal(SIGTERM, on_stop); signal(SIGINT, on_stop);
    printf("recorder: recording into %s\n", folder); fflush(stdout);

    unsigned long long before = 0; int cpus = libbpf_num_possible_cpus();
    unsigned long long *each = calloc(cpus, sizeof *each);
    const char *clean = getenv("RECORD_CLEAN"), *mb = getenv("RECORD_MB");
    unsigned long long quarter = (mb ? atoll(mb) : 2048) * 1024 * 1024 / 4;
    signal(SIGCHLD, SIG_IGN);                            /* the cleaner is started and left to itself */
    while (!stop) {
        if (clean && written > quarter) {
            written = 0;
            if (fork() == 0) { execl(clean, clean, (char *)0); _exit(1); }
        }
        ring_buffer__poll(ring, 500);
        if (asks) fflush(asks);
        /* Were any events lost because the buffer was full? Then the record says so itself. */
        unsigned zero = 0; unsigned long long all = 0;
        if (!bpf_map__lookup_elem(w->maps.lost, &zero, sizeof zero, each, cpus * sizeof *each, 0)) for (int i = 0; i < cpus; i++) all += each[i];
        if (all != before && asks) { fprintf(asks, "-\t0\t0\trecorder\twarns\ttoo much at once: %llu events were lost\t-\t-\n", all - before); before = all; }
    }
    if (asks) fclose(asks);
    ring_buffer__free(ring); watch_bpf__destroy(w);
    return 0;
}
