// lantern/avatar/brush.c: the brush that Matsya is painted with
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// ONE IDEA FOR EVERYTHING. A tail, an arm, a finger, a crown, an eye: each is a line with a width. You put down a few places
// ("here so wide, there so thin"), the brush finds a soft curve through them, and walks along it. At every step it paints
// straight across. So it always knows two things about a dot: how far along the line it is, and how far from its middle. From
// these come the round shape, the light, and the patterns (scales, folds, engraved gold).
//
// WHERE IT PAINTS. On a sheet of its own, one byte for a dot: 0 = nothing here, 1 = black, 255 = white. What is painted later
// lies over what is there. (2 = INK: whatever the paper isn't, so it's seen on black and on white.) Only at the very end,
// sheet_show makes pure black and pure white of it, with the same table as the light on the wall (grain_table,
// lantern/look/light.c), so he looks like fine sand too.
//
// THE LIGHT comes from the lantern (light_from). When you go to another word, the light on him moves.
//
// THE NUMBERS. Places are counted in 16ths of a dot, from the middle of the thing being painted. brush_at says where that middle
// is, how far it's turned, and how big it is.

enum { KNOTS = 24, INK = 2 };
u64 sheet_wide = 736; u64 sheet_high = 640;              // how big the sheet is, in dots. For the pond: as big as the picture
u64 pond_on;                                               // 1 = the sheet is the pond: it lies under your words (pond.c)
u8 harder[256];                                           // from soft grey to an engraving: dark gets black, light gets white
u8 *sheet;                                                 // the picture of him, before it becomes black and white
u64 sheet_x, sheet_y;                                      // where its upper left corner lies on the screen
u64 at_x, at_y, at_turn, at_size;                          // the place, the turn (4096 = all round) and the size (256 = usual)
u64 at_cos, at_sin;
u64 knot_x[24]; u64 knot_y[24]; u64 knot_w[24]; u64 knots; // the places you put down, and how wide it is there (half of it)
u64 light_x, light_y;                                      // which way the light comes from (256 long)
u8 round_[257]; u8 shape_[257];  // how far a round thing stands out, for each distance from its middle
u64 tone;                                                  // how bright the thing itself is, 0 to 255

// What a line can be made of.
enum { SKIN = 0, SCALES = 1, GOLD = 2, FLOWERS = 3, FIN = 4, HAIR = 5, CLOTH = 6, LINE = 7, EYE_WHITE = 8, BELLY = 9, WOOD = 10,
    BONE = 11, KOI = 12 };
u64 koi_skin(u64 along, u64 side, u64 l);                  // further down: lantern/avatar/koi.c

// brush_start: the memory for the sheet, once. 0 = there isn't enough.
u64 brush_start()
{
    if (sheet) return 1;
    u64 all = fine_wide * fine_high; if (all < 736 * 640) all = 736 * 640;
    sheet = take(all + 8); if (!sheet) return 0;
    for (u64 i = 0; i < 257; i++) {
        u64 r = root_of(65536 - i * i);
        if (r > 255) r = 255;
        round_[i] = (u8)r; shape_[i] = (u8)(40 + r * 200 / 256);
    }
    for (u64 i = 0; i < 256; i++) harder[i] = (u8)(smooth(24, 172, i) * 255 / 256);
    return 1;
}
// sheet_clean: nothing is on the sheet any more.
void sheet_clean() { u64 *p = (u64 *)sheet; for (u64 i = 0; i < sheet_wide * sheet_high / 8; i++) p[i] = 0; }
// brush_at: from now on the middle is here (in 16ths of a dot on the sheet), turned so far, and so big.
void brush_at(u64 x, u64 y, u64 turn_, u64 size)
{
    at_x = x; at_y = y; at_turn = turn_; at_size = size; at_cos = down(cosine(turn_ & 4095) * size, 8);
    at_sin = down(sine(turn_ & 4095) * size, 8);
}
// out_x, out_y: where a place of the thing lies on the sheet.
u64 out_x(u64 x, u64 y) { return at_x + down(x * at_cos - y * at_sin, 14); }
// out_y: the same from top to bottom.
u64 out_y(u64 x, u64 y) { return at_y + down(x * at_sin + y * at_cos, 14); }
// light_from: the light comes from there (in dots on the sheet), seen from the middle of the sheet.
void light_from(u64 x, u64 y)
{
    u64 a = x - sheet_wide / 2; u64 b = y - sheet_high / 2 + 60; u64 d = root_of(a * a + b * b) + 1;
    light_x = part(a * 200, d); light_y = part(b * 200, d) - 90;
}

