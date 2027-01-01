// needle/guide/words.c: the guide on the screen: its words, its links, and where a line is broken
// (It goes on in needle/guide/rows.c, needle/guide/draw.c, needle/guide/find.c, needle/guide/guide.c.)
//
// The guides are written in a small language for texts (Markdown), the same that GitHub shows: # is a headline, - a list, | a table, **bold**,
// `code`, and a link is its words in [ ], with where it leads in ( ) behind them. This part takes a piece of such a text apart,
// and lays it out in lines of the screen.
//
// A page becomes rows: for each row GD_WIDE letters, and as many looks (0 plain, 1 bold, 2 a link). Every link has one entry for
// each row it stands in: the row, from which letter, up to which, and where it leads.
enum { GD_WIDE = 128, GD_ROW = 257, GD_LINKS = 6000, GD_FLAT = 16000 };
enum { GD_PLAIN = 0, GD_BOLD = 1, GD_LINK = 2 };
u8 *gd_rows; u64 gd_many, gd_room;                         // the rows; how many there are, and how many fit
u64 *gd_links; u64 gd_links_many;                          // four numbers for each: row, from, to, and the place of its target
u8 *gd_flat; u8 *gd_look; u64 *gd_leads; u64 gd_long;      // one piece without its signs: letters, looks, targets
u64 gd_text_wide;                                          // how wide the text may be

// gd_letter, gd_look_at: a letter of a row, and how it looks. The byte behind both says what kind of row it is (1: a headline).
u8 *gd_letter(u64 r) { return gd_rows + r * GD_ROW; }
// gd_look_at: the looks of a row.
u8 *gd_look_at(u64 r) { return gd_rows + r * GD_ROW + GD_WIDE; }
// gd_kind: where the kind of a row stands.
u8 *gd_kind(u64 r) { return gd_rows + r * GD_ROW + GD_WIDE * 2; }
// gd_need: there have to be so many rows. New ones are empty. 0 = the room is full.
u64 gd_need(u64 n)
{
    if (n > gd_room) return 0;
    while (gd_many < n) {
        fill(gd_letter(gd_many), ' ', GD_WIDE); fill(gd_look_at(gd_many), 0, GD_WIDE + 1); gd_many++;
    }
    return 1;
}

// gd_one: one more letter for gd_flat.
void gd_one(u64 c, u64 look, u64 leads)
{
    if (gd_long >= GD_FLAT) return;
    if (c < 32 || c > 126) c = ' ';
    gd_flat[gd_long] = (u8)c; gd_look[gd_long] = (u8)look; gd_leads[gd_long] = leads; gd_long++;
}
// gd_bracket: does a link begin at p (words in [ ], and a target in ( ) behind them)? Then the place of its target, else 0. (The
// words may hold brackets of their own, in pairs: `list [FOLDER]`.)
u8 *gd_bracket(u8 *p, u8 *end)
{
    u64 deep = 0; while (p < end) {
        if (*p == '[') deep++;
        if (*p == ']') { deep--; if (!deep) { if (p + 2 < end && p[1] == '(') return p + 2; return 0; } }
        p++;
    }
    return 0;
}
// gd_flatten: take the signs out of a piece of the text (n letters from p), and remember what they meant.
void gd_flatten(u8 *p, u64 n)
{
    u8 *end = p + n; u64 bold = 0; u64 code = 0; u64 leads = 0; u64 deep = 0; gd_long = 0;
    while (p < end) {
        if (!leads && *p == '[') {
            u8 *to = gd_bracket(p, end); if (to) { leads = (u64)to; deep = 1; p++; continue; }
        }
        if (leads) {                                       // the end of its words: jump over the target
            if (*p == '[') deep++;
            if (*p == ']') {
                deep--; if (!deep) {
                    while (p < end && *p != ')') p++;
                    p++; leads = 0; continue;
                }
            }
        }
        if (*p == '`') { code = !code; p++; continue; }
        if (!code && p + 1 < end && *p == '*' && p[1] == '*') { bold = !bold; p = p + 2; continue; }
        if (!code && *p == '*' && (p + 1 == end || p[1] != ' ')) { p++; continue; }
        if (!code && *p == 92 && p + 1 < end && (p[1] == '|' || p[1] == '*' || p[1] == '_')) p++;
        if (!code && starts(p, (u8 *)"&lt;")) { gd_one('<', bold, leads); p = p + 4; continue; }
        u64 look = GD_PLAIN; if (bold) look = GD_BOLD; if (leads) look = GD_LINK;
        gd_one(*p, look, leads); p++;
    }
}
// gd_link_add: remember a piece of a link in this row.
void gd_link_add(u64 r, u64 from, u64 to, u64 leads)
{
    if (gd_links_many >= GD_LINKS) return;
    u64 *l = gd_links + gd_links_many * 4; l[0] = r; l[1] = from; l[2] = to; l[3] = leads; gd_links_many++;
}
// gd_break: how many of the letters from i on fit into so much width: up to a space, if there is one.
u64 gd_break(u64 i, u64 wide_)
{
    if (gd_long - i <= wide_) return gd_long - i;
    u64 k = wide_; while (k > 0 && gd_flat[i + k] != ' ') k--;
    if (!k) return wide_;
    return k;
}
// gd_lay: lay out what stands in gd_flat, from row r on, at this column, in lines of at most so many letters. "hang": the lines
// after the first one begin so much further to the right. The answer is how many rows it took. (r counts from 0; gd_need makes
// them.)
u64 gd_lay(u64 r, u64 column, u64 wide_, u64 hang)
{
    u64 i = 0; u64 used = 0; if (column + wide_ > GD_WIDE) wide_ = GD_WIDE - column;
    if (wide_ < hang + 4) hang = 0;
    while (i < gd_long || !used) {
        u64 x = column; u64 w = wide_; if (used) { x = x + hang; w = w - hang; }
        u64 n = gd_break(i, w); if (!gd_need(r + used + 1)) return used;
        u8 *t = gd_letter(r + used); u8 *look = gd_look_at(r + used); u64 from = 0; u64 leads = 0;
        for (u64 k = 0; k <= n; k++) {                     // (one step more than letters: it ends a link that reaches the edge)
            u64 now = 0; if (k < n) { now = gd_leads[i + k]; t[x + k] = gd_flat[i + k]; look[x + k] = gd_look[i + k]; }
            if (now != leads) { if (leads) gd_link_add(r + used, x + from, x + k, leads); from = k; leads = now; }
        }
        used++; i = i + n; while (i < gd_long && gd_flat[i] == ' ') i++;
    }
    return used;
}
