// lantern/sets/board.c: the page SETTINGS, as a game menu
//
//   PC  LOOK  ALERTS  BOX  NEEDLE  ROOMS  UPDATES          the tabs: q and e
//
//      LAMP         Faster mode       off   [ON]           | LOW BATTERY AT
//      SAND         Slower above      [85 C]               | what it means,
//   <> POWER        Low battery at    [20 %]               | how it is now,
//      HEALTH                                              | and how it came
//
// Tabs and pages are words of sand, as in the menu, with the lantern beside the page you're on (its light: lantern/look/light.c).
// The rows, and the explanation, are text. What stands in them comes from the list in lantern/sets/list.c.
// (His words, 25 Dec: "update the settings layout"; the drawings: notes/audit-25dec, 2 and 2b.)

enum { BOARD_ROW = 9, BOARD_LINES = 22, BOARD_HELP = 45 };  // the first row, how many lines, and how wide the explanation is
u64 set_tab;                                               // the tab you're on ("on" is its page, "line_on" the row)
// board_place: the page you're on, counted in the whole list.   board_set: the row you're on.   board_rows: how many it has.
u64 board_place() { u64 p = tab_place(set_tab, on); if (p == PLACES_MOST) return 0; return p; }
// board_set: the number of the row you're on, in the list.
u64 board_set() { return place_first[board_place()] + line_on; }
// board_rows: how many rows this page has.
u64 board_rows() { return place_rows(board_place()); }
// board_help: where the explanation begins. 0 = the screen is too narrow; then it stands in the line below.
u64 board_help() { if (columns < 130) return 0; return columns - BOARD_HELP; }
// board_wide: how wide a row may be.
u64 board_wide() { u64 end = columns - 3; if (board_help()) end = board_help() - 4; return end - right_col; }
// board_each: how many lines it is from one row to the next: two, if there's room.
u64 board_each() { if (board_rows() * 2 <= BOARD_LINES) return 2; return 1; }

// tabs_dots: the tabs as homes for sand. They're words too: number n is the first. The one you're on is lit all over.
u64 tab_from[7]; u64 tab_to[7];  // where each begins and ends (in dots), for its line and for the pointer
u64 tabs_dots(u64 n)
{
    u64 x = menu_left * 2; lit_too = n + set_tab;
    for (u64 t = 0; t < TABS; t++) {
        word_from[n + t] = new_count; word_small(tab_name(t), x / 2, TABS_Y, n + t); tab_from[t] = x;
        u8 *w = tab_name(t); for (u64 k = 0; w[k]; k++) x = x + letter_wide[letter_of(w[k])] + 5;
        tab_to[t] = x - 5; x = x + TABS_GAP; x = x / 2 * 2;
    }
    return n + TABS;
}