// from_here: a new line begins.   knot, knot_fine: it goes through this place, and is so wide there (to each side). knot counts
// in whole dots, knot_fine in 16ths.
void from_here() { knots = 0; }
// knot_fine: one place of the line, in 16ths of a dot.
void knot_fine(u64 x, u64 y, u64 w)
{
    if (knots >= KNOTS) return;
    if (w >> 63) w = 0;
    knot_x[knots] = out_x(x, y); knot_y[knots] = out_y(x, y); knot_w[knots] = w * at_size >> 8; knots++;
}
// knot: the same, in whole dots.
void knot(u64 x, u64 y, u64 w) { knot_fine(x * 16, y * 16, w * 16); }

// through: a number on the soft curve through b and c; a comes before them, d behind. t: how far from b to c, of 256.
u64 through(u64 a, u64 b, u64 c, u64 d, u64 t)
{
    u64 t2 = t * t; u64 t3 = t2 * t;
    return b + down((c - a) * t * 65536 + (2 * a - 5 * b + 4 * c - d) * t2 * 256 + (3 * b - a - 3 * c + d) * t3, 25);
}
// heading: which way the same curve goes there: how much the number grows.
u64 heading(u64 a, u64 b, u64 c, u64 d, u64 t)
{
    return down((c - a) * 65536 + (2 * a - 5 * b + 4 * c - d) * t * 512 + (3 * b - a - 3 * c + d) * t * t * 3, 13);
}
// blot: one dot of the sheet.
void blot(u64 x, u64 y, u64 v)
{
    x = x >> 4; y = y >> 4; if (x < sheet_wide && y < sheet_high) sheet[y * sheet_wide + x] = (u8)v;
}

