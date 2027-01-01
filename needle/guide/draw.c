// needle/guide/draw.c: the guide on the screen: how it looks
// (It belongs to needle/guide/words.c, which says what all of it is about.)
//
// At the left the headlines of the page, at the right its text. A link has a thin line under it, and the one you stand on is
// black on white. Headlines and strong words are drawn one dot thicker, because there's only one white.

u64 gd_side, gd_side_wide, gd_from, gd_high;  // in letters: the left part, where the text begins; and how many rows fit
enum { GD_TOP = 5 };                                       // the first line of both parts
u64 gd_top, gd_row, gd_col;                                // the first row on the screen; and where you stand
u64 gd_side_top;                                           // the first headline that is shown at the left
// gd_place_all: work out where everything stands. A narrow screen has no left part.
void gd_place_all()
{
    gd_side = 2; gd_side_wide = 0; gd_from = 2; if (columns >= 100) { gd_side_wide = 26; gd_from = 33; }
    if (columns >= 150) { gd_side_wide = 36; gd_from = 43; }
    gd_text_wide = columns - gd_from - 3; if (gd_text_wide > 118) gd_text_wide = 118;
    gd_high = rows - 3 - GD_TOP;
}
// gd_thick: make so many letters one dot thicker.
void gd_thick(u64 column, u64 row_, u64 letters)
{
    if (!ink_pic || !letters) return;
    ink_order(1, column * 8, row_ * 19, letters * 8, 19); u64 w = letters * 8;
    for (u64 y = 0; y < 19; y++) for (u64 x = w - 1; x > 0; x--)
        if (ink_dots[(y * w + x - 1) * 4 + 1] > 80) put32((u64)ink_dots + (y * w + x) * 4, 0xffffff);
    ink_order(2, column * 8, row_ * 19, letters * 8, 19);
}
// gd_link_at: the link at this place: its number + 1. 0 = there is none.
u64 gd_link_at(u64 r, u64 c)
{
    for (u64 i = 0; i < gd_links_many; i++) {
        u64 *l = gd_links + i * 4; if (l[0] == r && c >= l[1] && c < l[2]) return i + 1;
    }
    return 0;
}
// gd_draw_row: one row of the text, on its line of the screen.
void gd_draw_row(u64 r)
{
    if (r < gd_top || r >= gd_top + gd_high) return;
    u64 y = GD_TOP + r - gd_top; u8 b[140]; b[0] = 0;
    if (r >= gd_many) { put_at(gd_from, y, b, gd_text_wide, 0); return; }
    copy(b, gd_letter(r), GD_WIDE); b[gd_text_wide] = 0; put_at(gd_from, y, b, gd_text_wide, 0); u8 *look = gd_look_at(r);
    u64 i = 0; while (i < gd_text_wide) {                  // pieces that look the same
        u64 n = 1; while (i + n < gd_text_wide && look[i + n] == look[i]) n++;
        if (look[i] == GD_BOLD) gd_thick(gd_from + i, y, n);
        i = i + n;
    }
    // A thin line under each link. The one you stand on is turned around, in all of its rows.
    u64 here_ = gd_link_at(gd_row, gd_col); u64 leads = 0; if (here_) leads = gd_links[(here_ - 1) * 4 + 3];
    for (i = 0; i < gd_links_many; i++) {
        u64 *l = gd_links + i * 4; if (l[0] != r) continue;
        if (leads && l[3] == leads) ink_turn(gd_from + l[1], y, l[2] - l[1]);
        else ink_box((gd_from + l[1]) * 8, y * 19 + 17, (l[2] - l[1]) * 8, 1, 1);
    }
    if (*gd_kind(r)) ink_box(gd_from * 8, y * 19 + 18, gd_text_wide * 8, 1, 1);
}
// gd_head_now: under which headline do you stand? Its number + 1. 0 = above the first one.
u64 gd_head_now()
{
    u64 n = 0; while (n < gd_heads_many && (gd_head_row[n] & 0xffffffff) <= gd_row) n++;
    return n;
}
// gd_draw_side: the headlines, the one you're under in black on white. There may be more than fit: then they move along.
void gd_draw_side()
{
    if (!gd_side_wide) return;
    u64 now = gd_head_now(); u64 at_ = 0; if (now) at_ = now - 1;
    if (at_ < gd_side_top) gd_side_top = at_;
    if (at_ >= gd_side_top + gd_high) gd_side_top = at_ - gd_high + 1;
    for (u64 y = 0; y < gd_high; y++) {
        u64 i = gd_side_top + y; u8 b[90]; b[0] = 0; if (i < gd_heads_many) {
            for (u64 d = gd_head_row[i] >> 32; d > 2; d--) add(b, (u8 *)"  ");
            add(b, gd_heads + i * GD_HEAD_WIDE);
        }
        put_at(gd_side, GD_TOP + y, b, gd_side_wide, now && i == at_ && i < gd_heads_many);
    }
}
// gd_keys_draw: the line at the bottom: which key does what.
void gd_keys_draw()
{
    draw_bar(rows - 1, (u8 *)"", NORMAL); u64 x = 1; x = key_cap(x, (u8 *)"Enter", (u8 *)"follow a link");
    x = key_cap(x, (u8 *)"Tab", (u8 *)"next link"); x = key_cap(x, (u8 *)"Backspace", (u8 *)"the page before");
    x = key_cap(x, (u8 *)"letters", (u8 *)"search"); x = key_cap(x, (u8 *)"left, right", (u8 *)"headline");
    key_cap(x, (u8 *)"Esc", (u8 *)"back");
}
// gd_title_draw: the title in big letters. Those have no : and no comma, so of "3. SETTINGS: every setting" only SETTINGS stands
// there, and the whole title in small letters at the right.
void gd_title_draw()
{
    if (ink_word(28, 8, gd_title, columns * 8 - 60)) return;
    u8 *p = gd_title; while (is_number(*p) || *p == '.' || *p == ' ') p++;
    if (starts(p, (u8 *)"The map: ")) p = p + 9;
    u8 b[80]; u64 n = 0; while (p[n] && p[n] != ':' && p[n] != ',' && p[n] != '?' && p[n] != '(' && n < 70) {
        b[n] = p[n]; if (b[n] == '/' || b[n] == 39) b[n] = ' ';
        n++;
    }
    while (n && b[n - 1] == ' ') n--;
    b[n] = 0; if (!ink_word(28, 8, b, columns * 4)) { put_at(2, 1, gd_title, columns - 5, 0); return; }
    n = length(gd_title); if (n + 2 < columns / 2) put_at(columns - 3 - n, 1, gd_title, n, 0);
}
// gd_draw: all of it.
void gd_draw(u64 fresh)
{
    if (fresh) {
        clear(); gd_title_draw(); ink_box(20, 60, columns * 8 - 40, 1, 1);
        if (gd_side_wide) ink_box((gd_from - 3) * 8, 76, 1, (gd_high + 1) * 19, 1);
        gd_keys_draw();
    }
    for (u64 y = 0; y < gd_high; y++) gd_draw_row(gd_top + y);
    gd_draw_side(); draw_bar(rows - 2, pick_note, BRIGHT); pick_note[0] = 0;
}
// gd_go: stand at this place, and move the page along if it isn't on the screen.
void gd_go(u64 r, u64 c)
{
    if (r >= gd_many) { r = 0; if (gd_many) r = gd_many - 1; }
    if (c >= gd_text_wide) c = gd_text_wide - 1;
    u64 was = gd_row; u64 was_top = gd_top; u64 head = gd_head_now(); gd_row = r; gd_col = c;
    if (gd_row < gd_top) gd_top = gd_row;
    if (gd_row >= gd_top + gd_high) gd_top = gd_row - gd_high + 1;
    if (gd_top != was_top) { gd_draw(0); return; }
    // (a link may go on in the next rows, so a few around it are drawn again too)
    for (u64 i = 0; i < 7; i++) {
        if (was + i >= 3) gd_draw_row(was + i - 3);
        if (r + i >= 3 && r != was) gd_draw_row(r + i - 3);
    }
    if (gd_head_now() != head) gd_draw_side();
}
// gd_show_from: this row becomes the first one on the screen (a headline that was chosen).
void gd_show_from(u64 r) { gd_top = r; gd_row = r; gd_col = 0; gd_draw(0); }
