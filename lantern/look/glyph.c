// lantern/look/glyph.c: a big letter made of sand
// The letters themselves are in lantern/look/letters.c, which Needle has too.

// glyph: put a letter into the list for "form", at x, y (in cells). Each dot of the letter becomes 2 by 2 grains, and where a
// stair is, its corner is cut or filled, so the letter has twice as fine an edge. (A known trick for small pictures: "scale2x".)
// "part": so many of 256 dots, if there's not enough sand.
// glyph: one big letter as grains of sand: every dot of its picture becomes a few grains, and corners get rounded, so it doesn't
// look like bricks.
void glyph(u64 letter, u64 x, u64 y, u64 word, u64 part)
{
    for (u64 b = 0; b < LETTER_ROWS; b++) for (u64 a = 0; a < letter_wide[letter]; a++) {
        u64 p = glyph_has(letter, a, b); u64 up = glyph_has(letter, a, b - 1);
        u64 down = glyph_has(letter, a, b + 1); u64 l = glyph_has(letter, a - 1, b);
        u64 r = glyph_has(letter, a + 1, b);
        for (u64 k = 0; k < 4; k++) {
            u64 on_ = p;
            if (k == 0 && l == up && l != down && up != r) on_ = up;
            if (k == 1 && up == r && up != l && r != down) on_ = r;
            if (k == 2 && down == l && down != r && l != up) on_ = l;
            if (k == 3 && r == down && r != up && down != l) on_ = down;
            if (on_ && (part >= 256 || chance(256) < part)) form_grain((x + a) * 32 + k % 2 * 16 + 8,
                (y + b) * 32 + k / 2 * 16 + 8, word, 128);
        }
    }
}
