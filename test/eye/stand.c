// stand.c: what test/eye.py puts in the place of the PC and its pendrive: a folder on Linux, and Linux' own memory
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <malloc.h>
typedef unsigned long long U; typedef unsigned char u8;
extern U g_file_size; extern u8 g_info[1200]; extern u8 g_found[256];
char W[500]; U now_ = 20261225120000; U most = 0, used_ = 0; U no_write = 0; U took = 0;
static char *way(u8 *n) { static char b[2000]; int k = sprintf(b, "%s/", W); while (*n == '\\' || *n == '/') n++; for (; *n; n++) b[k++] = *n == '\\' ? '/' : *n; b[k] = 0; return b; }
u8 *g_take(U n) { size_t s; if (most && used_ + n > most) return 0; u8 *p = calloc(1, n + 8); used_ += malloc_usable_size(p); return p; }
void g_give(u8 *p) { if (p) { used_ -= malloc_usable_size(p); free(p); } }
u8 *g_read_file(u8 *n) { FILE *f = fopen(way(n), "rb"); struct stat s; g_file_size = 0; if (!f) return 0; fstat(fileno(f), &s); if (S_ISDIR(s.st_mode)) { fclose(f); return 0; }
  u8 *p = g_take(s.st_size + 1); if (!p) { fclose(f); return 0; } g_file_size = fread(p, 1, s.st_size, f); fclose(f); return p; }
U g_write_file(u8 *n, u8 *t, U s) { if (no_write) return 0; FILE *f = fopen(way(n), "wb"); if (!f) return 0; U k = fwrite(t, 1, s, f); fclose(f); return k == s; }
U g_exists(u8 *n) { return access(way(n), F_OK) == 0; }
U g_delete(u8 *n) { return remove(way(n)) == 0; }
void g_make_folder(u8 *n) { mkdir(way(n), 0755); }
typedef struct { DIR *d; char at[2000]; } F;
U g_open(u8 *n, U mode, U make, U folder) { char *w = way(n); DIR *d = opendir(w); if (!d) return 0; F *f = malloc(sizeof(F)); f->d = d; strcpy(f->at, w); return (U)f; }
void g_close(U f) { closedir(((F *)f)->d); free((F *)f); }
U g_next_in(U f_) { F *f = (F *)f_; struct dirent *e; while ((e = readdir(f->d))) if (e->d_name[0] != '.') { char b[3000]; struct stat s; snprintf(b, 3000, "%s/%s", f->at, e->d_name); if (stat(b, &s)) continue;
  snprintf((char *)g_found, 250, "%s", e->d_name); U size = s.st_size, kind = S_ISDIR(s.st_mode) ? 16 : 32; memcpy(g_info + 8, &size, 8); memcpy(g_info + 72, &kind, 8); return 1; } return 0; }
U g_ear_now() { return now_; }
void g_add_date(u8 *t) { strcat((char *)t, "2026-12-25_1200-00"); }
