// lantern/avatar/leaves.c: the leaves of the pond: lotus leaves of ink at its edges
// (What the pond is, stands in lantern/avatar/pond.c.)
//
// Four leaves are painted once, at the start, each on a small sheet of its own: for every dot how much ink it has. All leaves of
// the pond are these four, turned over in different ways. They lie on the water, over the fish. Each hangs on its place as on a
// spring: a fish or a ring pushes it away, and it comes back.

enum { LEAF_KINDS = 4, LEAVES = 30 };
u64 leaf_big[4] = { 88, 62, 31, 20 };                      // half as wide as the leaf, in dots
u8 *leaf_ink; u64 leaf_from[4];                            // their sheets, one behind the other, and where each begins
// Where they lie. To the side: below 2000 from the left edge, from 2000 on from the right edge. Up and down: below 2000 from the
// top, from 2000 on from where the water ends. (100 is the edge itself, so a leaf may lie half outside.) Then the kind.
// The first ones are "few", all of them are "many".
u64 leaf_x[30] = { 2110, 2240, 2205, 2130, 2280, 2270, 2160, 2325, 2175, 2290, 2250, 2310, 2200, 2130, 130, 172, 118, 86, 100, 168, 206,
    2420, 2385, 2460, 700, 745, 660, 330, 372, 250 };
u64 leaf_y[30] = { 118, 92, 222, 262, 148, 204, 300, 122, 2125, 2100, 2182, 2165, 2226, 2250, 2165, 2132, 2215, 2105, 110, 124, 108,
    104, 138, 2118, 100, 128, 112, 2110, 2134, 2112 };
u8 leaf_kind[30] = { 0, 1, 2, 2, 2, 3, 3, 3, 0, 1, 2, 3, 3, 2, 2, 3, 3, 1, 1, 3, 2, 2, 3, 3, 2, 3, 3, 2, 3, 2 };
u64 leaf_many;                                             // so many are there (a setting)
u64 *leaf_dx; u64 *leaf_dy; u64 *leaf_vx; u64 *leaf_vy;  // how far each is from its place now (256ths), and how quick (a second)

