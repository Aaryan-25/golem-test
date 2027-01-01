// lantern/look/picture.c: the picture at the right: the moon, or your own, made of sand
//
// A picture is a brightness for every dot, and how near that place is to you (so it can turn a little). Bright places get many
// grains and dark places few, so from a little distance the sand looks like the picture.

// moon_light: how bright is the moon at a, b from its middle, if it's r big? 0 = beside it. The light comes from the upper left;
// each place is as bright as it's turned towards the light. Some round, darker patches are its seas and craters.
// moon_patch: does this place lie in the round patch at x, y that is r big?
u64 moon_patch(u64 a, u64 b, u64 x, u64 y, u64 r) { u64 p = a - x; u64 q = b - y; return p * p + q * q < r * r; }
u64 moon_near;  // how far this place of the moon stands out towards you: 128 = not, 255 = most
u64 moon_light(u64 a, u64 b, u64 r)
{
    u64 d = a * a + b * b; if (d >= r * r) return 0;
    // the dark side: just a few grains
    u64 z = root_of(r * r - d); moon_near = 90 + z * 165 / r;
    u64 l = z * 150 + 0x100000000 - a * 190 - b * 90;
    if (l < 0x100000000) return 8;
    l = (l - 0x100000000) / r; if (l > 255) l = 255;
    u64 u = r / 10;
    u64 dark = moon_patch(a, b, 0 - u * 4, 0 - u * 3, u * 3) || moon_patch(a, b, 0 - u, u * 3, u * 2)
        || moon_patch(a, b, u * 2, 0 - u * 4, u * 2) || moon_patch(a, b, 0 - u * 6, u * 3, u)
        || moon_patch(a, b, u * 3, u * 2, u);
    if (dark) l = l * 6 / 10;
    return l + 8;
}

// own_picture: lantern\picture.bmp, if it's a plain one (24 or 32 bits for each dot, not packed). A BMP begins with "BM", and
// says where its dots start, how wide and high it is; its lines stand upside down, unless the height is below 0.
u8 *bmp; u64 bmp_wide, bmp_high, bmp_dots, bmp_each, bmp_line, bmp_down;
u64 own_picture()
{
    bmp = read_file((u8 *)"lantern\\picture.bmp"); if (!bmp) return 0;
    u64 b = (u64)bmp; u64 good = file_size > 60 && bmp[0] == 'B' && bmp[1] == 'M';
    if (good) {
        bmp_dots = get32(b + 10); bmp_wide = get32(b + 18); bmp_high = get32(b + 22); bmp_each = get16(b + 28) / 8; bmp_down = 1;
        if (bmp_high >> 31) { bmp_high = 0x100000000 - bmp_high; bmp_down = 0; }
        bmp_line = (bmp_wide * bmp_each + 3) / 4 * 4;
        good = (bmp_each == 3 || bmp_each == 4) && (get32(b + 30) == 0 || get32(b + 30) == 3) && bmp_wide > 0 && bmp_wide < 20000
            && bmp_high > 0 && bmp_high < 20000 && bmp_dots + bmp_line * bmp_high <= file_size;
    }
    if (!good) { give(bmp); bmp = 0; }
    return good;
}
// own_light: how bright your own picture is at this place, from 0 to 255. Green counts double, because the eye sees it best.
u64 own_light(u64 x, u64 y)
{
    if (bmp_down) y = bmp_high - 1 - y;
    u8 *p = bmp + bmp_dots + y * bmp_line + x * bmp_each;
    return ((u64)p[0] + p[1] * (u64)2 + p[2]) / 4;
}

// cloud: slow, soft spots, big ones with small ones in them, from 0 to 255: they give the moon a skin. (Made of chance numbers on
// a wide grid, with soft steps in between.)
// spot: a chance number from 0 to 255 for this square of the grid, always the same one.
u64 spot(u64 x, u64 y) { return mix_up(x * 7919 + y * 104729 + 5) & 255; }
// cloud_one: such a grid at one place, with soft steps. x and y are in 256ths of the grid.
u64 cloud_one(u64 x, u64 y)                                // x and y in 256ths of the grid
{
    u64 a = x >> 8; u64 b = y >> 8; u64 p = x & 255; u64 q = y & 255;
    p = (p * p * (768 - 2 * p)) >> 16; q = (q * q * (768 - 2 * q)) >> 16;
    return ((spot(a, b) * (256 - p) + spot(a + 1, b) * p) * (256 - q) + (spot(a, b + 1) * (256 - p) + spot(a + 1,
        b + 1) * p) * q) >> 16;
}
// cloud: the dark and light patches of the moon: soft noise, laid over itself in five sizes and bent a little.
u64 cloud(u64 x, u64 y)
{
    u64 bend = cloud_one(x / 2 + 9000, y / 2);
    return (cloud_one(x + bend * 3, y + bend) * 4 + cloud_one(x * 2 + bend * 5 + 700, y * 2) * 2 + cloud_one(x * 5,
        y * 5 + 300) + cloud_one(x * 11, y * 11)) / 8;
}

