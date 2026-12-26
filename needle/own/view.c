// view: shows a picture on the whole screen, in pure black and white
// setting: turned = off [off|on]  Black and white change places
// info: Type view FILE, or press Enter on a picture in the file manager. It knows JPG, PNG (Golem's own photos too) and BMP.
// info: + and - make it bigger and smaller, the arrows move it, 1 shows its real size, 0 fits it on the screen, i turns black and white round.
// info: Nothing is changed in the file.

// A picture is read into "grey": one number for each dot, 0 black to 255 white. Then it's shown with only black and white dots:
// bright places get many white ones, dark places few, and what a dot can't show is handed on to its neighbours (so nothing gets
// lost).
u8 *grey; u64 pic_wide, pic_high;
u8 *why;                                                   // what went wrong
// big32: a number of four bytes with its big end first.
u64 big32(u8 *p) { return (u64)p[0] << 24 | (u64)p[1] << 16 | (u64)p[2] << 8 | p[3]; }
// light_of: how bright a colour is. Green counts most, because the eye sees it best.
u64 light_of(u64 r, u64 g, u64 b) { return (r * 77 + g * 151 + b * 28) >> 8; }
// grey_take: take the memory for the picture. One byte for each dot: Golem shows no colours. 0 = too big, or sizes that can't be
// true.
u64 grey_take(u64 w, u64 h)
{
    if (!w || !h || w > 12000 || h > 12000 || w * h > 60000000) {
        why = (u8 *)"the picture is too big, or its size makes no sense";
        return 0;
    }
    pic_wide = w; pic_high = h; grey = take(w * h + 8); if (!grey) why = (u8 *)"not enough memory"; return grey != 0;
}

// ---- BMP: plain dots, line by line, the lowest line first
// ------------------------------------------------------------------------------------
// read_bmp: a BMP picture into plain dots. 0 = not one we can read, and "why" says why.
u64 read_bmp(u8 *f, u64 size)
{
    why = (u8 *)"this kind of BMP isn't known (packed, or with 16 bits)"; if (size < 60) return 0;
    u64 b = (u64)f; u64 first = get32(b + 10); u64 w = get32(b + 18); u64 h = get32(b + 22);
    u64 bits = get16(b + 28); u64 packed = get32(b + 30); u64 up = 1;
    if (h >> 31) { h = 0x100000000 - h; up = 0; }
    if ((packed && packed != 3) || (bits != 1 && bits != 4 && bits != 8 && bits != 24 && bits != 32)) return 0;
    if (!grey_take(w, h)) return 0;
    u64 line = (w * bits + 31) / 32 * 4; u64 colours = 14 + get32(b + 14); u64 many = get32(b + 46);
    if (!many && bits <= 8) many = 1 << bits;
    if (first > size || line * h > size - first || (bits <= 8 && colours + many * 4 > size)) {
        why = (u8 *)"the file ends too early";
        return 0;
    }
    for (u64 y = 0; y < h; y++) {
        u8 *p = f + first + y * line; u64 to = y; if (up) to = h - 1 - y;
        for (u64 x = 0; x < w; x++) {
            u64 v = 0;
            if (bits >= 24) { u8 *q = p + x * (bits / 8); v = light_of(q[2], q[1], q[0]); }
            else {
                u64 n = p[x * bits / 8]; if (bits < 8) n = n >> (8 - bits - x * bits % 8) & ((1 << bits) - 1);
                if (n < many) { u8 *q = f + colours + n * 4; v = light_of(q[2], q[1], q[0]); }
            }
            grey[to * w + x] = (u8)v;
        }
    }
    return 1;
}

