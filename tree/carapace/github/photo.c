// carapace/github/photo.c: a picture of the screen
// Goes with every report, so it shows what you see.

// The picture is a PNG, which every phone and PC can open. To keep it small (your phone's data!): four shades of grey, only
// what differs from the line above is written down, and "the same again, 258 times" takes only a few bits.
u8 *png; u64 png_size; u64 png_bits, png_count;
// png_byte: one whole byte.   png_put: a few bits. They are collected in png_bits until there are 8, then a byte is written.
void png_byte(u64 n) { png[png_size] = (u8)n; png_size++; }
void png_put(u64 n, u64 many)                              // bits, lowest first
{
    png_bits = png_bits | n << png_count; png_count = png_count + many;
    while (png_count >= 8) { png_byte(png_bits & 255); png_bits = png_bits >> 8; png_count = png_count - 8; }
}

// png_code: the same, but turned round: this picture kind wants its code words that way.
// highest bit first
void png_code(u64 n, u64 many)
{
    u64 t = 0; for (u64 i = 0; i < many; i++) t = t | (n >> i & 1) << (many - 1 - i); png_put(t, many);
}
// png_letter: the common ones get short code words and the rare ones longer ones, by a table that is fixed for every PNG.
void png_letter(u64 v)                                     // one byte, or a "the same again" sign, in PNG's fixed code
{
    if (v < 144) png_code(48 + v, 8);
    else if (v < 256) png_code(400 + v - 144, 9);
    else if (v < 280) png_code(v - 256, 7);
    else png_code(192 + v - 280, 8);
}

// png_again: "the one before, n times more". A picture of text is mostly the same dot over and over, so this saves nearly
// everything.
void png_again(u64 n)                                      // the byte before, n times more
{
    // Big steps first. The smallest step there is is 3, so never leave 1 or 2 behind.
    while (n == 258 || n > 260) { png_letter(285); png_code(0, 5); n = n - 258; }
    while (n == 115 || n > 117) { png_letter(280); png_put(0, 4); png_code(0, 5); n = n - 115; }
    while (n == 35 || n > 37) { png_letter(273); png_put(0, 3); png_code(0, 5); n = n - 35; }
    while (n > 0) {
        u64 k = n; if (k > 10) k = 10; if (n - k == 1 || n - k == 2) k = k - 3; png_letter(254 + k); png_code(0, 5); n = n - k;
    }
}
u64 png_from;
// png_begin and png_end: a PNG is a row of parts. Each has its size in front, its name, the content, and a check sum.
void png_begin(u8 *kind) { png_from = png_size; png_size = png_size + 4; copy(png + png_size, kind, 4); png_size = png_size + 4; }
void png_end()                                             // a part of a PNG has its size in front and a check sum behind it
{
    put_big32(png + png_from, png_size - png_from - 8); u64 c = 0xffffffff;
    for (u64 i = png_from + 4; i < png_size; i++) {
        c = c ^ png[i]; for (u64 j = 0; j < 8; j++) { u64 low = c & 1; c = c >> 1; if (low) c = c ^ 0xedb88320; }
    }
    put_big32(png + png_size, c ^ 0xffffffff); png_size = png_size + 4;
}

// make_png_of: a copy of a screen (w by h dots) as a PNG in "png", with so many bits for each dot: 2 = four shades of grey, 4 =
// sixteen (for the CRT). The copy is given back. 0 = not enough memory.
u64 make_png_of(u8 *dots, u64 w, u64 h, u64 bits)
{
    u64 each = 8 / bits; u64 across = (w + each - 1) / each + 1; u8 *lines = take(across * (h + 1));
    png = take(across * h * 2 + 1000);
    u64 good = dots != 0 && lines != 0 && png != 0;
    if (good) {
        // Four dots (or two) go into one byte. Line 0 is empty; the picture starts at line 1.
        for (u64 y = 0; y < h; y++) for (u64 x = 0; x < w; x++) {
            u8 *d = dots + (y * w + x) * 4; u64 light = ((u64)d[0] + d[1] + d[2]) / 3 >> (8 - bits);
            u8 *b = lines + across * (y + 1) + 1 + x / each;
            b[0] = (u8)(b[0] | light << (8 - bits - x % each * bits));
        }
        // From the last line up: only the difference with the line above it. The 2 in front says so.
        for (u64 y = h; y > 0; y--) {
            u8 *l = lines + across * y; for (u64 x = across - 1; x > 0; x--) l[x] = (u8)(l[x] - *(l + x - across)); l[0] = 2;
        }
        png_size = 0; png_bits = 0; png_count = 0; copy(png, (u8 *)"\x89PNG\r\n\x1a\n", 8); png_size = 8;
        png_begin((u8 *)"IHDR"); put_big32(png + png_size, w); put_big32(png + png_size + 4, h); png_size = png_size + 8;
        png_byte(bits); png_byte(0); png_byte(0); png_byte(0); png_byte(0); png_end();
        png_begin((u8 *)"IDAT"); png_byte(0x78); png_byte(1); png_put(3, 3); u8 *p = lines + across; u64 n = across * h;
        u64 a = 1; u64 b = 0;
        for (u64 i = 0; i < n;) {
            u64 same_ = 1; while (i + same_ < n && p[i + same_] == p[i]) same_++;
            png_letter(p[i]); if (same_ > 3) png_again(same_ - 1); else same_ = 1;
            for (u64 j = 0; j < same_; j++) { a = (a + p[i]) % 65521; b = (b + a) % 65521; }
            i = i + same_;
        }
        png_letter(256); if (png_count) png_put(0, 8 - png_count);
        put_big32(png + png_size, b << 16 | a); png_size = png_size + 4; png_end(); png_begin((u8 *)"IEND"); png_end();
    }
    give(dots); give(lines); if (!good) { give(png); png = 0; }
    return good;
}
// make_png: the usual one, with four shades.
u64 make_png(u8 *dots, u64 w, u64 h) { return make_png_of(dots, w, h, 2); }

// take_photo: the screen as it is now, as a PNG in "png". 0 = there's no picture to take.
u64 take_photo()
{
    if (token_shown || token_under) return 0;
    u8 *dots = screen_copy(); if (!dots) return 0;
    return make_png(dots, copy_wide, copy_high);
}
