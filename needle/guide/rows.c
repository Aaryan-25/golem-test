// needle/guide/rows.c: the guide on the screen: a page of the text becomes rows
// (It belongs to needle/guide/words.c, which says what all of it is about.)

// The headlines of the page that is open: they stand at the left. For each its row, its depth, and 60 letters of its words.
enum { GD_HEADS = 600, GD_HEAD_WIDE = 60, GD_CELLS = 8 };
u64 *gd_head_row; u8 *gd_heads; u64 gd_heads_many;
u8 gd_title[80];                                           // the title of the page (its first headline)

// gd_line: how long the line at p is.
u64 gd_line(u8 *p, u8 *end) { u64 n = 0; while (p + n < end && p[n] != '\n') n++; return n; }
// gd_cells: where the cells of a line of a table begin, and how long they are. The answer is how many there are. A | with a \ in
// front of it, or inside `code`, isn't a border.
u64 gd_cells(u8 *p, u64 n, u64 *from, u64 *long_)
{
    u64 many = 0; u64 i = 1; while (i < n && many < GD_CELLS) {
        while (i < n && p[i] == ' ') i++;
        u64 a = i; u64 code = 0; while (i < n) {
            if (p[i] == '`') code = !code;
            if (p[i] == '|' && !code && p[i - 1] != 92) break;
            i++;
        }
        if (i >= n) return many;                           // (behind the last border stands nothing)
        u64 b = i; while (b > a && p[b - 1] == ' ') b--;
        from[many] = a; long_[many] = b - a; many++; i++;
    }
    return many;
}
// gd_table: lay out a table: all lines from p on that begin with |. First: how wide does each column want to be? If that's too much
// together, the widest gets narrower, until it fits. The answer is the place behind the table.
u8 *gd_table(u8 *p, u8 *end)
{
    u64 want[8]; u64 from[8]; u64 long_[8]; for (u64 c = 0; c < GD_CELLS; c++) want[c] = 0;
    u64 columns_ = 0; u8 *q = p; while (q < end && *q == '|') {
        u64 n = gd_line(q, end); u64 many = 0; if (q[1] != '-') many = gd_cells(q, n, from, long_);
        if (many > columns_) columns_ = many;
        for (u64 c = 0; c < many; c++) { gd_flatten(q + from[c], long_[c]); if (gd_long > want[c]) want[c] = gd_long; }
        q = q + n + 1;
    }
    if (!columns_) return q;
    u64 room = gd_text_wide - (columns_ - 1) * 3; while (1) {
        u64 all = 0; u64 widest = 0; for (u64 c = 0; c < columns_; c++) {
            all = all + want[c]; if (want[c] > want[widest]) widest = c;
        }
        if (all <= room || want[widest] < 6) break;
        want[widest] = want[widest] - 1;
    }
    // Then the rows. Is there a line of --- under the first one? Then that one is the head, and bold.
    q = p + gd_line(p, end) + 1; u64 head = q < end && q[0] == '|' && q[1] == '-'; q = p; while (q < end && *q == '|') {
        u64 n = gd_line(q, end); if (q[1] == '-') { head = 0; q = q + n + 1; continue; }
        u64 many = gd_cells(q, n, from, long_); u64 x = 0; u64 r = gd_many; u64 high = 1;
        if (!gd_need(r + 1)) return end;
        for (u64 c = 0; c < many; c++) {
            gd_flatten(q + from[c], long_[c]); if (head) fill(gd_look, GD_BOLD, gd_long);
            u64 used = gd_lay(r, x, want[c], 0); if (used > high) high = used;
            x = x + want[c] + 3;
        }
        q = q + n + 1;
    }
    return q;
}
// gd_heading: a headline: remember it for the left side, and give it a row of its own with air above.
void gd_heading(u8 *p, u64 n)
{
    u64 deep = 0; while (deep < n && p[deep] == '#') deep++;
    u64 a = deep; while (a < n && p[a] == ' ') a++;
    gd_flatten(p + a, n - a); u8 t[80]; u64 k = 0;
    while (k < gd_long && k < GD_HEAD_WIDE - 2) {
        t[k] = gd_flat[k]; k++;
    }
    t[k] = 0;
    if (deep == 1) { copy(gd_title, t, k + 1); return; }   // (the title stands on top in big letters)
    if (gd_many) gd_need(gd_many + 1);
    for (u64 i = 0; i < gd_long; i++) if (gd_look[i] == GD_PLAIN) gd_look[i] = GD_BOLD;
    u64 r = gd_many; gd_lay(r, 0, gd_text_wide, 0); if (r < gd_many) *gd_kind(r) = 1;
    gd_need(gd_many + 1); if (gd_heads_many >= GD_HEADS) return;
    gd_head_row[gd_heads_many] = r | deep << 32; copy(gd_heads + gd_heads_many * GD_HEAD_WIDE, t, k + 1); gd_heads_many++;
}
// gd_layout: the whole page, from p up to "end".
void gd_layout(u8 *p, u8 *end)
{
    gd_many = 0; gd_links_many = 0; gd_heads_many = 0; gd_title[0] = 0; u64 box = 0; u64 empty = 1;
    while (p < end) {
        u64 n = gd_line(p, end);
        if (n > 2 && starts(p, (u8 *)"```")) { box = !box; p = p + n + 1; continue; }
        if (box) {                                         // code stays as it is, a bit further to the right
            gd_long = 0; for (u64 i = 0; i < n; i++) gd_one(p[i], GD_PLAIN, 0);
            gd_lay(gd_many, 4, gd_text_wide - 4, 2); empty = 0; p = p + n + 1; continue;
        }
        // One empty line is enough, however many there are.
        if (!n) { if (!empty) gd_need(gd_many + 1); empty = 1; p = p + 1; continue; }
        if (*p == '|') { p = gd_table(p, end); empty = 0; continue; }
        if (*p == '#') { gd_heading(p, n); empty = 1; p = p + n + 1; continue; }
        // A list: the lines after the first one begin under its words.
        u64 in_ = 0; while (in_ < n && p[in_] == ' ') in_++;
        u64 hang = 0; if (p[in_] == '-' && p[in_ + 1] == ' ') hang = 2;
        u64 d = in_; while (d < n && is_number(p[d])) d++;
        if (d > in_ && p[d] == '.' && p[d + 1] == ' ') hang = d - in_ + 2;
        gd_flatten(p + in_, n - in_); gd_lay(gd_many, in_, gd_text_wide - in_, hang); empty = 0; p = p + n + 1;
    }
}
