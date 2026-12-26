/* events.h: what the watcher (watch.bpf.c, inside the kernel) tells the recorder (recorder.c, an ordinary program).
 * One event = one thing a program asked the system for, and the answer. Long contents come in pieces of 4 KB. */
#ifndef EVENTS_H
#define EVENTS_H

enum { EV_START, EV_END, EV_OPEN, EV_READ, EV_WRITE, EV_CONNECT, EV_ACCEPT, EV_COPY, EV_RING };

#define SMALL 256          /* most events are small; they take less room in the buffer */
#define PIECE 4096

struct event {
    unsigned long long time;     /* nanoseconds since start-up */
    unsigned long long file;     /* the kernel's own address of the open file: tells one file from another */
    long long answer;            /* what the system answered: a number of bytes, a new file number, or minus an error */
    unsigned int pid, parent;
    unsigned int total, at, len; /* contents: the whole length, where this piece starts, how long this piece is */
    int fd, fd2;                 /* the file number asked about (fd2: the other one, for copies) */
    unsigned short kind;         /* EV_... */
    unsigned short family;       /* sockets: 1 = to a program here, 2 = internet (IPv4), 10 = internet (IPv6); 0 = no socket */
    unsigned short port;         /* internet: the other side's port */
    unsigned short hidden;       /* 1 = typed at a password question: not taken along */
    unsigned int peer;           /* family 1: the program on the other side */
    unsigned char addr[16];      /* internet: the other side's address */
    char name[16];               /* the program */
    unsigned char data[];        /* the contents; for EV_OPEN the path, for EV_START the whole command */
};
#endif
