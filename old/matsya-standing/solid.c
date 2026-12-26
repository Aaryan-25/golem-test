// lantern/avatar/solid.c: things that look solid, in a flat picture
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// "3d, but in 2d" (his words, 26 Dec). The brush (brush.c) paints lines with a width. Here every place has a depth too: how near
// it is to you. Three things come from that, and they make a picture look like a body:
//   - for each dot we remember how near it is ("deep"). What is nearer covers what is further away, whatever was painted first. So
//     an arm goes before the chest or behind it, and through the middle of a coil, without anybody sorting it
//   - before it's painted, everything is turned (frame_turn). So he can turn round, and it's always the same body
//   - each dot knows which way its place looks: to the lantern, to you, or away. That is its light
// Where something near lies before something far, solid_edges draws a dark line between them.
//
// Places are in dots: x to the right, y down, z towards you. Round is a tube with the same width all round. "flat_" makes it
// flatter from front to back, as a chest is.

u8 *deep_;                                                 // for each dot of the sheet: how near. 0 = nothing there
enum { NEAR_MIDDLE = 128 };                                // the depth 0, in "deep_"; one step is one and a half dots
u64 frame[9]; u64 frame_x, frame_y, frame_z;  // how the thing is turned (16384 is 1), and where its middle is (16ths)
u64 frame_size;                                            // how big: 256 = usual
u64 knot_z[24]; u64 flat_;                                 // how near each place of the line is; and how deep the tube is, of 256
u64 lift;                                                  // a little nearer than it is: for lines that lie on a surface

// solid_start: the memory for the depths, once.
u64 solid_start() { if (!deep_) deep_ = take(SHEET_WIDE * SHEET_HIGH + 8); return deep_ != 0; }
// solid_clean: nothing is there any more.
void solid_clean() { u64 *p = (u64 *)deep_; for (u64 i = 0; i < SHEET_WIDE * SHEET_HIGH / 8; i++) p[i] = 0; }
// frame_set: the middle (in 16ths on the sheet), not turned.
void frame_set(u64 x, u64 y, u64 z, u64 size)
{
    for (u64 i = 0; i < 9; i++) frame[i] = 16384 * (i % 4 == 0);
    frame_x = x; frame_y = y; frame_z = z; frame_size = size; flat_ = 256; lift = 0;
}
// frame_turn: turn it further. axis: 0 = it nods, 1 = it turns round, 2 = it leans to the side. a: 4096 = all round.
void frame_turn(u64 axis, u64 a)
{
    u64 c = cosine(a & 4095); u64 s = sine(a & 4095); u64 p = (axis + 1) % 3; u64 q = (axis + 2) % 3;
    for (u64 r = 0; r < 3; r++) {
        u64 u = frame[r * 3 + p]; u64 v = frame[r * 3 + q];
        frame[r * 3 + p] = down(u * c + v * s, 14); frame[r * 3 + q] = down(v * c - u * s, 14);
    }
}
u64 seen_x, seen_y, seen_z;                                // where a place lies on the sheet, and how near (16ths)
// see: where does this place lie? (x, y, z in 16ths.) What is nearer looks a bit bigger.
void see(u64 x, u64 y, u64 z)
{
    u64 a = down(x * frame[0] + y * frame[1] + z * frame[2], 14); u64 b = down(x * frame[3] + y * frame[4] + z * frame[5], 14);
    seen_z = frame_z + down(down(x * frame[6] + y * frame[7] + z * frame[8], 14) * frame_size, 8);
    u64 big = frame_size + part(seen_z, 70); seen_x = frame_x + down(a * big, 8); seen_y = frame_y + down(b * big, 8);
}
// frame_move: the middle goes to this place of the thing itself: a head on its neck. (In dots.)
void frame_move(u64 x, u64 y, u64 z) { see(x * 16, y * 16, z * 16); frame_x = seen_x; frame_y = seen_y; frame_z = seen_z; }
// at: the line goes through this place, and is so wide there (to each side). In dots.   at_fine: in 16ths.
void at_fine(u64 x, u64 y, u64 z, u64 w)
{
    if (knots >= KNOTS) return;
    see(x, y, z); knot_x[knots] = seen_x; knot_y[knots] = seen_y; knot_z[knots] = seen_z;
    knot_w[knots] = w * frame_size >> 8; knots++;
}
// at: the same in whole dots.
void at(u64 x, u64 y, u64 z, u64 w) { at_fine(x * 16, y * 16, z * 16, w * 16); }

