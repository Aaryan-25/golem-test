// lantern/avatar/koi.c: Matsya as a koi: a carp of ink, seen from above, as you see one in a pond
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// His words, 1 Jan 2027: "For golem6, lets have from this nothuman.be, fish", and: "This is for matsya". On that page koi of ink
// swim under the words. This is only the idea of it: the fish, his way and his spots are our own.
//
// HOW HE SWIMS. He goes round and round, on a circle that is never quite the same. His body isn't bent by hand: his nose is on
// the way, and every place behind it points where the nose pointed a moment ago. So he follows himself round each bend, as a
// real fish does. On top of that a wave runs through him, small at the head and big at the tail.
//
// HE IS INK IN WATER (his words: "Have that water ink feel"). Three things make it:
//   the spots   aren't round stamps: near each other they run together, and their edges bleed into the white
//   the fins    are veils: towards their ends more and more dots are missing
//   the water   around him is a small sheet of its own. His fins leave ink in it, and then the ink does what it does in real
//               water: it's carried along in slow whirls, spreads, gets thinner, and is gone

enum { KOI_SPINE = 12, KOI_STEP = 21, KOI_SPOTS = 8 };
// the water: squares of 4 by 4 dots, so many beside each other and so many lines
enum { WATER_WIDE = 184, WATER_HIGH = 160, WATER_ALL = 29440, INK_FULL = 65536 };
// how wide he is (half of it, in dots), from the nose to the root of the tail
u8 koi_wide[12] = { 10, 20, 25, 28, 28, 26, 22, 18, 13, 9, 7, 5 };
u64 koi_x[12]; u64 koi_y[12];                              // his spine, in 16ths of a dot
u64 koi_u[12]; u64 koi_v[12];                              // which way he points there: 16384 long, towards the nose
u64 koi_clock;                                             // how far round he is. It runs faster when he's excited
// his black spots: how far behind the nose, how far to the side, how big. (256 = half his own width at that place.)
u64 spot_along[8] = { 620, 930, 1330, 1560, 1960, 2330, 2850, 3700 };
u64 spot_side[8] = { 120, 420, 210, 90, 400, 170, 330, 256 };  // (0 = his left edge, 256 = the middle, 512 = his right edge)
u64 spot_big[8] = { 190, 260, 300, 230, 270, 260, 250, 330 };

