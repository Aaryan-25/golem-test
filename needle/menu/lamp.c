// needle/menu/lamp.c: the words of Needle's menu as dots, for the light of Lantern to fall on
//
// lantern/look/light.c makes the light, and asks for a list of all dots that belong to words: new_x and new_y (in 16ths of a
// dot), and new_word, whose dot it is. In Lantern grains of sand fly to these places. Here nothing flies: the dots are simply
// there.

enum { DIAMOND = 200, LAMP_DOTS = 60000 };                 // (DIAMOND: the word that isn't one, the diamond itself)
u64 *new_x; u64 *new_y; u8 *new_word; u64 new_count;
// ticks: the light may take the time it needs: in this menu nothing else moves.
u64 ticks() { return 0; }
// word_add: a word as dots, its left edge at x, its top at y. big: how high its letters are, in dots. The answer: where it ends.
// (Each dot asks the letter's picture, twice as fine as it is, what lies there: so it can have any size.)
u64 word_add(u8 *t, u64 x, u64 y, u64 big, u64 word)
{
    for (u64 k = 0; t[k]; k++) {
        u64 c = t[k]; if (c >= 'a' && c <= 'z') c = c - 32;
        u64 letter = letter_of(c); if (!letter_names()[letter]) { x = x + big / 2; continue; }
        u64 w = letter_wide[letter] * big / LETTER_ROWS;
        for (u64 b = 0; b < big; b++) for (u64 a = 0; a < w; a++) {
            if (new_count >= LAMP_DOTS || !glyph_half(letter, a * 64 / big, b * 64 / big)) continue;
            new_x[new_count] = (x + a) * 16 + 8; new_y[new_count] = (y + b) * 16 + 8; new_word[new_count] = (u8)word; new_count++;
        }
        x = x + w + big / 7;
    }
    return x - big / 7;
}
