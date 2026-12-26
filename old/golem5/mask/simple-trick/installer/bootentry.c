/*
 * bootentry: adds "Golem 5" to the PC's own start-up list (UEFI), first in line, so the PC opens Golem 5's
 * boot menu (Limine) by itself, where you pick Golem 5 or Windows. Part of Mask -> Simple Trick (the installer).
 * (This is the job efibootmgr does on other systems; this is our own small version.)
 *
 * THE IDEA, IN PLAIN WORDS
 * A UEFI PC keeps a few small notes in its own memory (NVRAM), called variables. Linux shows each one as a
 * file in /sys/firmware/efi/efivars. Two kinds matter here:
 *   Boot0000, Boot0001 …  one start-up choice each: a name ("Golem 5") and where its program is
 *                         (this disk part, the file \EFI\golem\BOOTX64.EFI)
 *   BootOrder             which choices to try, in order (a list of those numbers)
 * We write a new BootXXXX, and put its number at the front of BootOrder. Windows' own choice stays in the list,
 * so nothing is lost: Limine's menu also offers Windows.
 *
 * How "where its program is" is written (the UEFI rules call it a "device path"), three pieces in a row:
 *   1. "hard drive" piece: which part of the disk (its number, where it starts, its size, its unique id)
 *   2. "file" piece:       the program's path on that part, like \EFI\golem\BOOTX64.EFI
 *   3. "end" piece
 * Every text inside is UCS-2: each letter takes two bytes (the letter, then a 0, for plain English letters).
 *
 *   bootentry PART-NUMBER START SIZE PART-UUID NAME PATH
 *     PART-NUMBER  the disk part's number (1, 2 …)        START, SIZE  in 512-byte sectors
 *     PART-UUID    the part's unique id (sfdisk --part-uuid DISK NUMBER prints it)
 *     NAME         what the PC's start-up list shows      PATH  e.g. \EFI\golem\BOOTX64.EFI
 */
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fs.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define VARS "/sys/firmware/efi/efivars"
#define GLOBAL "8be4df61-93ca-11d2-aa0d-00e098032b8c"   /* the id UEFI uses for its own variables */

static uint8_t buf[4096];
static size_t len;

static void add(const void *p, size_t n) { memcpy(buf + len, p, n); len += n; }
static void add16(uint16_t v) { uint8_t b[2] = { v, v >> 8 }; add(b, 2); }
static void add32(uint32_t v) { for (int i = 0; i < 4; i++) { uint8_t b = v >> (8 * i); add(&b, 1); } }
static void add64(uint64_t v) { for (int i = 0; i < 8; i++) { uint8_t b = v >> (8 * i); add(&b, 1); } }
static void add_text(const char *s) { for (; *s; s++) add16((uint8_t)*s); add16(0); }   /* UCS-2, ends with 0 */

static int die(const char *msg) { fprintf(stderr, "bootentry: %s (%s)\n", msg, strerror(errno)); return 1; }

/* A part's unique id as written ("1b4e28ba-2fa1-11d2-883f-0016d3cca427") into the 16 bytes UEFI wants.
 * The first three groups are stored backwards (smallest byte first); the last two as written. */
static int guid_bytes(const char *s, uint8_t out[16])
{
    char hex[33]; int n = 0;
    for (; *s && n < 32; s++) if (isxdigit((unsigned char)*s)) hex[n++] = *s;
    if (n != 32) return 0;
    uint8_t b[16];
    for (int i = 0; i < 16; i++) { char t[3] = { hex[2*i], hex[2*i+1], 0 }; b[i] = strtoul(t, NULL, 16); }
    int order[16] = { 3,2,1,0, 5,4, 7,6, 8,9,10,11,12,13,14,15 };
    for (int i = 0; i < 16; i++) out[i] = b[order[i]];
    return 1;
}

