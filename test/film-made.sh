#!/bin/bash
# film-made.sh OUT: a copy of the code in the folder OUT in which Eye makes up a film for itself: letters, then a big picture with words, a round thing that moves. Only for test/film-page.py. Never publish an Eye from that copy.
set -e
here=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$1"; tar cf - -C "$here" --exclude=.git --exclude=./notes --exclude=./old --exclude=./guides --exclude=./out . | tar xf - -C "$1"
python3 - "$1/eye/pages/film.c" <<'P'
import sys; p = sys.argv[1]; s = open(p).read(); a = "void film_open()\n{\n"; assert s.count(a) == 1
s = s.replace(a, r'''void film_open()
{
    if (!reel_table() && !flm_since) {
        u64 f = 0; u64 size = REEL_LINES + 4194304; if (!ask(boot, 40, 0, 2, size / 4096, (u64)&f, 0, 0)) {
            fill((u8 *)f, 0, size); put64(f, RL_MARK_IS); put64(f + RL_SIZE, size); put64(f + RL_RING, 4194304); copy((u8 *)f + RL_ROOM, (u8 *)"made-up", 8);
            u64 head_ = 0;
            for (u64 i = 0; i < 40; i++) {
                u64 k = 2; u64 w = 1024; u64 h = 768; if (i < 5) { k = 1; w = 80; h = 25; }
                u64 n = reel_line(k, w); u64 from = 0; u64 to = h; if (i > 5) { from = 300 + i * 4; to = from + 90; }
                u64 r = f + RL_LIST + i * REEL_ROW; put64(r, i * 300); put64(r + 8, k); put64(r + 16, w); put64(r + 24, h); put64(r + 32, head_);
                for (u64 y = from; y < to; y++) {
                    u8 *q = (u8 *)f + REEL_LINES + head_; put16((u64)q, y); q = q + 2; head_ = head_ + n + 2;
                    for (u64 x = 0; x < w; x++) {
                        if (k == 1) { q[x * 2] = (u8)('a' + (x + y + i) % 26); q[x * 2 + 1] = (u8)(7 + (y == 3) * 105); continue; }
                        u64 on = 0; if (y < 200) { u64 c = (u8)"THE ROOM SAYS SOMETHING ONLY ONCE "[x / 8 % 34]; if (c > 32) on = small_letters[(c - 32) * 2 + (y % 16 > 7)] >> (y % 8 * 8 + x % 8) & 1; }
                        else on = (x * 16 / 1024 * 4 > (x & 3) * 16 + (y & 3) * 4) & (y > 500); u64 dx = x - 200 - i * 12; u64 dy = y - 340 - i * 4; if (dx * dx + dy * dy < 1600) on = 1;
                        if (on) q[x / 8] = (u8)(q[x / 8] | 1 << (x & 7));
                    }
                }
                put64(r + 40, head_ - get64(r + 32)); put64(f + RL_MANY, i + 1); put64(f + RL_CLOCK, i * 300 + 200);
            }
            put64(ears + EAR_FILM, f);
        }
    }
'''); open(p, "w").write(s)
P
