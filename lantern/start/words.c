// lantern/start/words.c: every text on the screen, and when it's written
// (It goes on in lantern/start/clock.c, lantern/start/pages.c, lantern/start/news.c, lantern/start/draw.c, lantern/start/close.c, lantern/start/act.c, lantern/start/type.c, lantern/start/point.c, lantern/start/start.c.)
//
// The start of Lantern, the keys, and the lines of text at the bottom
//
// Lantern draws about 30 pictures a second while something moves. After a while without a key (a setting) it lets the sand come
// to rest, and then it only waits, so the processor rests too.

u64 still;                                                 // pictures since the last key
enum { ROOM_PANEL = 88, ROOM_LINE = 96, ROOM_NET = 112, ROOM_SEEN = 120, ROOM_EYE = 128, ROOM_FROM = 136, ROOM_TOP = 168,
    // ROOM_TAB: the tab in SETTINGS; ROOM_ANSWER: 1 = what Golem shows next is an answer, not a page
    ROOM_ALERT = 176, ROOM_KEYS = 248, ROOM_ANSWER = 256, ROOM_TAB = 264,
    // ROOM_DOES: a fingerprint of what the word you were on does
    ROOM_DOES = 272 };
// which lines stand at the right: the page WI-FI has its own (lantern/pages/air.c)
// set_page: which lines stand at the right on a page that isn't SETTINGS: those of WI-FI (3), BLUETOOTH (4), or the saves (5).
u64 set_page() { if (panel == PANEL_BLUE) return 4; if (panel == PANEL_SAVES) return 5; return 3; }
// pages_: how many pages stand in the column now.
u64 pages_()
{
    if (panel == PANEL_PAGE || panel == PANEL_AIR || panel == PANEL_BLUE || panel == PANEL_SAVES) return 1;
    return tab_pages(set_tab);
}
u8 place_word[24];
// page_of: the title of the page that is open.
u8 *page_of(u64 p)
{
    if (panel == PANEL_PAGE) return read_title;
    if (panel == PANEL_AIR) return (u8 *)"WI-FI";
    if (panel == PANEL_BLUE) return (u8 *)"BLUETOOTH";
    if (panel == PANEL_SAVES) return (u8 *)"SAVES";
    place_name(place_word, tab_place(set_tab, p)); return place_word;
}
u64 from_panel, from_menu, from_on, from_line;              // where you were when a page came, so Esc brings you back there

