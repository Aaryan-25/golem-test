// needle/menu/place.c: Needle's menu: opening it, and its keys
// (It belongs to needle/menu/does.c, which says what all of it is about.)

// ---- The place itself
u8 menu_want[40];                                          // a group or an extension to begin with ("extensions look"); "" = none
// menu_first: the page to begin with: the wanted one.
u64 menu_first()
{
    u64 g = 0; if (menu_tab == TAB_MENU) { g = G_GO; if (place_text) g = G_SAVE; }
    if (menu_tab == TAB_GUIDE) g = G_GUIDE;
    for (u64 k = 0; k < GROUPS; k++) {
        u8 *t = group_name(k); u64 n = 0; while (t[n] && lower(t[n]) == lower(menu_want[n])) n++;
        if (!t[n] && !menu_want[n]) return k;
    }
    u64 i = 0; if (menu_want[0]) i = ext_find(menu_want);
    if (i) { g = group_of(i); if (menu_tab == TAB_EXTENSIONS) copy(place_ext, ext_called(i), length(ext_called(i)) + 1); }
    return g;
}
// menu_enter: Enter on a row. 1 = the menu closes: "line" is what to do now (or the open text is worked on already).
u64 menu_enter(u8 *h, u8 *line)
{
    if (h[0] == 'Z') { check_page(); return 0; }
    if (h[0] == 'N') { ext_do('n', h); return 0; }
    if (h[0] == 'E' || h[0] == 'G') { ext_do(13, h); return 0; }
    if (h[0] == 'I') { ext_page(ext_find(h + 1)); return 0; }
    if (h[0] == 'K' || h[0] == 'S') { set_do(13, h); return 0; }
    if (h[0] == 'O') { u8 e[60]; e[0] = 'E'; e[1] = 0; add(e, place_ext); ext_do(h[1], e); return 0; }
    if (h[0] == 'P' && h[1] == '0') {
        if (line) { copy(line, (u8 *)"info", 5); return 1; }
        say_note((u8 *)"for that one, first leave the text", (u8 *)""); return 0;
    }
    if (h[0] == 'P') {                                     // the guide needs the whole screen, so the menu closes first
        if (line) { copy(line, (u8 *)"guide ", 7); add(line, h + 1); if (h[1] == 's') line[5] = 0; return 1; }
        light_close(); pick_end(); guide(h + 1, 0); return 1;
    }
    if (h[0] == 'A') { light_close(); pick_end(); live_call((u64)h[1] - '0', WHEN_ACTION, (u64)h[2] - '0', 0); return 1; }
    if (h[0] == 'C' && !line) {                            // a command works on the open text
        light_close(); pick_end(); cursor_shown(1); run_on_text(h + 1, (u8 *)"");
        live_go_to(go_name, go_line); wait_key();
        return 1;
    }
    u8 words[200]; words[0] = 0; if (h[0] == 'C') {
        ask_text((u8 *)"Words behind its name (or just Enter): ", words, 190); if (asked_esc) return 0;
        copy(line, h + 1, length(h)); add(line, (u8 *)" "); add(line, words); return 1;
    }
    if (h[0] != 'L' || !line) return 0;
    u64 q = 1; while (h[q] && h[q] != '?') q++;
    if (h[q] && !ask_text(h + q + 1, words, 190)) return 0;
    copy(line, h + 1, q - 1); line[q - 1] = 0; add(line, words); return 1;
}
// open_tabs: the menu. tab: which one is open first. line: on the command screen, a line to do afterwards comes back in it (then
// the answer is 1); 0 = a text is open.
u64 open_tabs(u64 tab, u8 *line)
{
    menu_tab = tab; place_find[0] = 0; place_ext[0] = 0; place_text = line == 0; if (!live_on) heads_read();
    if (!pick_begin()) return 0;
    pick_at = 0; pick_top = 0; u8 h[256]; u64 went = 0; u64 new_page = 1; u64 kept_row = 0;
    menu_pages(menu_first()); menu_want[0] = 0; light_begin(); pick_drawn = 0;
    while (1) {
        // (an order may have used the screen, or the list. pick_drawn is 0 then)
        if (!pick_rows && !pick_begin()) break;
        cursor_shown(0); menu_fill(); if (!pick_drawn) { clear(); light_anew(); new_page = 1; }
        if (new_page) light_words();
        new_page = 0; pick_drawn = 1; menu_draw(); u64 k = menu_key(); cursor_shown(1); u64 n = length(place_find);
        h[0] = 0; h[1] = 0; if (pick_count) copy(h, pick_hidden(pick_at), 256);
        u64 g = 0; if (menu_words_many) g = menu_group[menu_page];
        if (k == ESC) {
            if (play_over()) break;
            if (n) { place_find[0] = 0; continue; }
            if (place_ext[0]) { place_ext[0] = 0; pick_at = kept_row; continue; }
            break;
        }
        // the left button: the guide tells about it, and then the menu is back as it was. A command chosen there is done now.
        if (k == MENU_TELLS) {
            u64 stood = pick_at; u64 top_ = pick_top; light_close(); pick_end(); cursor_shown(1);
            went = guide(menu_told, line);
            if (went) break;
            light_begin(); pick_drawn = 0; pick_at = stood; pick_top = top_; new_page = 1; continue;
        }
        // another tab, or another page
        if (!n && (k == 'q' || k == 'e' || k == P_CLICK)) {
            if (k == 'e') menu_tab = (menu_tab + 1) % TABS;
            if (k == 'q') menu_tab = (menu_tab + TABS - 1) % TABS;
            if (menu_tab == TAB_GUIDE) g = G_GUIDE;
            if (menu_tab == TAB_MENU && !place_text) g = G_GO;
            place_ext[0] = 0; pick_at = 0; pick_top = 0; menu_pages(g); new_page = 1; continue;
        }
        if ((k == 9 || k == PAGE_DOWN || k == PAGE_UP || k == P_MOVE) && menu_words_many) {
            if (k == PAGE_UP) menu_page = (menu_page + menu_words_many - 1) % menu_words_many;
            else if (k != P_MOVE) menu_page = (menu_page + 1) % menu_words_many;
            place_find[0] = 0; place_ext[0] = 0; pick_at = 0; pick_top = 0; new_page = 1; continue;
        }
        if (k == 8) { if (n) place_find[n - 1] = 0; else { place_ext[0] = 0; pick_at = kept_row; } continue; }
        // right on an extension: its own page
        if (k == RIGHT && !place_ext[0] && h[0] == 'E') {
            kept_row = pick_at; copy(place_ext, h + 1, length(h)); place_find[0] = 0; pick_at = 0;
            pick_top = 0; continue;
        }
        if (k == LEFT && place_ext[0] && h[0] != 'S') { place_ext[0] = 0; pick_at = kept_row; continue; }
        if (k == RIGHT || k == '+') { if (h[0] == 'S') set_do('+', h); else if (h[0] != 'K') k = 13; }
        if ((k == LEFT || k == '-') && h[0] == 'S') { set_do('-', h); continue; }
        if (k == DELETE && (h[0] == 'S' || h[0] == 'K')) { set_do(k, h); continue; }
        if (k == 13) { if (menu_enter(h, line)) { went = 1; break; } continue; }
        if (k >= 32 && k < 127 && n < 40 && (k != 32 || n)) {
            place_find[n] = (u8)k; place_find[n + 1] = 0; place_ext[0] = 0; pick_at = 0; pick_top = 0;
        }
    }
    if (!went && line) line[0] = 0;
    light_close(); if (pick_rows) pick_end();
    cursor_shown(1); return went;
}
// menu_open: Needle's menu, as Ctrl+E opens it: on the tab you chose in its settings. 1 = a command was chosen, it's in "line".
u64 menu_open(u8 *line)
{
    heads_read(); u64 t = TAB_MENU; u8 *o = needle_set((u8 *)"opens"); if (o[0] == 'e' || o[0] == 's') t = TAB_EXTENSIONS;
    if (o[0] == 'i') t = TAB_GUIDE;
    return open_tabs(t, line);
}
