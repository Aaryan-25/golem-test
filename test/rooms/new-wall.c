// new-wall.c: does every NEW room get the whole second wall, and does every older room keep what its file says? (new-wall.sh)
// The real pages of Lantern (lantern/menu/rooms.c, lantern/sets/), the real "mantle may new" and the real "mantle browser" run here, with a few files in memory instead of a pendrive. Dice press the words. After each press every room's file is read again, by a small reader of this test's own (file_says): it must say what it has to say, and nobody else's file may have changed by one letter.
// WHO=1: Lantern   2: Mantle   3: Golem (the browser's room)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define rename rename_golem
#include "all.c"
#undef rename
typedef unsigned long long U;
static struct { char n[120]; u8 *d; U size; } F[200]; static int files_, opened[9], at_[9]; static U wrong_, new_ones, pressed_, old_ones;
static int fi(const char *n) { for (int i = 0; i < files_; i++) if (!strcasecmp(F[i].n, n)) return i; return -1; }
u64 write_file(u8 *n, u8 *d, u64 k) { int i = fi((char *)n); if (i < 0) { i = files_++; if (files_ > 200) { puts("too many files_"); exit(3); } strcpy(F[i].n, (char *)n); F[i].d = 0; } free(F[i].d); F[i].d = malloc(k + 1); memcpy(F[i].d, d, k); F[i].d[k] = 0; F[i].size = k; return 1; }
u8 *read_file(u8 *n) { int i = fi((char *)n); if (i < 0) return 0; u8 *t = malloc(F[i].size + 1); memcpy(t, F[i].d, F[i].size + 1); file_size = F[i].size; return t; }
u64 delete(u8 *n) { int i = fi((char *)n); if (i < 0) return 0; free(F[i].d); F[i] = F[--files_]; return 1; }
static int in_(int i, const char *d) { int k = strlen(d); return !strncasecmp(F[i].n, d, k) && F[i].n[k] == '\\' && !strchr(F[i].n + k + 1, '\\'); }
static char fold[9][120];
u64 open(u8 *n, u64 a, u64 b, u64 c) { int any = 0; for (int i = 0; i < files_; i++) any |= in_(i, (char *)n); if (!any) return 0; for (int h = 1; h < 9; h++) if (!opened[h]) { opened[h] = 1; at_[h] = 0; strcpy(fold[h], (char *)n); return h; } puts("too many open"); exit(3); }
void close(u64 h) { opened[h] = 0; }
u64 exists(u8 *n) { return fi((char *)n) >= 0; }
void make_folder(u8 *n) { }
u64 next_in(u64 h) { while (at_[h] < files_) { int i = at_[h]++; if (in_(i, fold[h])) { strcpy((char *)found, F[i].n + strlen(fold[h]) + 1); memset(info, 0, 100); return 1; } } return 0; }
u8 *take(u64 n) { return calloc(1, n + 64); }
void give(u8 *p) { free(p); }
static char out_[1 << 16]; static U outs; void show_n(u8 *t, u64 n) { for (u64 i = 0; i < n && outs < sizeof out_ - 1; i++) out_[outs++] = t[i]; out_[outs] = 0; }
static U seed_ = 1; static U roll_(U n) { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 7; seed_ ^= seed_ << 17; return (seed_ >> 20) % n; }
#define NO(...) do { wrong_++; printf("NO   "); printf(__VA_ARGS__); puts(""); if (wrong_ > 20) { puts("(too many)"); exit(1); } } while (0)
// this test's own reader: every line "second wall X", the strongest counts. lines = how many there are
static int lines_; static int file_says(const char *t) { int v = 0; lines_ = 0; for (const char *p = t; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : 0) { if (strncmp(p, "second wall ", 12)) continue; lines_++; int w = !strncmp(p + 12, "full", 4) ? 2 : !strncmp(p + 12, "yes", 3); if (w > v) v = w; } return v; }
static char *room_text(const char *n) { char p[120]; sprintf(p, "mantle\\rooms\\%s.txt", n); int i = fi(p); return i < 0 ? 0 : (char *)F[i].d; }
static const char *OLD[] = { "disk linux\r\nmemory 64\r\n", "disk old.img\r\nmemory 256\r\ninternet yes\r\ndisk stays yes\r\n", "disk old.img\nsecond wall no\nsound yes\n", "disk linux\nsecond wall yes\n", "# mine\r\ndisk linux\r\nsecond wall full\r\nbig picture no\r\n" }; static const int OLD_IS[] = { 0, 0, 0, 1, 2 };
#if WHO == 1
static const char *DISKS[] = { "linux", "golem", "browser.img", "win.img", "a b.img", "other.iso", "Big-System_2.iso", "x.img" }; static const char *W3[] = { "no", "yes", "full" }; static const char *M3[] = { "SECOND WALL OFF", "SECOND WALL ON", "SECOND WALL FULL" };
static struct { char n[60]; int is; char was[3000]; } R[20]; static int rooms_;
static void look(const char *did, int who) {                // who: the room that was just changed. All others must be as they were, letter by letter
    for (int i = 0; i < rooms_; i++) { char *t = room_text(R[i].n); if (!t) { NO("%s: the file of %s is gone", did, R[i].n); continue; }
        int v = file_says(t); if (v != R[i].is) NO("%s: %s says %s and must say %s", did, R[i].n, W3[v], W3[R[i].is]);
        if (i != who && strcmp(t, R[i].was)) NO("%s: the file of %s changed too", did, R[i].n); strcpy(R[i].was, t);
        if (!may_read((u8 *)R[i].n) || (int)next_is(MA_SECOND) != v) NO("%s: Mantle reads %llu in the file of %s", did, next_is(MA_SECOND), R[i].n); }
}
static void menu_says(int i) { char m[80]; sprintf(m, "menu MORE %s\n", R[i].n); char *p = strstr((char *)menu_text, m); if (!p) { NO("no page MORE for %s", R[i].n); return; } char *e = strstr(p + 5, "\nmenu "); char c = 0; if (e) { c = *e; *e = 0; }
    if (!strstr(p, M3[R[i].is])) NO("its page MORE doesn't say %s", M3[R[i].is]); if (e) *e = c; }