u64 iris_x, iris_y, iris_r;                                // the iris of the eye that is painted now (in 16ths, on the sheet)
u64 pattern_from;                                          // the pattern moves along by this much (hair in the water, folds)
// pattern: what the thing is made of, at this place. "along": how far along the line, counted in 256ths of its own half width, so
// a pattern gets smaller where the line gets thinner. "side": -256 to 256 across. "l": the light there. The answer: how bright.
u64 pattern(u64 kind, u64 along, u64 side, u64 l)
{
    along = along + pattern_from; u64 s = side + 256;
    if (kind == SCALES) {
        // Rows of round scales, each row half a scale further than the one before. A dot belongs to the row whose arc it's under.
        u64 deep = along & 127; u64 row_ = along >> 7; u64 x = (s * 3 + (row_ & 1) * 128) & 255; u64 a = size_(x - 128) * 2;
        u64 arc_ = round_[a] >> 1; if (deep >= arc_) { deep = deep - arc_; arc_ = 127; }
        u64 edge = arc_ - deep; if (edge < 18 || deep > 200) return l >> 3;
        if (edge < 36) return l * 5 >> 2;
        return l * (222 - edge) >> 8;
    }
    if (kind == GOLD) {
        u64 a = along % 90; if (a < 12) return l / 6;
        if (a > 38 && a < 62 && (s / 34 & 1)) return l / 3;
        return l;
    }
    if (kind == FLOWERS) {
        u64 a = along % 420; u64 y = size_(a - 210); u64 d = root_of(y * y + size_(side) * size_(side));
        if (d > 236) return l / 8;
        if (d < 62) return l / 5;
        if (d < 96) return l;
        u64 petal = (a > 210) * 3 + (side * 3 + 768) / 512; if ((y * 3 / (size_(side) / 2 + 40) + petal) & 1) return l * 5 >> 3;
        return l;
    }
    if (kind == FIN) {
        u64 ray_ = (s * 9 / 2) & 255; if (ray_ < 70) return 1 + l / 9;
        return l * (150 + (ray_ - 70) / 2) >> 8;
    }
    if (kind == HAIR) { u64 ray_ = (s * 3 + along / 6) & 255; if (ray_ < 46) return l * 3 >> 2; return l >> 4; }
    if (kind == CLOTH) {
        u64 fold = (s * 4 + along / 3) & 511; if (fold > 255) fold = 511 - fold;
        return l * (90 + fold * 160 / 255) >> 8;
    }
    if (kind == BONE) {                                    // old bone: pits, and long worn lines
        u64 pit = mix_up((along >> 5) * 64 + (s >> 5)) & 255; u64 a = (along & 31) - 16; u64 b = (s & 31) - 16;
        if (pit < 90 && a * a + b * b < 6 + pit / 2) return l >> 2;
        u64 worn = (s * 5 + (mix_up(along >> 6) & 31)) & 127; if (worn < 9 && pit < 150) return l >> 1;
        return l * (205 + (pit >> 3)) >> 8;
    }
    if (kind == KOI) return koi_skin(along, side, l);
    if (kind == BELLY) { u64 a = along % 74; if (a < 14) return l / 3; return l; }
    if (kind == WOOD) { if (s % 170 < 24) return l / 6; return l * (170 + (along / 40 * 37 & 63)) >> 8; }
    return l;
}
// paint: paint the line through all places. kind: what it's made of. edge: how thick its black outline is, in 16ths of a dot.
void paint(u64 kind, u64 edge)
{
    u64 far_along = 0; if (knots < 2) return;
    for (u64 k = 0; k + 1 < knots; k++) {
        u64 a = k; if (k) a = k - 1;
        u64 d = k + 1; if (k + 2 < knots) d = k + 2;
        u64 dx = knot_x[k + 1] - knot_x[k]; u64 dy = knot_y[k + 1] - knot_y[k];
        // So many steps: as many as the outer side of the bend needs, or it would get cracks.
        u64 ax = knot_x[k + 1] - knot_x[a]; u64 ay = knot_y[k + 1] - knot_y[a]; u64 bx = knot_x[d] - knot_x[k];
        u64 by = knot_y[d] - knot_y[k]; u64 ab = (root_of(ax * ax + ay * ay) + 1) * (root_of(bx * bx + by * by) + 1);
        u64 bend_ = size_(ax * by - ay * bx) * 256 / ab;
        // (a slip in a sum: no line rather than an endless one)
        // (A wide thing is painted two dots at a time: nobody sees it, and it's twice as quick.)
        u64 wide = knot_w[k] + knot_w[k + 1] > 800; u64 near_ = 10 + wide; u64 pace = 11 + wide * 5;
        u64 n = (root_of(dx * dx + dy * dy) + (knot_w[k] + knot_w[k + 1]) * bend_ / 256) / near_ + 1; if (n > 2000) return;
        u64 each = root_of(dx * dx + dy * dy) * 1024 / n;
        for (u64 i = 0; i < n + (k + 2 == knots); i++) {
            u64 t = i * 256 / n; u64 x = through(knot_x[a], knot_x[k], knot_x[k + 1], knot_x[d], t);
            u64 y = through(knot_y[a], knot_y[k], knot_y[k + 1], knot_y[d], t);
            u64 w = through(knot_w[a], knot_w[k], knot_w[k + 1], knot_w[d], t); if (w >> 63 || w < 6) w = 6;
            // Straight across the line: the way it goes here, turned by a quarter.
            u64 u = heading(knot_x[a], knot_x[k], knot_x[k + 1], knot_x[d], t);
            u64 v = heading(knot_y[a], knot_y[k], knot_y[k + 1], knot_y[d], t);
            u64 long_ = root_of(u * u + v * v); if (!long_) continue;
            u64 nx = part(0 - v * 4096, long_); u64 ny = part(u * 4096, long_); far_along = far_along + each / w;
            u64 lit = down(nx * light_x + ny * light_y, 12);  // how much this side looks at the light, of 256
            // (side is counted along in 65536ths, because dividing is slow, and this happens for every dot)
            u64 side_fine = 0; u64 side_step = pace * 512 * 32768 / w;
            for (u64 c = 0 - w; c + w <= w * 2; c = c + pace) {
                u64 side = (side_fine >> 16) - 256; side_fine = side_fine + side_step; if (side == 256) side = 255;
                u64 px = x + down(nx * c, 12); u64 py = y + down(ny * c, 12); u64 g = 1;
                if (kind == LINE) g = tone;
                else if (size_(c) + edge <= w || !edge) {
                    // The round shape: the middle looks at you, the sides look away. The light is what looks at the lantern.
                    u64 l = down(lit * side, 8) + shape_[size_(side)];
                    if (l >> 63) l = 0;
                    l = l * tone >> 8; if (l > 255) l = 255;
                    if (kind) {
                        if (kind == EYE_WHITE) {
                            u64 p = px - iris_x; u64 q = py - iris_y; u64 r = root_of(p * p + q * q); l = 255;
                            if (r < iris_r) l = 1;
                            p = p + iris_r * 3 / 8; q = q + iris_r * 3 / 8;
                            if (r < iris_r && p * p + q * q < iris_r * iris_r / 11) l = 255;
                        } else l = pattern(kind, far_along >> 2, side, l);
                    }
                    // Where the light doesn't reach, a thin edge still catches a little of it: so he stands out from the dark.
                    if (kind != EYE_WHITE && lit * side >> 63 && size_(side) * w > (w - edge - 20) * 256) l = l + 120;
                    g = l; if (g > 255) g = 255; if (g < 3) g = 3;
                }
                blot(px, py, g);
                if (wide && c + pace <= w) blot(px + down(nx * 8, 12), py + down(ny * 8, 12), g);
                // (at the outer side of a bend the steps lie further apart: one more dot, half a step back)
                if (w > 200 && (wide || size_(side) > 90)) {
                    blot(px - down(ny * 12, 12), py + down(nx * 12, 12), g);
                    if (wide && c + pace <= w) blot(px + down(nx * 8 - ny * 12, 12), py + down(ny * 8 + nx * 12, 12), g);
                }
            }
        }
    }
}
// ball_at: a round thing. kind: SKIN is plain and round, LINE is flat.
void ball_at(u64 x, u64 y, u64 r, u64 kind, u64 edge)
{
    u64 cx = out_x(x, y); u64 cy = out_y(x, y); r = r * at_size >> 8; if (!r) return;
    for (u64 b = 0; b <= 2 * r; b = b + 16) for (u64 a = 0; a <= 2 * r; a = a + 16) {
        u64 p = a - r; u64 q = b - r; u64 d = root_of(p * p + q * q); if (d > r) continue;
        u64 g = 1; if (kind == LINE) g = tone;
        else if (d + edge <= r) {
            u64 l = part(p * light_x + q * light_y, r) + shape_[d * 256 / r]; if (l >> 63) l = 0;
            g = l * tone >> 8; if (g < 3) g = 3;
            if (g > 255) g = 255;
        }
        blot(cx + p, cy + q, g);
    }
}
// thread: a thin line through the places, in one brightness.
void thread(u64 bright_) { u64 was = tone; tone = bright_; paint(LINE, 0); tone = was; }

