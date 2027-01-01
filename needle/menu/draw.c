// needle/menu/draw.c: Needle's menu: drawing the page, and waiting for a key
// (It belongs to needle/menu/does.c, which says what all of it is about.)

// ---- Drawing the page, and waiting for a key
u64 menu_each;                                             // how many lines from one row to the next: 2 if there's room
// menu_lines: how many lines there are for rows.
u64 menu_lines() { return rows - 4 - MENU_ROW; }
// menu_row_draw: row i. The one you're on is white.
void menu_row_draw(u64 i)
{
    if (i < pick_top) return;
    u64 y = (i - pick_top) * menu_each; if (y >= menu_lines()) return;
    u8 *t = (u8 *)""; if (i < pick_count) t = pick_shown(i); else if (!i) t = (u8 *)"nothing here";
    put_at(menu_from, MENU_ROW + y, t, menu_wide, i < pick_count && i == pick_at);
}
// menu_help_draw: what the row you're on means.
void menu_help_draw()
{
    if (!menu_help_wide) return;
    u64 end = MENU_ROW + menu_lines();
    ink_box(menu_help * 8 - 16, (MENU_ROW - 1) * 19, (columns - menu_help) * 8 + 8, (menu_lines() + 1) * 19, 0);
    ink_box(menu_help * 8 - 16, (MENU_ROW - 1) * 19, 1, (menu_lines() + 1) * 19, 1); if (!pick_count) return;
    u8 head[60]; u8 *b = take(6000); if (!b) return;
    row_about(head, b, pick_hidden(pick_at), pick_shown(pick_at)); u64 y = MENU_ROW + 1;
    if (!ink_word(menu_help * 8, (MENU_ROW - 1) * 19, head, menu_help_wide * 8)) {
        put_at(menu_help, MENU_ROW - 1, head, menu_help_wide, 0); y--;
    }
    say_wrapped(menu_help, y + 1, b, menu_help_wide, end); give(b);
}
// menu_draw: rows, explanation, the search, and the line with the keys.
void menu_draw()
{
    if (!pick_count) pick_at = 0; else if (pick_at >= pick_count) pick_at = pick_count - 1;
    menu_each = 1; if (pick_count * 2 <= menu_lines()) menu_each = 2;
    u64 seen = menu_lines() / menu_each; if (pick_at < pick_top) pick_top = pick_at;
    if (pick_at >= pick_top + seen) pick_top = pick_at - seen + 1;
    ink_box(menu_from * 8 - 8, MENU_ROW * 19, menu_wide * 8 + 16, menu_lines() * 19, 0);
    for (u64 i = pick_top; i < pick_top + seen && (i < pick_count || !i); i++) menu_row_draw(i);
    menu_help_draw(); u8 t[120]; t[0] = 0; if (place_find[0]) { add(t, (u8 *)"search: "); add(t, place_find); add(t, (u8 *)"_"); }
    else if (place_ext[0]) { add(t, (u8 *)"extension: "); add(t, place_ext); }
    put_at(columns - 44, 3, t, 40, 0); draw_bar(rows - 2, pick_note, BRIGHT); pick_note[0] = 0; u8 *bar_ = (u8 *)"";
    if (menu_tab == TAB_EXTENSIONS && !place_ext[0]) bar_ = (u8 *)" q, e: tab    Tab: page    Enter: on, off    right: its settings, its script, and more    type to find    Esc: back";
    else if (menu_tab == TAB_EXTENSIONS
        || menu_tab == TAB_KEYS) bar_ = (u8 *)" q, e: tab    Tab: page    Enter, left, right: change    Delete: as it came    type to find    Esc: back";
    else bar_ = (u8 *)" q, e: tab    Tab: page    Enter: do it    type to find    Esc: back";
    draw_bar(rows - 1, bar_, NORMAL);
}
enum { MENU_TELLS = 2001 };                                // (no key has this number: the guide opens, menu_told says with what)
u8 menu_told[300];
// menu_tell_page: about a page of the menu: that chapter of the guide, or the group of extensions.
void menu_tell_page(u64 p)
{
    if (menu_group[p] < G_NEEDLE) { add(menu_told, (u8 *)"about:word extensions"); return; }
    add(menu_told, (u8 *)"about:word menu");
}
// menu_tell: about a row, by its hidden word (needle/menu/groups.c): which page of the guide tells about it?
void menu_tell(u8 *h)
{
    u64 i = 0; if (h[0] == 'E' || h[0] == 'G' || h[0] == 'I' || h[0] == 'C') {
        add(menu_told, (u8 *)"about:ext "); add(menu_told, h + 1); return;
    }
    if (h[0] == 'O') { add(menu_told, (u8 *)"about:ext "); add(menu_told, place_ext); return; }
    if (h[0] == 'K' || h[0] == 'S' || h[0] == 'A') i = (u64)h[1] - '0';
    if (i) { add(menu_told, (u8 *)"about:ext "); add(menu_told, ext_called(i)); return; }
    if (h[0] == 'P' && h[1] != '0') { add(menu_told, h + 1); return; }         // (a chapter: that is its page in the guide)
    if (h[0] == 'P') { add(menu_told, (u8 *)"about:word info"); return; }
    if (h[0] == 'L') {
        add(menu_told, (u8 *)"about:word "); u64 n = length(menu_told);
        for (u64 k = 1; h[k] && h[k] != ' ' && n < 90; k++) { menu_told[n] = h[k]; n++; }
        menu_told[n] = 0; return;
    }
    add(menu_told, (u8 *)"about:word menu");
}
// menu_key: wait for a key; meanwhile the lantern glides to its place. The arrow keys, and clicks on another row, are done here.
u64 menu_key()
{
    while (1) {
        u64 busy = light_draw(); u64 k = 0; if (busy) k = key_now(); else k = pointer_wait(0);
        if (!k) continue;
        u64 last = 0; if (pick_count) last = pick_count - 1;
        u64 seen = menu_lines() / menu_each; u64 to = pick_at;
        // The left button tells about it, the right one opens it.
        k = button(k); if (k == P_CLICK || k == P_RIGHT) {
            menu_told[0] = 0; u64 opens = k == P_RIGHT;
            u64 x = pointer_column(); u64 y = pointer_row();
            if (y < 5) for (u64 t = 0; t < TABS; t++) if (x * 8 + 12 >= tab_from[t] && x * 8 <= tab_to[t] + 12) {
                if (!opens) { add(menu_told, (u8 *)"about:word menu"); return MENU_TELLS; }
                menu_tab = t; return P_CLICK;
            }
            if (x < menu_from) for (u64 p = 0; p < menu_words_many; p++) if (y * 19 + 19 >= page_y[p]
                && y * 19 <= page_y[p] + 34) {
                if (!opens) { menu_tell_page(p); return MENU_TELLS; }
                menu_page = p; return P_MOVE;
            }
            if (x < menu_from || y < MENU_ROW || x > menu_from + menu_wide) continue;
            to = pick_top + (y - MENU_ROW) / menu_each; if (to >= pick_count) continue;
            pick_at = to; if (opens) return 13;
            menu_tell(pick_hidden(to)); return MENU_TELLS;
        }
        else if (k == P_DRAG) continue;
        else if (k == UP) { if (to) to--; else to = last; }
        else if (k == DOWN) { to++; if (to > last) to = 0; }
        else if (k == P_UP) { if (to > 3) to = to - 3; else to = 0; }
        else if (k == P_DOWN) { to = to + 3; if (to > last) to = last; }
        else if (k == HOME) to = 0;
        else if (k == END) to = last;
        else return k;
        if (to == pick_at) continue;
        u64 was = pick_at; pick_at = to; if (to < pick_top || to >= pick_top + seen) { menu_draw(); continue; }
        menu_row_draw(was); menu_row_draw(to); menu_help_draw();
    }
}