// panel_draw: the lines of the page that is open (SETTINGS has its own: lantern/sets/board.c). The one you're on is turned round.
// set_cut: its value didn't fit, so it stands in the line below too.
// panel_top: the first line you see. A long list (a hundred saves) scrolls, and never runs into the empty lines of the screen.
u64 set_cut; u64 panel_top;
u64 panel_shown;                                           // so many lines it had the last time
void panel_draw()
{
    if (panel == PANEL_SETTINGS) { board_draw(); return; }
    u64 wide = right_wide(); u64 x = right_col; u64 y = 1; keep_none(0); keep_set(1, x, y, wide, right_lines());
    if (panel == PANEL_PAGE) { page_draw(); return; }
    // where the values begin: at 30, but on a narrow screen right behind the longest name
    u64 p = set_page(); u64 n = set_count(p); u64 at_ = 0; u64 most = 0;
    for (u64 i = 0; i < n; i++) {
        set_row(p, i);
        if (length(set_name) + 4 > at_) at_ = length(set_name) + 4;
        if (length(set_value) > most) most = length(set_value);
    }
    if (at_ < 30 && 30 + most <= wide) at_ = 30;
    u64 high = right_lines(); if (line_on < panel_top) panel_top = line_on;
    if (line_on >= panel_top + high) panel_top = line_on + 1 - high;
    if (panel_top && panel_top + high > n) { panel_top = 0; if (n > high) panel_top = n - high; }
    for (u64 i = panel_top; i < n && i < panel_top + high; i++) {
        set_row(p, i); u8 t[400]; t[0] = 0; add(t, (u8 *)"  "); add(t, set_name); while (length(t) < at_) add(t, (u8 *)" ");
        add(t, set_value);
        if (i == line_on) set_cut = length(t) > wide;
        u64 c = ink_plain();
        if (i == line_on) {
            c = TURNED;
        }
        put_at(x, y + i - panel_top, t, wide, c);
    }
    // (the list got shorter: nothing of the longer one stays)
    for (u64 i = n; i < panel_shown && i < high; i++) put_at(x, y + i, (u8 *)"", wide, ink_plain());
    panel_shown = n;
}
// explain: the explanation, under the word you're on; and the look at it, at the right. says_cut: it's longer than the place
// under the word; then the whole of it stands in the line at the bottom (say_all).
u64 says_cut;
u64 sure; u8 sure_does[80];  // you chose to switch off, restart, or delete a room's settings: are you sure?
void explain()
{
    u64 col = col_of(word_x(on)); u64 row = text_row(word_y(on) + 28); u64 end = columns - 3;
    if (peek_on) end = right_col - 2; else if (picture_size) end = col_of(picture_left);
    if (end < col + 24) end = col + 24;
    u8 *t = row_says;
    if (sure) {
        t = (u8 *)"Switch the laptop off?   y: yes     n: no";
        if (sure_does[0] == 'r') t = (u8 *)"Restart the laptop?   y: yes     n: no";
        if (sure_does[0] == '@') t = (u8 *)"Delete this room, and its last moment? Its disk stays.   y: yes     n: no";
    }
    // (while the spider is there, the texts step aside)
    says_cut = 0; if (!menu_items || spider) { keep_none(0); if (spider) keep_none(1); return; }
    // no bigger than the text: around it is the lit wall
    u64 w = length(t) + 1; u64 lines = 1; if (w > end - col) { w = end - col; lines = lines_of(t, w); }
    // down to the next word
    u64 under = bar_row - 1;
    if (on + 1 < menu_items) under = text_row(word_y(on + 1));
    u64 free = 2;
    if (under > row + 2) free = under - row;
    says_cut = lines > free; if (says_cut) lines = free;
    // first take away what stood at the right: the explanation may reach over there, and would lose its end
    if (!peek_on || keep_col[1] != right_col) keep_none(1);
    keep_set(0, col, row, w, lines); keep_text(0, t, ink_bright()); if (!peek_on) return;
    keep_set(1, right_col, 1, right_wide(), right_lines()); keep_text(1, peek, BRIGHT);
}
// THE BOX above the bar: the list of what fits while you type. (What it does, and its answer, stand beside the bar:
// lantern/box/answer.c.)
// box_wide: how wide that list is, in letters.
u64 box_wide() { return BAR_WIDE; }                        // as wide as the text box under it
// box_lines: how many lines the box above the bar needs now.
u64 box_lines() { if (searching && find_size) return tip_rows(); return 0; }
// box_size: make its place as big as it has to be.
void box_size()
{
    u64 n = box_lines(); if (panel || asleep) n = 0;
    if (n == keep_lines[2] * (keep_wide[2] != 0)) return;
    keep_none(2); if (n) keep_set(2, bar_x(), bar_row - 1 - n, box_wide(), n);
}
// box_draw: draw the rows you see of that list.
void box_draw()
{
    if (!keep_wide[2]) return;
    tip_window(); for (u64 i = 0; i < tip_rows(); i++) {
        u64 r = tip_top + i; u8 t[300]; t[0] = 0; add(t, tip(r, TIP_FILL));
        while (length(t) < 22) add(t, (u8 *)" ");
        if (t[21] != ' ') add(t, (u8 *)"  ");              // (a long name: a gap behind it)
        add(t, tip(r, TIP_SAYS)); u64 c = BRIGHT;
        if (r == tip_on) c = TURNED;
        put_at(keep_col[2], keep_row[2] + i, t, keep_wide[2], c);
    }
}
// THE LINE OF KEYS under the menu goes away when you've used some keys (keys_known, a setting): then you know them. Esc brings it
// back, whenever you want to see it again.
u64 keys_seen;
// news_words: what Golem left for us ("auto 22:13: a new task: 2026-12-24_zd-wifi.txt"), as a person would say it ("22:13   a new
// task: wifi"). Nothing new = no words at all.
void news_words(u8 *to, u8 *t)
{
    to[0] = 0; if (!t[0] || has(t, (u8 *)"nothing new")) return;
    if (!starts(t, (u8 *)"auto ")) { put_text(to, t, 190); return; }
    put_text(to, t + 5, 5); add(to, (u8 *)"   "); t = t + 10; while (*t == ':' || *t == ' ') t++;
    if (!starts(t, (u8 *)"a new task: ")) { put_text(to + length(to), t, 150); return; }
    add(to, (u8 *)"a new task: "); t = t + 12; u8 *name = t;  // the name without its date, its order letters, and ".txt"
    for (u64 i = 0; t[i]; i++) if (t[i] == '_') { name = t + i + 1; break; }
    for (u64 i = 0; name[i]; i++) if (name[i] == '-') { name = name + i + 1; break; }
    u64 n = 0; while (name[n] && name[n] != '.') n++; put_text(to + length(to), name, n);
}
// bar_wrong: the word in front is no command, and nothing fits: Enter would do nothing.
u64 bar_wrong() { u8 w[64]; first_word(find, w); return find_size && !tip_count && !cmd_find(w); }
u8 spider_why[200];  // the whole reason why the spider came: at rest it stands in the lowest line, until a key
// say_all: write every text that belongs to what is open now. Called after each change: nothing here remembers what stood there
// before.
void say_all()
{
    pointer_hide(); if (panel != PANEL_SETTINGS) keep_none(6);
    // Eye's page has its own words.
    if (panel == PANEL_EYE) { eye_words(); return; }
    // At rest there are no words.
    if (asleep) {
        keep_none(0); keep_none(1); side_size(); say(bar_row, (u8 *)"", BRIGHT);
        say(rows - 2, (u8 *)"", ink_plain()); say(rows - 1, spider_why, ink_plain());      // (only why the spider came)
        return;
    }
    // The lowest line: a trouble, else something new from Golem, else the keys that work now.
    u8 note[200]; news_words(note, desk + DESK_NOTE);
    u8 *keys_ = (u8 *)"up, down: choose     Enter: open     or just type a command";
    if (menu_now) keys_ = (u8 *)"up, down: choose     Enter: do it     or just type     Esc: back";
    if (keys_seen > keys_known) keys_ = (u8 *)"";
    if (searching) keys_ = (u8 *)"up, down: choose     Tab: fill it in     Enter: do it     Esc: close";
    if (searching && !find_size) keys_ = (u8 *)"up: older lines     Esc: close";
    if (answer_on && page_last()) {
        keys_ = (u8 *)"Page up, Page down: the answer     Esc: it goes";
        if (searching) keys_ = (u8 *)"up, down: choose     Tab: fill it in     Enter: do it     Page up, down: the answer     Esc: close";
        if (searching && !find_size) keys_ = (u8 *)"up: older lines     Enter: the answer on a whole page     Esc: close";
    }
    box_size(); side_size();
    // A page is open at the right.
    if (panel == PANEL_PAGE) {
        u8 t[100]; page_where(t); panel_draw(); say(rows - 2, t, BRIGHT);
        keys_ = (u8 *)"up, down: read on     Esc: back";
        if (!page_last()) keys_ = (u8 *)"Esc: back";
        if (read_asks) keys_ = (u8 *)"up, down: read it";
    }
    else if (panel == PANEL_SETTINGS) {
        panel_draw(); u8 s[260]; s[0] = 0; if (!board_help() && board_rows()) set_piece(s, board_set(), 5);
        say(rows - 2, s, ink_bright());
        keys_ = (u8 *)"q, e: tab     up, down: choose     left, right: change     Delete: as it came     type to find     Esc: back";
    }
    else if (panel) {
        panel_draw(); set_row(set_page(), line_on); u8 s[400]; s[0] = 0;
        if (set_cut) {
            add(s, set_value); add(s, (u8 *)"     ");
        }
        put_text(s + length(s), set_says, 190); say(rows - 2, s, ink_bright());
        keys_ = (u8 *)"up, down: choose     Enter: do it     Esc: back";
    }
    // No page: the menu. Here is the explanation of the chosen word, the box and the bar.
    else {
        u64 free_ = 0; menu_row(menu_now, on);
        if (picture_missing) say(rows - 2,
            (u8 *)"your picture isn't there, or not a plain BMP (lantern\\picture.bmp), so here is the eye", ink_bright());
        else if (pig_missing) say(rows - 2, (u8 *)"the pig isn't on this disk yet (lantern\\pig.bin), so here is the eye",
            ink_bright());
        else if (searching && bar_wrong()) say(rows - 2, (u8 *)"no such command, and nothing with that name", ink_bright());
        else free_ = 1;
        explain();
        if (free_ && says_cut) say(rows - 2, row_says, ink_bright());
        else if (free_) say(rows - 2, (u8 *)"", ink_plain());
        box_draw(); side_draw(); bar_text();
        if (sure) keys_ = (u8 *)"y: yes     n: no";
    }
    if (trouble[0]) say(rows - 1, trouble, ink_plain());
    else if (note[0]) say(rows - 1, note, ink_plain()); else say(rows - 1, keys_, ink_plain());
}
