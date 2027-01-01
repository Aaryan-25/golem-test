// needle/menu/board.c: how Needle's menu looks: tabs on top, pages at the left in the light of the lantern, rows in the middle, and at
// the right what the row means. (The drawing: notes/audit-25dec, 3. It's the same design as SETTINGS in Lantern.)
//
// The light, the shadows and the big words are a picture at the left. The rows and explanations are the firmware's text. The
// picture lies only where no text is, so neither has to know about the other.

enum { TAB_MENU = 0, TAB_EXTENSIONS = 1, TAB_KEYS = 2, TAB_GUIDE = 3, TABS = 4, MENU_ROW = 9 };
u64 menu_tab, menu_page;                                   // which tab, and which of its pages (a group: needle/menu/groups.c)
u8 menu_words[320]; u64 menu_words_many;                   // the pages that stand at the left: 20 letters for the name of each
u64 menu_group[16];                                        // ... and which group each of them is
u64 menu_from, menu_wide, menu_help, menu_help_wide;  // in letters: the rows, and the explanation (a width of 0: there's none)
u64 light_there;                                           // 1 = there is a picture
u64 lamp_to_x, lamp_to_y;                                  // where the lantern belongs now (in cells)
u64 tab_from[4]; u64 tab_to[4]; u64 page_y[16];  // where each tab and page stands, in dots, for its line and the pointer
// menu_tab_name: the word of a tab.
u8 *menu_tab_name(u64 t)
{
    if (t == 0) return (u8 *)"DO";
    if (t == 1) return (u8 *)"EXTENSIONS";
    if (t == 2) return (u8 *)"KEYS";
    return (u8 *)"GUIDE";
}

// light_begin: get everything ready. If this PC has no picture we can draw, the rows are there all the same.
void light_begin()
{
    menu_from = 53; if (columns < 150) menu_from = 38;
    menu_help_wide = 0; menu_wide = columns - 3 - menu_from;
    if (columns >= 150) { menu_help_wide = 40; menu_help = columns - 44; menu_wide = menu_help - 5 - menu_from; }
    light_there = 0; paper = 0; pair = 1; ink_start(); if (!pixels_start()) return;
    set_shades(); sums_start(); new_x = (u64 *)take(LAMP_DOTS * 8);
    new_y = (u64 *)take(LAMP_DOTS * 8); new_word = take(LAMP_DOTS);
    // (the light ends before the rows begin, softly. No line of typing lies on this floor)
    light_end = (menu_from * 8 - 14) / pair / 2; light_soft = light_end / 3; slot_x = 0; slot_end = 0; slot_y = 0; lamp_on = 1;
    look_rim = 1; light_far = 330; lamp_x = 0; lamp_y = 0; if (new_x && new_y && new_word) light_there = shadow_start();
}
// light_close: give all the memory back.
void light_close()
{
    give((u8 *)to_pixels); give(cells); give(shown); give(wall); give(solid); give(darkness); give((u8 *)word_cell);
    give((u8 *)new_x); give((u8 *)new_y); give(new_word); to_pixels = 0; cells = 0; shown = 0; wall = 0; solid = 0; darkness = 0;
    word_cell = 0; new_x = 0; new_y = 0; new_word = 0; light_there = 0; ink_end();
}
// light_anew: the screen was just emptied: so nothing of the picture is on it any more. (The text beside it stays untouched,
// because there our picture is black too.)
void light_anew() { if (light_there) fill(shown, 0, fine_wide * fine_high); }
// light_words: the words have changed (another tab, another page): lay them out. The page you're on is bigger, and the lantern
// belongs beside it.
void light_words()
{
    if (!light_there) return;
    new_count = 0; u64 x = 122; if (menu_from < 50) x = 76;
    u64 at_ = x; for (u64 t = 0; t < TABS; t++) {
        tab_from[t] = at_; tab_to[t] = word_add(menu_tab_name(t), at_, 52, 25, 100 + t); at_ = tab_to[t] + 34;
    }
    // The pages: as far apart as there's room for, down to the floor.
    u64 n = menu_words_many; if (!n) n = 1;
    u64 step = (floor_line - 150 - 40) / n; if (step > 42) step = 42;
    u64 big = 25; if (step < 30) big = step * 3 / 4;
    u64 y = 150; for (u64 i = 0; i < menu_words_many; i++) {
        page_y[i] = y; if (i != menu_page) { word_add(menu_words + i * 20, x, y, big, i); y = y + step; continue; }
        word_add(menu_words + i * 20, x, y + 4, big * 8 / 5, i); lamp_to_x = (x - 48) / 2; lamp_to_y = (y + 4 + big * 4 / 5) / 2;
        y = y + step * 5 / 3;
    }
    if (!menu_words_many) { lamp_to_x = (x - 48) / 2; lamp_to_y = 170 / 2; }
    if (!lamp_x) { lamp_x = lamp_to_x * 16; lamp_y = lamp_to_y * 16; }
    shadow_words();
}
// light_draw: one picture. The lantern glides a bit towards its place, and all shadows with it. 1 = it isn't there yet.
u64 light_draw()
{
    if (!light_there) return 0;
    u64 busy = wall_draw(lamp_to_x, lamp_to_y, 16, 256, fine_high); wall_copy();
    // A word you aren't on is a dark shape, and only its edge catches light.
    for (u64 i = 0; i < new_count; i++) {
        u64 x = new_x[i] >> 4; u64 y = new_y[i] >> 4; u64 w = new_word[i];
        ink = 0; if (w == menu_page || w == 100 + menu_tab || is_edge(x, y)) ink = 255;
        dot(x, y);
    }
    ink = 255; for (u64 y = 0; y < 4; y++) for (u64 x = tab_from[menu_tab]; x < tab_to[menu_tab]; x++) dot(x, 82 + y);
    // the diamond: a bright middle, a thin dark ring, a bright rim
    u64 cx = lamp_x / 8; u64 cy = lamp_y / 8;
    for (u64 b = 0; b < 31; b++) for (u64 a = 0; a < 31; a++) {
        u64 d = size_(a - 15) + size_(b - 15);
        if (d < 15 && d != 10 && d != 11 && cx + a > 15 && cy + b > 15) dot(cx + a - 15, cy + b - 15);
    }
    show_cells(); return busy || lamp_x != lamp_to_x * 16 || lamp_y != lamp_to_y * 16;
}