static int row_of(const char *n) { sets_build(); for (U i = 0; i < sets_many; i++) { if (set_kind(i) != 'r') continue; U r = room_of(i); if (r == RIGHT_SECOND && !strcmp((char *)room_name, n)) return i; } return -1; }
int main(int n, char **v) { U seeds = atoi(v[1]); menu_text = calloc(1, MENU_ROOM + 4096);
    for (U s = 1; s <= seeds; s++) { seed_ = s * 0x9e3779b97f4a7c15 + 7; while (files_) delete((u8 *)F[0].n); rooms_ = 0; rooms_at = 0; rooms_inner = 0; built_in_menu();
        for (int i = 3; i < 8; i++) { char p[80]; sprintf(p, "%smantle\\disks\\%s", roll_(2) ? "2:\\" : "", DISKS[i]); write_file((u8 *)p, (u8 *)"x", 1); }
        for (int k = roll_(4); k > 0; k--) { int o = roll_(5); sprintf(R[rooms_].n, "old%d", k); R[rooms_].is = OLD_IS[o]; strcpy(R[rooms_].was, OLD[o]); char p[80]; sprintf(p, "mantle\\rooms\\%s.txt", R[rooms_].n); write_file((u8 *)p, (u8 *)OLD[o], strlen(OLD[o])); rooms_++; old_ones++; }
        rooms_menu(); look("nothing", -1);
        for (int step = 0; step < 40; step++) { char w[120], did[160]; U what = roll_(10); trouble[0] = 0;
            if (what < 3 && rooms_ < 8) { const char *d = DISKS[roll_(8)]; char had[20][60]; int h = rooms_; for (int i = 0; i < h; i++) strcpy(had[i], R[i].n);
                sprintf(w, "@new %s", d); sprintf(did, "seed %llu, NEW ROOM %s", s, d); U m = rooms_do((u8 *)w); if (m == 99) { NO("%s: %s", did, trouble); continue; }
                int found_ = 0; U many = may_list(); for (U i = 0; i < many; i++) { char *q = (char *)may_row(i); int is = 0; for (int j = 0; j < h; j++) is |= !strcmp(q, had[j]); if (is) continue; found_++; strcpy(R[rooms_].n, q); R[rooms_].is = 2; strcpy(R[rooms_].was, room_text(q)); file_says(room_text(q)); if (lines_ != 1) NO("%s: %d lines about the wall", did, lines_); rooms_++; }
                if (found_ != 1) NO("%s: %d new files_", did, found_); new_ones++; look(did, -1); menu_says(rooms_ - 1); continue; }
            if (!rooms_) continue; int i = roll_(rooms_); int was = R[i].is;
            if (what == 3) { sprintf(w, "@drop %s", R[i].n); rooms_do((u8 *)w); if (room_text(R[i].n)) NO("DELETE left the file"); R[i] = R[--rooms_]; look("DELETE", -1); continue; }
            if (what < 6) { sprintf(w, "@may %c %s", '0' + RIGHT_SECOND, R[i].n); sprintf(did, "seed %llu, Enter on SECOND WALL of %s", s, R[i].n); R[i].is = (was + 1) % 3; rooms_do((u8 *)w); pressed_++; look(did, i); menu_says(i); continue; }
            if (what < 8) { int r = row_of(R[i].n); if (r < 0) { NO("SETTINGS has no row SECOND WALL for %s", R[i].n); continue; } set_look(r); if ((int)set_is[r] != was) NO("seed %llu, SETTINGS shows %llu for %s and its file says %d", s, set_is[r], R[i].n, was);
                U up = roll_(3); sprintf(did, "seed %llu, SETTINGS, %s, SECOND WALL, %s", s, R[i].n, up == 2 ? "as it came" : up ? "right" : "left"); R[i].is = up == 2 ? 2 : up ? (was + 1) % 3 : (was + 2) % 3; set_change(r, up); pressed_++; look(did, i); rooms_menu(); menu_says(i); continue; }
            U r = roll_(RIGHTS_ALL); if (r == RIGHT_SECOND) continue; may_read((u8 *)R[i].n); if (!right_there(r)) continue; sprintf(w, "@may %c %s", (int)('0' + r), R[i].n); sprintf(did, "seed %llu, Enter on %s of %s", s, right_word(r), R[i].n); rooms_do((u8 *)w); look(did, i); }
    }
    printf("  %llu new rooms, %llu older ones, %llu times SECOND WALL was changed\n", new_ones, old_ones, pressed_); if (new_ones < seeds || pressed_ < seeds || old_ones < seeds / 2) NO("the dice hardly did anything"); return wrong_ != 0; }
