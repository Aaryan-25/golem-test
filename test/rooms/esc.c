// esc.c: does Mantle tell a short Esc from a held one (mantle/view/screen.c)? With pretend keys and a pretend clock, for test/rooms/esc.sh. Each line: when which key goes down and comes up, and what must come out.
extern int printf(const char *, ...); extern int strcmp(const char *, const char *);
unsigned long long t_now, t_down[40], t_up[40], t_key[40]; int t_n, t_read, t_delay, t_rate, t_many; unsigned long long t_queue[400], t_when[400]; int t_first, t_end;
unsigned long long ticks(void) { return t_now * 1000; }
unsigned long long key_now(void) { if (t_first < t_end && t_when[t_first] <= t_now) return t_queue[t_first++]; return 0; }
#include "mantle_all.c"
static u8 a[4096], b[4096];
// run: so many keys, then what the room and Mantle got: e = Esc for the room, x = another key, L = Lantern
static int run(const char *name, int delay, int rate, int n, int *k, const char *must)
{
    char got[64]; int g = 0; t_now = 1000; t_n = n; t_first = t_end = 0; esc_first = 0; esc_again = 0; fill((u8 *)esc_row, 0, 40); fill(a, 0, 4096); fill(b, 0, 4096); parts = (u64)a; chips = (u64)b; ticks_ms = 1000;
    for (int i = 0; i < n; i++) { t_key[i] = k[i * 3]; t_down[i] = 1000 + k[i * 3 + 1]; t_up[i] = t_down[i] + k[i * 3 + 2]; }
    for (unsigned long long t = 1000; t < 9000; t++) for (int i = 0; i < n; i++) { int next = i + 1 < n && t_down[i + 1] <= t; int say = t == t_down[i]; if (rate && t > t_down[i] && t < t_up[i] && !next && t >= t_down[i] + delay && (t - t_down[i] - delay) % rate == 0) say = 1; if (say && t_end < 400) { t_queue[t_end] = t_key[i]; t_when[t_end++] = t; } }
    int over = 0; while (t_now < 9000 && !over) { t_now += 33; u64 r = screen_keys_only(); for (u64 n = get64(parts + P_COUNT); n; n--) { u64 c = key_take(); if (c < 128 && g < 60) got[g++] = c == 1 ? 'e' : 'x'; } if (r) { got[g++] = 'L'; over = 1; } } got[g] = 0;
    int ok = !strcmp(got, must); printf("%s %-60s repeats %d/%d: %s%s%s at %llu ms\n", ok ? "ok " : "BAD", name, delay, rate, got, ok ? "" : ", should be ", ok ? "" : must, t_now - 1000); return ok;
}
int main()
{
    int good_ = 1; int E = 279;
    for (int d = 250; d <= 500; d += 250) for (int r = 33; r <= 92; r += 59) {
        good_ &= run("a short press", d, r, 1, (int[]){E, 0, 90}, "e");
        good_ &= run("held", d, r, 1, (int[]){E, 0, 1500}, "L");
        good_ &= run("two quick ones", d, r, 2, (int[]){E, 0, 70, E, 160, 70}, "ee");
        good_ &= run("two slow ones", d, r, 2, (int[]){E, 0, 80, E, 1200, 80}, "ee");
        good_ &= run("Esc, then a letter at once (as in vi)", d, r, 2, (int[]){E, 0, 70, 'a', 120, 60}, "ex");
        good_ &= run("a letter, Esc, a letter", d, r, 3, (int[]){'a', 0, 60, E, 100, 60, 'a', 210, 60}, "xex");
        good_ &= run("short, then held", d, r, 2, (int[]){E, 0, 70, E, 900, 1500}, "eL");
    }
    good_ &= run("never repeats: held is like short", 500, 0, 1, (int[]){E, 0, 1500}, "e");
    good_ &= run("never repeats: five quick presses", 500, 0, 5, (int[]){E, 0, 60, E, 180, 60, E, 360, 60, E, 540, 60, E, 720, 60}, "eeeeL");
    good_ &= run("never repeats: a letter, F12", 500, 0, 2, (int[]){'a', 0, 60, 278, 200, 60}, "xL");
    good_ &= run("a short Esc, F12 right behind it", 500, 92, 2, (int[]){E, 0, 60, 278, 150, 60}, "eL");
    printf(good_ ? "OK: esc\n" : "BAD: esc\n"); return !good_;
}