// ---- Text to read, where the rows are
// say_wrapped: a text in lines of at most so many letters, broken at the spaces. It begins at this line and goes to "end" at
// most.
// Lines that are there already (after a new line) stay. The answer is the line after it.
u64 say_wrapped(u64 column, u64 row_, u8 *t, u64 wide_, u64 end)
{
    while (*t && row_ < end) {
        u64 n = 0; u64 cut = 0; while (t[n] && t[n] != '\n' && n < wide_) { if (t[n] == ' ') cut = n; n++; }
        if (t[n] && t[n] != '\n' && t[n] != ' ' && cut) n = cut;
        u8 b[300]; if (n > 290) n = 290;
        copy(b, t, n); b[n] = 0; put_at(column, row_, b, wide_, 0); row_++; t = t + n;
        while (*t == ' ') t++;
        if (*t == '\n') t++;
    }
    return row_;
}
// text_read: show a longer text in place of the rows and the explanation, and let it be scrolled, until a key means something
// else. head: its big word.
void text_read(u8 *head, u8 *t)
{
    u64 wide_ = columns - 3 - menu_from; u64 lines = rows - 4 - MENU_ROW; u64 top_ = 0; u64 many = 0;
    while (*t == '\n') t++;
    for (u64 i = 0; t[i]; i++) many = many + (t[i] == '\n');
    ink_box(menu_from * 8 - 8, (MENU_ROW - 1) * 19, (columns - menu_from) * 8, (rows - 2 - MENU_ROW) * 19, 0);
    ink_box(menu_from * 8 - 8, (MENU_ROW - 1) * 19, (columns - menu_from) * 8, 19, 0); u64 first = MENU_ROW;
    if (ink_word(menu_from * 8, (MENU_ROW - 1) * 19, head, wide_ * 8)) { first = MENU_ROW + 2; lines = lines - 2; }
    draw_bar(rows - 1, (u8 *)" up, down: scroll     Esc: back", NORMAL);
    while (1) {
        u8 *p = t; for (u64 i = 0; i < top_ && *p; i++) { while (*p && *p != '\n') p++; if (*p) p++; }
        for (u64 y = 0; y < lines; y++) {
            u8 b[300]; u64 n = 0; while (p[n] && p[n] != '\n' && n < 290) { b[n] = p[n]; n++; }
            b[n] = 0; put_at(menu_from, first + y, b, wide_, 0); p = p + n; while (*p && *p != '\n') p++;
            if (*p) p++;
        }
        u64 k = pointer_wait(0); u64 most = 0; if (many > lines) most = many - lines;
        if (k == DOWN || k == P_DOWN) top_ = top_ + 1; else if (k == PAGE_DOWN) top_ = top_ + lines;
        else if (k == UP || k == P_UP) {
            if (top_) top_--;
        } else if (k == PAGE_UP) {
            if (top_ > lines) top_ = top_ - lines; else top_ = 0;
        }
        else return;
        if (top_ > most) top_ = most;
    }
}
// read_begin: collect what a piece of code shows (it thinks it writes on the screen), and then show it here.
void read_begin() { reading = 1; page_begin(); }
// read_show: show what was collected.
void read_show(u8 *head)
{
    u8 *t = page_text; u64 n = page_length; page_text = 0; page_on = 0; reading = 0; if (!t) return;
    if (n >= RECORD_SIZE) n = RECORD_SIZE - 1;
    t[n] = 0; text_read(head, t); give(t);
}