// koi_skin: how bright his skin is at this place: white, with a faint net of scales, and the spots. (The brush asks, for KOI.)
u64 koi_skin(u64 along, u64 side, u64 l)
{
    // Every spot darkens what's near it, and all that adds up: so two that are close run together, as ink does.
    u64 s = side + 256; u64 dark = 0;
    for (u64 i = 0; i < KOI_SPOTS; i++) {
        u64 a = size_(along - spot_along[i]); u64 b = size_(s - spot_side[i]); u64 r = spot_big[i];
        if (a >= r || b >= r) continue;
        u64 d = a * a + b * b; r = r * r; if (d < r) { d = (r - d) * 256 / r; dark = dark + d * d / 256; }
    }
    // (the edges waver, in large and in small)
    if (dark) dark = dark + 95 + down(sine(along * 13 + s * 7) * 52, 14) + down(sine(s * 23 - along * 9) * 40, 14)
        + (own_number(along / 9, s / 20) >> 3);
    u64 wet = smooth(130, 290, dark);                      // 256 = all ink; in between it bleeds into the white
    // his outline: a stroke of the brush, thick and thin, and now and then not there at all
    u64 rim = 222 + down(sine(along * 2 + (side >> 63) * 1700) * 30, 14); if (size_(side) > rim) l = l >> 2;
    // the scales: a net so faint that it's only there in the soft light
    if (along > 820 && along < 3000) {
        u64 deep = along & 127; u64 x = (s * 3 + (along >> 7 & 1) * 128) & 255; u64 arc_ = round_[size_(x - 128) * 2] >> 1;
        if (deep >= arc_) { deep = deep - arc_; arc_ = 127; }
        if (arc_ - deep < 20) l = l * 9 >> 4;
    }
    return l * (264 - wet) >> 8;
}
// koi_way: where his spine runs now.
void koi_way()
{
    u64 p = koi_clock / 3; u64 wide = 2640 + down(sine(him_clock / 9) * 260, 14);
    u64 high_ = 1820 + down(sine(him_clock / 7 + 900) * 240, 14);
    u64 x = down(cosine(p) * wide, 14) + down(sine(p * 2 + 700) * 170, 14) + am[LOOK_X] * 5;
    u64 y = down(sine(p) * high_, 14) + down(cosine(p * 3) * 90, 14) + am[LOOK_Y] * 4;
    for (u64 i = 0; i < KOI_SPINE; i++) {
        // which way does the circle go at p? (How much x and y grow there.)
        u64 a = 0 - down(sine(p) * wide, 14) + down(cosine(p * 2 + 700) * 340, 14);
        u64 b = down(cosine(p) * high_, 14) - down(sine(p * 3) * 270, 14); u64 long_ = root_of(a * a + b * b) + 1;
        koi_u[i] = part(a * 16384, long_); koi_v[i] = part(b * 16384, long_);
        // the wave: to the side, more and more towards the tail
        u64 w = down(sine(swim_clock * 3 - i * 400) * (i * i * (60 + am[SWAY]) / 130), 14);
        koi_x[i] = x - down(koi_v[i] * w, 14); koi_y[i] = y + down(koi_u[i] * w, 14);
        // one step back: on the body, and by as much on the circle
        x = x - down(koi_u[i] * KOI_STEP * 16, 14); y = y - down(koi_v[i] * KOI_STEP * 16, 14);
        p = p - KOI_STEP * 16 * 652 / long_;
    }
}
// ---- The water
u64 *water_ink; u64 *water_next;                           // how much ink is in each square (INK_FULL = black), now and next
u64 water_since;                                           // when the water moved last (on his own clock)
// water_start: the memory for it, once. 0 = there isn't enough: then he swims in clear water.
u64 water_start()
{
    if (water_ink) return 1;
    water_ink = (u64 *)take(WATER_ALL * 16 + 16); if (!water_ink) return 0;
    water_next = water_ink + WATER_ALL; for (u64 i = 0; i < WATER_ALL * 2; i++) water_ink[i] = 0;
    return 1;
}
// koi_end: Lantern closes: give the water back. (The two halves change places: the one in front is what was taken.)
void koi_end()
{
    if (!water_ink) return;
    if (water_next < water_ink) water_ink = water_next;
    give((u8 *)water_ink); water_ink = 0;
}
// water_drop: a drop of ink falls into the water, at this place of the sheet (in 16ths). It's soft: three by three squares.
void water_drop(u64 x, u64 y, u64 much)
{
    x = x >> 6; y = y >> 6; if (!water_ink || x - 2 >= WATER_WIDE - 4 || y - 2 >= WATER_HIGH - 4) return;
    for (u64 b = 0; b < 3; b++) for (u64 a = 0; a < 3; a++) {
        u64 i = (y + b - 1) * WATER_WIDE + x + a - 1; u64 v = water_ink[i] + (much >> ((a != 1) + (b != 1)));
        if (v > INK_FULL) v = INK_FULL;
        water_ink[i] = v;
    }
}
// water_moves: the water goes "ms" further. Each square asks: where was the water a moment ago that is here now? It takes the ink
// from there, a little mixed with its neighbours' (so it spreads), and a little less of it (so it's gone after some seconds).
void water_moves(u64 ms)
{
    if (!ms) return;
    if (ms > 100) ms = 100;
    u64 t = him_clock / 5; u64 stays = 256 * 256 - ms * 26;
    for (u64 y = 2; y < WATER_HIGH - 2; y++) {
        u64 w1 = sine(y * 74 + t); u64 w2 = sine(y * 181 - t * 2 + 800);
        for (u64 x = 2; x < WATER_WIDE - 2; x++) {
            // Slow whirls: how the water flows to the side changes from above to below, and the other way round. (256ths of a
            // square)
            u64 i = y * WATER_WIDE + x; u64 u = down((w1 + w2) * ms, 16);
            u64 v = down((sine(x * 67 - t + 500) + sine(x * 163 + t * 2)) * ms, 16);
            u64 px = (x << 8) - u; u64 py = (y << 8) - v; u64 fx = px & 255; u64 fy = py & 255;
            u64 *p = water_ink + (py >> 8) * WATER_WIDE + (px >> 8);
            if (!(p[0] | p[1] | p[WATER_WIDE] | water_ink[i - 1] | water_ink[i + 1] | water_ink[i - WATER_WIDE])) {
                water_next[i] = 0; continue;
            }
            u64 a = p[0] * (256 - fx) + p[1] * fx; u64 b = p[WATER_WIDE] * (256 - fx) + p[WATER_WIDE + 1] * fx;
            u64 here = (a * (256 - fy) + b * fy) >> 16;
            u64 near_ = (water_ink[i - 1] + water_ink[i + 1] + water_ink[i - WATER_WIDE] + water_ink[i + WATER_WIDE]) >> 2;
            water_next[i] = ((here * 15 + near_) >> 4) * stays >> 16;
        }
    }
    u64 *was = water_ink; water_ink = water_next; water_next = was;
}
// water_show: the ink in the water, onto the sheet, wherever nothing is painted yet. It's made of single dots, like everything.
void water_show()
{
    u8 *noise = (u8 *)grain_table;
    for (u64 y = 2; y < WATER_HIGH - 2; y++) for (u64 x = 2; x < WATER_WIDE - 2; x++) {
        u64 *p = water_ink + y * WATER_WIDE + x; u64 a = p[0]; u64 b = p[1]; u64 c = p[WATER_WIDE]; u64 d = p[WATER_WIDE + 1];
        if (a + b + c + d < 2400) continue;                // (clear water)
        for (u64 j = 0; j < 4; j++) for (u64 i = 0; i < 4; i++) {
            u64 v = ((a * (4 - i) + b * i) * (4 - j) + (c * (4 - i) + d * i) * j) >> 12;
            u64 sx = x * 4 + i; u64 sy = y * 4 + j; u8 *to = sheet + sy * SHEET_WIDE + sx;
            if (!*to && v > noise[(sy + 31 & 63) * 64 + (sx & 63)]) *to = INK;
        }
    }
}

