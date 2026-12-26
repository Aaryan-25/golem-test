// desk.c: carapace/disk/sectors.c on Linux, with a pretend pendrive in memory: thousands of power cuts in seconds. bash test/part/desk.sh
// For each layout: stop after every single write of part make (and with that last block torn: half of it rubbish, or only its first 20 bytes new), look at the lists as a firmware would, and then let part make go on: it has to finish, or say no and write nothing.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <sys/mman.h>
typedef unsigned long long u64; typedef unsigned char u8;
enum { FIRST = 2048, END = 4095, ALL = 1200 * 2048 };      // (a small Golem part, so it's quick)
u8 *disk, *golem_; u64 writes, stop_at, torn, touched; jmp_buf cut; u8 media[64], table[64]; u64 quiet = 1;
u64 where_[4096 * 4]; u8 (*old_)[512]; u64 undo;                                  // every write can be taken back
u64 ask(u64 t, u64 off, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)
{
    if (!t && off == 40) { *(u64 *)d = (u64)calloc(1, 262144); return 0; }
    if (t != (u64)table) return 1;
    if (off == 40) return 0;
    if (off == 24) { memcpy((u8 *)e, disk + c * 512, d); return 0; }
    if (off != 32) return 1;
    if (c < 1 || (c + d / 512 > FIRST && c <= END) || c + d / 512 > ALL) { printf("WRITES WHERE IT MUST NOT: %llu\n", c); touched++; return 1; }
    for (u64 i = 0; i < d / 512; i++) { if (undo == 4096 * 4) { puts("too many"); exit(1); } where_[undo] = c + i; memcpy(old_[undo++], disk + (c + i) * 512, 512); }
    writes++; if (writes == stop_at && torn) { u64 k = torn == 1 ? 256 : 20; memcpy(disk + c * 512, (u8 *)e, k); if (torn == 1) for (u64 i = 256; i < 512; i++) disk[c * 512 + i] = rand(); longjmp(cut, 1); }
    memcpy(disk + c * 512, (u8 *)e, d); if (writes == stop_at) longjmp(cut, 1); return 0;
}
u64 boot, runtime, me, record, play, page_text, file_size; u8 name_disk[16], name_random[16]; u8 *kept_; u64 kept_n;
u8 *take(u64 n) { return calloc(1, n); } void give(u8 *p) { }                 // (never given back: longjmp)
void copy(u8 *a, u8 *b, u64 n) { memmove(a, b, n); } void fill(u8 *a, u64 v, u64 n) { memset(a, v, n); } u64 same_bytes(u8 *a, u8 *b, u64 n) { return !memcmp(a, b, n); }
u64 get16(u64 p) { return *(unsigned short *)p; } u64 get32(u64 p) { return *(unsigned *)p; } u64 get64(u64 p) { return *(u64 *)p; }
void put16(u64 p, u64 v) { *(unsigned short *)p = v; } void put32(u64 p, u64 v) { *(unsigned *)p = v; } void put64(u64 p, u64 v) { *(u64 *)p = v; }
void show(u8 *t) { if (!quiet) printf("%s", t); } void show_line(u8 *t) { if (!quiet) puts(t); } void show_number(u64 n) { if (!quiet) printf("%llu", n); } void show_hex(u64 n, u64 k) { if (!quiet) printf("%llx", n); } void show_n(u8 *t, u64 n) { if (!quiet) printf("%.*s", (int)n, t); }
u64 length(u8 *t) { return strlen(t); } u64 same(u8 *a, u8 *b) { return !strcmp(a, b); } void add(u8 *a, u8 *b) { strcat(a, b); } void add_date(u8 *a) { strcat(a, "now"); } u64 ticks() { static u64 t; return t += 77; }
u64 write_file(u8 *n, u8 *b, u64 k) { kept_ = b; kept_n = k; return 1; } u8 *read_file(u8 *n) { file_size = kept_n; return kept_; }
u64 way_of(u64 a) { return 0; } u64 way_last(u64 a) { return 0; } u64 way_is_part(u64 a) { return 0; } u64 way_ends(u64 a) { return 0; } u64 two_find() { return 1; } void page_drop() { } u64 yes() { return 1; }
u8 *part_find();
#include PART                                                                 // (carapace/disk/parts.c, only with part_find's name changed: that one asks the real firmware)
u64 step_[8];
u8 *part_find()
{
    pt_disk = (u64)table; put64((u64)table + 8, (u64)media); pt_media = 0; pt_last = ALL - 1; pt_first = FIRST; pt_end = END; pt_step = (u64)step_; put32(pt_step + 4, 1); memcpy((u8 *)pt_step + 24, "GolemGolemGolem6", 16);
    return 0;
}
void head(u64 at, u64 other, u64 room, u64 list_at, u8 *l)
{
    u8 *h = disk + at * 512; u64 p = (u64)h; memset(h, 0, 512); memcpy(h, "EFI PART", 8); put32(p + 8, 0x10000); put32(p + 12, 92); put64(p + 24, at); put64(p + 32, other); put64(p + 40, room); put64(p + 48, ALL - 34); memcpy(h + 56, "thependriveitsel", 16);
    put64(p + 72, list_at); put32(p + 80, 128); put32(p + 84, 128); put32(p + 88, check32(l, 16384)); put32(p + 16, check32(h, 92));
}
void lay(u64 front, u64 stale, u64 second, u64 spare, u64 room)
{
    static u8 l[16384]; memset(disk, 0, FIRST * 512); madvise(disk + (END + 1) * 512, (ALL - END - 1) * 512ull, MADV_DONTNEED); memcpy(l, kind_data, 16); memcpy(l + 16, "GolemGolemGolem6", 16); put64((u64)l + 32, FIRST); put64((u64)l + 40, END); for (u64 i = 0; i < 6; i++) l[56 + i * 2] = "GOLEM6"[i];
    disk[450] = 0xee; put32((u64)disk + 454, 1); put32((u64)disk + 458, 135167); disk[510] = 0x55; disk[511] = 0xaa;
    if (stale) memcpy(disk + stale * 512, l, 16384);
    memcpy(disk + front * 512, l, 16384); memcpy(disk + spare * 512, l, 16384); head(1, second, room, front, l); head(second, 1, room, spare, l);
}
u64 good_at(u64 at) { u8 *h = disk + at * 512; u64 l = get64((u64)h + 72); return l < ALL - 32 && part_head(h, at, disk + l * 512) ? l : 0; }
u64 good_lists()                                                             // block 1 and its list, the other head it names and its list; both the same, and Golem's row in them
{ u64 a = good_at(1); if (!a) return 0; u64 b = good_at(get64((u64)disk + 512 + 32)); return b && !memcmp(disk + a * 512, disk + b * 512, 16384) && !memcmp(disk + a * 512 + 16, "GolemGolemGolem6", 16); }
u64 run(u64 stop, u64 torn_) { writes = 0; stop_at = stop; torn = torn_; if (setjmp(cut)) return 1; part_make(); return 0; }
void back() { while (undo) { undo--; memcpy(disk + where_[undo] * 512, old_[undo], 512); } }
u64 bad; void wrong(char *t, u64 n) { printf("  BAD: %s, write %llu\n", t, n); bad++; }
u64 finished(u64 front) { return good_lists() && good_at(1) == front && get64((u64)disk + 512 + 32) == ALL - 1 && good_at(ALL - 1) == ALL - 33 && !part_ready() && pt_state == PART_THERE; }
void layout(char *name, u64 front, u64 stale, u64 second, u64 spare, u64 room)
{
    lay(front, stale, second, spare, room); undo = 0; run(0, 0); u64 all = writes; if (!finished(front)) { wrong(name, 0); quiet = 0; lay(front, stale, second, spare, room); part_look(); part_make(); quiet = 1; }
    back(); u64 on = 0, no = 0, mended = 0;
    for (u64 t = 0; t < 3; t++) for (u64 n = 1; n <= all; n++) {
        if (!run(n, t)) wrong("it ended too early", n);
        u64 last = where_[undo - 1];
        if (last == 1 && t) { if (!good_lists()) { if (good_at(ALL - 1) || get64((u64)disk + 512 + 32) != ALL - 1 && good_at(second)) mended++; else wrong("block 1 torn, and no good spare", n); } }      // the firmware takes the spare one
        else {
            if (!good_lists()) wrong(name, n);
            run(0, 0); if (finished(front)) on++; else wrong("it couldn't be finished", n);
        }
        back(); if (!good_lists() || part_ready() || pt_state != PART_CAN) { wrong("the test itself", n); return; }
    }
    printf("%s: %llu writes; went on and finished %llu, block 1 torn with a good spare %llu\n", name, all, on, mended);
}
void refuse(char *name, u64 says) { quiet = 1; writes = undo = 0; u8 *no = part_ready(); run(0, 0); if (!no || writes) wrong(name, writes); else printf("no, and nothing written: %s: %s\n", name, no); }
int main()
{
    disk = mmap(0, ALL * 512ull, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0); old_ = malloc(4096 * 4 * 512); u64 L = ALL - 1; for (u64 i = FIRST * 512; i < (END + 1) * 512; i++) disk[i] = i * 7 >> 3;
    golem_ = malloc((END + 1 - FIRST) * 512); memcpy(golem_, disk + FIRST * 512, (END + 1 - FIRST) * 512);
    layout("Golem's image, made bigger", 2, 0, 6143, 6111, 34); layout("the owner's: 2016, an old copy at 2", 2016, 2, L, L - 32, 2048); layout("2016, nothing at 2", 2016, 0, L, L - 32, 2048);
    layout("sgdisk -e", 2, 0, L, L - 32, 34); layout("spare list further in front", 2016, 2, L, L - 100, 2048); layout("list at 777", 777, 0, L, L - 32, 2048); layout("list at 20", 20, 0, L, L - 32, 2048); layout("list at 2016, spare in the middle", 2016, 2, 6143, 6111, 2048);
    u64 at[] = { 0, 1, 2017, 2047, 2048, 4000, 4095, 4096, 4097, L - 32, ALL, ~0ull, ~0ull - 30 };
    for (int i = 0; i < 13; i++) { lay(2016, 2, L, L - 32, 2048); u8 *h = disk + 512; put64((u64)h + 72, at[i]); if (at[i] < ALL - 40) put32((u64)h + 88, check32(disk + at[i] * 512, 16384)); put32((u64)h + 16, 0); put32((u64)h + 16, check32(h, 92)); char t[60]; sprintf(t, "list at %lld", at[i]); refuse(t, 0); }
    lay(2016, 2, L, L - 32, 2040); refuse("a part could lie on the list", 0); lay(2016, 2, L, L - 32, 2049); refuse("room begins inside Golem's part", 0); lay(2016, 2, L, L - 31, 2048); refuse("the spare list reaches its head", 0); lay(2016, 2, L, 4096, 2048); refuse("the spare list right behind Golem's part", 0);
    lay(2016, 2, L, L - 32, 2048); disk[(L - 32) * 512 + 60] ^= 1; refuse("the spare list damaged", 0); lay(2016, 2, L, L - 32, 2048); disk[L * 512 + 60] ^= 1; refuse("the spare head damaged", 0); lay(2016, 2, L, L - 32, 2048); disk[2016 * 512 + 60] ^= 1; refuse("the first list damaged", 0);
    // Every single place part_write can be told: only block 1, the first list, and behind Golem's part.
    lay(2016, 2, L, L - 32, 2048); part_ready(); u8 b[1024]; for (u64 i = 0; i < 4200; i++) for (u64 n = 1; n < 3; n++) { undo = 0; stop_at = 0; memcpy(b, disk + i * 512, 1024); u64 may = i == 1 && n == 1 || i >= 2016 && i + n <= 2048 || i > END; if (part_write(i, b, n) != may) wrong("part_write", i); }
    if (memcmp(golem_, disk + FIRST * 512, (END + 1 - FIRST) * 512) || touched) wrong("Golem's part or block 0", 0);
    printf("DESK, bad: %llu\n", bad); return bad != 0;
}
