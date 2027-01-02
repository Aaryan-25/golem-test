// lantern/avatar/koi.c: Matsya as a koi: a carp of ink, seen from above, as you see one in a pond
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// His words, 1 Jan 2027: "For golem6, lets have from this nothuman.be, fish", and: "This is for matsya". On that page koi of ink
// swim under the words. This is only the idea of it: the fish, his way and his spots are our own.
//
// HIS BODY is twelve places in a row. The first is his nose. Each of the others is pulled along by the one before it
// (fish_follows, lantern/avatar/pond.c), so he bends by himself when he turns, as a real fish does. On top of that a wave runs
// through him, small at the head and big at the tail.
//
// HE IS INK IN WATER (his words: "Have that water ink feel"):
//   the spots   aren't round stamps: near each other they run together, and their edges bleed into the white
//   the fins    are veils: towards their ends more and more dots are missing, and ink gets into the water there
//               (lantern/avatar/water.c)
// His friends are painted by the same lines. Only their size and their spots are others.

enum { KOI_SPINE = 12, KOI_STEP = 21, KOI_SPOTS = 8 };
// how wide he is (half of it, in dots), from the nose to the root of the tail
u8 koi_wide[12] = { 10, 20, 25, 28, 28, 26, 22, 18, 13, 9, 7, 5 };
// and how much his belly adds to that, at each place. ("Ok fatten up the fish as well", 1 Jan 2027.) SETTINGS, LOOK, KOI,
// "Belly":
// slim = none of it, fat = once, round = twice
u8 koi_belly[12] = { 1, 4, 9, 13, 15, 14, 11, 7, 4, 2, 1, 0 };
// koi_half: half of how wide he is at this place, in dots, with his belly.
u64 koi_half(u64 i) { return koi_wide[i] + koi_belly[i] * look_koi_belly; }
u64 koi_x[12]; u64 koi_y[12];                              // his spine, in 16ths of a dot
u64 koi_u[12]; u64 koi_v[12];                              // which way he points there: 16384 long, towards the nose
u64 koi_beat;                                              // the clock of the tail of the one that is painted now
u64 koi_has = 255; u64 koi_over, koi_more;  // which of the eight spots he has, mirrored or not, and how much darker
// his black spots: how far behind the nose, how far to the side, how big. (256 = half his own width at that place.)
u64 spot_along[8] = { 620, 930, 1330, 1560, 1960, 2330, 2850, 3700 };
u64 spot_side[8] = { 120, 420, 210, 90, 400, 170, 330, 256 };  // (0 = his left edge, 256 = the middle, 512 = his right edge)
u64 spot_big[8] = { 190, 260, 300, 230, 270, 260, 250, 330 };

