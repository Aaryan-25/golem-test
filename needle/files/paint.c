// needle/files/paint.c: thin lines, big words and pure white bars, for the pages with a look of their own
//
// The text itself is the firmware's. Three things it can't do: a line as thin as one dot, the big letters of Lantern
// (lantern/look/letters.c), and black letters on PURE white (its own white ground is grey). They go to the screen by the
// firmware's order for pictures, "Blt": so the CRT lies over them too (drivers/screen/glass.c).

u64 ink_pic, ink_left, ink_over;  // the firmware's picture part; where the first letter of the text begins
u8 *ink_dots; enum { INK_ROOM = 1000000 };                 // room for the piece that is worked on, 4 bytes for each dot
// ink_start: find the picture. 0 = there is none, then everything here does nothing.
u64 ink_start()
{
    if (!ink_dots) ink_dots = take(INK_ROOM);
    if (!ink_dots || ask(boot, 320, (u64)name_screen, 0, (u64)&ink_pic, 0, 0, 0)) { ink_pic = 0; return 0; }
    u64 about = get64(get64(ink_pic + 24) + 8); u64 w = get32(about + 4); u64 h = get32(about + 8); ink_left = 0; ink_over = 0;
    if (w > columns * 8) ink_left = (w - columns * 8) / 2;
    if (h > all_rows * 19) ink_over = (h - all_rows * 19) / 2;
    return 1;
}
// ink_end: give the room back.
void ink_end() { give(ink_dots); ink_dots = 0; ink_pic = 0; }
// ink_order: what: 0 one colour, 1 from the screen into ink_dots, 2 from there onto the screen. In dots, from the first letter
// on.
void ink_order(u64 what, u64 x, u64 y, u64 w, u64 h)
{
    if (!ink_pic || !w || !h || (what && w * h * 4 > INK_ROOM)) return;
    firmware_function go = (firmware_function)get64(ink_pic + 16); x = x + ink_left; y = y + ink_over;
    if (what == 1) go(ink_pic, (u64)ink_dots, 1, x, y, 0, 0, w, h, w * 4);
    else go(ink_pic, (u64)ink_dots, what, 0, 0, x, y, w, h, w * 4);
}
// ink_box: a box in white (or black).
void ink_box(u64 x, u64 y, u64 w, u64 h, u64 white)
{
    if (!ink_dots) return;
    u64 c = 0; if (white) c = 0xffffff;
    put32((u64)ink_dots, c); ink_order(0, x, y, w, h);
}
// ink_turn: so many letters from here on become black on pure white.
void ink_turn(u64 column, u64 row_, u64 letters)
{
    ink_order(1, column * 8, row_ * 19, letters * 8, 19);
    if (!ink_pic) return;
    for (u64 i = 0; i < letters * 8 * 19; i++) {
        u64 c = 0xffffff; if (ink_dots[i * 4 + 1] > 80) c = 0;
        put32((u64)ink_dots + i * 4, c);
    }
    ink_order(2, column * 8, row_ * 19, letters * 8, 19);
}
// put_at: a text at letter "column" of a line, exactly so many letters wide. turned: black on white.
void put_at(u64 column, u64 row_, u8 *t, u64 wide_, u64 turned)
{
    if (column + wide_ >= columns) wide_ = columns - 1 - column;
    if (wide_ > 250 || column >= columns) return;
    u8 b[1100]; b[0] = 0; put_wide(b, t, wide_); cursor(column, row_); color(BRIGHT); show(b); color(NORMAL);
    if (turned) ink_turn(column, row_, wide_);
}
// ink_word: a word in big letters, 32 dots high, with its left edge at x. Small letters become capitals, because only those are
// there. A letter that has no picture: 0 comes back, and nothing is drawn. most: how wide it may be.
u64 ink_word(u64 x, u64 y, u8 *t, u64 most)
{
    u8 w[80]; u64 n = length(t); if (!ink_pic || n > 70) return 0;
    for (u64 i = 0; i <= n; i++) {
        w[i] = t[i]; if (w[i] >= 'a' && w[i] <= 'z') w[i] = (u8)(w[i] - 32);
        if (w[i] && w[i] != ' ' && !letter_names()[letter_of(w[i])]) return 0;
    }
    u64 all = word_wide(w); if (!all || all > most || all * LETTER_ROWS * 4 > INK_ROOM) return 0;
    fill(ink_dots, 0, all * LETTER_ROWS * 4); u64 a = 0;
    for (u64 i = 0; i < n; i++) {
        if (w[i] == ' ') { a = a + 14; continue; }
        u64 l = letter_of(w[i]); for (u64 b = 0; b < LETTER_ROWS; b++) for (u64 c = 0; c < letter_wide[l]; c++)
            if (letter_dot(l, c, b)) put32((u64)ink_dots + (b * all + a + c) * 4, 0xffffff);
        a = a + letter_wide[l] + 4;
    }
    ink_order(2, x, y, all, LETTER_ROWS); return 1;
}
