// drivers/blue/squeeze.c: headphones: squeezing the sound (SBC)
// (It belongs to drivers/blue/pipes.c, which says what all of it is about.)

// ---- Squeezing: SBC
//
// One FRAME holds 128 moments of both sides. For every 8 moments the last 80 are weighed (hd_shape), folded into 16, and turned
// into 8 bands with a row of waves (cosines). For each band the frame says how loud its loudest of the 16 numbers is (the SCALE,
// 4 bits), and how many bits each number gets follows from the scales alone, so the headphones can work it out too.
// The weights are from the open standard, times 1048576, and 200000 more, so that none is below zero here.
u64 hd_shape[80] = {
    200000, 200164, 200360, 200582, 200864, 201195, 201548, 201870,
    202110, 202206, 202091, 201695, 200946, 199813, 198270, 196333,
    205934, 208419, 210966, 213366, 215364, 216677, 217009, 216063,
    213566, 209288, 203066, 194845, 184648, 172622, 159027, 144229,
    271302, 287016, 302315, 316598, 329252, 339738, 347591, 352452,
    354094, 352452, 347591, 339738, 329252, 316598, 302315, 287016,
    128698, 144229, 159027, 172622, 184648, 194845, 203066, 209288,
    213566, 216063, 217009, 216677, 215364, 213366, 210966, 208419,
    194066, 196333, 198270, 199813, 200946, 201695, 202091, 202206,
    202110, 201870, 201548, 201195, 200864, 200582, 200360, 200164
};
u64 hd_wave[9] = { 32768, 32138, 30274, 27246, 23170, 18205, 12540, 6393, 0 };  // a quarter of a cosine, in 8 steps, times 32768
u64 hd_past[160];                                          // the last 80 moments of each side, the newest first
u64 hd_band[256];  // side * 128 + moment * 8 + band: the numbers of this frame, times 32768
u64 hd_scale[16]; u64 hd_need[16]; u64 hd_bits[16];
u64 hd_box, hd_box_n; u8 *hd_to; u64 hd_to_n;              // bits that wait until 8 are there; where the frame goes

// hd_half: divide by 2 so many times, also a number below zero.
u64 hd_half(u64 n, u64 times) { if (n >> 63) return 0 - ((0 - n) >> times); return n >> times; }
// hd_cos: the cosine of n sixteenths of half a round.
u64 hd_cos(u64 n) { n = n & 31; if (n > 16) n = 32 - n; if (n > 8) return 0 - hd_wave[16 - n]; return hd_wave[n]; }
u64 hd_cosines[128];
// hd_begin_sound: start packing sound: forget what came before, and work out the waves once.
void hd_begin_sound()
{
    for (u64 i = 0; i < 160; i++) hd_past[i] = 0;
    // (i - 4, but not below zero: 32 is a whole round)
    for (u64 b = 0; b < 8; b++) for (u64 i = 0; i < 16; i++) hd_cosines[b * 16 + i] = hd_cos((2 * b + 1) * (i + 28));
}
// hd_split: 8 moments at "from" (4 bytes each: left, right) become 8 bands, from low tones to high ones.
void hd_split(u64 side, u64 from, u64 moment)              // 8 moments at "from" (4 bytes each: left, right) into 8 bands
{
    u64 x = side * 80; u64 y[16]; for (u64 i = 79; i >= 8; i--) hd_past[x + i] = hd_past[x + i - 8];
    for (u64 i = 0; i < 8; i++) { u64 v = get16(from + i * 4 + side * 2); if (v > 32767) v = v - 65536; hd_past[x + 7 - i] = v; }
    for (u64 i = 0; i < 16; i++) {
        u64 s = 0;
        for (u64 k = i; k < 80; k = k + 16) s = s + hd_past[x + k] * (hd_shape[k] - 200000);
        y[i] = hd_half(s, 10);
    }
    for (u64 b = 0; b < 8; b++) {
        u64 s = 0;
        for (u64 i = 0; i < 16; i++) s = s + y[i] * hd_cosines[b * 16 + i];
        hd_band[side * 128 + moment * 8 + b] = hd_half(s, 10);
    }
}
// hd_put: put some bits into the piece that is being made.
void hd_put(u64 n, u64 bits)
{
    hd_box = hd_box << bits | n; hd_box_n = hd_box_n + bits;
    while (hd_box_n >= 8) {
        hd_box_n = hd_box_n - 8; hd_to[hd_to_n] = (u8)(hd_box >> hd_box_n); hd_to_n++;
    }
    hd_box = hd_box & 255;
}
// hd_check: the checksum of a sound piece, for one more byte.
u64 hd_check(u64 c, u64 byte_)
{
    c = c ^ byte_;
    for (u64 i = 0; i < 8; i++) {
        c = c << 1;
        if (c & 256) c = c ^ 0x11d;
    }
    return c;
}