// leaf_paint: one leaf: round, with a cut up to its middle, veins that run outwards, and blots where the ink stood longer.
void leaf_paint(u64 k)
{
    u64 r = leaf_big[k]; u64 wide = r * 2; u8 *to = leaf_ink + leaf_from[k]; u64 veins = 13; if (k > 1) veins = 7;
    for (u64 b = 0; b < wide; b++) for (u64 a = 0; a < wide; a++) {
        u64 x = a - r; u64 y = b - r; u64 d = root_of((x * x + y * y) * 256); u64 rim = r * 16;      // (d in 16ths of a dot)
        // the edge waves
        rim = rim - rim / 14 + down(sine(x * 9000 / r + y * 4000 / r) * (rim / 30), 14) + down(sine(y * 13000 / r) * (rim / 36),
            14);
        if (d >= rim) { to[b * wide + a] = 0; continue; }
        u64 ink_ = 176 + down(sine(x * 5000 / r + k * 900) * 34, 14) + down(sine(y * 7000 / r + x * 3000 / r) * 34, 14);
        // towards its edge it bleeds out
        if (rim - d < rim / 6) ink_ = ink_ - (rim / 6 - (rim - d)) * 90 / (rim / 6);
        // the veins are left white, thinner and thinner towards the edge; and the cut is one of them, much wider
        for (u64 v = 0; v < veins; v++) {
            u64 c = cosine(v * 4096 / veins + k * 300); u64 s = sine(v * 4096 / veins + k * 300); u64 along = x * c + y * s;
            if (along >> 63) continue;
            u64 off = size_(y * c - x * s) >> 10; u64 thick = 18 - d * 12 / rim; if (v == 0) thick = d / 5;
            if (k > 1) thick = thick / 2 + (v == 0) * d / 10;
            if (off < thick) { ink_ = 30; if (v == 0 && d > rim / 8) ink_ = 0; }
        }
        to[b * wide + a] = (u8)ink_;
    }
}
// leaves_start: paint the four, once. 0 = there isn't enough memory.
u64 leaves_start()
{
    if (leaf_ink) return 1;
    u64 all = 0; for (u64 k = 0; k < LEAF_KINDS; k++) { leaf_from[k] = all; all = all + leaf_big[k] * leaf_big[k] * 4; }
    leaf_ink = take(all); if (!leaf_ink) return 0;
    for (u64 k = 0; k < LEAF_KINDS; k++) leaf_paint(k);
    return 1;
}
// leaf_at_x, leaf_at_y: the middle of this leaf now, in dots: its place, how far it was pushed, and a slow sway.
u64 leaf_at_x(u64 i)
{
    u64 x = leaf_x[i] - 100; if (leaf_x[i] >= 2000) x = fine_wide - (leaf_x[i] - 2100);
    return x + down(leaf_dx[i] + down(sine(him_clock / 3 + i * 700) * 700, 14), 8);
}
// leaf_at_y: the same from top to bottom.
u64 leaf_at_y(u64 i)
{
    u64 y = leaf_y[i] - 100; if (leaf_y[i] >= 2000) y = water_end - (leaf_y[i] - 2100);
    return y + down(leaf_dy[i] + down(sine(him_clock / 4 + i * 1100) * 500, 14), 8);
}
// leaves_move: each is pulled back to its place, and slows down.
void leaves_move(u64 ms)
{
    for (u64 i = 0; i < leaf_many; i++) {
        leaf_vx[i] = leaf_vx[i] - part((leaf_dx[i] * 7 + leaf_vx[i] * 2) * ms, 1000);
        leaf_vy[i] = leaf_vy[i] - part((leaf_dy[i] * 7 + leaf_vy[i] * 2) * ms, 1000);
        leaf_dx[i] = leaf_dx[i] + part(leaf_vx[i] * ms, 1000); leaf_dy[i] = leaf_dy[i] + part(leaf_vy[i] * ms, 1000);
    }
}
// leaves_push: what is near this dot gets a push: so much to the right and down (256ths of a dot in a second).
void leaves_push(u64 x, u64 y, u64 near_, u64 to_x, u64 to_y)
{
    for (u64 i = 0; i < leaf_many; i++) {
        u64 a = size_(leaf_at_x(i) - x); u64 b = size_(leaf_at_y(i) - y); u64 r = leaf_big[leaf_kind[i]] + near_;
        if (a >= r || b >= r) continue;
        u64 most = 9000; u64 v = leaf_vx[i] + to_x; if (size_(v) < most) leaf_vx[i] = v;
        v = leaf_vy[i] + to_y; if (size_(v) < most) leaf_vy[i] = v;
    }
}
// stems: under the water each small leaf has a stem, down to the edge of the pond that is nearest.
void stems()
{
    brush_at(0, 0, 0, 256);
    for (u64 i = 0; i < leaf_many; i++) {
        if (leaf_kind[i] < 2) continue;
        u64 x = leaf_at_x(i); u64 y = leaf_at_y(i); u64 to_x = x + 46; u64 to_y = water_end + 20; if (i & 1) to_x = x - 30;
        if (leaf_y[i] < 2000) to_y = 0 - 20; if (x > fine_wide - 170) to_x = fine_wide + 10;
        if (x < 170) to_x = 0 - 10;
        u64 w = down(sine(him_clock / 5 + i * 600) * 9, 14); from_here(); knot_fine(x * 16, y * 16, 13);
        knot_fine((x + part(to_x - x, 3) + w) * 16, (y + part(to_y - y, 2)) * 16, 9); knot_fine(to_x * 16, to_y * 16, 14);
        thread(110 + paper * 20);
    }
}
// leaves: all of them, onto the sheet, over everything that swims there. Each line of a leaf sways a little by itself, as if the
// water under it moved.
void leaves()
{
    u8 *noise = (u8 *)grain_table; u8 ink_ = (u8)(255 - paper * 254); u8 bare = (u8)(1 + paper * 254);
    for (u64 i = 0; i < leaf_many; i++) {
        u64 k = leaf_kind[i]; u64 r = leaf_big[k]; u64 wide = r * 2; u64 x = leaf_at_x(i) - r; u64 y = leaf_at_y(i) - r;
        for (u64 b = 0; b < wide; b++) {
            u64 sy = y + b; if (sy >= water_end) continue;
            u64 row_ = b; if (i & 2) row_ = wide - 1 - b;
            u8 *from = leaf_ink + leaf_from[k] + row_ * wide; u8 *n = noise + (sy & 63) * 64;
            u64 sx = x + down(sine(him_clock / 3 + b * 40 + i * 500) * 3, 14); u8 *to = sheet + sy * sheet_wide;
            u64 first = 0; if (sx >> 63) first = 0 - sx;
            for (u64 a = first; a < wide && sx + a < fine_wide; a++) {
                u64 d = from[a]; if (i & 1) d = from[wide - 1 - a];
                if (!d) continue;
                // (on black the ink is light: with less of it the leaf doesn't outshine your words)
                if (!paper) d = d / 2;
                if (d > n[sx + a & 63]) to[sx + a] = ink_; else if (d > 20) to[sx + a] = bare;
            }
        }
    }
}
