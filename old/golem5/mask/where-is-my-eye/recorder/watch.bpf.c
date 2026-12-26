/* watch.bpf.c: the watcher. It runs inside the Linux kernel (as eBPF: small programs the kernel checks and then lets sit
 * on its own events) and sees every program ask the system for something: open this file, read, write, connect, send.
 *
 * HOW: a program asks the system through "system calls". The kernel announces each one twice: when it is asked
 * (sys_enter) and when it is answered (sys_exit). On the way in we remember what was asked; on the way out we have the
 * answer and, for reads and writes, the contents, and send both to recorder.c through one big shared buffer ("ring").
 * If that buffer is ever full, events are lost: they are counted, and the record says so.
 *
 * WHAT IT CAN'T SEE: contents a program reads by mapping a file into its memory (the open is recorded, the file is still
 * there to look at), and contents moved through io_uring (that a program uses it is recorded). */
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>
#include <bpf/bpf_core_read.h>
#include <bpf/bpf_endian.h>
#include "events.h"

char LICENSE[] SEC("license") = "GPL";

/* ---- The kernel's own structures: only the fields we look at. When the watcher is loaded, their real places are looked
 *      up in the running kernel ("preserve_access_index"), so it fits any kernel version. ------------------------------ */
#pragma clang attribute push(__attribute__((preserve_access_index)), apply_to = record)
struct pt_regs { unsigned long di, si, dx, r10, r8, r9; };
struct inode { unsigned short i_mode; unsigned int i_rdev; };
struct file { struct inode *f_inode; void *private_data; };
struct fdtable { unsigned int max_fds; struct file **fd; };
struct files_struct { struct fdtable *fdt; };
struct mm_struct { unsigned long arg_start, arg_end; };
struct task_struct { struct files_struct *files; struct mm_struct *mm; struct task_struct *real_parent; int tgid; int pid; };
struct upid { int nr; };
struct pid { struct upid numbers[1]; };
struct in6_addr { unsigned char bytes[16]; } ;
struct sock_common { unsigned short skc_family; unsigned short skc_dport; unsigned int skc_daddr; struct in6_addr skc_v6_daddr; };
struct sock { struct sock_common __sk_common; struct pid *sk_peer_pid; };
struct socket { struct sock *sk; };
struct ktermios { unsigned int c_lflag; };
struct tty_struct { struct ktermios termios; };
struct tty_file_private { struct tty_struct *tty; };
#pragma clang attribute pop
/* What programs hand over for "several buffers at once" (these are fixed by Linux, they never move). */
struct buffers { void *base; unsigned long len; };
struct message { void *name; int namelen; struct buffers *iov; unsigned long iovlen; };

/* ---- Shared with recorder.c ------------------------------------------------------------------------------------------ */
struct { __uint(type, BPF_MAP_TYPE_RINGBUF); __uint(max_entries, 64 << 20); } ring SEC(".maps");
struct { __uint(type, BPF_MAP_TYPE_PERCPU_ARRAY); __uint(max_entries, 1); __type(key, unsigned); __type(value, unsigned long long); } lost SEC(".maps");
/* Programs whose contents aren't taken (their asks are): the virtual PCs, whose disks would fill the record. */
struct { __uint(type, BPF_MAP_TYPE_HASH); __uint(max_entries, 64); __type(key, char[16]); __type(value, char); } quiet SEC(".maps");
const volatile unsigned int self = 0;            /* the recorder itself: watching it would never end */

/* ---- What was asked, kept until the answer comes (one per thread) ------------------------------------------------------- */
struct ask { long id; unsigned long a, b, c, d; };
struct { __uint(type, BPF_MAP_TYPE_HASH); __uint(max_entries, 65536); __type(key, unsigned long long); __type(value, struct ask); } asked SEC(".maps");