// koi_wet: how much ink is in his skin here? 256 = all. In between it bleeds into the white.
// Every spot darkens what's near it, and all that adds up: so two that are close run together, as ink does.
u64 koi_wet(u64 along, u64 s)
{
    u64 dark = 0;
    for (u64 i = 0; i < KOI_SPOTS; i++) {
        if (!(koi_has >> i & 1)) continue;
        u64 a = size_(along - spot_along[i]); u64 b = size_(s - spot_side[i]); u64 r = spot_big[i];
        if (a >= r || b >= r) continue;
        u64 d = a * a + b * b; r = r * r; if (d < r) { d = (r - d) * 256 / r; dark = dark + d * d / 256; }
    }
    // (the edges waver, in large and in small)
    dark = dark + koi_more;
    if (dark) dark = dark + 95 + down(sine(along * 13 + s * 7) * 52, 14) + down(sine(s * 23 - along * 9) * 40, 14)
        + (own_number(along / 9, s / 20) >> 3);
    return smooth(130, 290, dark);
}
// THE SKINS. Working out the spots takes long, and they never change. So for each fish it's done once, and kept as a small map:
// 512 places from the nose to the tail, 64 from side to side. 0 to 255 = how much ink.
enum { SKIN_LONG = 512, SKIN_ALL = 32768 };
u8 *skins; u8 *skin_now;                                   // all maps, one behind the other; and the one of this fish
// skin_make: the map of fish f, with the spots that koi_has, koi_over and koi_more say.
void skin_make(u64 f)
{
    u8 *to = skins + f * SKIN_ALL; for (u64 a = 0; a < SKIN_LONG; a++) for (u64 b = 0; b < 64; b++) {
        u64 s = b * 8 + 4; if (koi_over) s = 512 - s;
        u64 v = koi_wet(a * 9, s); if (v > 255) v = 255;
        to[a * 64 + b] = (u8)v;
    }
}
// koi_skin: how bright his skin is at this place: white, with a faint net of scales, and the spots. (The brush asks, for KOI.)
u64 koi_skin(u64 along, u64 side, u64 l)
{
    u64 s = side + 256; u64 a = along * (8 + look_koi_belly * 3) / 72;
    // (the brush measures along him in widths of his own: so a fatter fish would have longer spots, if this didn't even it out)
    if (a >= SKIN_LONG) a = SKIN_LONG - 1;
    u64 wet = skin_now[a * 64 + (s >> 3 & 63)];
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
// koi_takes: take this fish to be painted: his spine (256ths of a dot on the screen, x and y), his size, and the clock of his
// tail.
void koi_takes(u64 *x, u64 *y, u64 size, u64 beat)
{
    koi_beat = beat; brush_at(down(x[0], 4), down(y[0], 4), 0, size);
    for (u64 i = 0; i < KOI_SPINE; i++) {
        u64 a = i; if (i) a = i - 1;                       // he points there from the place behind to the one before
        u64 b = a + 1; u64 p = x[a] - x[b]; u64 q = y[a] - y[b]; u64 long_ = root_of(p * p + q * q) + 1;
        koi_u[i] = part(p * 16384, long_); koi_v[i] = part(q * 16384, long_);
        // the wave: to the side, more and more towards the tail
        u64 w = down(sine(beat * 3 - i * 400) * (i * i * (60 + am[SWAY]) / 130), 14);
        koi_x[i] = part((x[i] - x[0]) * 16, size) - down(koi_v[i] * w, 14);
        koi_y[i] = part((y[i] - y[0]) * 16, size) + down(koi_u[i] * w, 14);
    }
    light_from(down(lamp_x, 3) - down(x[0], 8) + sheet_wide / 2, down(lamp_y, 3) - down(y[0], 8) + sheet_high / 2 - 60);
}
// koi_fin: a veil. It grows at place i of his spine, "side" from the middle (in 16ths), turned by "turn_" from where he points.
// half: how far it opens to each side. bend: its end hangs behind by so much. ink: how much of it gets into the water.
void koi_fin(u64 i, u64 side, u64 turn_, u64 long_, u64 half, u64 bend, u64 ink_)
{
    u64 x = koi_x[i] - down(koi_v[i] * side, 14); u64 y = koi_y[i] + down(koi_u[i] * side, 14);
    u64 pace = 6000 * 256 / (long_ * at_size) + 1;
    u64 step_ = 11 * 256 / at_size; if (!step_) step_ = 1;
    for (u64 b = 0; b <= half * 2; b = b + pace) {
        u64 off = size_(b - half) * 256 / half; u64 ray_ = b * 1792 / half & 255; u64 own = own_number(b * 7 / half, i);
        // (each of its rays has a length of its own, so the end is ragged)
        u64 end = long_ * (256 - (off * off >> 9) - own / 5) >> 8; u64 px = 0; u64 py = 0;
        u64 u = 0; u64 v = 0; u64 k = 0;
        for (u64 r = 0; r < end; r = r + step_) {
            u64 far_ = r * 256 / end;
            if (!(k & 3)) {                                // which way the ray runs here. (Every fourth step is enough)
                u64 a = turn_ + b - half + down(bend * (far_ * far_ >> 8), 8)
                    + down(sine(koi_beat * 2 - r * 2 + i * 700) * (far_ / 3), 14);
                u64 c = cosine(a); u64 s = sine(a); u = down(koi_u[i] * c - koi_v[i] * s, 14);
                v = down(koi_u[i] * s + koi_v[i] * c, 14);
            }
            k++; u64 to_x = x + down(u * r, 14); u64 to_y = y + down(v * r, 14);
            px = out_x(to_x, to_y);
            py = out_y(to_x, to_y);
            // towards the end, and between the rays, more and more dots are missing
            u64 gone = (far_ * far_ >> 8) * 3 / 4 + (ray_ > 110) * far_ / 4 + 24;
            if (own_number(px >> 4, py >> 4) < gone) continue;
            u64 light = 172 - far_ / 4; if (paper) light = 96; if (ray_ < 60) light = 84 - paper * 40;
            blot(px, py, light);
        }
        if (ink_ && (own + him_clock / 40 + b) % 5 == 0) water_drop(px, py, ink_);
    }
}
// koi: all of him, from the water up: the fins, the body, the fin on his back, the eyes. loses: how much ink he leaves.
void koi(u64 loses)
{
    u64 open_ = am[FLARE]; u64 beat = down(sine(koi_beat * 3 - 5000) * 190, 14);
    u64 row_ = down(sine(koi_beat * 2) * 130, 14);
    u64 e = KOI_SPINE - 1;
    // the tail is turned by half a circle, because it points away from the nose: two long veils and a short one between them.
    // The fins at his sides row
    koi_fin(e, 0, 2048 - 330 - part(open_, 3) + beat, 2050, 240, beat * 2 - 200, loses);
    koi_fin(e, 0, 2048 + 330 + part(open_, 3) + beat, 1850, 240, beat * 2 + 200, loses);
    koi_fin(e, 0, 2048 + beat, 1150, 260, beat * 2, 0);
    u64 by = koi_half(3) * 12; u64 by2 = koi_half(7) * 12;  // (the fins grow at his sides, however fat he is)
    koi_fin(3, 0 - by, 0 - 1380 + row_ - part(open_, 3), 1180, 340 + part(open_, 4), 0 - 420, loses / 2);
    koi_fin(3, by, 1380 - row_ + part(open_, 3), 1180, 340 + part(open_, 4), 420, loses / 2);
    koi_fin(7, 0 - by2, 0 - 1600 - row_, 640, 280, 0 - 300, 0); koi_fin(7, by2, 1600 + row_, 640, 280, 300, 0);
    // the body
    tone = 255; from_here(); for (u64 i = 0; i < KOI_SPINE; i++) knot_fine(koi_x[i], koi_y[i], koi_half(i) * 16);
    pattern_from = 0; paint(KOI, 0);
    // the fin on his back: seen from above it's only a dark line, which sways
    from_here(); for (u64 i = 3; i < 8; i++) {
        u64 s = down(sine(koi_beat * 3 - i * 500) * (i - 3) * 22, 14);
        knot_fine(koi_x[i] - down(koi_v[i] * s, 14), koi_y[i] + down(koi_u[i] * s, 14), 20 - size_(i - 5) * 6);
    }
    thread(1);
    // the eyes, one at each side of his head; and two feelers at the mouth
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1; if (i) m = 0 - 1;
        u64 s = m * koi_half(1) * 10; u64 x = koi_x[1] - down(koi_v[1] * s, 14); u64 y = koi_y[1] + down(koi_u[1] * s, 14);
        tone = 1; ball_at(x, y, 58, LINE, 0);
        if (am[LIDS] > 60 && !(am[LIDS] >> 63)) { tone = 255; ball_at(x - 14, y - 16, 20, LINE, 0); }
        from_here(); for (u64 k = 0; k < 3; k++) {
            u64 a = 20 + k * 60; u64 b = m * (76 + k * 62 + down(sine(koi_beat * 2 + i * 900) * k * 18, 14));
            knot_fine(koi_x[0] + down(koi_u[0] * a - koi_v[0] * b, 14), koi_y[0] + down(koi_v[0] * a + koi_u[0] * b, 14),
                18 - k * 6);
        }
        thread(150);
    }
    nose_x = out_x(koi_x[0], koi_y[0]); nose_y = out_y(koi_x[0], koi_y[0]);
}
