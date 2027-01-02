// lantern/start/point.c: the pointer in Lantern
// (It belongs to lantern/start/words.c, which says what all of it is about.)

// ---- The pointer in Lantern
// under_word: which word of the menu is under the arrow? 99 = none.   under_line: which line of the settings.   under_tip: which
// row of the list above the box.
u64 under_word()
{
    u64 x = pointer_x / (2 * pair); u64 y = pointer_y / (2 * pair);
    if (x + 24 < menu_left || x > menu_left + menu_wide + 12) return 99;
    for (u64 i = 0; i < menu_items; i++) {
        u64 a = word_y(i); u64 z = a + menu_step;
        if (i == on) z = a + big_room() - 4;
        if (i + 1 < menu_items && z > word_y(i + 1)) z = word_y(i + 1);
        if (y >= a && y < z) return i;
    }
    return 99;
}
// under_line: on which line of an open page the pointer stands. 99 = on none.
u64 under_line()
{
    u64 y = pointer_row();
    if (pointer_column() < right_col || y < 1 || y > right_lines() || y - 1 + panel_top >= set_count(set_page())) return 99;
    return y - 1 + panel_top;
}
// under_tip: on which line of the list above the bar the pointer stands. 99 = on none.
u64 under_tip()
{
    u64 y = pointer_row(); u64 x = pointer_column();
    u64 n = tip_rows(); if (!n || y + 1 + n < bar_row || y + 1 >= bar_row || x < bar_x() || x > bar_x() + BAR_WIDE) return 99;
    return tip_top + y + 1 + n - bar_row;
}
// under_box: does the pointer stand on the bar?
u64 under_box()
{
    u64 y = pointer_row(); u64 x = pointer_column();
    return y + 1 >= bar_row && y <= bar_row + 1 && x + 1 >= bar_x() && x <= bar_x() + BAR_WIDE;
}
// tells: the left button: Needle opens the guide with a page about it (needle/guide/about.c), and Esc there comes back here.
// kind: word, set or page. The answer: Lantern closes for it.
enum { POINT_LEAVES = 2002 };                              // (no key has this number)
u64 tells(u8 *kind, u8 *what)
{
    u8 l[260]; l[0] = 0; add(l, (u8 *)"guide about:"); add(l, kind); add(l, (u8 *)" ");
    put_text(l + length(l), what, 200); busy((u8 *)"guide"); leave(l); return POINT_LEAVES;
}
// tells_set: about the row of SETTINGS you point at.
u64 tells_set()
{
    u8 k[260]; set_piece(k, board_set(), 1); if (same(k, (u8 *)"room-right")) return tells((u8 *)"word", (u8 *)"@may");
    if (same(k, (u8 *)"room-start")) return tells((u8 *)"word", (u8 *)"mantle");
    return tells((u8 *)"set", k);
}
// tells_head: about a tab, or a page, of SETTINGS. mark: how its headline begins in the guide.
u64 tells_head(u8 *mark, u8 *name)
{
    u8 t[100]; t[0] = 0; add(t, mark); put_text(t + length(t), name, 60); return tells((u8 *)"page", t);
}
// point: what a move or a click means here. The left button (P_CLICK) tells about the thing under the pointer, the right one
// opens it: that is the key that does the same, so everything goes on as if you had typed it. 0 = nothing more to do. Going back
// is Esc alone.
u64 point(u64 k)
{
    k = button(k); u64 pressed = k == P_CLICK || k == P_RIGHT; u64 opens = k == P_RIGHT;
    // (the wheel over the answer goes through the answer)
    if (answer_on && pointer_column() >= answer_col() && pointer_row() + 6 >= bar_row) {
        if (k == P_UP) return PAGE_UP;
        if (k == P_DOWN) return PAGE_DOWN;
    }
    if (k == P_UP) return UP;
    if (k == P_DOWN) return DOWN;
    // (a question is answered with y or n, not with a click by mistake)
    if (k == P_DRAG || sure || read_asks || panel == PANEL_EYE) return 0;
    if (panel == PANEL_PAGE) { if (pressed && !page_last()) return PAGE_DOWN; return 0; }
    if (searching) {
        u64 t = under_tip();
        if (t == 99) {
            if (pressed && !under_box()) return ESC;
            return 0;
        }
        if (t != tip_on || !tabbed) {
            tip_on = t; tabbed = 1; find_fill(tip(tip_on, TIP_FILL)); find_new(0);
        }
        if (opens) return 13;
        if (!pressed) return 0;
        u8 *does = tip(tip_on, TIP_DOES); if (!does[0]) does = tip(tip_on, TIP_FILL);
        if (does[0] == '=' && does[1]) return tells((u8 *)"set", does + 1);
        return tells((u8 *)"word", does);
    }
    if (panel == PANEL_SETTINGS) {                         // a tab, a page, or a row
        u64 t = under_tab(); if (t < TABS) {
            if (opens && t != set_tab) open_board(t, 0, 0);
            if (k == P_CLICK) return tells_head((u8 *)"## The tab ", tab_name(t));
            return 0;
        }
        u64 w = under_word(); if (w < menu_items) {
            if (w != on) board_go(w, 0);
            if (k == P_CLICK) return tells_head((u8 *)"### ", page_of(on));
            return 0;
        }
        u64 l = under_set(); if (l == 99) return 0;
        if (l != line_on) { line_on = l; say_all(); }
        if (opens) return 13;
        if (pressed) return tells_set();
        return 0;
    }
    if (panel == PANEL_SAVES && (saved_asks || saved_types)) return 0;      // (nor what was asked there)
    if (panel) {
        u64 l = under_line();
        if (l == 99) return 0;
        if (l != line_on) {
            line_on = l; say_all();
        }
        if (opens) return 13;
        if (pressed && panel == PANEL_BLUE) return tells((u8 *)"word", (u8 *)"%blue");
        if (pressed && panel == PANEL_SAVES) return tells((u8 *)"word", (u8 *)"%saves");
        if (pressed) return tells((u8 *)"word", (u8 *)"%wifi");
        return 0;
    }
    if (pressed && under_box()) return ' ';                // (a space opens the empty box)
    u64 w = under_word(); if (w == 99) return 0;
    if (w != on) go_to(w);
    if (opens) return 13;
    if (pressed && menu_row(menu_now, on)) return tells((u8 *)"word", row_does);
    return 0;
}
