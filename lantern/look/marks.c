// lantern/look/marks.c: the fine lines over the picture, after Gather: small brackets that lock onto places in the picture and say where they are, hairlines
// between them, and a ruler around the frame
//
// Five brackets sit on fixed places. Three ride on the wind: each picks a place past the line, goes with the grains that leave
// there, and starts again. When the picture is new they first jump about, searching, and then lock.

// Tiny digits, 5 by 7 dots: one number for each, a bit for each dot, line by line. After the 9: + - and .
u64 tiny[13] = { 0x3a318c62e, 0x3884210c4, 0x7c226422e, 0x3a306422e, 0x211f4a988, 0x3a3083c3f, 0x3a317844c, 0x8442221f,
    0x3a317462e, 0x1910f462e, 0x84f9080, 0xf8000, 0x108000000 };
// tiny_at: one of these tiny signs, at x, y.
void tiny_at(u64 x, u64 y, u64 what)
{
    for (u64 b = 0; b < 7; b++) for (u64 a = 0; a < 5; a++) if ((tiny[what] >> (b * 5 + a)) & 1) dot(x + a, y + b);
}
// tiny_part: a number like +0.34: "v" is in 256ths and can be below 0. (Nobody uses it now.)
void tiny_part(u64 x, u64 y, u64 v)
{
    u64 s = 10;
    if (v >> 63) {
        s = 11; v = 0 - v;
    }
    v = v * 100 / 256; tiny_at(x, y, s); tiny_at(x + 7, y, v / 100 % 10); tiny_at(x + 12, y, 12);
    tiny_at(x + 17, y, v / 10 % 10); tiny_at(x + 24, y, v % 10);
}
// hairline: every third dot of a straight line.
void hairline(u64 x0, u64 y0, u64 x1, u64 y1, u64 each)
{
    u64 a = x1 - x0; if (a >> 63) a = 0 - a;
    u64 b = y1 - y0; if (b >> 63) b = 0 - b;
    if (b > a) a = b;
    if (!a || a > 4000) return;
    for (u64 i = 0; i <= a; i = i + each) dot(x0 + less((x1 - x0) * (i * 4096 / a), 12),
        y0 + less((y1 - y0) * (i * 4096 / a), 12));
}
// bracket: four corners and a small cross.
void bracket(u64 x, u64 y, u64 r)
{
    u64 c = r * 42 / 100;
    for (u64 i = 0; i <= c; i++) {
        dot(x - r + i, y - r); dot(x - r, y - r + i); dot(x + r - i, y - r); dot(x + r, y - r + i);
        dot(x - r + i, y + r); dot(x - r, y + r - i); dot(x + r - i, y + r); dot(x + r, y + r - i);
    }
    for (u64 i = 0; i < 5; i++) { dot(x - 2 + i, y); dot(x, y - 2 + i); }
}
// gone_far: did it jump to a new place? Then don't glide there.
u64 gone_far(u64 a, u64 b) { u64 d = a - b; if (d >> 63) d = 0 - d; return d > 60 * 16; }
enum { MARKS = 8, FIXED = 5 };
u64 mark_x[8]; u64 mark_y[8];                              // where each one is, in 16ths of a dot
// the fixed places, in 500ths of the picture
u64 fixed_x[5] = { 100, 420, 250, 160, 330 }; u64 fixed_y[5] = { 250, 200, 80, 400, 330 };
u64 marks_clock;                                           // since when this picture is there
// marks_draw: x, y: the middle of the picture, and "r": half its size, in dots.
void marks_draw(u64 cx, u64 cy, u64 r, u64 ms)
{
    marks_clock = marks_clock + ms; u64 breath = wave(time_ % 5600 * 1024 / 5600); if (!r || marks_clock < 900) return;
    for (u64 k = 0; k < MARKS; k++) {
        u64 x = 0; u64 y = 0; u64 thin = 0; u64 q = mix_up(k + 77); u64 locked = marks_clock > 1500 + k * 160;
        if (k < FIXED) {
            x = (cx - r) * 16 + fixed_x[k] * r * 32 / 500;
            y = (cy - r) * 16 + fixed_y[k] * r * 32 / 500;
            x = x + less(less(x - cx * 16, 4) * breath * 11, 14);
        }
        else {                                             // a rider: the same life as a grain that leaves
            u64 life = 5000 + (q & 2047); u64 n = (time_ + (q >> 12 & 4095)) / life;
            u64 ph = (time_ + (q >> 12 & 4095)) % life * 1024 / life; u64 z = mix_up(n * 8 + k);
            x = (cx + r * 30 / 100 + (z & 255) * r * 35 / 25600) * 16;
            y = (cy - r / 2 + (z >> 8 & 255) * r / 256) * 16; u64 gone = 0;
            if (ph > 330) gone = (ph - 330) * 1024 / 694;
            if (drift_on) {
                u64 go = ((gone * root_of(gone * 1024)) >> 10) * r * 3 / 2 / 64;
                x = x + less(go * WIND_X, 8); y = y - less(go * WIND_UP, 8);
            }
            thin = gone > 800 || ph < 40;
        }
        // Not locked: the marks jump around, searching.
        if (!locked) {
            u64 j = mix_up(marks_clock / 110 * 8 + k); x = (cx - r) * 16 + (j & 1023) * r / 32;
            y = (cy - r) * 16 + ((j >> 12) & 1023) * r / 32;
        }
        // Each one moves softly to where it should be. One that comes from far away jumps.
        if (!mark_x[k]) { mark_x[k] = x; mark_y[k] = y; }
        u64 f = ms * 9; if (k >= FIXED && gone_far(mark_x[k], x)) f = 1024; if (f > 1024) f = 1024;
        mark_x[k] = mark_x[k] + less((x - mark_x[k]) * f, 10);
        mark_y[k] = mark_y[k] + less((y - mark_y[k]) * f, 10);
        if (thin) continue;
        u64 a = mark_x[k] >> 4; u64 b = mark_y[k] >> 4; u64 size = 11 + (q >> 30) % 9; bracket(a, b, size);
        // Hairlines between marks that are close to each other.
        for (u64 j = 0; j < k; j++) {
            u64 dx = less(mark_x[j] - mark_x[k], 4); u64 dy = less(mark_y[j] - mark_y[k], 4);
            u64 d = dx * dx + dy * dy;
            if (locked && d < r * r * 11 / 10) {
                u64 each = 3;
                if (d > r * r / 3) each = 6;
                hairline(mark_x[j] >> 4, mark_y[j] >> 4, a, b, each);
            }
        }
    }
    // The ruler: small lines all around, a longer one at every fifth and tenth.
    u64 o = r * 110 / 100;
    for (u64 n = 0; n <= 40; n++) {
        u64 l = 4;
        if (n % 5 == 0) l = 8;
        if (n % 10 == 0) l = 13;
        u64 p = n * 2 * r / 40;
        for (u64 i = 0; i < l; i = i + 2) {
            dot(cx - r + p, cy - o - i); dot(cx - r + p, cy + o + i); dot(cx - o - i, cy - r + p);
            dot(cx + o + i, cy - r + p);
        }
    }
    for (u64 i = 0; i < 17; i++) {
        u64 z = i - 8; dot(cx - o + z, cy - o); dot(cx - o, cy - o + z); dot(cx + o + z, cy - o);
        dot(cx + o, cy - o + z); dot(cx - o + z, cy + o); dot(cx - o, cy + o + z);
        dot(cx + o + z, cy + o); dot(cx + o, cy + o + z);
    }
}
