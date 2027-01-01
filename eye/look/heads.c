// eye/look/heads.c: the big words on top of Eye and Health, in the letters of Lantern
// (Spider draws with eye/draw.c too, but has no big words. So this is a script of its own.)

// head: a word in the big letters of Lantern (lantern/look/letters.c), "big" dots high. The page you're on is full, and the
// others are only outlines, as the words of the menu are that stand in the dark. The answer: how wide it is.
u64 head(u64 x, u64 y, u8 *t, u64 big, u64 full)
{
    u64 from = x; for (u64 k = 0; t[k]; k++) {
        u64 l = letter_of(t[k]); if (!letter_names()[l]) { x = x + big / 2; continue; }
        u64 w = letter_wide[l] * big / LETTER_ROWS; u64 s = 64;      // (glyph_half counts in half dots of the letter's picture)
        for (u64 b = 0; b < big; b++) for (u64 a = 0; a < w; a++) {
            u64 p = a * s / big; u64 q = b * s / big; if (!glyph_half(l, p, q)) continue;
            // inside: there's a piece of the letter at all four sides of it
            u64 step = s / big + 1; u64 in = glyph_half(l, p + step, q) && glyph_half(l, p - step, q);
            in = in && glyph_half(l, p, q + step) && glyph_half(l, p, q - step); if (full || !in) dot(x + a, y + b);
        }
        x = x + w + big / 7;
    }
    return x - big / 7 - from;
}
