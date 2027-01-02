// lantern/box/answer.c: the two places beside the text box: what a command does (left), and its answer (right)
//
//        the menu                                    the eye
//   WHAT IT DOES          the list                   ANSWER        1 to 6 of 9
//   in a few lines        [ the text box ]           the answer itself, to scroll
//
// So a command never throws you out of Lantern: you see the menu, the box and the eye all the time. (Before, every answer longer
// than five lines took the whole page.) On a screen too narrow for that there's only the list, and an answer gets a page.
// The answer is the same text as a page's (lantern/pages/page.c), and is cut into lines and scrolled by the same pieces.
// The numbers of the places (lantern/pages/words.c): 3 the explanation, 4 the answer's title, 5 the answer.
enum { SIDE_FITS = 160, SIDE_LEFT = 5 };                   // so many letters wide must the screen be; where the left one begins
// (answer_long: a setting: how long a short answer stays, in thousandths of a second)
u64 answer_left;                                           // how much of that is left. 0 = it stays until Esc
// side_fits: is the screen wide enough for both places beside the box?
u64 side_fits() { return columns >= SIDE_FITS; }
// answer_beside: does an answer stand beside the box (a setting), or on a page?
u64 answer_beside() { return side_fits() && answer_there; }

// answer_off: the answer goes away.
void answer_off() { if (answer_on) read_text = 0; answer_on = 0; answer_left = 0; }
// answer_take: the text from Golem becomes the answer. A short one fades by itself, a longer one, which you have to read, stays
// until Esc or until the next one comes.
void answer_take()
{
    matsya_when(WHEN_ANSWER); answer_on = 1; read_top = 0; page_count(); answer_left = 0;
    if (!page_last()) answer_left = answer_long;
}
// side_words: the title and the explanation for the row you're on, or for what you typed if there's no list. 0 = nothing to say.
u8 side_name[70]; u8 side_text[300];
u64 side_words()
{
    side_name[0] = 0; side_text[0] = 0; if (!searching || !find_size) return 0;
    if (tip_count) {
        put_text(side_name, tip(tip_on, TIP_FILL), 60);
        if (!tip(tip_on, TIP_DOES)[0] && how_find(side_name)) add(side_text, how_more);
        else add(side_text, tip(tip_on, TIP_SAYS));
        // "edit notes.txt" has no line of its own: then the one of "edit" counts
        u8 w[64]; first_word(side_name, w);
        if (!how_more[0] && has(side_name, (u8 *)" ") && how_find(w)) { side_text[0] = 0; add(side_text, how_more); }
    } else {
        u8 w[64]; first_word(find, w); if (!cmd_find(w)) return 0;
        add(side_name, w); if (how_find(w)) add(side_text, how_more); else add(side_text, cmd_says);
        // "mantle disk new mine 20": is there a line for its first three words, or its first two? That one says more
        u8 l[70]; put_text(l, find, 60); u64 n = length(l); for (u64 i = 0; i < n; i++) l[i] = lower(l[i]);
        while (n > length(w)) {
            while (n && l[n - 1] == ' ') n--;
            l[n] = 0; if (n > length(w) && how_find(l)) {
                copy(side_name, l, n + 1); side_text[0] = 0; add(side_text, how_more); break;
            }
            while (n && l[n - 1] != ' ') n--;
        }
    }
    for (u64 i = 0; side_name[i]; i++) if (side_name[i] >= 'a' && side_name[i] <= 'z') side_name[i] = (u8)(side_name[i] - 32);
    return side_text[0] != 0;
}
// side_size: make room for both places, or free it. (Before anything is written: a place that goes is wiped.)
void side_size()
{
    u64 can = side_fits() && !panel && !asleep;
    if (can && list_says && side_words()) keep_set(3, SIDE_LEFT - 1, bar_row - 4, bar_x() - SIDE_LEFT - 3, 5); else keep_none(3);
    if (can && answer_on) {
        keep_set(4, answer_col(), bar_row - 6, page_wide(), 1); keep_set(5, answer_col(), bar_row - 4, page_wide(), page_high());
    } else { keep_none(4); keep_none(5); }
}
// side_draw: write them. An answer gets fainter in its last two seconds.
void side_draw()
{
    if (keep_wide[3]) {
        // (one empty letter in front, so the sand doesn't touch the words)
        u8 b[300]; u64 p = 0; b[0] = ' '; copy(b + 1, side_name, length(side_name) + 1);
        put_at(keep_col[3], keep_row[3], b, keep_wide[3], BRIGHT);
        for (u64 i = 1; i < keep_lines[3]; i++) {
            p = wrapped(side_text, p, b + 1, keep_wide[3] - 2);
            put_at(keep_col[3], keep_row[3] + i, b, keep_wide[3], ink_plain());
        }
    }
    if (!keep_wide[5]) return;
    u8 t[120]; t[0] = 0; add(t, (u8 *)"ANSWER"); u8 n[40]; n[0] = 0;
    if (page_last()) {
        add_number(n, read_top + 1, 0); add(n, (u8 *)" to "); add_number(n, read_top + page_high(), 0);
        add(n, (u8 *)" of "); add_number(n, read_count, 0);
    }
    while (length(t) + length(n) < keep_wide[4]) add(t, (u8 *)" ");
    add(t, n); thin = 0;
    if (answer_left && answer_left < 2000) thin = 1;
    if (answer_left && answer_left < 900) thin = 3;
    put_at(keep_col[4], keep_row[4], t, keep_wide[4], BRIGHT); page_draw(); thin = 0;
}
// side_lines: the line under the title, and at the edge the bar that says how far you are. They are part of the picture, so they
// are drawn with each one.
void side_lines()
{
    if (!keep_wide[5]) return;
    keep_part(4); u64 x = keep_x; u64 y = keep_y + keep_h + 4; u64 end = keep_x + keep_w; line(x, y, end, y, 256);
    if (!page_last()) return;
    keep_part(5); u64 a = keep_h * read_top / read_count; u64 z = keep_h * (read_top + page_high()) / read_count;
    if (z > keep_h) z = keep_h;
    line(end + 4, keep_y, end + 4, keep_y + keep_h, 256);
    for (u64 i = 5; i < 8; i++) line(end + i, keep_y + a, end + i, keep_y + z, 256);
}
// answer_key: page up and page down go through the answer. 1 = the key was for it.
u64 answer_key(u64 k)
{
    if (!answer_on || (k != PAGE_UP && k != PAGE_DOWN)) return 0;
    if (answer_left) answer_left = answer_long;
    if (k == PAGE_DOWN) page_go(read_top + page_high());
    else if (read_top > page_high()) page_go(read_top - page_high()); else page_go(0);
    return 1;
}