// koi_fin: a veil. It grows at place i of his spine, "side" from the middle (in 16ths), turned by "turn_" from where he points.
// half: how far it opens to each side. bend: its end hangs behind by so much. ink: how much of it gets into the water.
void koi_fin(u64 i, u64 side, u64 turn_, u64 long_, u64 half, u64 bend, u64 ink_)
{
    u64 x = koi_x[i] - down(koi_v[i] * side, 14); u64 y = koi_y[i] + down(koi_u[i] * side, 14); u64 pace = 6000 / long_ + 1;
    for (u64 b = 0; b <= half * 2; b = b + pace) {
        u64 off = size_(b - half) * 256 / half; u64 ray_ = b * 1792 / half & 255; u64 own = own_number(b * 7 / half, i);
        // (each of its rays has a length of its own, so the end is ragged)
        u64 end = long_ * (256 - (off * off >> 9) - own / 5) >> 8; u64 px = 0; u64 py = 0;
        for (u64 r = 0; r < end; r = r + 11) {
            u64 far_ = r * 256 / end; u64 a = turn_ + b - half + down(bend * (far_ * far_ >> 8), 8)
                + down(sine(swim_clock * 2 - r * 2 + i * 700) * (far_ / 3), 14);
            u64 c = cosine(a); u64 s = sine(a); u64 u = down(koi_u[i] * c - koi_v[i] * s, 14);
            u64 v = down(koi_u[i] * s + koi_v[i] * c, 14); px = out_x(x + down(u * r, 14), y + down(v * r, 14));
            py = out_y(x + down(u * r, 14), y + down(v * r, 14));
            // towards the end, and between the rays, more and more dots are missing
            u64 gone = (far_ * far_ >> 8) * 3 / 4 + (ray_ > 110) * far_ / 4 + 24;
            if (own_number(px >> 4, py >> 4) < gone) continue;
            u64 light = 172 - far_ / 4; if (paper) light = 96; if (ray_ < 60) light = 84 - paper * 40;
            blot(px, py, light);
        }
        if (ink_ && (own + him_clock / 40 + b) % 5 == 0) water_drop(px, py, ink_);
    }
}
// koi_ring: a ring on the water, "r" wide. left: how much of it is still there, of 256.
void koi_ring(u64 x, u64 y, u64 r, u64 left)
{
    for (u64 i = 0; i < 3; i++) {
        from_here(); for (u64 k = 0; k < 6; k++) knot_fine(x + down(cosine(i * 1365 + k * 273) * r, 14),
            y + down(sine(i * 1365 + k * 273) * r * 7 / 8, 14), 4 + left / 24);
        thread(INK);
    }
}
u64 ring_since, ring_at_x, ring_at_y;                      // the ring he left on the water: since when, and where
// koi_rings: where his nose touched the water, rings go outwards. Every five seconds, or so often as "often" says.
void koi_rings(u64 often)
{
    u64 t = him_clock - ring_since; if (t > often) { ring_since = him_clock; ring_at_x = koi_x[0]; ring_at_y = koi_y[0]; t = 0; }
    for (u64 i = 0; i < 2; i++) {
        u64 from = i * 420; if (t <= from || t - from > 2300) continue;
        u64 m = (t - from) * 256 / 2300; koi_ring(ring_at_x, ring_at_y, 90 + m * 5, 256 - m);
    }
}
// koi: all of him, from the water up: the fins, the body, the fin on his back, the eyes.
void koi()
{
    u64 open_ = am[FLARE]; u64 beat = down(sine(swim_clock * 3 - 5000) * 190, 14);
    u64 row_ = down(sine(swim_clock * 2) * 130, 14);
    u64 e = KOI_SPINE - 1;
    // How much ink he loses: more when he's quick. (Nothing while he stands still in a picture that may not move.)
    u64 ms = him_clock - water_since; water_since = him_clock; if (ms > 100) ms = 100;
    u64 loses = ms * (24 + am[SWIM] / 5); water_moves(ms * (water_ink != 0));
    // the tail is turned by half a circle, because it points away from the nose: two long veils and a short one between them.
    // The fins at his sides row
    koi_fin(e, 0, 2048 - 330 - part(open_, 3) + beat, 2050, 240, beat * 2 - 200, loses);
    koi_fin(e, 0, 2048 + 330 + part(open_, 3) + beat, 1850, 240, beat * 2 + 200, loses);
    koi_fin(e, 0, 2048 + beat, 1150, 260, beat * 2, 0);
    koi_fin(3, 0 - 340, 0 - 1380 + row_ - part(open_, 3), 1180, 340 + part(open_, 4), 0 - 420, loses / 2);
    koi_fin(3, 340, 1380 - row_ + part(open_, 3), 1180, 340 + part(open_, 4), 420, loses / 2);
    koi_fin(7, 0 - 220, 0 - 1600 - row_, 640, 280, 0 - 300, 0); koi_fin(7, 220, 1600 + row_, 640, 280, 300, 0);
    // the body
    tone = 255; from_here(); for (u64 i = 0; i < KOI_SPINE; i++) knot_fine(koi_x[i], koi_y[i], koi_wide[i] * 16);
    pattern_from = 0; paint(KOI, 0);
    // the fin on his back: seen from above it's only a dark line, which sways
    from_here(); for (u64 i = 3; i < 8; i++) {
        u64 s = down(sine(swim_clock * 3 - i * 500) * (i - 3) * 22, 14);
        knot_fine(koi_x[i] - down(koi_v[i] * s, 14), koi_y[i] + down(koi_u[i] * s, 14), 20 - size_(i - 5) * 6);
    }
    thread(1);
    // the eyes, one at each side of his head; and two feelers at the mouth
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1; if (i) m = 0 - 1;
        u64 s = m * 208; u64 x = koi_x[1] - down(koi_v[1] * s, 14); u64 y = koi_y[1] + down(koi_u[1] * s, 14);
        tone = 1; ball_at(x, y, 58, LINE, 0);
        if (am[LIDS] > 60 && !(am[LIDS] >> 63)) { tone = 255; ball_at(x - 14, y - 16, 20, LINE, 0); }
        from_here(); for (u64 k = 0; k < 3; k++) {
            u64 a = 20 + k * 60; u64 b = m * (76 + k * 62 + down(sine(swim_clock * 2 + i * 900) * k * 18, 14));
            knot_fine(koi_x[0] + down(koi_u[0] * a - koi_v[0] * b, 14), koi_y[0] + down(koi_v[0] * a + koi_u[0] * b, 14),
                18 - k * 6);
        }
        thread(150);
    }
    water_show(); nose_x = out_x(koi_x[0], koi_y[0]); nose_y = out_y(koi_x[0], koi_y[0]);
}
