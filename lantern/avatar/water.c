// lantern/avatar/water.c: the water of the pond: the ink in it, and how it flows
// (What the pond is, stands in lantern/avatar/pond.c.)
//
// THE INK. The screen is divided into small squares (4 dots wide, or 8 when this laptop needs it easier). Each holds a number:
// how much ink is in it. The fish leave ink, and then it does what ink does in real water: it's carried along, spreads, gets
// thinner, and is gone.
//
// THE FLOW. Which way the water goes is kept in much bigger squares, 32 dots wide. Three things make it flow: slow whirls, which
// are always there; the fish, who pull it along; and the rings that run over it when you press a key.

enum { INK_FULL = 65536, FLOW = 32, FLOW_MID = 1048576 };
u64 *water_ink; u64 *water_next;                           // the ink in each square (INK_FULL = black), now and next
u64 water_bits, water_wide, water_high;                    // a square is 4 dots wide: 2 bits. 8 dots: 3. And how many there are
u64 water_end;                                             // below this dot is no water any more
u64 *flow_x; u64 *flow_y; u64 flow_wide, flow_high;        // 256ths of a dot in a second, and FLOW_MID = it stands still

// water_squares: how many squares are there, if each has so many bits?
void water_squares(u64 bits) { water_bits = bits; water_wide = fine_wide >> bits; water_high = water_end >> bits; }
// water_start: the memory for all of it, once. 0 = there isn't enough.
u64 water_start(u64 bits)
{
    if (water_ink) return 1;
    water_end = fine_high; u64 all = (fine_wide >> 2) * (water_end >> 2); flow_wide = fine_wide / FLOW + 2;
    flow_high = water_end / FLOW + 2; water_ink = (u64 *)take((all + flow_wide * flow_high) * 16 + 16);
    if (!water_ink) return 0;
    water_next = water_ink + all; flow_x = water_next + all; flow_y = flow_x + flow_wide * flow_high;
    for (u64 i = 0; i < all * 2; i++) water_ink[i] = 0;
    for (u64 i = 0; i < flow_wide * flow_high * 2; i++) flow_x[i] = FLOW_MID;
    water_squares(bits); return 1;
}
// water_stop: give the memory back. (The two halves change places: the one in front is what was taken.)
void water_stop()
{
    if (!water_ink) return;
    if (water_next < water_ink) water_ink = water_next;
    give((u8 *)water_ink); water_ink = 0;
}
// water_easier: from now on with squares twice as wide: a quarter of the work. Each takes the ink of the four it covers.
void water_easier()
{
    if (water_bits != 2) return;
    u64 was = water_wide; u64 *from = water_ink; water_squares(3);
    for (u64 y = 0; y < water_high; y++) for (u64 x = 0; x < water_wide; x++) {
        u64 *p = from + y * 2 * was + x * 2; water_next[y * water_wide + x] = (p[0] + p[1] + p[was] + p[was + 1]) >> 2;
    }
    water_ink = water_next; water_next = from;
}
// water_drop: a drop of ink falls into the water, here (in 16ths of a dot). It's soft: three by three squares.
void water_drop(u64 x, u64 y, u64 much)
{
    x = x >> (4 + water_bits); y = y >> (4 + water_bits); if (x - 2 >= water_wide - 4 || y - 2 >= water_high - 4) return;
    if (water_bits == 3) much = much / 3;
    for (u64 b = 0; b < 3; b++) for (u64 a = 0; a < 3; a++) {
        u64 i = (y + b - 1) * water_wide + x + a - 1; u64 v = water_ink[i] + (much >> ((a != 1) + (b != 1)));
        if (v > INK_FULL) v = INK_FULL;
        water_ink[i] = v;
    }
}
// water_pull: at this dot the water is pulled along: so quickly to the right and down (256ths of a dot in a second).
void water_pull(u64 x, u64 y, u64 to_x, u64 to_y)
{
    x = x / FLOW; y = y / FLOW; if (x >= flow_wide - 1 || y >= flow_high - 1) return;
    for (u64 k = 0; k < 4; k++) {                          // (the four corners around it, a quarter of the way each time)
        u64 i = (y + k / 2) * flow_wide + x + k % 2; flow_x[i] = flow_x[i] + part(to_x + FLOW_MID - flow_x[i], 4);
        flow_y[i] = flow_y[i] + part(to_y + FLOW_MID - flow_y[i], 4);
    }
}
// water_calms: what was pulled slows down, and is still after about two seconds.
void water_calms(u64 ms)
{
    for (u64 i = 0; i < flow_wide * flow_high; i++) {
        flow_x[i] = flow_x[i] - part((flow_x[i] - FLOW_MID) * ms, 700);
        flow_y[i] = flow_y[i] - part((flow_y[i] - FLOW_MID) * ms, 700);
    }
}
// whirl_x, whirl_y: the slow whirls at this big square: how it flows to the side changes from above to below, and round again.
u64 whirl_x(u64 y) { return down(sine(y * 590 + him_clock / 5) + sine(y * 1447 - him_clock * 2 / 5 + 800), 4); }
// whirl_y: the same for up and down.
u64 whirl_y(u64 x) { return down(sine(x * 540 - him_clock / 5 + 500) + sine(x * 1303 + him_clock * 2 / 5), 4); }
// water_moves: the ink goes "ms" further. Each square asks: where was the water a moment ago that is here now? It takes the ink
// from there, a little mixed with its neighbours' (so it spreads), and a little less of it (so it's gone after some seconds).
void water_moves(u64 ms)
{
    u64 size = 1 << water_bits; u64 m = ms * 1048576 / (1000 * size); u64 mid = FLOW_MID * m >> 20; u64 w = water_wide;
    for (u64 y = 1; y < water_high - 1; y++) {
        u64 fy = y * size; u64 down_ = fy % FLOW; u64 *a = flow_x + fy / FLOW * flow_wide;
        u64 *b = flow_y + fy / FLOW * flow_wide;
        u64 wx = whirl_x(fy / FLOW) * (FLOW - down_) + whirl_x(fy / FLOW + 1) * down_; u64 stays = 65536 - ms * 26;
        // (near the lower edge it thins out quickly, or the water would end in a straight line)
        if (y + 9 > water_high) stays = stays - ms * 60 * (y + 9 - water_high);
        u64 k = 99999; u64 u0 = 0; u64 u1 = 0; u64 v0 = 0; u64 v1 = 0;
        for (u64 x = 1; x < w - 1; x++) {
            u64 i = y * w + x; u64 fx = x * size; u64 *q = water_ink + i;
            // (most of the water is clear, and so is all around it: then nothing can come here)
            if (!(q[0] | q[1] | q[0 - 1] | q[w] | q[0 - w])) { water_next[i] = 0; continue; }
            if (fx / FLOW != k) {                          // another big square: the flow at its left and its right side
                k = fx / FLOW; u0 = a[k] * (FLOW - down_) + a[k + flow_wide] * down_ + wx;
                u1 = a[k + 1] * (FLOW - down_) + a[k + 1 + flow_wide] * down_ + wx;
                v0 = b[k] * (FLOW - down_) + b[k + flow_wide] * down_ + whirl_y(k) * FLOW;
                v1 = b[k + 1] * (FLOW - down_) + b[k + 1 + flow_wide] * down_ + whirl_y(k + 1) * FLOW;
            }
            u64 r = fx % FLOW; u64 px = (x << 8) + mid - (((u0 * (FLOW - r) + u1 * r) >> 10) * m >> 20);
            u64 py = (y << 8) + mid - (((v0 * (FLOW - r) + v1 * r) >> 10) * m >> 20);
            if (px >> 8 >= w - 1 || py >> 8 >= water_high - 1) { water_next[i] = 0; continue; }
            u64 *p = water_ink + (py >> 8) * w + (px >> 8); px = px & 255; py = py & 255;
            u64 here = ((p[0] * (256 - px) + p[1] * px) * (256 - py) + (p[w] * (256 - px) + p[w + 1] * px) * py) >> 16;
            u64 near_ = (q[0 - 1] + q[1] + q[0 - w] + q[w]) >> 2; water_next[i] = ((here * 15 + near_) >> 4) * stays >> 16;
        }
    }
    u64 *was = water_ink; water_ink = water_next; water_next = was;
}
// water_show: the ink in the water, onto the sheet, wherever nothing is painted yet. It's made of single dots, like everything.
void water_show()
{
    u8 *noise = (u8 *)grain_table; u64 size = 1 << water_bits; u64 less_ = 8 + 2 * water_bits;
    for (u64 y = 0; y < water_high - 1; y++) for (u64 x = 0; x < water_wide - 1; x++) {
        u64 *p = water_ink + y * water_wide + x; u64 a = p[0]; u64 b = p[1]; u64 c = p[water_wide]; u64 d = p[water_wide + 1];
        if (a + b + c + d < 1800) continue;                // (clear water)
        for (u64 j = 0; j < size; j++) {
            u64 l = a * (size - j) + c * j; u64 r = b * (size - j) + d * j; u64 sy = (y << water_bits) + j;
            u8 *to = sheet + sy * sheet_wide + (x << water_bits); u8 *n = noise + (sy + 31 & 63) * 64;
            for (u64 i = 0; i < size; i++)
                if (!to[i] && (l * (size - i) + r * i) >> less_ > n[(x << water_bits) + i & 63]) to[i] = INK;
        }
    }
}
