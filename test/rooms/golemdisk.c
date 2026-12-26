// golemdisk.c: is the disk that Mantle makes for "mantle golem" (mantle/making/uefi.c) a right FAT? Mantle's own functions, but the pendrive is an ordinary folder. For test/rooms/golemdisk.sh, which builds it twice: HOST = the half that asks Linux.
#ifdef HOST
#include <dirent.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
static char p_[600]; static DIR *d_[8]; static char n_[8][300];
static char *real_(unsigned char *n) { sprintf(p_, "%s", n); for (int i = 0; p_[i]; i++) if (p_[i] == '\\') p_[i] = '/'; return p_; }
unsigned char *h_read(unsigned char *n, unsigned long long *size) { struct stat s; if (stat(real_(n), &s) || S_ISDIR(s.st_mode)) return 0; unsigned char *b = malloc(s.st_size + 8); FILE *f = fopen(p_, "rb"); *size = fread(b, 1, s.st_size, f); fclose(f); return b; }
int h_open(unsigned char *n) { for (int i = 1; i < 8; i++) if (!d_[i]) { d_[i] = opendir(real_(n)); sprintf(n_[i], "%s", p_); return d_[i] ? i : 0; } return 0; }
void h_close(int h) { closedir(d_[h]); d_[h] = 0; }
int h_next(int h, char *to, int *dir) { struct dirent *e; while ((e = readdir(d_[h]))) { if (e->d_name[0] == '.') continue; char t[700]; sprintf(t, "%s/%s", n_[h], e->d_name); struct stat s; stat(t, &s); *dir = S_ISDIR(s.st_mode); sprintf(to, "%s", e->d_name); return 1; } return 0; }
void *h_pages(unsigned long long n) { return aligned_alloc(4096, n); }
void h_write(char *name, void *p, unsigned long long n) { FILE *f = fopen(name, "wb"); fwrite(p, 1, n, f); fclose(f); }
#else
extern int printf(const char *, ...); extern int chdir(char *); extern void *h_pages(unsigned long long); extern void h_write(char *, void *, unsigned long long);
extern unsigned char *h_read(unsigned char *, unsigned long long *); extern int h_open(unsigned char *); extern void h_close(int); extern int h_next(int, char *, int *);
unsigned char *read_file(unsigned char *); unsigned long long next_in(unsigned long long);
#include "mantle_all.c"
u8 *read_file(u8 *n) { return h_read(n, &file_size); }
u64 next_in(u64 h) { int dir; if (!h_next(h, (char *)found, &dir)) return 0; put64((u64)info + 72, dir * 16); return 1; }
static u64 pages(u64 a, u64 b, u64 n, u64 at) { put64(at, (u64)h_pages(n * 4096)); return 0; }
static u64 zero(u64 a) { return 0; }
static u64 slots[64]; static u8 note[4096];
int main(int c, char **v)
{
    boot = (u64)slots; for (int i = 0; i < 64; i++) slots[i] = (u64)zero; slots[5] = (u64)pages; room_note = (u64)note; root = (u64)slots; chdir(v[1]);
    if (!golem_disk()) { printf("BAD: no disk\n"); return 1; }
    h_write(v[2], (void *)fat_at, FAT_SIZE); printf("%llu pieces used\n", fat_next); return 0;
}
#endif
