// lantern/look/ground.c: what the spider walks on
//
// The spider's scripts (spider/) are the same ones as in the program Spider. There, these few things come from eye/draw.c.
// Lantern has a way of drawing of its own, so here they are for Lantern: the same names, the same meaning, drawn into the sand's
// picture ("dot", lantern/look/pixels.c).

// own_number: every dot has a number of its own from 0 to 255.   dust: a dot, if there's so much light (0 to 256).
u64 own_number(u64 x, u64 y)
{
    u64 h = (y * 0x9e3779b97f4a7c15 + x) * 0xbf58476d1ce4e5b9;
    h = (h ^ (h >> 31)) * 0x94d049bb133111eb;
    return h >> 56;
}
// dust: a dot, but only by chance: "light" says how likely. The same place always decides the same, so it doesn't flicker.
void dust(u64 x, u64 y, u64 light) { if (light > own_number(x, y)) dot(x, y); }
// line: from one place to another. It counts in 65536ths of a dot.
void line(u64 x, u64 y, u64 to_x, u64 to_y, u64 light)
{
    u64 a = to_x - x; u64 b = to_y - y; u64 n = size_(a); if (size_(b) > n) n = size_(b);
    if (!n) { dust(x, y, light); return; }
    if (n > 8000) return;
    a = part(a << 16, n); b = part(b << 16, n); x = (x << 16) + 32768; y = (y << 16) + 32768;
    for (u64 i = 0; i <= n; i++) { dust(x >> 16, y >> 16, light); x = x + a; y = y + b; }
}
// box_dust: the same for a whole box: a soft grey made of black and white only.
void box_dust(u64 x, u64 y, u64 w, u64 h, u64 light)
{
    for (u64 j = 0; j < h; j++) for (u64 i = 0; i < w; i++) dust(x + i, y + j, light);
}
// quarter: a quarter of a turn in 256 steps, worked out at the start: each step turns a little further.
u64 quarter[257];
// turn_start: work that quarter out, once.
void turn_start()
{
    u64 c = 1073741824; u64 s = 0;
    for (u64 i = 0; i < 257; i++) {
        quarter[i] = (s + 32768) >> 16; u64 d = (c * 1073721611 - s * 6588356) >> 30;
        s = (s * 1073721611 + c * 6588356) >> 30; c = d;
    }
}
// sine, cosine: from -16384 to 16384. A full turn is 4096.
// quarter_at: look up the quarter, and between two entries take what lies between.
u64 quarter_at(u64 a)
{
    u64 i = a >> 2;
    if (i > 255) return quarter[256];
    return quarter[i] + ((quarter[i + 1] - quarter[i]) * (a & 3) >> 2);
}
// sine: how high a point is that has gone the angle a around a circle. 4096 is once around, the answer goes to 65536. One quarter
// is enough, the others are its mirror.
u64 sine(u64 a)
{
    a = a & 4095; if (a < 1024) return quarter_at(a);
    if (a < 2048) return quarter_at(2048 - a);
    if (a < 3072) return 0 - quarter_at(a - 2048);
    return 0 - quarter_at(4096 - a);
}
// cosine: the same for how far to the right.
u64 cosine(u64 a) { return sine(a + 1024); }