/* The numbers of the system calls (x86-64). */
enum { S_read = 0, S_write = 1, S_open = 2, S_pread = 17, S_pwrite = 18, S_readv = 19, S_writev = 20, S_sendfile = 40,
       S_connect = 42, S_accept = 43, S_sendto = 44, S_recvfrom = 45, S_sendmsg = 46, S_recvmsg = 47, S_creat = 85,
       S_openat = 257, S_splice = 275, S_accept4 = 288, S_preadv = 295, S_pwritev = 296, S_copy_file_range = 326,
       S_preadv2 = 327, S_pwritev2 = 328, S_uring_setup = 425, S_openat2 = 437 };

static __always_inline int wanted(long id) {
    switch (id) {
    case S_read: case S_write: case S_open: case S_pread: case S_pwrite: case S_readv: case S_writev: case S_sendfile:
    case S_connect: case S_accept: case S_sendto: case S_recvfrom: case S_sendmsg: case S_recvmsg: case S_creat:
    case S_openat: case S_splice: case S_accept4: case S_preadv: case S_pwritev: case S_copy_file_range:
    case S_preadv2: case S_pwritev2: case S_uring_setup: case S_openat2: return 1;
    }
    return 0;
}

SEC("raw_tracepoint/sys_enter")
int on_ask(struct bpf_raw_tracepoint_args *ctx) {
    long id = ctx->args[1];
    unsigned long long who = bpf_get_current_pid_tgid();
    if (!wanted(id) || who >> 32 == self) return 0;
    struct pt_regs *r = (void *)ctx->args[0];
    struct ask q = { .id = id, .a = BPF_CORE_READ(r, di), .b = BPF_CORE_READ(r, si), .c = BPF_CORE_READ(r, dx), .d = BPF_CORE_READ(r, r10) };
    bpf_map_update_elem(&asked, &who, &q, BPF_ANY);
    return 0;
}

/* ---- Filling in an event ------------------------------------------------------------------------------------------------ */
static __always_inline void who_is_it(struct event *e, int kind, long answer, int fd) {
    struct task_struct *t = (void *)bpf_get_current_task();
    __builtin_memset(e, 0, sizeof *e);
    e->time = bpf_ktime_get_boot_ns();
    e->kind = kind; e->answer = answer; e->fd = fd; e->fd2 = -1;
    e->pid = bpf_get_current_pid_tgid() >> 32;
    e->parent = BPF_CORE_READ(t, real_parent, tgid);
    bpf_get_current_comm(e->name, sizeof e->name);
}
/* what_is_it: looks file number FD up in the program's table: which file, and if it's a socket, who is on the other side. */
static __always_inline void what_is_it(struct event *e, int fd) {
    struct task_struct *t = (void *)bpf_get_current_task();
    struct fdtable *table = BPF_CORE_READ(t, files, fdt);
    struct file **slot = BPF_CORE_READ(table, fd), *f = 0;
    if (fd < 0 || (unsigned)fd >= BPF_CORE_READ(table, max_fds)) return;
    bpf_probe_read_kernel(&f, sizeof f, slot + fd);
    if (!f) return;
    e->file = (unsigned long long)f;
    struct inode *i = BPF_CORE_READ(f, f_inode);
    unsigned type = BPF_CORE_READ(i, i_mode) & 0170000;
    if (type == 0140000) {                                       /* a socket */
        struct socket *s = BPF_CORE_READ(f, private_data);
        struct sock *k = BPF_CORE_READ(s, sk);
        e->family = BPF_CORE_READ(k, __sk_common.skc_family);
        if (e->family == 1) e->peer = BPF_CORE_READ(k, sk_peer_pid, numbers[0].nr);
        else if (e->family == 2) { unsigned a = BPF_CORE_READ(k, __sk_common.skc_daddr); __builtin_memcpy(e->addr, &a, 4); }
        else if (e->family == 10) BPF_CORE_READ_INTO(&e->addr, k, __sk_common.skc_v6_daddr);
        if (e->family == 2 || e->family == 10) e->port = bpf_ntohs(BPF_CORE_READ(k, __sk_common.skc_dport));
    } else if (type == 0020000) {                                /* a device: is it a terminal asking for a password? */
        unsigned major = BPF_CORE_READ(i, i_rdev) >> 20;
        if (major == 4 || major == 5 || (major >= 136 && major <= 143)) {
            struct tty_file_private *p = BPF_CORE_READ(f, private_data);
            unsigned flags = BPF_CORE_READ(p, tty, termios.c_lflag);
            /* Whole lines (ICANON, 2) but nothing shown while typing (ECHO, 8, off): that is how passwords are asked. */
            e->hidden = (flags & 2) && !(flags & 8);
        }
    }
}