#elif WHO == 2
int main(int n, char **v) { U seeds = atoi(v[1]); static const char *D[] = { "", " linux", " win.img", " a.iso", " golem" };
    for (U s = 1; s <= seeds; s++) { seed_ = s * 0x9e3779b97f4a7c15 + 7; while (files_) delete((u8 *)F[0].n); char w[90], name[20]; sprintf(name, "r%llu", roll_(1000)); const char *d = D[roll_(5)]; sprintf(w, " new %s%s", name, d); outs = 0; may_command((u8 *)w);
        char *t = room_text(name); if (!t) { NO("mantle may%s made nothing: %s", w, out_); continue; } if (file_says(t) != 2 || lines_ != 1) NO("mantle may%s: the wall isn't full:\n%s", w, t); new_ones++;
        // an older file, and a save from before: the room gets the stronger of both, and a save without a name inside nothing by itself
        int o = roll_(5), had = roll_(3); write_file((u8 *)"mantle\\rooms\\old.txt", (u8 *)OLD[o], strlen(OLD[o])); may_read((u8 *)"old"); if ((int)next_is(MA_SECOND) != OLD_IS[o]) NO("an older file gives %llu instead of %d", next_is(MA_SECOND), OLD_IS[o]); old_ones++;
        u8 save[MA_ROOM]; memset(save, 0, sizeof save); strcpy((char *)save + MA_NAME, "old"); put64((u64)save + MA_SECOND, had); may_both(save, 0); int must = had > OLD_IS[o] ? had : OLD_IS[o]; if ((int)next_is(MA_SECOND) != must) NO("save %d, file %d: the room gets %llu", had, OLD_IS[o], next_is(MA_SECOND));
        memset(save, 0, sizeof save); may_both(save, 0); if (next_is(MA_SECOND)) NO("an older save without a name got a wall that it never had"); may_default(); }
    printf("  %llu times mantle may new, %llu older files and saves\n", new_ones, old_ones); return wrong_ != 0; }
#else
int main(int n, char **v) { write_file((u8 *)"2:\\mantle\\disks\\browser.img", (u8 *)"x", 1); if (!browser_ready()) NO("browser_ready: %s", out_); char *t = room_text("browser"); if (!t || file_says(t) != 2 || lines_ != 1) NO("the browser's room: the wall isn't full: %s", t);
    write_file((u8 *)"mantle\\rooms\\browser.txt", (u8 *)OLD[0], strlen(OLD[0])); if (!browser_ready() || strcmp(room_text("browser"), OLD[0])) NO("the browser's older file was changed"); printf("  the browser's room, new and old\n"); return wrong_ != 0; }
#endif