// picture_dots: the homes of the picture. Each dot has a brightness, and it's handed on: a dot takes a grain when enough has come
// together, and passes what is left to its neighbours (3 parts of 8 to the right, 3 down, 2 down to the right; the next line goes
// the other way). So the grains lie evenly, close together where it's bright, and never in clumps. That's how Gather does it,
// along another path.
u64 picture_missing;                                       // you want your own, but it isn't there (or not a plain BMP)
void gaze_dots();                                          // the eye: lantern/eye/dial.c
void picture_dots()
{
    picture_missing = 0; if (!picture_size) return;
    if (look_picture >= FACE_EYE) { gaze_dots(); return; }
    u64 size = picture_size * 2; u64 w = size; u64 h = size; u64 r = size / 2; u64 own = 0;       // in dots
    if (look_picture == FACE_OWN) {
        own = own_picture(); picture_missing = !own;
        if (own) { if (bmp_wide > bmp_high) h = w * bmp_high / bmp_wide; else w = h * bmp_wide / bmp_high; }
        if (!w || !h) { own = 0; w = size; h = w; }
    }
    u8 *map = take(w * h); u8 *deep = take(w * h); u64 *rest = (u64 *)take((w + 4) * 16);
    u64 sum = 1;
    if (!map || !deep || !rest) {
        give(map); give(deep); give((u8 *)rest);
        return;
    }
    for (u64 y = 0; y < h; y++) for (u64 x = 0; x < w; x++) {
        u64 l = 0; u64 near_ = 128; if (own) { l = own_light(x * bmp_wide / w, y * bmp_high / h); near_ = 64 + l / 2; }
        else {
            l = moon_light(x - r, y - r, r); near_ = moon_near;
            if (l) {
                l = l * (90 + cloud(x * 256 / 70 + y / 3, y * 256 / 34)) / 210;
                l = l * l / 255 * 3 / 5 + l * 2 / 5 + 3;
            }
            if (l > 255) l = 255;
        }
        map[y * w + x] = (u8)l; deep[y * w + x] = (u8)near_; sum = sum + l;
    }
    u64 left = grains - new_count; if (left > 12000) left = left - 6000;      // (some stay spare, for the word that gets bigger)
    u64 each = left * 65536 / sum;          // light -> grains, in 65536ths of a grain, at most a whole one
    u64 *here_ = rest; u64 *next_ = rest + w + 4;
    for (u64 y = 0; y < h; y++) {
        for (u64 i = 0; i < w + 4; i++) next_[i] = 0;
        for (u64 n = 0; n < w; n++) {
            u64 x = n; if (y & 1) x = w - 1 - n;
            u64 a = map[y * w + x] * each; if (a > 60000) a = 60000; a = a + here_[x + 1]; if (!map[y * w + x]) continue;
            if (!(a >> 63) && a >= 32768 + (mix_up(y * w + x) & 8191)) {
                form_grain((picture_x * 2 - w / 2 + x) * 16 + 8, (picture_y * 2 - h / 2 + y) * 16 + 8, IN_PICTURE,
                    deep[y * w + x]); a = a - 65536;
            }
            // (a can be below 0 now: the dots around it get less.)
            u64 p = less(a * 3, 3); u64 q = less(a * 2, 3); next_[x + 1] = next_[x + 1] + p;
            if (y & 1) {
                here_[x] = here_[x] + p; next_[x] = next_[x] + q;
            } else {
                here_[x + 2] = here_[x + 2] + p; next_[x + 2] = next_[x + 2] + q;
            }
        }
        u64 *z = here_; here_ = next_; next_ = z;
    }
    give(map); give(deep); give((u8 *)rest); if (own) { give(bmp); bmp = 0; }
}