// hd_share: who gets how many bits? A water line sinks from the loudest band down, until hd_pool bits are given away. (Everything
// is 64 more than in the standard, so nothing falls below zero.)
void hd_share()
{
    u64 line_ = 0; u64 given = 0;
    for (u64 i = 0; i < 16; i++) {
        // what the ear hears better or worse, at 48000
        u64 b = i & 7; u64 n = hd_scale[i]; u64 more = 0; if (b == 6) more = 1; if (b == 7) more = 2; if (!b) n = n + 4;
        if (!hd_scale[i]) n = 59; else if (n > more) n = 64 + (n - more) / 2; else n = 64 + n - more;
        hd_need[i] = n; if (n > line_) line_ = n;
    }
    line_++; u64 all = 0;
    while (all < hd_pool) {
        given = all; u64 l = line_; line_--;
        for (u64 i = 0; i < 16; i++) { u64 n = hd_need[i]; if (n >= l && n < l + 15) all++; if (n == l) all++; }
        if (all > hd_pool) break; given = all;
    }
    // (if the last step gave too much, it doesn't count, and what is left is given out one by one further down)
    if (all == hd_pool) line_--;
    for (u64 i = 0; i < 16; i++) {
        u64 n = 0;
        if (hd_need[i] >= line_ + 2) n = hd_need[i] - line_;
        if (n > 16) n = 16;
        hd_bits[i] = n;
    }
    for (u64 k = 0; k < 16 && given < hd_pool; k++) {      // band 0 left, band 0 right, band 1 left ...
        u64 i = k / 2 + (k & 1) * 8;
        if (hd_bits[i] >= 2 && hd_bits[i] < 16) { hd_bits[i] = hd_bits[i] + 1; given++; }
        else if (hd_need[i] == line_ + 1 && hd_pool > given + 1) { hd_bits[i] = 2; given = given + 2; }
    }
    for (u64 k = 0; k < 16 && given < hd_pool; k++) {
        u64 i = k / 2 + (k & 1) * 8;
        if (hd_bits[i] < 16) {
            hd_bits[i] = hd_bits[i] + 1; given++;
        }
    }
}
// hd_frame_size: how many bytes one packed piece has.
u64 hd_frame_size() { return 12 + hd_pool * 2; }
// hd_frame: 128 moments (512 bytes) into one frame.
void hd_frame(u64 from, u8 *to)
{
    for (u64 m = 0; m < 16; m++) { hd_split(0, from + m * 32, m); hd_split(1, from + m * 32, m); }
    for (u64 i = 0; i < 16; i++) {
        u64 big = 0;
        for (u64 m = 0; m < 16; m++) {
            u64 v = hd_band[(i >> 3) * 128 + m * 8 + (i & 7)];
            if (v >> 63) v = 0 - v;
            if (v > big) big = v;
        }
        u64 s = 0; while (s < 15 && big >= (u64)65536 << s) s++; hd_scale[i] = s;
    }
    // (louder than the loudest possible: cut)
    for (u64 i = 0; i < 256; i++) {
        u64 v = hd_band[i]; u64 top = ((u64)65536 << 15) - 1;
        if (v >> 63) {
            if (0 - v > top) hd_band[i] = 0 - top;
        } else if (v > top) hd_band[i] = top;
    }
    hd_share(); hd_to = to; hd_to_n = 4; hd_box = 0; hd_box_n = 0;
    to[0] = 0x9c; to[1] = 0xf9; to[2] = (u8)hd_pool; for (u64 i = 0; i < 16; i++) hd_put(hd_scale[i], 4);
    u64 c = hd_check(hd_check(15, to[1]), to[2]); for (u64 i = 4; i < 12; i++) c = hd_check(c, to[i]); to[3] = (u8)c;
    for (u64 m = 0; m < 16; m++) for (u64 i = 0; i < 16; i++) {
        u64 bits = hd_bits[i]; if (!bits) continue;
        // from "minus the scale to plus the scale" into "0 to the most that so many bits can say"
        u64 v = hd_band[(i >> 3) * 128 + m * 8 + (i & 7)] + ((u64)65536 << hd_scale[i]);
        hd_put(v * (((u64)1 << bits) - 1) >> (hd_scale[i] + 17), bits);
    }
    if (hd_box_n) hd_put(0, 8 - hd_box_n);
}