/* ---- Sending contents, in pieces ------------------------------------------------------------------------------------------ */
struct job { struct event e; unsigned long from; unsigned int len; unsigned int base; };

static __always_inline void missed(void) {
    unsigned zero = 0; unsigned long long *n = bpf_map_lookup_elem(&lost, &zero);
    if (n) (*n)++;
}
/* fill: one event with contents. "room" is a fixed number (the kernel's checker wants proof that n never passes it;
 * barrier_var keeps the compiler from removing that proof as "obvious"). */
static __always_inline long fill(struct job *j, unsigned at, unsigned n, const unsigned room) {
    struct event *e = bpf_ringbuf_reserve(&ring, sizeof *e + room, 0);
    if (!e) { missed(); return 1; }
    __builtin_memcpy(e, &j->e, sizeof *e);
    e->at = j->base + at;
    barrier_var(n);
    if (n > room) n = room;
    e->len = bpf_probe_read_user(e->data, n, (void *)(j->from + at)) ? 0 : n;
    bpf_ringbuf_submit(e, 0);
    return 0;
}
static long one_piece(unsigned int i, void *arg) {
    struct job *j = *(struct job **)arg;
    if (!j) return 1;
    unsigned at = i * PIECE;
    if (at >= j->len) return 1;                                  /* 1 = stop */
    unsigned n = j->len - at;
    if (n <= SMALL) return fill(j, at, n, SMALL);
    return fill(j, at, n, PIECE);
}
static __always_inline void contents(struct job *j, unsigned long from, unsigned int len, unsigned int base) {
    j->from = from; j->len = len; j->base = base;
    bpf_loop(4096, one_piece, &j, 0);                            /* up to 16 MB in one call */
}
/* An event without contents (or whose contents stay out). */
static __always_inline void bare(struct event *from) {
    struct event *e = bpf_ringbuf_reserve(&ring, sizeof *e, 0);
    if (!e) { missed(); return; }
    __builtin_memcpy(e, from, sizeof *e); e->len = 0;
    bpf_ringbuf_submit(e, 0);
}
/* The jobs are too big for eBPF's small stack, so they live here (one per processor). */
struct { __uint(type, BPF_MAP_TYPE_PERCPU_ARRAY); __uint(max_entries, 1); __type(key, unsigned); __type(value, struct job); } desk SEC(".maps");

struct several { struct job *j; struct buffers *iov; unsigned long count; unsigned int left, base; };
static long one_buffer(unsigned int i, void *arg) {
    struct several *s = arg; struct buffers b;
    if (i >= s->count || !s->left) return 1;
    if (bpf_probe_read_user(&b, sizeof b, s->iov + i)) return 1;
    unsigned n = b.len > s->left ? s->left : b.len;
    struct job *j = s->j; if (!j) return 1;
    contents(j, (unsigned long)b.base, n, s->base);
    s->left -= n; s->base += n;
    return 0;
}

/* path: an event whose contents are one text (a path) */
static __always_inline void with_text(struct event *from, const void *text) {
    struct event *e = bpf_ringbuf_reserve(&ring, sizeof *e + PIECE, 0);
    if (!e) { missed(); return; }
    __builtin_memcpy(e, from, sizeof *e);
    long n = bpf_probe_read_user_str(e->data, PIECE, text);
    e->len = n > 0 ? n : 0;
    bpf_ringbuf_submit(e, 0);
}

