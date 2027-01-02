// lantern/avatar/things.c: what belongs to his feelings: water, bubbles, hands, a pot, the boat, the books
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// All these are painted with the same brush (lantern/avatar/brush.c). Here the middle (0, 0) is the middle of the sheet's width,
// and MIDDLE dots under its top. t: how long the feeling lasts already, in thousandths of a second.

enum { MIDDLE = 262 };
// after: how far something has come that begins at "from" and takes so long: 0 to 256, softly.
u64 after(u64 t, u64 from, u64 long_) { return smooth(from, from + long_, t); }
// soften: both ends of the water thin out into single dots. (The ring used to end it. Now nothing does, and it looked cut off.)
void soften()
{
    u64 mid = out_x(0, 0) >> 4; for (u64 a = 0; a < sheet_wide; a++) {
        u64 far_ = size_(a - mid); if (far_ < 170) continue;
        u64 left = 0; if (far_ < 254) left = (254 - far_) * 3;
        for (u64 b = 0; b < sheet_high; b++) {
            u8 *p = sheet + b * sheet_wide + a;
            if (*p == INK && own_number(a, b) >= left) *p = 0;
        }
    }
}
// soften_foot: whatever reaches the lower edge of the sheet thins out before it: Manu's arms.
void soften_foot()
{
    for (u64 b = sheet_high - 110; b < sheet_high; b++) {
        u64 left = (sheet_high - b) * 256 / 110;
        for (u64 a = 0; a < sheet_wide; a++) if (own_number(a, b) >= left) sheet[b * sheet_wide + a] = 0;
    }
}
// water: the surface: rows of small waves from one side to the other, "y" dots under the middle. Under it more rows, thinner.
void water(u64 y, u64 deep)
{
    for (u64 r = 0; r < deep; r++) {
        u64 w = 13 - r * 2; if (r > 4) w = 5;
        for (u64 half = 0; half < 2; half++) {             // (more places than one line may have: two halves)
            from_here(); for (u64 i = 0; i < 21; i++) {
                u64 x = (i + half * 20) * 200 - 4000; u64 out_ = 256; if (size_(x) > 3000) out_ = (4000 - size_(x)) * 256 / 1000;
                u64 up = down(sine(i * 1024 + half * 20480 + him_clock * (6 + r) / 8 * (1 + r % 2) + r * 1500) * (52 - r * 5),
                    14);
                knot_fine(x, y * 16 + r * 240 + up + down(sine(him_clock / 3 + i * 330 + half * 6600 + r * 900) * 60, 14),
                    w * out_ / 256);
            }
            thread(INK);
        }
    }
    soften();
}
// under: everything below this line is taken off the sheet again: what is under water isn't seen. (y: dots under the middle.)
void under(u64 y)
{
    y = out_y(0, y * 16) >> 4; for (u64 i = y * sheet_wide; i < sheet_wide * sheet_high; i++) sheet[i] = 0;
}
// drops: water that flies up from (x, y) and falls again. m: how far on it is, 0 to 256.
void drops(u64 x, u64 y, u64 many, u64 m)
{
    if (!m || m >= 256) return;
    for (u64 i = 0; i < many; i++) {
        u64 r = mix_up(i + 77); u64 side = (r & 1023) - 512; u64 up = 900 + (r >> 10 & 1023) * 2;
        u64 px = x + part(side * m * 9, 256); u64 py = y - up * m / 90 + m * m * (up / 256 + 5) / 256 * 3; tone = INK;
        u64 size = (44 + (r >> 20 & 63)) * (270 - m) / 200; if (size > 12) ball_at(px, py, size, LINE, 0);
    }
}
// bubble: a thin ring with a spot of light.
void bubble(u64 x, u64 y, u64 r)
{
    for (u64 i = 0; i < 3; i++) {
        from_here();
        for (u64 k = 0; k < 5; k++) knot_fine(x + down(cosine(i * 1365 + k * 342) * r, 14),
            y + down(sine(i * 1365 + k * 342) * r, 14), 9);
        thread(INK);
    }
    tone = INK; ball_at(x - r / 3, y - r / 3, r / 5, LINE, 0);
}
// bubbles: they rise from (x, y), one after another, and sway.
void bubbles(u64 x, u64 y, u64 many)
{
    for (u64 i = 0; i < many; i++) {
        u64 long_ = 4200 + i * 700; u64 t = (him_clock + i * 1700) % long_; u64 m = t * 256 / long_;
        u64 r = 40 + (mix_up(i + him_clock / long_ * 7) & 63);
        if (m > 236) continue;
        bubble(x + down(sine(t * 2 + i * 900) * (60 + m), 14) + i * 90 - many * 45, y - m * 15, r * (100 + m) / 256);
    }
}
// rays: light all around (x, y), from r on, "long_" long.
void rays(u64 x, u64 y, u64 r, u64 long_, u64 many)
{
    for (u64 i = 0; i < many; i++) {
        u64 a = i * 4096 / many + him_clock / 24; u64 l = long_ * (150 + down(sine(him_clock * 2 + i * 1700) * 106, 14)) / 256;
        from_here(); knot_fine(x + down(cosine(a) * r, 14), y + down(sine(a) * r, 14), 13);
        knot_fine(x + down(cosine(a) * (r + l), 14), y + down(sine(a) * (r + l), 14), 6); thread(INK);
    }
}
// two_hands: Manu's hands, held together like a bowl. front: 0 = what lies behind the fish, 1 = what lies before it.
void two_hands(u64 front)
{
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1; if (i) m = 0 - 1;
        tone = 226; if (!front) {
            for (u64 k = 0; k < 4; k++) {                  // the fingers stand up behind it, like the petals of a flower
                u64 n = 3 - k; from_here(); knot(m * (18 + n * 30), 190, 17); knot(m * (24 + n * 41), 128 - n * 2, 16);
                knot(m * (24 + n * 47), 66 + n * 8, 14); knot(m * (21 + n * 48), 28 + n * 14, 11);
                knot(m * (20 + n * 48), 17 + n * 14, 3); paint(SKIN, 18);
            }
            continue;
        }
        // the arm from below, the ball of the hand, and the thumb, which lies along the side
        from_here(); knot(m * 60, 372, 36); knot(m * 56, 310, 33); knot(m * 60, 262, 38);
        knot(m * 66, 216, 60); knot(m * 70, 176, 66);
        knot(m * 76, 152, 48); paint(SKIN, 20);
        from_here(); knot(m * 98, 222, 17); knot(m * 152, 180, 20); knot(m * 160, 134, 17);
        knot(m * 150, 104, 11); knot(m * 146, 92, 3); paint(SKIN, 18);
        from_here(); knot(m * 116, 206, 1); knot(m * 76, 222, 2); knot(m * 36, 204, 1); thread(1);
        from_here(); knot(m * 100, 176, 1); knot(m * 66, 188, 2); knot(m * 20, 176, 1); thread(1);
        for (u64 k = 0; k < 6; k++) {                      // his bracelets, of seeds
            tone = 150; ball_at(m * (28 + k * 13) * 16, (296 + (k * 5 - k * k)) * 16, 112, SKIN, 14);
        }
    }
    if (!front) return;
    // the water in the bowl
    for (u64 r = 0; r < 2; r++) {
        from_here(); for (u64 i = 0; i < 9; i++) {
            u64 w = 14; if (i == 0 || i == 8) w = 6;
            knot_fine((i * 27 - 108) * 16, (142 + r * 12) * 16 + down(sine(him_clock + i * 900 + r * 1400) * 30, 14), w);
        }
        thread(INK);
    }
}
// pot: a round pot of clay, "size" big (256 = usual). cracks: how broken it is, 0 to 3. front: the part that hides the fish.
void pot(u64 size, u64 cracks, u64 front)
{
    u64 s = size; tone = 220;
    if (!front) {
        from_here(); knot_fine(0 - 5 * s, 0 - s * 2, s * 2 / 3); knot_fine(0, 0 - s * 2 - 40, s);
        knot_fine(5 * s, 0 - s * 2, s * 2 / 3); paint(LINE, 0);
        return;
    }
    from_here(); knot_fine(0, 0 - s, s * 5); knot_fine(0, s, s * 5); knot_fine(0, 4 * s, s * 9);
    knot_fine(0, 8 * s, s * 10); knot_fine(0, 12 * s, s * 8); knot_fine(0, 14 * s, s * 5);
    knot_fine(0, 15 * s, s); paint(SKIN, 20);
    from_here(); knot_fine(0, 0 - s * 2, s * 6); knot_fine(0, 0 - s, s * 6); paint(SKIN, 18);
    for (u64 i = 0; i < 9; i++) { tone = 1; ball_at((i * 2 - 8) * s, 6 * s + (16 - (i - 4) * (i - 4)) * s / 10, s / 2, LINE, 0); }
    from_here(); knot_fine(0 - 9 * s, 4 * s, 10); knot_fine(0, 5 * s, 14); knot_fine(9 * s, 4 * s, 10); thread(1);
    from_here(); knot_fine(0 - 9 * s, 8 * s, 10); knot_fine(0, 10 * s, 14); knot_fine(9 * s, 8 * s, 10); thread(1);
    for (u64 i = 0; i < cracks; i++) {
        from_here(); u64 m = 1; if (i == 1) m = 0 - 1;
        u64 x = m * i * 3 * s; knot_fine(x, 0 - s, 20); knot_fine(x + s, 2 * s, 24);
        knot_fine(x - s, 4 * s, 22); knot_fine(x + m * s, 7 * s, 18); knot_fine(x, 10 * s, 6);
        thread(1);
    }
}
// shards: the pieces of the pot fly away. m: how far, 0 to 256.
void shards(u64 m)
{
    if (!m || m >= 256) return;
    for (u64 i = 0; i < 14; i++) {
        u64 r = mix_up(i + 5); u64 a = i * 293 + (r & 127); u64 d = 900 + m * (12 + (r >> 8 & 7));
        u64 b = a + m * (3 + (r >> 12 & 7)) * 4;
        u64 x = down(cosine(a) * d, 14); u64 y = down(sine(a) * d, 14) + m * m / 24 + 1200;
        u64 l = (180 + (r >> 20 & 127)) * (300 - m) / 256;
        tone = 215; from_here();
        knot_fine(x - down(cosine(b) * l, 14), y - down(sine(b) * l, 14), l / 6);
        knot_fine(x, y, l * 3 / 4);
        knot_fine(x + down(cosine(b) * l, 14), y + down(sine(b) * l, 14), l / 4); paint(SKIN, 15);
    }
}
// sounds: rings of sound from the shell.
void sounds(u64 x, u64 y, u64 t)
{
    for (u64 i = 0; i < 4; i++) {
        u64 m = (t / 5 + i * 64) & 255; u64 r = 420 + m * 11;
        from_here();
        for (u64 k = 0; k < 7; k++) knot_fine(x + down(cosine(1500 + k * 180) * r, 14), y + down(sine(1500 + k * 180) * r, 14),
            5 + (256 - m) / 14);
        thread(INK);
    }
}
// boat: Manu's boat, with the seven sages in it. (x, y): the middle of its deck.
void boat(u64 x, u64 y)
{
    u64 s = down(sine(him_clock * 3 / 4) * 90, 14); y = y + s;
    // the sages: their heads with the knot of hair, and their shoulders
    for (u64 i = 0; i < 7; i++) {
        u64 a = x + (i * 23 - 70) * 16; u64 b = y - (26 + (i & 1) * 7) * 16;
        tone = 235; from_here(); knot_fine(a, b, 60); knot_fine(a, b + 200, 170); knot_fine(a, b + 420, 190); paint(CLOTH, 14);
        ball_at(a, b - 70, 122, SKIN, 15); tone = 90; ball_at(a, b - 215, 66, SKIN, 13); tone = 255;
        from_here(); knot_fine(a - 20, b - 10, 70); knot_fine(a - 26, b + 130, 20); paint(LINE, 0);
        for (u64 k = 0; k < 2; k++) { tone = 1; ball_at(a - 60 + k * 72, b - 80, 14, LINE, 0); }
    }
    // the hull: high at both ends
    tone = 225; from_here(); knot_fine(x - 2000, y - 640, 40); knot_fine(x - 1700, y - 160, 150);
    knot_fine(x - 1100, y + 170, 270); knot_fine(x, y + 270, 330);
    knot_fine(x + 1100, y + 170, 270); knot_fine(x + 1650, y - 160, 150); knot_fine(x + 1900, y - 560, 40); paint(WOOD, 20);
}
// rope: Vasuki, the king of snakes, from the horn to the boat. (From and to: on the sheet.) His head looks back at the end.
void rope(u64 x, u64 y, u64 tx, u64 ty)
{
    tone = 250; from_here(); for (u64 i = 0; i < 9; i++) {
        u64 s = down(sine(him_clock * 2 + i * 1100) * (i % 8 * 26), 14) + (16 - (i - 4) * (i - 4)) * 44;
        knot_fine(x + part((tx - x) * i, 8), y + part((ty - y) * i, 8) + s, 66);
    }
    paint(SCALES, 13);
    // three rounds about the horn, and his hood
    for (u64 i = 0; i < 3; i++) {
        from_here(); knot_fine(x - 150, y - 60 + i * 95, 40); knot_fine(x, y + i * 95, 52);
        knot_fine(x + 150, y - 60 + i * 95, 40); paint(SCALES, 13);
    }
    from_here(); knot_fine(x + 60, y - 70, 50); knot_fine(x + 230, y - 260, 70);
    knot_fine(x + 260, y - 480, 180); knot_fine(x + 190, y - 640, 130);
    knot_fine(x + 90, y - 700, 24); paint(BELLY, 14);
    for (u64 k = 0; k < 2; k++) { tone = 1; ball_at(x + 150 + k * 120, y - 560, 24, LINE, 0); }
}
// book: a book of palm leaves between two boards, bound with two strings.
void book(u64 x, u64 y, u64 half)
{
    tone = 255; from_here(); knot_fine(x - half, y, 122); knot_fine(x + half, y, 122); paint(SKIN, 24);
    from_here(); knot_fine(x - half, y - 10, 7); knot_fine(x + half, y - 10, 7); thread(1);
    from_here(); knot_fine(x - half, y + 46, 7); knot_fine(x + half, y + 46, 7); thread(1);
    for (u64 k = 0; k < 2; k++) {                          // its two ends, and the strings
        u64 a = x - half + k * half * 2; from_here(); knot_fine(a, y - 122, 12); knot_fine(a, y + 122, 12); thread(1);
        a = x - half / 2 + k * half; from_here(); knot_fine(a, y - 122, 17); knot_fine(a, y + 122, 17); thread(1);
    }
}
// scripture: an open book that hovers beside him, with its letters and its light.
void scripture(u64 x, u64 y)
{
    y = y + down(sine(him_clock * 5 / 8) * 90, 14); rays(x, y - 60, 1150, 520, 22);
    for (u64 i = 0; i < 2; i++) {
        u64 m = 1; if (i) m = 0 - 1;
        tone = 255; from_here(); knot_fine(x + m * 10, y, 420);
        knot_fine(x + m * 300, y - 110, 430); knot_fine(x + m * 640, y - 70, 420);
        knot_fine(x + m * 860, y + 10, 410); paint(SKIN, 17);
        from_here(); knot_fine(x + m * 866, y - 400, 13); knot_fine(x + m * 866, y + 420, 13); thread(1);
        for (u64 k = 0; k < 6; k++) for (u64 w = 0; w < 3; w++) {
            if (mix_up(k * 3 + w + i * 40) % 7 == 0) continue;
            u64 a = m * (110 + w * 230); u64 b = y - 330 + k * 118 - 70 + w * w * 20; from_here();
            knot_fine(x + a, b, 10); knot_fine(x + a + m * 160, b + 8, 10); thread(1);
        }
    }
}
// sleepy: small bubbles that grow and rise, one after another, slowly.
void sleepy(u64 x, u64 y)
{
    for (u64 i = 0; i < 3; i++) {
        u64 t = (him_clock + i * 1500) % 4500; u64 m = t * 256 / 4500; if (m > 240) continue;
        bubble(x - m * 3 - down(sine(t + i * 500) * 70, 14), y - m * 9, 24 + m * 2 / 3);
    }
}