// sheet_show: put the sheet into the picture, in pure black and pure white. On white paper his light parts stay white, and he
// isn't turned into a negative: there every dot of the picture means the opposite (set_shades, lantern/look/pixels.c).
void sheet_show(u64 grown)
{
    u8 *noise = (u8 *)grain_table;
    for (u64 b = 0; b < sheet_high; b++) {
        u64 y = sheet_y + b; if (y >= fine_high) continue;
        u64 foot = 256; if (pond_on && fine_high - y < 52) foot = (fine_high - y) * 5;      // (its lower edge thins out)
        u64 typing = pond_on && slot_end && y + 4 > slot_y;              // (and the text box stays free of it)
        u8 *from = sheet + b * sheet_wide; u8 *to = cells + y * fine_wide; u8 *n = noise + (y & 63) * 64;
        for (u64 a = 0; a < sheet_wide; a++) {
            if (a % 8 == 0 && !get64((u64)from + a)) { a = a + 7; continue; }
            u64 g = from[a]; u64 x = sheet_x + a; if (!g || x >= fine_wide) continue;
            // (the pond: whatever swims there, swims under your words)
            if (pond_on && solid[y * fine_wide + x]) continue;
            if (foot < 256 && n[(x + 29) & 63] >= foot) continue;
            if (typing && x + 4 > slot_x && x < slot_end + 4) continue;
            if (grown < 256 && n[(x + 17) & 63] >= grown) continue;      // (he forms out of the sand)
            u64 white = harder[g] > n[x & 63]; white = white != paper || g == INK;
            // (the wind takes only what is seen, and leaves the dark behind: lantern/look/blow.c. In the pond it takes the ink,
            // not the fish)
            if (white && grown == 256 && x >= blow_from && (!pond_on || g == INK) && blown(x, y, mix_up(y * 4096 + x))) {
                u64 bx = x + blow_x; u64 by = y + blow_y; to[x] = 0;
                if (bx < fine_wide && by < fine_high
                    && noise[(by & 63) * 64 + (bx & 63)] < blow_light) cells[by * fine_wide + bx] = 255;
                continue;
            }
            to[x] = (u8)(255 * white);
        }
    }
}
