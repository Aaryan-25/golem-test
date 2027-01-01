// spider/marks.c: scratches and sparks: what the claws leave behind
//
// Where a claw comes down hard, it leaves a scratch with a broken sign next to it, and sometimes a flat sliver. They fade in 2.4
// seconds. The original fades the colour; here there are only black and white, so they lose their dots one by one instead
// ("light" in eye/draw.c).

enum { SCARS = 75, SCAR = 8, SLIVERS = 28, SLIVER = 8 };
// a scratch: its middle, half its length, ...
enum { S_X = 0, S_Y = 1, S_WAY_X = 2, S_WAY_Y = 3, S_LIFE = 4, S_SIGN = 5, S_SIGN_X = 6, S_SIGN_Y = 7 };
enum { V_X = 0, V_Y = 1, V_WIDE = 2, V_HIGH = 3, V_LIFE = 4 };
u64 scars[600]; u64 scar_next;                             // they go round: number 76 is written over the oldest
u64 slivers[224]; u64 sliver_next;
// broken_signs: the signs a scratch is made of.
u8 *broken_signs() { return (u8 *)"#@%!*?/\\0xE+&~^[]"; }

// scratch: a claw came down at x, y.   "hard": how hard, up to ONE.
void scratch(u64 x, u64 y, u64 hard)
{
    u64 *s = scars + scar_next * SCAR; scar_next = (scar_next + 1) % SCARS;
    u64 way = between_(0, TURN); u64 half_ = times(between_(14 * ONE, 32 * ONE), num(700) + hard / 2) / 2;
    s[S_X] = x; s[S_Y] = y; s[S_WAY_X] = times(cos_(way), half_); s[S_WAY_Y] = times(sin_(way), half_); s[S_LIFE] = num(2400);
    s[S_SIGN] = broken_signs()[luck() * 17 >> 16];
    s[S_SIGN_X] = x + between_(0 - 16 * ONE, 16 * ONE);
    s[S_SIGN_Y] = y + between_(0 - 14 * ONE, 14 * ONE);
    if (hard > num(650) && luck() < num(350)) {
        u64 *v = slivers + sliver_next * SLIVER; sliver_next = (sliver_next + 1) % SLIVERS;
        v[V_X] = x + between_(0 - 65 * ONE, 20 * ONE);
        v[V_Y] = y + between_(0 - 20 * ONE, 20 * ONE); v[V_WIDE] = between_(45 * ONE, 145 * ONE);
        v[V_HIGH] = 2 + luck() % 3; v[V_LIFE] = between_(num(180), num(550));
    }
}
// scars_fade: "time" has passed.
void scars_fade(u64 time)
{
    for (u64 i = 0; i < SCARS; i++) {
        u64 *s = scars + i * SCAR;
        if (s[S_LIFE] > time) s[S_LIFE] = s[S_LIFE] - time; else s[S_LIFE] = 0;
    }
    for (u64 i = 0; i < SLIVERS; i++) {
        u64 *v = slivers + i * SLIVER;
        if (v[V_LIFE] > time) v[V_LIFE] = v[V_LIFE] - time; else v[V_LIFE] = 0;
    }
}

// stroke: a line between two places (in 65536ths of a dot), 1 or 2 dots thick.
void stroke(u64 x, u64 y, u64 to_x, u64 to_y, u64 thick, u64 light)
{
    x = dot_of(x); y = dot_of(y); to_x = dot_of(to_x); to_y = dot_of(to_y); line(x, y, to_x, to_y, light); if (thick < 2) return;
    if (size_(to_x - x) > size_(to_y - y)) line(x, y + 1, to_x, to_y + 1, light); else line(x + 1, y, to_x + 1, to_y, light);
}
// spark_: a crooked line that is another one in every picture: in the middle it strays furthest, up to "stray".
void spark_(u64 x, u64 y, u64 to_x, u64 to_y, u64 pieces, u64 stray, u64 thick, u64 light)
{
    u64 a = to_x - x; u64 b = to_y - y; u64 l = far_(a, b) + 1; u64 side_x = 0 - over(b, l);
    u64 side_y = over(a, l); u64 was_x = x; u64 was_y = y;
    for (u64 i = 1; i <= pieces; i++) {
        u64 u = ONE * i / pieces; u64 off = 0;
        if (i < pieces) off = times(between_(0 - stray, stray), sin_(HALF_TURN * i / pieces));
        u64 p = x + times(a, u) + times(side_x, off); u64 q = y + times(b, u) + times(side_y, off);
        stroke(was_x, was_y, p, q, thick, light); was_x = p; was_y = q;
    }
}

// scars_draw: all scratches and slivers. How much life is left says how many of its dots are still there.
void scars_draw()
{
    for (u64 i = 0; i < SCARS; i++) {
        u64 *s = scars + i * SCAR; if (!s[S_LIFE]) continue;
        u64 left = over(s[S_LIFE], num(2400)); u64 thick = 1; if (left > ONE / 2) thick = 2;
        stroke(s[S_X] - s[S_WAY_X], s[S_Y] - s[S_WAY_Y], s[S_X] + s[S_WAY_X], s[S_Y] + s[S_WAY_Y], thick, left * 218 >> 16);
        if (left <= ONE / 4) continue;
        u64 c = s[S_SIGN]; u64 x = dot_of(s[S_SIGN_X]); u64 y = dot_of(s[S_SIGN_Y]);
        for (u64 k = 0; k < 128; k++) if (small_letters[(c - 32) * 2 + k / 64] >> (k & 63) & 1) dust(x + k % 8, y + k / 8,
            left * 218 >> 16);
    }
    for (u64 i = 0; i < SLIVERS; i++) {
        u64 *v = slivers + i * SLIVER;
        if (v[V_LIFE]) box_dust(dot_of(v[V_X]), dot_of(v[V_Y]), v[V_WIDE] >> 16, v[V_HIGH], over(v[V_LIFE], num(550)) >> 8);
    }
}