/* ---- The answer has come --------------------------------------------------------------------------------------------------- */
SEC("raw_tracepoint/sys_exit")
int on_answer(struct bpf_raw_tracepoint_args *ctx) {
    unsigned long long who = bpf_get_current_pid_tgid();
    struct ask *found = bpf_map_lookup_elem(&asked, &who);
    if (!found) return 0;
    struct ask q = *found;
    bpf_map_delete_elem(&asked, &who);
    long answer = ctx->args[1];
    unsigned zero = 0; struct job *j = bpf_map_lookup_elem(&desk, &zero);
    if (!j) return 0;

    int kind = EV_READ;
    switch (q.id) {
    case S_open: case S_creat:       who_is_it(&j->e, EV_OPEN, answer, answer); with_text(&j->e, (void *)q.a); return 0;
    case S_openat: case S_openat2:   who_is_it(&j->e, EV_OPEN, answer, answer); j->e.fd2 = q.a; with_text(&j->e, (void *)q.b); return 0;
    case S_connect:                  who_is_it(&j->e, EV_CONNECT, answer, q.a); what_is_it(&j->e, q.a); bare(&j->e); return 0;
    case S_accept: case S_accept4:   if (answer < 0) return 0;
                                     who_is_it(&j->e, EV_ACCEPT, answer, answer); what_is_it(&j->e, answer); bare(&j->e); return 0;
    case S_sendfile:                 who_is_it(&j->e, EV_COPY, answer, q.b); j->e.fd2 = q.a; bare(&j->e); return 0;
    case S_splice: case S_copy_file_range: who_is_it(&j->e, EV_COPY, answer, q.a); j->e.fd2 = q.c; bare(&j->e); return 0;
    case S_uring_setup:              who_is_it(&j->e, EV_RING, answer, answer); bare(&j->e); return 0;
    case S_write: case S_pwrite: case S_writev: case S_pwritev: case S_pwritev2: case S_sendto: case S_sendmsg: kind = EV_WRITE;
    }
    if (answer == 0 || answer == -11 || answer == -4) return 0;  /* nothing moved: end of file, or "try again later" */
    who_is_it(&j->e, kind, answer, q.a); what_is_it(&j->e, q.a);
    if (answer < 0) { bare(&j->e); return 0; }                   /* refused */
    j->e.total = answer;
    if (j->e.hidden || bpf_map_lookup_elem(&quiet, j->e.name)) { bare(&j->e); return 0; }

    struct several s = { .j = j, .left = answer };
    struct message m;
    switch (q.id) {
    case S_readv: case S_writev: case S_preadv: case S_pwritev: case S_preadv2: case S_pwritev2:
        s.iov = (void *)q.b; s.count = q.c; break;
    case S_sendmsg: case S_recvmsg:
        if (bpf_probe_read_user(&m, sizeof m, (void *)q.b)) return 0;
        s.iov = m.iov; s.count = m.iovlen; break;
    default: contents(j, q.b, answer, 0); return 0;
    }
    bpf_loop(1024, one_buffer, &s, 0);
    return 0;
}

/* ---- Programs starting and ending ------------------------------------------------------------------------------------------- */
SEC("raw_tracepoint/sched_process_exec")
int on_start(void *ctx) {
    struct event *e = bpf_ringbuf_reserve(&ring, sizeof *e + PIECE, 0);
    if (!e) { missed(); return 0; }
    who_is_it(e, EV_START, 0, -1);
    struct task_struct *t = (void *)bpf_get_current_task();
    unsigned long a = BPF_CORE_READ(t, mm, arg_start), n = BPF_CORE_READ(t, mm, arg_end) - a;
    if (n > PIECE - 1) n = PIECE - 1;
    e->total = n; e->len = bpf_probe_read_user(e->data, n & (PIECE - 1), (void *)a) ? 0 : n;
    bpf_ringbuf_submit(e, 0);
    return 0;
}
SEC("raw_tracepoint/sched_process_exit")
int on_end(void *ctx) {
    unsigned long long who = bpf_get_current_pid_tgid();
    bpf_map_delete_elem(&asked, &who);
    if (who >> 32 != (unsigned)who || who >> 32 == self) return 0;     /* only a thread of it ended */
    struct event *e = bpf_ringbuf_reserve(&ring, sizeof *e, 0);
    if (!e) { missed(); return 0; }
    who_is_it(e, EV_END, 0, -1);
    bpf_ringbuf_submit(e, 0);
    return 0;
}