// row_text: one row as text: its name, all it can be, and what it is now in [ ]. A * in front: you changed it.
void row_text(u8 *t, u64 i, u64 wide)
{
    u8 w[260]; t[0] = 0; u64 kind = set_kind(i);
    if (set_wears(i) && set_is[i] != set_came(i)) add(t, (u8 *)"*"); else add(t, (u8 *)" ");
    if (kind == 'r' && room_of(i) != RIGHT_MEMORY) { w[0] = 0; }
    set_piece(w, i, 0); add(t, w); while (length(t) < 22) add(t, (u8 *)" ");
    if (kind == 'd') { add(t, (u8 *)"Enter"); return; }
    if (kind == 'i') { set_piece(w, i, 6); u64 n = 0; for (u64 k = 0; is_number(w[k]); k++) n = n * 10 + w[k] - '0'; set_about(n);
        put_text(t + length(t), set_value, wide - 22); return; }
    u64 begin = length(t); u8 v[60]; if (!set_numbers(i)) {
        // all the words, side by side
        u8 all[260]; u8 one[24]; set_piece(all, i, 3);
        for (u64 k = 0; opt_word(one, all, k) && length(t) < 200; k++) {
            u64 from = length(t); set_show(v, i, k);
            if (k == set_is[i]) {
                for (u64 j = 0; v[j]; j++) if (v[j] >= 'a' && v[j] <= 'z') v[j] = (u8)(v[j] - 32);
                add(t, (u8 *)"["); add(t, v); add(t, (u8 *)"]");
            } else { add(t, (u8 *)" "); add(t, v); add(t, (u8 *)" "); }
            while (length(t) < from + 8) add(t, (u8 *)" ");
            add(t, (u8 *)" ");
        }
        if (length(t) <= wide + 2) return;
        t[begin] = 0;                                      // (too many for this screen: only what it is now)
    }
    set_show(v, i, set_is[i]);
    for (u64 j = 0; v[j]; j++) if (v[j] >= 'a' && v[j] <= 'z' && !set_numbers(i)) v[j] = (u8)(v[j] - 32);
    add(t, (u8 *)"["); add(t, v); add(t, (u8 *)"]");
}
// title_break: the big title is too wide for one line? Then the place of the space where its second line begins. 0 = it fits.
u64 title_break(u8 *t)
{
    u64 most = (BOARD_HELP - 3) * 8 / pair; u64 x = 0; u64 best = 0;
    for (u64 k = 0; t[k]; k++) {
        u64 c = t[k]; if (c >= 'a' && c <= 'z') c = c - 32;
        u64 letter = letter_of(c); if (c == ' ' && x <= most) best = k;
        if (letter == length(letter_names())) x = x + 12; else x = x + letter_wide[letter] + 3;
    }
    if (x <= most) return 0;
    return best;
}
u64 board_wipes;                                           // how often the screen was wiped, when it was written
u64 board_print[24];  // a fingerprint of each line that's on the screen: only new ones are written
// board_draw: write the rows, and at the right what the one you're on means.
void board_draw()
{
    u64 wide = board_wide(); u64 each = board_each(); u64 n = board_rows(); u64 first = place_first[board_place()];
    keep_none(0);
    if (board_wipes != wipes || keep_wide[1] != wide || keep_row[1] != BOARD_ROW
        || keep_col[1] != right_col) fill((u8 *)board_print, 0, BOARD_LINES * 8);
    board_wipes = wipes;
    keep_set(1, right_col, BOARD_ROW, wide, BOARD_LINES);
    for (u64 l = 0; l < BOARD_LINES; l++) {
        u8 t[400]; t[0] = 0; u64 i = l / each; u64 c = ink_plain();
        if (l % each == 0 && i < n) row_text(t, first + i, wide);
        if (i == line_on && l % each == 0 && i < n) c = TURNED;
        u64 h = fingerprint(t, length(t)) + c * 7 + paper + 1; if (board_print[l] == h) continue;
        board_print[l] = h; put_at(right_col, BOARD_ROW + l, t, wide, c);
    }
    if (!board_help()) return;
    // The explanation: what it means, how it is now, how it came, and what it can be.
    u8 t[900]; u8 v[260]; v[0] = 0; if (n) set_piece(v, first + line_on, 0);
    u64 down_ = 2; if (title_break(v)) down_ = 4;
    keep_set(6, board_help(), BOARD_ROW + down_, BOARD_HELP - 3, BOARD_LINES - down_); u64 s = first + line_on; t[0] = 0;
    if (n) { set_piece(v, s, 5); add(t, v); }
    u64 k = 0; if (n) k = set_kind(s);
    if (k == 'r') {
        u64 r = room_of(s);
        if (r == RIGHT_MEMORY) add(t, (u8 *)"So much memory the room gets. A save with more than this can't be loaded.");
        else if (r == RIGHT_SIZE) add(t,
            (u8 *)"The room's own disk is made when it starts for the first time. It takes room only as it's written. Afterwards its size can't be changed.");
        else add(t, right_says(r, set_is[s]));
    }
    if (n && set_wears(s)) {
        add(t, (u8 *)"\n\nNow         "); set_show(v, s, set_is[s]); add(t, v);
        add(t, (u8 *)"\nAs it came  "); set_show(v, s, set_came(s)); add(t, v);
        if (set_numbers(s)) {
            add(t, (u8 *)"\n\nFrom "); set_show(v, s, num_least); add(t, v); set_numbers(s); add(t, (u8 *)" to ");
            set_show(v, s, num_most); add(t, v); add(t, (u8 *)".");
        }
        set_piece(v, s, 7); if (k == 'g' && v[0]) add(t, (u8 *)"\n\nChanged at once: you see it on this page.");
        else if (k == 'g') add(t, (u8 *)"\n\nIt counts when you leave this page.");
    }
    keep_text(6, t, ink_plain());
}
// board_lines: what is drawn into each picture: the line under your tab, the long line beside the explanation, and its title.
void board_lines()
{
    ink = 255; for (u64 y = 0; y < 4; y++) for (u64 x = tab_from[set_tab]; x < tab_to[set_tab]; x++) dot(x, TABS_Y * 2 + 35 + y);
    if (!keep_wide[6] || !board_rows()) return;
    keep_part(6); u64 left = keep_x; u64 low = keep_y + keep_h; keep_part(1); u64 top_ = keep_y - 14;
    for (u64 y = top_; y < low; y++) dot(left - 22, y);
    u8 t[260]; set_piece(t, board_set(), 0); u64 x = left; u64 break_ = title_break(t);
    for (u64 k = 0; t[k]; k++) {
        if (break_ && k == break_) { x = left; top_ = top_ + 34; continue; }
        u64 c = t[k]; if (c >= 'a' && c <= 'z') c = c - 32;
        u64 letter = letter_of(c); if (letter == length(letter_names())) { x = x + 12; continue; }
        if (x + letter_wide[letter] + 4 > fine_wide) break;
        for (u64 b = 0; b < LETTER_ROWS; b++) for (u64 a = 0; a < letter_wide[letter]; a++) if (letter_dot(letter, a,
            b)) dot(x + a, top_ + b);
        x = x + letter_wide[letter] + 3;
    }
}
// board_look: ask how everything on this page is now (files, rooms).
void board_look() { u64 f = place_first[board_place()]; u64 n = board_rows(); for (u64 i = 0; i < n; i++) set_look(f + i); }
// under_tab: which tab is under the arrow? 99 = none.   under_set: which row?
u64 under_tab()
{
    u64 x = pointer_x / pair; u64 y = pointer_y / pair; if (y < TABS_Y * 2 - 8 || y > TABS_Y * 2 + 44) return 99;
    for (u64 t = 0; t < TABS; t++) if (x + 12 >= left_ + tab_from[t] && x <= left_ + tab_to[t] + 12) return t;
    return 99;
}
// under_set: on which row the pointer stands. 99 = on none.
u64 under_set()
{
    u64 y = pointer_row(); u64 x = pointer_column();
    if (x < right_col || x > right_col + board_wide() || y < BOARD_ROW) return 99;
    u64 l = (y - BOARD_ROW) / board_each(); if (l >= board_rows()) return 99;
    return l;
}