// ---- PNG: packed ("deflate"): first unpack, then undo the filter of each line
// --------------------------------------------------------------------
// The packed text is a row of bits. In it stand code words of different length (short ones for what comes often), and each means
// either one byte, or "the same as so far back, so many bytes". The lengths of the words are given; the words themselves follow
// from them.
u8 *in_; u64 in_size, in_at, bits_, bits_n, bad;
u8 *out_; u64 out_size, out_at;
// bit_take: the next bits of the packed text.
u64 bit_take(u64 n)
{
    while (bits_n < n) {
        if (in_at >= in_size) {
            bad = 1;
            return 0;
        }
        bits_ = bits_ | (u64)in_[in_at] << bits_n; in_at++; bits_n = bits_n + 8;
    }
    u64 v = bits_ & (((u64)1 << n) - 1); bits_ = bits_ >> n; bits_n = bits_n - n; return v;
}
// A table of code words: count[n] = how many are n bits long; then the signs, sorted. Table 0: bytes and lengths, 1: how far
// back.
u64 count_[32]; u64 signs_[640];
// table_make: make such a table out of the length of each word.
void table_make(u64 which, u8 *lengths_, u64 n)
{
    u64 start[17]; u64 c = which * 16; for (u64 i = 0; i < 16; i++) count_[c + i] = 0;
    for (u64 i = 0; i < n; i++) count_[c + lengths_[i]] = count_[c + lengths_[i]] + 1;
    count_[c] = 0; start[1] = 0; for (u64 i = 1; i < 16; i++) start[i + 1] = start[i] + count_[c + i];
    for (u64 i = 0; i < n; i++) if (lengths_[i]) {
        u64 l = lengths_[i]; signs_[which * 320 + start[l]] = i; start[l] = start[l] + 1;
    }
}
// sign_take: PNG: read bits until they make one of the known signs. Common signs are short, rare ones long.
u64 sign_take(u64 which)
{
    u64 code = 0; u64 first = 0; u64 index = 0;
    for (u64 n = 1; n < 16; n++) {
        code = code | bit_take(1); if (bad) return 0; u64 c = count_[which * 16 + n];
        if (code < first + c) return signs_[which * 320 + index + code - first];
        index = index + c; first = (first + c) * 2; code = code * 2;
    }
    bad = 1; return 0;
}
// out_byte: PNG: one more byte is unpacked.
void out_byte(u64 v) { if (out_at < out_size) { out_[out_at] = (u8)v; out_at++; } else bad = 1; }
u8 order_[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
// unpack: PNG: unpack the whole of it. It comes in blocks: some are stored as they are, others in signs, which stand for a byte
// or for "the same as so far back".
void unpack()
{
    u8 l[330]; u64 last = 0;
    while (!last && !bad) {
        last = bit_take(1); u64 how = bit_take(2);
        if (how == 0) {                                    // not packed at all
            bits_ = 0; bits_n = 0; if (in_at + 4 > in_size) { bad = 1; return; }
            u64 n = in_[in_at] | (u64)in_[in_at + 1] << 8; in_at = in_at + 4; if (in_at + n > in_size) { bad = 1; return; }
            for (u64 i = 0; i < n; i++) out_byte(in_[in_at + i]); in_at = in_at + n; continue;
        }
        if (how == 3) { bad = 1; return; }
        if (how == 1) {                                    // the fixed words
            for (u64 i = 0; i < 288; i++) { l[i] = 8; if (i >= 144) l[i] = 9; if (i >= 256) l[i] = 7; if (i >= 280) l[i] = 8; }
            table_make(0, l, 288); for (u64 i = 0; i < 30; i++) l[i] = 5; table_make(1, l, 30);
        } else {                                           // words of its own: their lengths come first, and those are packed too
            u64 a = bit_take(5) + 257; u64 b = bit_take(5) + 1; u64 c = bit_take(4) + 4;
            if (a > 286 || b > 30) {
                bad = 1;
                return;
            }
            for (u64 i = 0; i < 19; i++) l[i] = 0; for (u64 i = 0; i < c; i++) l[order_[i]] = (u8)bit_take(3);
            table_make(0, l, 19); u64 n = 0;
            while (n < a + b && !bad) {
                u64 s = sign_take(0); if (s < 16) { l[n] = (u8)s; n++; continue; }
                u64 v = 0; u64 times = 0; if (s == 16) { if (!n) { bad = 1; return; } v = l[n - 1]; times = 3 + bit_take(2); }
                if (s == 17) times = 3 + bit_take(3);
                if (s == 18) times = 11 + bit_take(7);
                if (n + times > a + b) { bad = 1; return; } while (times) { l[n] = (u8)v; n++; times--; }
            }
            if (bad) return; table_make(0, l, a); table_make(1, l + a, b);
        }
        while (!bad) {
            u64 s = sign_take(0); if (bad) return; if (s < 256) { out_byte(s); continue; } if (s == 256) break;
            // so long: 3 to 10 one by one, then in steps of 2, 4, 8 ...
            s = s - 257;
            if (s > 28) {
                bad = 1;
                return;
            }
            u64 n = 3 + s;
            if (s >= 8 && s < 28) {
                u64 e = s / 4 - 1; n = 3 + ((4 + s % 4) << e) + bit_take(e);
            }
            if (s == 28) n = 258;
            u64 d = sign_take(1);
            if (d > 29) {
                bad = 1;
                return;
            }
            u64 far_ = 1 + d;
            if (d >= 4) {
                u64 e = d / 2 - 1; far_ = 1 + ((2 + d % 2) << e) + bit_take(e);
            }
            if (far_ > out_at) { bad = 1; return; } while (n && !bad) { out_byte(out_[out_at - far_]); n--; }
        }
    }
}
// apart: how far apart two numbers are.
u64 apart(u64 a, u64 b) { if (a > b) return a - b; return b - a; }
// read_png: a PNG file to a grey picture: check its head, collect its pieces, unpack them, and undo the filter of each line.
u64 read_png(u8 *f, u64 size)
{
    why = (u8 *)"this kind of PNG isn't known (woven, or with 16 bits)"; if (size < 60) return 0;
    u64 w = big32(f + 16); u64 h = big32(f + 20); u64 bits = f[24]; u64 kind = f[25]; if (f[28] || bits > 8 || !bits) return 0;
    u64 parts = 1; if (kind == 2) parts = 3; if (kind == 4) parts = 2; if (kind == 6) parts = 4;
    if (kind == 1 || kind == 5 || kind > 6 || (parts > 1 && bits != 8)) return 0;
    if (!grey_take(w, h)) return 0;
    // Its pieces: a length, a name, the content, a check number. IDAT = the packed dots (all of them, one behind the other), PLTE
    // = the colours
    in_ = take(size);
    if (!in_) {
        why = (u8 *)"not enough memory";
        return 0;
    }
    in_size = 0; u8 *colours = 0; u64 many = 0; u64 p = 8;
    while (p + 12 <= size) {
        u64 n = big32(f + p); if (n > size - p - 12) break; u8 *t = f + p + 4;
        if (same_bytes(t, (u8 *)"IDAT", 4)) { copy(in_ + in_size, t + 4, n); in_size = in_size + n; }
        if (same_bytes(t, (u8 *)"PLTE", 4)) { colours = t + 4; many = n / 3; }
        p = p + n + 12;
    }
    u64 line = (w * parts * bits + 7) / 8; u64 back = parts * bits / 8; if (!back) back = 1;
    out_size = (line + 1) * h; out_ = take(out_size + 8); if (!out_) { give(in_); why = (u8 *)"not enough memory"; return 0; }
    out_at = 0; in_at = 2; bits_ = 0; bits_n = 0; bad = 0; unpack(); give(in_); in_ = 0;
    // (half a picture is shown as far as it goes)
    if (out_at < line + 1) { give(out_); why = (u8 *)"the file is damaged"; return 0; }
    for (u64 y = 0; y < h; y++) {
        // The filter: a byte was written as "how much more than the one at the left (1), above (2), between them (3), or the best
        // guess (4)".
        u8 *q = out_ + y * (line + 1) + 1; u8 *o = q - line - 1; u64 how = *(q - 1);
        for (u64 x = 0; x < line; x++) {
            u64 a = 0; u64 b = 0; u64 c = 0; if (x >= back) a = q[x - back]; if (y) b = o[x]; if (y && x >= back) c = o[x - back];
            u64 g = 0; if (how == 1) g = a; if (how == 2) g = b; if (how == 3) g = (a + b) / 2;
            if (how == 4) {
                u64 pa = apart(b, c); u64 pb = apart(a, c); u64 pc = apart(a + b, c * 2); g = c;
                if (pb <= pc) g = b;
                if (pa <= pb && pa <= pc) g = a;
            }
            if (how) q[x] = (u8)(q[x] + g);
        }
        for (u64 x = 0; x < w; x++) {
            u64 v = 0; u8 *d = q + x * parts;
            if (parts >= 3) v = light_of(d[0], d[1], d[2]); else if (bits == 8) v = d[0];
            else v = q[x * bits / 8] >> (8 - bits - x * bits % 8) & ((1 << bits) - 1);
            if (kind == 3) {
                u8 *z = colours + v * 3;
                if (colours && v < many) v = light_of(z[0], z[1], z[2]); else v = 0;
            } else if (bits < 8) v = v * 255 / ((1 << bits) - 1);
            grey[y * w + x] = (u8)v;
        }
    }
    give(out_); out_ = 0; return 1;
}

// ---- JPG: what phones and cameras make
// --------------------------------------------------------------------------------------------------------
// The picture is cut into squares of 8 by 8 dots. Each square is written as 64 numbers: how much of the even tone is in it, and
// how much of 63 patterns of waves, from coarse to fine. Most of the fine ones are 0, and that's what makes the file small. The
// light and the two colours are packed apart; only the light is needed here, but the colours have to be read past. The numbers
// are packed as code words (as in PNG, but laid out differently). Not known: the kind that comes in several rounds, from coarse
// to fine ("progressive"); some web pages use it.
u8 *jp; u64 jp_size, jp_at, jp_box, jp_box_n;              // the file; bits that wait
// 8 tables of code words: for each length the first word, how many, and where their signs are
u64 jp_first[128]; u64 jp_many[128]; u64 jp_from[128]; u8 jp_signs[2048];
u64 jp_steps[256];                                         // 4 tables: by how much each of the 64 numbers was divided
u8 jp_way[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14,
    21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47,
    55, 62, 63 };
u64 jp_quarter[9] = { 8192, 8035, 7568, 6811, 5793, 4551, 3135, 1598, 0 };      // a quarter of a wave, times 8192
u64 jp_waves[64]; u64 jp_n[64]; u64 jp_t[64];
// jp_wave: how high wave number u is at place x, once worked out and then looked up.
u64 jp_wave(u64 n) { n = n & 31; if (n > 16) n = 32 - n; if (n > 8) return 0 - jp_quarter[16 - n]; return jp_quarter[n]; }
// jp_bits: JPG: the next n bits. (In a JPG a 0 follows every 255: that one is thrown away.)
u64 jp_bits(u64 n)
{
    while (jp_box_n < n) {
        // (255 and then not 0 is a mark, not part of the picture: zeros from there on)
        u64 b = 0;
        if (jp_at < jp_size) {
            b = jp[jp_at];
            if (b == 255) {
                if (jp_at + 1 < jp_size && !jp[jp_at + 1]) jp_at = jp_at + 2; else b = 0;
            } else jp_at++;
        }
        jp_box = (jp_box << 8 | b) & 0xffffffff; jp_box_n = jp_box_n + 8;
    }
    jp_box_n = jp_box_n - n; return jp_box >> jp_box_n & (((u64)1 << n) - 1);
}
// jp_sign: JPG: read bits until they make one of the known signs.
u64 jp_sign(u64 which)
{
    u64 code = 0;
    for (u64 l = 1; l < 17; l++) {
        code = code << 1 | jp_bits(1); u64 k = which * 16 + l - 1;
        if (code < jp_first[k] + jp_many[k]
            && code >= jp_first[k]) return jp_signs[which * 256 + jp_from[k] + code - jp_first[k]];
    }
    bad = 1; return 0;
}
// jp_value: a number of so many bits. If its first bit is 0, it's below zero.
u64 jp_value(u64 n) { if (!n) return 0; u64 v = jp_bits(n); if (v >> (n - 1)) return v; return v - (((u64)1 << n) - 1); }
// jp_square: read one square; "keep": and work out its 64 dots, into grey at x, y.
u64 jp_square(u64 tones, u64 waves_, u64 steps, u64 before, u64 keep, u64 x, u64 y)
{
    for (u64 i = 0; i < 64; i++) jp_n[i] = 0;
    u64 even_ = before + jp_value(jp_sign(tones) & 15); jp_n[0] = even_ * jp_steps[steps * 64];
    u64 any = 0;
    for (u64 i = 1; i < 64 && !bad; i++) {
        u64 s = jp_sign(4 + waves_); u64 n = s & 15; i = i + (s >> 4);
        if (!n) {
            if (s != 0xf0) break;
            continue;
        }
        if (i > 63) {
            bad = 1; break;
        }
        jp_n[jp_way[i]] = jp_value(n) * jp_steps[steps * 64 + i]; any = 1;
    }
    if (!keep || x >= pic_wide || y >= pic_high) return even_;
    // Put the waves together again: first along the lines, then down.
    for (u64 v = 0; v < 8; v++) for (u64 a = 0; a < 8; a++) {
        u64 s = 0;
        if (any) {
            for (u64 u = 0; u < 8; u++) if (jp_n[v * 8 + u]) s = s + jp_n[v * 8 + u] * jp_waves[u * 8 + a];
        } else if (!v) s = jp_n[0] * jp_waves[a];
        jp_t[v * 8 + a] = s;
    }
    for (u64 b = 0; b < 8 && y + b < pic_high; b++) for (u64 a = 0; a < 8 && x + a < pic_wide; a++) {
        u64 s = ((u64)128 << 28) + ((u64)1 << 27);
        if (any) for (u64 v = 0; v < 8; v++) s = s + jp_t[v * 8 + a] * jp_waves[v * 8 + b];
        else s = s + jp_t[a] * jp_waves[b];
        if (s >> 63) s = 0; s = s >> 28; if (s > 255) s = 255; grey[(y + b) * pic_wide + x + a] = (u8)s;
    }
    return even_;
}
// big16: two bytes, big end first.
u64 big16(u8 *p) { return (u64)p[0] << 8 | p[1]; }
// jp_turn: phones write down how they were held: 3 = upside down, 6 and 8 = on their side. Then the picture is turned.
void jp_turn(u64 how)
{
    if (how != 3 && how != 6 && how != 8) return;
    u8 *g = take(pic_wide * pic_high + 8);
    if (!g) return;
    u64 w = pic_wide; u64 h = pic_high;
    for (u64 y = 0; y < h; y++) for (u64 x = 0; x < w; x++) {
        u64 to = (h - 1 - y) * w + w - 1 - x;
        if (how == 6) to = x * h + h - 1 - y;
        if (how == 8) to = (w - 1 - x) * h + y;
        g[to] = grey[y * w + x];
    }
    give(grey); grey = g; if (how != 3) { pic_wide = h; pic_high = w; }
}
// jp_held: that note, in the piece of the file with the facts about the photo (EXIF). 1 = as it is.
u64 jp_held(u8 *p, u64 n)
{
    if (n < 20 || !same_bytes(p, (u8 *)"Exif", 4)) return 1;
    u8 *t = p + 6; n = n - 6; u64 little = t[0] == 'I'; u64 at = big32(t + 4);
    if (little) at = get32((u64)t + 4);
    if (at + 2 > n) return 1;
    u64 many = big16(t + at); if (little) many = get16((u64)t + at); at = at + 2;
    for (u64 i = 0; i < many && at + 12 <= n; i++) {
        u64 k = big16(t + at); u64 v = big16(t + at + 8);
        if (little) {
            k = get16((u64)t + at); v = get16((u64)t + at + 8);
        }
        if (k == 0x112) return v;
        at = at + 12;
    }
    return 1;
}
// read_jpg: a JPG file to a grey picture. Only the brightness is used. It's stored as waves in squares of 8 by 8 dots: read the
// numbers, and add the waves up again.
u64 read_jpg(u8 *f, u64 size)
{
    why = (u8 *)"the file is damaged"; jp = f; jp_size = size; bad = 0; u64 at = 2; u64 again = 0;
    u64 held = 1; u64 many = 0; u64 who[3]; u64 across[3]; u64 down[3]; u64 steps[3];
    u64 most_a = 1; u64 most_d = 1;
    // The waves that a JPG is made of, worked out once.
    for (u64 u = 0; u < 8; u++) for (u64 a = 0; a < 8; a++) {
        jp_waves[u * 8 + a] = jp_wave((2 * a + 1) * u);
        if (!u) jp_waves[a] = 5793;
    }
    for (u64 i = 0; i < 128; i++) { jp_first[i] = 0; jp_many[i] = 0; } for (u64 i = 0; i < 256; i++) jp_steps[i] = 1;
    // A JPG is a row of pieces. Each begins with 255 and a letter that says what it is.
    while (at + 4 <= size) {
        if (f[at] != 255) {
            at++; continue;
        }
        u64 k = f[at + 1];
        if (k == 255 || !k || k == 1 || (k >= 0xd0 && k < 0xd9)) {
            at++;
            if (k != 255) at++;
            continue;
        }
        if (k == 0xd9) break;
        // How long is this piece?
        u64 n = big16(f + at + 2); if (n < 2 || at + 2 + n > size) return 0; u8 *p = f + at + 4; n = n - 2; u64 i = 0;
        // How the camera was held (e1), after how many squares it begins anew (dd), and by how much the numbers were made smaller
        // (db).
        if (k == 0xe1) held = jp_held(p, n);
        if (k == 0xdd && n >= 2) again = big16(p);
        if (k == 0xdb) while (i < n) {
            u64 wide_ = p[i] >> 4; u64 t = p[i] & 3; i++;
            if (i + 64 * (1 + (wide_ != 0)) > n) return 0;
            for (u64 j = 0; j < 64; j++) {
                if (wide_) {
                    jp_steps[t * 64 + j] = big16(p + i); i = i + 2;
                } else {
                    jp_steps[t * 64 + j] = p[i]; i++;
                }
            }
        }
        if (k == 0xc4) while (i + 17 <= n) {  // code words: 16 numbers say how many there are of each length, then their signs
            u64 t = (p[i] >> 4 & 1) * 4 + (p[i] & 3); i++; u64 code = 0; u64 sum = 0;
            for (u64 l = 0; l < 16; l++) {
                jp_first[t * 16 + l] = code; jp_many[t * 16 + l] = p[i + l];
                jp_from[t * 16 + l] = sum; sum = sum + p[i + l]; code = (code + p[i + l]) << 1;
            }
            i = i + 16; if (sum > 256 || i + sum > n) return 0; copy(jp_signs + t * 256, p + i, sum); i = i + sum;
        }
        // Kinds of JPG that aren't known.
        if (k == 0xc2) { why = (u8 *)"this JPG comes in several rounds (progressive): that kind isn't known yet"; return 0; }
        if (k > 0xc2 && k < 0xd0 && k != 0xc4 && k != 0xc8 && k != 0xcc) { why = (u8 *)"this kind of JPG isn't known"; return 0; }
        // Its size, and how the brightness and the two colours are stored (c0).
        if (k == 0xc0 || k == 0xc1) {
            if (n < 9 || p[0] != 8) {
                why = (u8 *)"this kind of JPG isn't known";
                return 0;
            }
            many = p[5];
            if ((many != 1 && many != 3) || n < 6 + many * 3 || grey) return 0;
            for (u64 j = 0; j < many; j++) {
                u8 *q = p + 6 + j * 3; who[j] = q[0]; across[j] = q[1] >> 4; down[j] = q[1] & 15;
                steps[j] = q[2] & 3;
                if (!across[j] || across[j] > 4 || !down[j] || down[j] > 4) return 0;
                if (across[j] > most_a) most_a = across[j];
                if (down[j] > most_d) most_d = down[j];
            }
            if (across[0] != most_a || down[0] != most_d) {
                why = (u8 *)"this kind of JPG isn't known";
                return 0;
            }
            if (!grey_take(big16(p + 3), big16(p + 1))) return 0;
        }
        at = at + 4 + n; if (k != 0xda) continue;
        // The picture itself.
        if (!many || !grey) return 0;
        u64 here = p[0];
        if (!here || here > many || n < 1 + here * 2) return 0;
        u64 which[3]; u64 a_[3]; u64 b_[3]; u64 light_ = 0;
        for (u64 j = 0; j < here; j++) {
            which[j] = 3;
            for (u64 m = 0; m < many; m++) if (who[m] == p[1 + j * 2]) which[j] = m;
            if (which[j] == 3) return 0;
            if (!which[j]) light_ = 1;
            b_[j] = p[2 + j * 2] & 3; a_[j] = p[2 + j * 2] >> 4 & 3;
        }
        if (!light_) continue;                             // (only a colour)
        u64 wa = most_a; u64 wd = most_d;
        if (here == 1) {
            wa = 1; wd = 1;
        }
        u64 cols = (pic_wide + wa * 8 - 1) / (wa * 8);
        u64 lines_ = (pic_high + wd * 8 - 1) / (wd * 8);
        jp_at = at; jp_box = 0; jp_box_n = 0; u64 before[3]; for (u64 j = 0; j < 3; j++) before[j] = 0; u64 until = again;
        for (u64 my = 0; my < lines_ && !bad; my++) for (u64 mx = 0; mx < cols && !bad; mx++) {
            if (again && !until) {
                jp_box_n = 0; jp_box = 0;
                while (jp_at + 1 < size && !(f[jp_at] == 255 && f[jp_at + 1] >= 0xd0 && f[jp_at + 1] < 0xd8)) jp_at++;
                jp_at = jp_at + 2;
                for (u64 j = 0; j < 3; j++) before[j] = 0;
                until = again;
            }
            if (again) until--;
            for (u64 j = 0; j < here; j++) {
                u64 c = which[j]; u64 na = across[c]; u64 nd = down[c]; if (here == 1) { na = 1; nd = 1; }
                for (u64 v = 0; v < nd; v++) for (u64 u = 0; u < na; u++) before[j] = jp_square(a_[j], b_[j], steps[c], before[j],
                    !c, (mx * na + u) * 8, (my * nd + v) * 8);
            }
            if (jp_at >= size && my + 1 < lines_) bad = 1;
        }
        jp_turn(held); return 1;                           // (a damaged one is shown as far as it goes)
    }
    return 0;
}

// ---- Showing it
// ------------------------------------------------------------------------------------------------------------------------------
u64 gop, screen_w, screen_h;
u64 size_;                                                 // how big: 1024 = its real size
u64 mid_x, mid_y;                                          // which dot of the picture stands in the middle
u64 turned;
// part_of: so many 16ths of a number that may be below zero.
u64 part_of(u64 a, u64 n) { if (a >> 63) return 0 - (0 - a) * n / 16; return a * n / 16; }
// picture: show it: make it fit, and turn grey into black and white dots. What a dot is too bright or too dark goes to its
// neighbours, so from far away it looks grey.
void picture()
{
    u64 w = screen_w; u64 h = screen_h; u8 *dots = take(w * h * 4);
    u64 *rest = (u64 *)take((w + 2) * 16);
    if (!dots || !rest) {
        give(dots); give((u8 *)rest);
        return;
    }
    // rest: what is left over, for the next line (each number is a little above 100000, so it's never below zero)
    u64 *next = rest + w + 2; for (u64 i = 0; i < w + 2; i++) { rest[i] = 100000; next[i] = 100000; }
    u64 step = 1024 * 256 / size_;                         // so many 256ths of a dot of the picture for each dot of the screen
    u64 far_x = mid_x * 256 + 0x40000000 - w / 2 * step;
    u64 far_y = mid_y * 256 + 0x40000000 - h / 2 * step; u64 zero = 0x40000000;
    for (u64 y = 0; y < h; y++) {
        u64 fy = far_y + y * step; u64 carry = 100000;
        for (u64 x = 0; x < w; x++) {
            u64 fx = far_x + x * step; u64 v = 0; u64 there = 0;
            if (fx >= zero && fy >= zero) {
                u64 px = (fx - zero) / 256; u64 py = (fy - zero) / 256;
                if (px < pic_wide && py < pic_high) {
                    there = 1;
                    // Smaller than real: the middle of all dots that fall together (at most 4 by 4 of them)
                    u64 many = step / 256;
                    if (many > 4) many = 4;
                    u64 sum = 0; u64 n = 0;
                    if (many < 2) {
                        v = grey[py * pic_wide + px];
                    }
                    else {
                        for (u64 b = 0; b < many; b++) for (u64 a = 0; a < many; a++) {
                            u64 qx = px + a * step / 256 / many;
                            u64 qy = py + b * step / 256 / many;
                            if (qx < pic_wide && qy < pic_high) {
                                sum = sum + grey[qy * pic_wide + qx]; n++;
                            }
                        }
                        if (n) v = sum / n;
                    }
                    if (turned) v = 255 - v;
                }
            }
            u64 d = 0;
            if (there) {
                u64 all = v * 16 + carry + rest[x + 1];    // (200000 too much)
                u64 white = all >= 200000 + 128 * 16; if (white) d = 0xffffff;
                u64 left = all - 100000; if (white) left = left - 255 * 16;      // = what is left over, + 100000
                // 7 parts of 16 go to the right, 3 down to the left, 5 down, 1 down to the right
                u64 l = left - 100000; carry = 100000 + part_of(l, 7);
                next[x] = next[x] + part_of(l, 3); next[x + 1] = next[x + 1] + part_of(l, 5);
                if (x + 2 < w + 2) next[x + 2] = next[x + 2] + part_of(l, 1);
            } else carry = 100000;
            put32((u64)dots + (y * w + x) * 4, d);
        }
        for (u64 i = 0; i < w + 2; i++) { rest[i] = next[i]; next[i] = 100000; }
    }
    firmware_function go = (firmware_function)get64(gop + 16);
    go(gop, (u64)dots, 2, 0, 0, 0, 0, w, h, 0); give(dots); give((u8 *)rest);
}

// extension: as a command: view FILE.
void extension(u8 *words)
{
    if (!words[0]) { show_line((u8 *)"view FILE shows a picture (JPG, PNG or BMP). Or press Enter on one in files."); return; }
    u8 *f = read_file(words); u64 n = file_size; if (!f) { show((u8 *)"view: there's no such file: "); show_line(words); return; }
    u64 good = 0; why = (u8 *)"only JPG, PNG and BMP can be shown";
    if (n > 2 && f[0] == 'B' && f[1] == 'M') good = read_bmp(f, n);
    else if (n > 8 && f[0] == 0x89 && f[1] == 'P' && f[2] == 'N') good = read_png(f, n);
    else if (n > 4 && f[0] == 0xff && f[1] == 0xd8) good = read_jpg(f, n);
    give(f); u64 p = 0;
    if (good && ask(boot, 320, (u64)name_screen, 0, (u64)&p, 0, 0, 0)) {
        good = 0; why = (u8 *)"this screen can't be painted";
    }
    if (!good) { show((u8 *)"view: "); show_line(why); give(grey); return; }
    if (page_text) page_drop();                            // (it needs the whole screen)
    gop = p; u64 about = get64(get64(p + 24) + 8); screen_w = get32(about + 4);
    screen_h = get32(about + 8);
    if (all_rows * 19 < screen_h) screen_h = screen_h - (screen_h - all_rows * 19) / 2;
    screen_h = screen_h - (all_rows - rows) * 19;          // the lowest lines stay empty, as everywhere
    turned = setting_is((u8 *)"turned", (u8 *)"on"); ask(screen, 64, screen, 0, 0, 0, 0, 0); clear();
    u64 fit = screen_w * 1024 / pic_wide; u64 fit_h = screen_h * 1024 / pic_high;
    if (fit_h < fit) fit = fit_h;
    if (fit > 8192) fit = 8192;
    if (fit < 16) fit = 16;
    if (fit > 1024) fit = fit / 1024 * 1024;               // (small pictures grow in whole steps, so a QR code stays square)
    size_ = fit; mid_x = pic_wide / 2; mid_y = pic_high / 2;
    while (1) {
        picture(); u64 k = key(); if (play_over() || k == ESC || k == 'q' || k == 13) break;
        u64 move = 200 * 1024 / size_ + 1;
        if (k == '+' || k == '=') {
            size_ = size_ * 5 / 4;
            if (size_ > 1024) size_ = (size_ + 1023) / 1024 * 1024;
            if (size_ > 16384) size_ = 16384;
        }
        if (k == '-') { if (size_ > 1024) size_ = size_ - 1024; else size_ = size_ * 4 / 5; if (size_ < 16) size_ = 16; }
        if (k == '1') size_ = 1024;
        if (k == '0') { size_ = fit; mid_x = pic_wide / 2; mid_y = pic_high / 2; }
        if (k == 'i') turned = 1 - turned;
        if (k == LEFT) { if (mid_x > move) mid_x = mid_x - move; else mid_x = 0; }
        if (k == RIGHT) { mid_x = mid_x + move; if (mid_x > pic_wide) mid_x = pic_wide; }
        if (k == UP) { if (mid_y > move) mid_y = mid_y - move; else mid_y = 0; }
        if (k == DOWN) { mid_y = mid_y + move; if (mid_y > pic_high) mid_y = pic_high; }
    }
    give(grey); grey = 0; clear(); ask(screen, 64, screen, 1, 0, 0, 0, 0);
}