/* efivarfs marks its files "can't be changed" (immutable) to stop accidents; we lift that for one file. */
static void allow_change(const char *path)
{
    int fd = open(path, O_RDONLY); if (fd < 0) return;
    int flags;
    if (ioctl(fd, FS_IOC_GETFLAGS, &flags) == 0) { flags &= ~FS_IMMUTABLE_FL; ioctl(fd, FS_IOC_SETFLAGS, &flags); }
    close(fd);
}

/* Write a variable: 4 bytes of settings (kept after switch-off, seen at start-up and while running = 7),
 * then the data, all in ONE write (efivarfs needs that). */
static int write_var(const char *path, const uint8_t *data, size_t n)
{
    uint8_t all[4096 + 4] = { 7, 0, 0, 0 };
    memcpy(all + 4, data, n);
    allow_change(path);
    int fd = open(path, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return 0;
    ssize_t w = write(fd, all, n + 4);
    close(fd);
    return w == (ssize_t)(n + 4);
}

int main(int argc, char **argv)
{
    if (argc != 7) { fprintf(stderr, "bootentry PART-NUMBER START SIZE PART-UUID NAME PATH\n"); return 1; }
    uint32_t part = strtoul(argv[1], NULL, 10);
    uint64_t start = strtoull(argv[2], NULL, 10), size = strtoull(argv[3], NULL, 10);
    uint8_t guid[16];
    if (!guid_bytes(argv[4], guid)) { fprintf(stderr, "bootentry: \"%s\" isn't a part's unique id\n", argv[4]); return 1; }
    if (access(VARS, W_OK)) return die("can't write UEFI variables: is this a UEFI start, with efivarfs mounted?");

    /* The device path: hard drive piece (42 bytes), file piece, end piece. */
    uint8_t path[1024]; size_t keep = len; len = 0;
    add((uint8_t[]){ 4, 1 }, 2); add16(42);                   /* type 4 (media), subtype 1 (hard drive) */
    add32(part); add64(start); add64(size); add(guid, 16);
    add((uint8_t[]){ 2, 2 }, 2);                              /* 2 = GPT disk, 2 = its id is a GUID */
    size_t file_len = 4 + 2 * (strlen(argv[6]) + 1);
    add((uint8_t[]){ 4, 4 }, 2); add16(file_len); add_text(argv[6]);   /* type 4, subtype 4 (file) */
    add((uint8_t[]){ 0x7f, 0xff }, 2); add16(4);              /* the end piece */
    size_t path_len = len; memcpy(path, buf, len); len = keep;

    /* The start-up choice: active (1), how long the path is, the name, the path. */
    len = 0;
    add32(1); add16(path_len); add_text(argv[5]); add(path, path_len);

    /* Use the first free number (Boot0000 … BootFFFF), unless a choice with our name already exists. */
    char file[256]; int number = -1;
    for (int i = 0; i < 0x10000 && number < 0; i++) {
        snprintf(file, sizeof file, VARS "/Boot%04X-" GLOBAL, i);
        if (access(file, F_OK)) number = i;
    }
    if (number < 0) return die("no free start-up number");
    snprintf(file, sizeof file, VARS "/Boot%04X-" GLOBAL, number);
    if (!write_var(file, buf, len)) return die("couldn't write the start-up choice");

    /* BootOrder: our number first, then every other number as it was (without ours twice). */
    uint8_t order[4096]; size_t n = 0; uint8_t old[4096]; ssize_t got = 0;
    snprintf(file, sizeof file, VARS "/BootOrder-" GLOBAL);
    int fd = open(file, O_RDONLY);
    if (fd >= 0) { got = read(fd, old, sizeof old); close(fd); }
    order[n++] = number & 0xff; order[n++] = number >> 8;
    for (ssize_t i = 4; i + 1 < got; i += 2)                  /* skip the 4 settings bytes */
        if ((old[i] | old[i+1] << 8) != number) { order[n++] = old[i]; order[n++] = old[i+1]; }
    if (!write_var(file, order, n)) return die("couldn't change the start-up order");
    printf("bootentry: \"%s\" is start-up choice Boot%04X, first in line\n", argv[5], number);
    return 0;
}
