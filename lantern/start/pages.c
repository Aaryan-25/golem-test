// lantern/start/pages.c: going from one menu or page to another
// (It belongs to lantern/start/words.c, which says what all of it is about.)

// menu_form: let the sand take the shape of the menu and its picture.
void menu_form()
{
    peek_on = peek_make(); eye_clock = 0; eye_open_ = 256; face_leaves(); menu_place(); menu_dots(mark_now());
    picture_dots(); form(); say_all();
}
// open_menu: another menu: its words are made of the sand of the old ones.
void open_menu(u64 m, u64 at_)
{
    if (panel) { panel = 0; wipe(); }      // the lines of the settings go
    menu_now = m; on = at_; eye_part = 0; marks_clock = 0; menu_form();
}
// go_to: another word of the same menu. Only the words move. But if a text comes in place of the picture, or the other way round,
// all sand does. The same when the other word has another face.
void go_to(u64 at_)
{
    on = at_; if (face_here() != look_picture) { flight_soft = 1; marks_clock = 5000; menu_form(); return; }
    u64 was = peek_on; peek_on = peek_make();
    if (gaze_on) { if (was != peek_on) keep_none(1); }     // the eye stays, whatever stands beside it
    else if (was != peek_on) { flight_soft = 1; marks_clock = 5000; menu_form(); return; }
    words_move(mark_now()); say_all();
}
// open_panel: open a page at the right: settings, info, a text, Wi-Fi or the eye.
void open_panel(u64 which, u64 p)
{
    if (which != PANEL_PAGE) answer_off(); answer_on = 0; answer_left = 0;      // (as a page the same text gets another place)
    u64 was = panel == which; if (!panel) menu_now = 0;
    spider_gone(); panel = which; on = p; line_on = 0; picture_missing = 0; eye_part = 0;
    peek_on = 0; menu_place();
    if (which == PANEL_PAGE) page_count();
    wipe(); if (was) words_move(mark_now()); else { menu_dots(mark_now()); form(); }
    say_all();
}
// open_board: SETTINGS, at this tab, page and row.   open_setting: at the row with this key.
void open_board(u64 tab, u64 p, u64 l)
{
    // (there may be new rooms, and from any tab you can go on to ROOMS)
    look_keep(); if (panel != PANEL_SETTINGS) { sets_build(); golem_read(); }
    set_tab = tab; if (p >= tab_pages(tab)) p = 0;
    open_panel(PANEL_SETTINGS, p); board_look(); if (l < board_rows()) line_on = l; say_all();
}
// open_setting: SETTINGS, on the row with this key. There's none: the first page.
void open_setting(u8 *key_)
{
    u64 i = set_find(key_); if (i == sets_many) { open_board(0, 0, 0); return; }
    u64 p = set_place[i]; u64 t = place_tab(p); u64 n = 0; while (tab_place(t, n) != p && n < PLACES_MOST) n++;
    open_board(t, n, i - place_first[p]);
}
// board_go: another page of the same tab, at row l. Only the words move, as in the menu.
void board_go(u64 p, u64 l)
{
    on = p; line_on = 0; menu_place(); board_look(); if (l < board_rows()) line_on = l; words_move(mark_now()); say_all();
}
// board_step: up or down one row. After the last row comes the next page, and before the first one the page before.
void board_step(u64 down_)
{
    u64 n = tab_pages(set_tab); if (!n) return;
    if (down_) { if (line_on + 1 < board_rows()) line_on++; else { board_go((on + 1) % n, 0); return; } }
    else if (line_on) line_on--;
    else { u64 p = (on + n - 1) % n; board_go(p, place_rows(tab_place(set_tab, p)) - 1); return; }
    say_all();
}
// open_home: back to the menu that has the word with this behind it (SETTINGS stands under SYSTEM), and onto that word.
// There's none: the first menu.
void open_home(u8 *does)
{
    for (u64 m = 0; menu_row(m, 0); m++) for (u64 i = 0; menu_row(m, i); i++) if (same(row_does, does)) {
        open_menu(m, i);
        return;
    }
    open_menu(0, 0);
}
// open_page: what a command showed. Its big word gathers quickly, and the text is there at once.
void open_page()
{
    if (panel != PANEL_PAGE) { from_panel = panel; from_menu = menu_now; from_on = on; from_line = line_on; flight_soft = 1; }
    asleep = 0; lamp_on = look_lamp; still = 0; open_panel(PANEL_PAGE, 0);
    if (read_asks && page_last()) { page_go(read_count); say_all(); }      // a question stands at the end
}
// close_page: back to where you were.
void close_page()
{
    if (from_panel == PANEL_SETTINGS) {
        open_board(set_tab, from_on, from_line);
        return;
    }
    if (from_panel || !menu_row(from_menu, from_on)) { from_menu = 0; from_on = 0; }
    open_menu(from_menu, from_on);
}
// open_eye: where is my eye.
void open_eye()
{
    wipe(); say(rows - 2, (u8 *)"reading all scripts, to see what hangs on what ...", BRIGHT);
    if (!eye_look()) {
        panel = 0; trouble[0] = 0; add(trouble, (u8 *)"the scripts can't be read"); open_menu(0, 0);
        return;
    }
    if (eye_on >= eye_count) eye_on = 0;
    answer_off(); for (u64 i = 0; i < PLACES; i++) keep_wide[i] = 0; panel = PANEL_EYE;
    menu_now = 0; on = 0; wipe(); eye_place(); eye_part = 1; eye_open_ = 256; eye_clock = 0;
    look_x = 0; look_y = 0;
    if (form_start()) {
        eye_dots(grains * 78 / 100); shadow_words(); fill_grid(wall); form();
    }
    say_all();
}
// lamp_to: where the lamp wants to be.
// While you point, the pointer IS the lantern: the diamond leaves its word, and the light and all shadows go where it goes. Leave
// it alone, and it flies back.
// lamp_to_x: where the lamp wants to be, from left to right.
u64 lamp_to_x()
{
    if (pointer_here() && panel != PANEL_EYE) return (pointer_x / pair - left_) / 2;
    if (panel == PANEL_EYE) return wide_ + 100;
    return word_x(on) - 24;
}
// lamp_to_y: how high the lamp should go: to the pointer if you use it, else to the chosen word.
u64 lamp_to_y()
{
    if (pointer_here() && panel != PANEL_EYE) return pointer_y / pair / 2;
    if (panel == PANEL_EYE) return 0;
    return word_y(on) + 14;
}
