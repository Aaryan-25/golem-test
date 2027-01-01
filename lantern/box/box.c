// lantern/box/box.c: the text box: where it stands, and how it's drawn
// (It belongs to lantern/box/pool.c, which says what all of it is about.)

// ---- The box where you type
// A plain text box. While you don't type, its edge is only dotted. (The thread with the needle that was here before:
// old/lantern-needle-bar.)
enum { BAR_WIDE = 60 };                                    // so many letters
// bar_x: the column where the box begins, so that it stands in the middle.
u64 bar_x() { return (columns - BAR_WIDE) / 2; }
u64 pluck;  // thousandths of a second: the box shakes (nothing fits; or the spider's leg taps on it)
// bar_left: where the box begins, in dots of the picture.
u64 bar_left()
{
    u64 left = 0;
    if (screen_wide > columns * 8) left = (screen_wide - columns * 8) / 2;
    return (left + bar_x() * 8) / pair - left_ / pair;
}
// the one leg of the spider, for small things (lantern/pages/spider.c): how much of its time is left, in thousandths of a second,
// how long it stays in all, and its words
u64 leg_clock; enum { LEG_LONG = 6000 };
u8 leg_words[80];
// bar_text: what you typed, the cursor (a white block), and faint behind it what comes next: the rest of the word that Tab would
// fill in, or what the command wants to know.
void bar_text()
{
    if (!searching) {                                      // nobody types: empty, or the words of the spider's leg
        u8 *w = (u8 *)""; if (leg_clock) w = leg_words;
        put_at(bar_x(), bar_row, w, BAR_WIDE, BRIGHT); return;
    }
    u8 t[100]; t[0] = 0; u8 word_[64]; u64 rest = first_word(find, word_);
    if (tip_count && !tabbed && begins(tip(tip_on, TIP_FILL), find)) add(t, tip(tip_on, TIP_FILL) + find_size);
    else if (find_size && cmd_find(word_) && !find[rest]) { add(t, (u8 *)" "); add(t, cmd_args); }
    if (!t[0]) add(t, (u8 *)" ");
    u64 from = 0; if (find_size > BAR_WIDE - 12) from = find_size - (BAR_WIDE - 12);      // a long line: you see its end
    u64 n = find_size - from; if (n) put_at(bar_x(), bar_row, find + from, n, BRIGHT);
    u8 c[2]; c[0] = t[0]; c[1] = 0; put_at(bar_x() + n, bar_row, c, 1, TURNED);
    thin = 1; put_at(bar_x() + n + 1, bar_row, t + 1, BAR_WIDE - n - 1, BRIGHT); thin = 0;
    // More rows than you see: say which one you're on, at the end of the box.
    if (tip_count <= list_rows || n > BAR_WIDE - 14) return;
    u8 of[24]; of[0] = 0; add_number(of, tip_on + 1, 0); add(of, (u8 *)" of "); add_number(of, tip_count, 0);
    put_at(bar_x() + BAR_WIDE - length(of), bar_row, of, length(of), BRIGHT);
}
// 1 = write them after this picture (the picture is drawn 8 dots at a time, so the edge could wipe a bit of a letter away)
u64 bar_again;
u64 bar_was;                                               // how the edge was in the last picture
// bar_draw: the edge of the box. "ms": how long since the last picture. "on_": is there a box on this page? 1 = it moves.
u64 bar_draw(u64 ms, u64 on_)
{
    if (pluck > ms) pluck = pluck - ms; else pluck = 0;
    if (!on_) { bar_was = 9; return 0; }
    u64 move = 0; if (pluck) move = less(wave(pluck * 9) * pluck, 15);
    u64 left = bar_left() - 7 + move; u64 right = bar_left() + BAR_WIDE * 8 / pair + 6 + move;
    u64 top_ = bar_base - 25; u64 low = bar_base + 1; u64 each = 3;
    if (searching) each = 1;
    for (u64 x = left; x <= right; x = x + each) { dot(x, top_); dot(x, low); }
    for (u64 y = top_; y <= low; y = y + each) { dot(left, y); dot(right, y); }
    u64 is_ = searching + 2 * (pluck != 0); if (is_ != bar_was) bar_again = 1;
    bar_was = is_; return pluck != 0;
}
