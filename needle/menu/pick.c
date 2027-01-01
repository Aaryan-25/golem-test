// needle/menu/pick.c: a list on the whole screen, to choose from
// The file manager, the menu, the info pages and the extensions all use this one. They fill the list, and say what a key does.

enum { PICK_MOST = 1000, PICK_WIDE = 512 };                // so many rows; of each, 0 to 255 is shown, 256 to 511 is hidden
u8 *pick_rows; u64 pick_count;
u64 pick_at, pick_top;                                     // the row you are on, and the first row on the screen
u8 pick_note[250];                                         // one line above the bar: what just happened. Shown once
// 1 = the screen still shows a list, so it needn't be emptied first (no flicker)
u64 pick_drawn;
// say_note: a few words for the line at the bottom, shown with the next picture.
void say_note(u8 *t, u8 *more) { u8 b[700]; b[0] = 0; add(b, t); add(b, more); put_short(pick_note, b, 240); }

// pick_begin: an empty list. 0 = no memory.   pick_end: done with it; the screen is empty again.
u64 pick_begin() { if (!pick_rows) pick_rows = take(PICK_MOST * PICK_WIDE); pick_count = 0; return pick_rows != 0; }
// pick_end: the list closes.
void pick_end()
{
    give(pick_rows); pick_rows = 0; pick_count = 0; pick_at = 0; pick_top = 0; pick_note[0] = 0; pick_drawn = 0; clear();
}

// pick_add: one more row: what is shown, and what is hidden behind it (a file's name, a command).
// pick_shown: what row i of the list shows.
u8 *pick_shown(u64 i) { return pick_rows + i * PICK_WIDE; }
// pick_hidden: what belongs to a row but isn't shown, such as the whole path.
u8 *pick_hidden(u64 i) { return pick_rows + i * PICK_WIDE + 256; }
// pick_add: one more row.
void pick_add(u8 *shown, u8 *hidden)
{
    if (pick_count >= PICK_MOST) return;
    put_short(pick_shown(pick_count), shown, 250); put_short(pick_hidden(pick_count), hidden, 250); pick_count++;
}

// draw_bar: a text over the whole width of line y, filled up with spaces, so what was there is gone.
void draw_bar(u64 y, u8 *t, u64 colour)
{
    u8 b[300]; u64 width = columns - 1; if (width > 290) width = 290;
    put_short(b, t, width); u64 n = length(b); while (n < width) { b[n] = ' '; n++; }
    b[n] = 0; cursor(0, y); color(colour); show(b); color(NORMAL);
}
// draw_pick: draw row i of a list to choose from, at line y.
void draw_pick(u64 i, u64 y)                               // one row; the one you are on has a > in front
{
    u8 b[260]; b[0] = 0; if (i == pick_at && i < pick_count) add(b, (u8 *)"> "); else add(b, (u8 *)"  ");
    if (i < pick_count) add(b, pick_shown(i)); else if (i == 0) add(b, (u8 *)"(nothing here)");
    draw_bar(y, b, NORMAL);
}

// pick: show the list, let the arrow keys move, and give back the first key that means something else (Enter, Esc, a letter).
// The row you were on is in pick_at. When you move by one, only two rows are drawn again, so it stays quick.
u64 pick(u8 *title, u8 *bar)
{
    u64 lines = rows - 5; u64 all = 1; u64 before = 0; if (!pick_drawn) clear();
    if (pick_count == 0) pick_at = 0; else if (pick_at >= pick_count) pick_at = pick_count - 1;
    draw_bar(0, title, BRIGHT); draw_bar(rows - 2, pick_note, BRIGHT); draw_bar(rows - 1, bar, NORMAL); pick_note[0] = 0;
    while (1) {
        if (pick_at < pick_top) { pick_top = pick_at; all = 1; }
        if (pick_at >= pick_top + lines) { pick_top = pick_at - lines + 1; all = 1; }
        if (all) { for (u64 i = 0; i < lines; i++) draw_pick(pick_top + i, 2 + i); }
        else { draw_pick(before, 2 + before - pick_top); draw_pick(pick_at, 2 + pick_at - pick_top); }
        all = 0; before = pick_at; cursor(0, 2 + pick_at - pick_top);
        u64 k = pointer_wait(0); u64 last = 0; if (pick_count) last = pick_count - 1;
        // The left button goes to a row (these lists have no page in the guide), the right one is Enter on it. The wheel is three
        // rows.
        k = button(k); if (k == P_CLICK || k == P_RIGHT) {
            u64 y = pointer_row();
            if (y < 2 || y >= 2 + lines || pick_top + y - 2 >= pick_count) continue;
            pick_at = pick_top + y - 2; if (k == P_RIGHT) { draw_pick(before, 2 + before - pick_top); return 13; }
            continue;
        }
        if (k == P_DRAG) continue;
        if (k == P_UP) { if (pick_at > 3) pick_at = pick_at - 3; else pick_at = 0; continue; }
        if (k == P_DOWN) { pick_at = pick_at + 3; if (pick_at > last) pick_at = last; continue; }
        if (k == UP) { if (pick_at > 0) pick_at--; }
        else if (k == DOWN) { if (pick_at < last) pick_at++; }
        else if (k == PAGE_UP) { if (pick_at > lines) pick_at = pick_at - lines; else pick_at = 0; }
        else if (k == PAGE_DOWN) { pick_at = pick_at + lines; if (pick_at > last) pick_at = last; }
        else if (k == HOME) pick_at = 0;
        else if (k == END) pick_at = last;
        else { pick_drawn = k != ESC; return k; }
    }
}

