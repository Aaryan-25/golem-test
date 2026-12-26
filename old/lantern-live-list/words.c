// lantern/words.c: lines of text, in the firmware's letters

// text_row: which line of the firmware's text is at this height of the grid?   put_at: a text at x, y, filled up to "wide"
// letters.
u64 text_row(u64 cell)
{
    u64 over = text_over(); u64 p = cell * pair * 2;
    if (p < over) return 0;
    return (p - over) / LETTER_HIGH + 1;
}
// put_at: write a text at a place, filled up with spaces to its full width, so nothing of an older one is left. It never goes
// over the edge of the screen.
void put_at(u64 x, u64 y, u8 *t, u64 wide, u64 colour)
{
    u8 b[300]; if (wide > 290) wide = 290;
    // (nothing of it would be on the screen. Without this line "wide" went below 0, which is a huge number, and the text ran over
    // its room)
    if (x + 1 >= columns) return;
    if (x + wide >= columns) wide = columns - x - 1;
    put_text(b, t, wide); u64 n = length(b); while (n < wide) { b[n] = ' '; n++; }
    b[n] = 0; cursor(x, y); color(BRIGHT); show(b); pure_text(x, y, n, colour == TURNED);
    // The text wiped the sand there. So note that it's black now: if there is sand in that place in the next picture, it's drawn
    // again.
    u64 left = text_left() + x * 8; if (left < left_) return;
    u64 a = (left - left_) / pair; u64 top_ = (text_over() + y * LETTER_HIGH) / pair;
    u64 w = n * 8 / pair;
    if (a >= fine_wide) return;
    if (a + w > fine_wide) w = fine_wide - a;
    for (u64 k = 0; k < LETTER_HIGH / pair && top_ + k < fine_high; k++) fill(shown + (top_ + k) * fine_wide + a, 0, w);
}
// say: one line in the middle, over the whole width.
u64 say_end[2];                                            // where the texts of the two lowest lines end, in letters
void say(u64 y, u8 *t, u64 colour)
{
    u8 b[300]; u64 w = columns - 1; if (w > 290) w = 290;
    u64 k = length(t); u64 before = 0; if (k < w) before = (w - k) / 2;
    if (y + 2 == rows || y + 1 == rows) { say_end[y + 2 - rows] = (before + k) * (k > 0); screen_dirty = 1; }
    fill(b, ' ', before); put_text(b + before, t, w - before); put_at(0, y, b, w, colour);
}

// wrapped: copy one line of a text into "to", broken at a space if it's longer than "wide". The answer: where the next one
// begins.
u64 wrapped(u8 *t, u64 at_, u8 *to, u64 wide)
{
    u64 n = 0; while (t[at_ + n] && t[at_ + n] != '\n' && n < wide) { to[n] = t[at_ + n]; if (to[n] < 32) to[n] = ' '; n++; }
    if (n == wide && t[at_ + n] && t[at_ + n] != '\n' && t[at_ + n] != ' ') {
        u64 k = n;
        while (k > wide / 2 && to[k - 1] != ' ') k--;
        if (k > wide / 2) n = k;
    }
    to[n] = 0; at_ = at_ + n; if (t[at_] == ' ' && n) at_++; if (t[at_] == '\n') at_++;
    return at_;
}
// lines_of: how many lines does it take?
u64 lines_of(u8 *t, u64 wide)
{
    u8 b[300]; u64 n = 0; u64 p = 0;
    while (t[p] && n < 1000) {
        p = wrapped(t, p, b, wide); n++;
    }
    return n;
}

// PLACES FOR TEXT in the middle of the sand: 0 is the explanation under the word you're on, 1 is everything at the right, 2 is
// the box above the search bar. Nothing of the sand is drawn there.
u64 keep_col[3]; u64 keep_row[3]; u64 keep_wide[3]; u64 keep_lines[3];      // in letters and lines. keep_wide 0 = there is none
// keep_part: the dots under it: x, y, wide, high.
u64 keep_x, keep_y, keep_w, keep_h;
void keep_part(u64 k)
{
    u64 left = 0; if (screen_wide > columns * 8) left = (screen_wide - columns * 8) / 2;
    u64 a = left + keep_col[k] * 8; if (a > left_) a = a - left_; else a = 0;
    keep_x = a / pair; keep_y = (text_over() + keep_row[k] * LETTER_HIGH) / pair;
    keep_w = keep_wide[k] * 8 / pair; keep_h = keep_lines[k] * LETTER_HIGH / pair;
    // The screen is drawn 8 dots at a time. If a place began in the middle of such a piece, the light beside it would wipe away a
    // bit of its first letter. So it's made a little wider.
    u64 far_ = (keep_x + keep_w + 7) / 8 * 8; keep_x = keep_x / 8 * 8; keep_w = far_ - keep_x;
    if (keep_x + keep_w > fine_wide) keep_w = fine_wide - keep_x;
    if (keep_y > fine_high) keep_y = fine_high;
    if (keep_y + keep_h > fine_high) keep_h = fine_high - keep_y;
}
// keep_black: no sand where texts stand: wipe those three places in the picture.
void keep_black(u8 *grid)
{
    for (u64 k = 0; k < 3; k++) {
        if (!keep_wide[k]) continue;
        keep_part(k);
        for (u64 y = 0; y < keep_h; y++) fill(grid + (keep_y + y) * fine_wide + keep_x, 0, keep_w);
    }
}
// keep_none: the text goes away.   keep_set: here is one now.
void keep_none(u64 k)
{
    if (keep_wide[k]) for (u64 i = 0; i < keep_lines[k]; i++) put_at(keep_col[k], keep_row[k] + i, (u8 *)"", keep_wide[k],
        BRIGHT);
    keep_wide[k] = 0;
}
// keep_set: from now on a text stands here (k: which of the three places). If the place changes, the old one is freed first.
void keep_set(u64 k, u64 col, u64 row, u64 wide, u64 lines)
{
    if (col + wide >= columns) wide = columns - col - 1;
    if (keep_col[k] != col || keep_row[k] != row || keep_wide[k] != wide || keep_lines[k] != lines) keep_none(k);
    keep_col[k] = col; keep_row[k] = row; keep_wide[k] = wide; keep_lines[k] = lines; keep_black(shown);
}
// keep_text: put a text there, the rest empty. keep_end: is it too long, then its end counts, not its beginning (the log: the
// newest is last).
u64 keep_end;
void keep_text(u64 k, u8 *t, u64 colour)
{
    u8 b[300]; u64 p = 0;
    if (keep_end && k == 1 && keep_wide[k]) {
        u64 n = lines_of(t, keep_wide[k]);
        while (n > keep_lines[k]) { p = wrapped(t, p, b, keep_wide[k]); n--; }
    }
    for (u64 i = 0; i < keep_lines[k]; i++) {
        p = wrapped(t, p, b, keep_wide[k]);
        put_at(keep_col[k], keep_row[k] + i, b, keep_wide[k], colour);
    }
}