// put_dot: one dot of something solid: only if nothing nearer is there.
void put_dot(u64 px, u64 py, u64 near_, u64 g)
{
    px = px >> 4; py = py >> 4; if (px >= SHEET_WIDE || py >= SHEET_HIGH) return;
    u64 i = py * SHEET_WIDE + px; if (deep_[i] > near_) return;
    deep_[i] = (u8)near_; sheet[i] = (u8)g;
}
// near_step: a depth (16ths) as a number for "deep_".
u64 near_step(u64 z)
{
    z = z + lift + NEAR_MIDDLE * 24;
    if (z >> 63) return 1;
    z = z / 24;
    if (z > 255) return 255;
    return z + !z;
}
// light_on: how bright is a place that looks this way? (a, b, c: 256 long.) The lantern, a little light from everywhere, and a
// thin cold light from behind at the right, so his dark side stands out from the dark room.
u64 light_on(u64 a, u64 b, u64 c)
{
    u64 l = down(a * lamp_a + b * lamp_b + c * lamp_c, 8); if (l >> 63) l = 0;
    l = 22 + l * 236 / 256;
    if (!(a >> 63) && a > 150 && c < 150) l = l + (a - 150) * 2;
    if (l > 255) l = 255;
    return l;
}
// tube: paint the line as something round and solid. kind: what it's made of (the same as for paint, brush.c).
void tube(u64 kind)
{
    u64 far_along = 0; if (knots < 2) return;
    for (u64 k = 0; k + 1 < knots; k++) {
        u64 a = k; if (k) a = k - 1;
        u64 d = k + 1; if (k + 2 < knots) d = k + 2;
        u64 dx = knot_x[k + 1] - knot_x[k]; u64 dy = knot_y[k + 1] - knot_y[k]; u64 dz = knot_z[k + 1] - knot_z[k];
        u64 long_ = root_of(dx * dx + dy * dy); u64 real = root_of(dx * dx + dy * dy + dz * dz) + 1;
        u64 ax = knot_x[k + 1] - knot_x[a]; u64 ay = knot_y[k + 1] - knot_y[a];
        u64 bx = knot_x[d] - knot_x[k]; u64 by = knot_y[d] - knot_y[k];
        u64 ab = (root_of(ax * ax + ay * ay) + 1) * (root_of(bx * bx + by * by) + 1);
        // So many steps: as many as the outer side of a bend needs.
        u64 n = (long_ + (knot_w[k] + knot_w[k + 1]) * (size_(ax * by - ay * bx) * 256 / ab) / 256) / 11 + 1;
        if (n > 2000) return;
        u64 each = real * 1024 / n;
        for (u64 i = 0; i < n + (k + 2 == knots); i++) {
            u64 t = i * 256 / n; u64 x = through(knot_x[a], knot_x[k], knot_x[k + 1], knot_x[d], t);
            u64 y = through(knot_y[a], knot_y[k], knot_y[k + 1], knot_y[d], t);
            u64 z = through(knot_z[a], knot_z[k], knot_z[k + 1], knot_z[d], t);
            u64 w = through(knot_w[a], knot_w[k], knot_w[k + 1], knot_w[d], t); if (w >> 63 || w < 6) w = 6;
            u64 u = heading(knot_x[a], knot_x[k], knot_x[k + 1], knot_x[d], t);
            u64 v = heading(knot_y[a], knot_y[k], knot_y[k + 1], knot_y[d], t);
            u64 q = heading(knot_z[a], knot_z[k], knot_z[k + 1], knot_z[d], t); u64 h = root_of(u * u + v * v); if (!h) h = 1;
            u64 whole = root_of(u * u + v * v + q * q) + 1; u64 nx = part(0 - v * 4096, h); u64 ny = part(u * 4096, h);
            // (how much of the line goes across the picture, and how much towards you: a tube that points at you shows its front)
            u64 flat = h * 256 / whole; u64 tip = part(q * 256, whole);
            far_along = far_along + each / w; u64 pace = 11;
            if (w > 420) pace = 15;
            for (u64 c = 0 - w; c + w <= w * 2; c = c + pace) {
                u64 side = part(c * 256, w); u64 round = round_[size_(side)];
                u64 px = x + down(nx * c, 12); u64 py = y + down(ny * c, 12);
                u64 bulge = round * w * flat_ >> 16; if (kind == LINE) bulge = 0;      // (a drawn line is flat)
                u64 near_ = near_step(z + bulge); u64 sx = px >> 4; u64 sy = py >> 4;
                if (sx >= SHEET_WIDE || sy >= SHEET_HIGH || deep_[sy * SHEET_WIDE + sx] > near_) continue;
                u64 g = tone; if (kind != LINE) {
                    u64 na = down(nx * side, 12) + down(ny * tip * round, 20) * 1;
                    u64 nb = down(ny * side, 12) - down(nx * tip * round, 20);
                    g = light_on(na, nb, round * flat >> 8) * tone >> 8;
                    if (kind) g = pattern(kind, far_along >> 2, side, g);
                    if (g > 255) g = 255;
                    if (g < 3) g = 3;
                }
                put_dot(px, py, near_, g);
                if (w > 90) {
                    put_dot(px - down(ny * 9, 12), py + down(nx * 9, 12), near_, g);
                    if (pace > 11) put_dot(px + down(nx * 8, 12), py + down(ny * 8, 12), near_, g);
                }
            }
        }
    }
}
// oval: a round thing that may be wider than high, or flat. (x, y, z): its middle in dots; rx, ry, rz: how far it reaches.
void oval(u64 x, u64 y, u64 z, u64 rx, u64 ry, u64 rz, u64 kind)
{
    see(x * 16, y * 16, z * 16); u64 cx = seen_x; u64 cy = seen_y; u64 cz = seen_z;
    // How wide is it, seen from here? Turned, a flat thing shows its side.
    u64 a = root_of((size_(frame[0]) * rx >> 6) * (size_(frame[0]) * rx >> 6) + (size_(frame[2]) * rz >> 6) * (size_(frame[2]) * rz >> 6)) / 16;
    u64 c = root_of((size_(frame[6]) * rx >> 6) * (size_(frame[6]) * rx >> 6) + (size_(frame[8]) * rz >> 6) * (size_(frame[8]) * rz >> 6)) / 16;
    a = a * frame_size / 256 + 1; u64 b = ry * 16 * frame_size / 256 + 1; c = c * frame_size / 256 + 1;
    for (u64 j = 0; j <= 2 * b; j = j + 14) {
        u64 q = part((j - b) * 256, b); u64 wide = round_[size_(q) & 511] * a >> 8;
        for (u64 i = 0; i <= 2 * wide; i = i + 14) {
            u64 p = part((i - wide) * 256, a); u64 r = 65536 - p * p - q * q; if (r >> 63) r = 0;
            u64 s = root_of(r); u64 g = tone;
            if (kind != LINE) {
                g = light_on(p, q, s) * tone >> 8;
                if (kind) g = pattern(kind, (q + 256) * 2, p, g);
                if (g > 255) g = 255;
                if (g < 3) g = 3;
            }
            put_dot(cx + i - wide, cy + j - b, near_step(cz + (s * c >> 8)), g);
        }
    }
}
// solid_edges: a dark line where something near lies before something far, and around all of him.
void solid_edges()
{
    for (u64 y = 1; y + 1 < SHEET_HIGH; y++) {
        u8 *d = deep_ + y * SHEET_WIDE; u8 *s = sheet + y * SHEET_WIDE;
        for (u64 x = 1; x + 1 < SHEET_WIDE; x++) {
            if (x % 8 == 1 && x + 9 < SHEET_WIDE && !get64((u64)d + x)) { x = x + 7; continue; }
            u64 a = d[x]; if (!a) continue;
            // (the further one of two neighbours gets the line)
            u64 most = d[x + 1]; if (d[x - 1] > most) most = d[x - 1];
            if (d[x + SHEET_WIDE] > most) most = d[x + SHEET_WIDE];
            if (d[x - SHEET_WIDE] > most) most = d[x - SHEET_WIDE];
            if (most > a + 5) s[x] = 3;
            else if (!d[x + 1] || !d[x - 1] || !d[x + SHEET_WIDE] || !d[x - SHEET_WIDE]) { if (paper) s[x] = 3; }
        }
    }
}