// ask_text: a question on the line above the bar. What is in "to" already stands there, to change. 1 = you typed something, 0 =
// just Enter, or Esc (then asked_esc is 1).
u64 asked_esc;
u64 ask_text(u8 *question, u8 *to, u64 size)
{
    u8 *h = history; history = 0; draw_bar(rows - 2, (u8 *)"", NORMAL); cursor(0, rows - 2); color(BRIGHT); show(question);
    color(NORMAL);
    u64 e = esc_leaves; esc_leaves = 1; asked_esc = read_line(to, size, 0) == 2 || play_over(); esc_leaves = e; history = h;
    if (asked_esc) { to[0] = 0; return 0; }
    return to[0] != 0;
}
// ask_yes: a question where only the key y means yes.
u64 ask_yes(u8 *question, u8 *about)
{
    u8 b[1000]; b[0] = 0; add(b, question); add(b, about); add(b, (u8 *)"?   y: yes   any other key: no");
    draw_bar(rows - 2, b, BRIGHT); return lower(key()) == 'y';
}
// wait_key: after something was shown: wait until you have read it. (reading: it is only collected, for the menu to show it:
// needle/menu/board.c)
u64 reading;
void wait_key() { if (reading) return; color(TURNED); show((u8 *)" any key: back "); color(NORMAL); key(); clear(); }

// list_ask: choose one line of a text. What you type is searched for. The answer is the number of the line, 0 = Esc.
// has_in: is this text somewhere in that one? Big or small letters don't matter.
u64 has_in(u8 *t, u8 *what)
{
    for (u64 i = 0; t[i]; i++) { u64 k = 0; while (what[k] && lower(t[i + k]) == lower(what[k])) k++; if (!what[k]) return 1; }
    return what[0] == 0;
}
// list_ask: a list to choose from, with a line to search in. The answer is the number of the row, 0 = Esc.
u64 list_ask(u8 *title, u8 *t)
{
    u8 find_[60]; find_[0] = 0; u64 got = 0; u64 kept = 0;
    while (!got) {
        if (!pick_begin()) return 0;
        u64 n = 0; pick_at = kept;
        for (u8 *p = t; *p;) {
            u8 r[260]; u64 k = 0; while (*p && *p != '\n') { if (k < 250) { r[k] = *p; if (r[k] < 32) r[k] = ' '; k++; } p++; }
            r[k] = 0; n++; u8 h[24]; h[0] = 0; add_number(h, n, 0); if (*p) p++;
            if (has_in(r, find_)) pick_add(r, h);
        }
        u8 b[400]; b[0] = 0; put_short(b, title, 200); add(b, (u8 *)"      search: "); add(b, find_); add(b, (u8 *)"_");
        u64 k = pick(b, (u8 *)" Enter: this one   letters: search   Esc: back"); kept = 0; u64 m = length(find_);
        if (k == ESC) { if (find_[0] && !play_over()) { find_[0] = 0; continue; } break; }
        if (k == 13 && pick_count) { u8 *h = pick_hidden(pick_at); while (is_number(*h)) { got = got * 10 + *h - '0'; h++; } }
        else if (k == 8) { if (m) find_[m - 1] = 0; }
        else if (k >= 32 && k < 127 && m < 40) { find_[m] = (u8)k; find_[m + 1] = 0; }
        else kept = pick_at;
    }
    pick_end(); return got;
}
