// needle/editor/lines.c: the notepad: lines and rows
// (It goes on in needle/editor/draw.c, needle/editor/edit.c.)
//
// Edit: a bare notepad
// By itself it can show a text, move through it, type and delete, and nothing else. Saving, undo, finding and the line numbers
// are extensions. At each moment where one could step in, Needle asks needle/extensions/live.c.

// further down: needle/menu/place.c: the menu, the extensions, the settings and the info
u64 open_tabs(u64 tab, u8 *line);
u64 place_restart;                         // it switched extensions on or off, or opened another text

// ---- To the left of the lines
// Extensions with "touches: line" write something to the left of each line. margin_of puts it all together, one behind the other,
// each as wide as it was for the lowest line on the screen, so everything stays in its column.
u64 margin_wide[60]; u64 margin_all;
u8 margin_now[200];
// margin_of: how wide is what extensions put to the left of this line?
u64 margin_of(u64 number, u64 measure)                     // measure: find out how wide each one is. 1 = that changed
{
    u64 other = 0; margin_now[0] = 0; u64 total = 0;
    for (u64 i = 1; i < ext_count; i++) {
        if (!live_go[i] || !((ext_after[i] | ext_before[i] | ext_instead[i]) >> WHEN_LINE & 1)) continue;
        if (number) live_call(i, WHEN_LINE, number, 0); else note[NOTE_MARGIN] = 0;
        u8 *m = note + NOTE_MARGIN; u64 n = length(m);
        if (measure) { if (n != margin_wide[i]) other = 1; margin_wide[i] = n; }
        if (total + margin_wide[i] > 60) continue;
        for (u64 k = 0; k < margin_wide[i]; k++) { if (k < n) margin_now[total] = m[k]; else margin_now[total] = ' '; total++; }
        margin_now[total] = 0;
    }
    if (measure) margin_all = total;
    return other;
}

// ---- Lines and rows
// A line of the text can be hidden (folded away), and a long one can go on in the next row of the screen (wrapped).
// hidden: is this place in a hidden piece? Then the start of the line after it, else 0.
u64 hidden(u64 p)
{
    if (live_peeks) return 0;
    for (u64 i = 0; i < live_hides; i++) if (p >= live_hide[i * 2] && p < live_hide[i * 2 + 1]) return live_hide[i * 2 + 1];
    return 0;
}
u64 NO_LINE = 0xffffffffffffffff;
// next_line and line_before: the next (or last) line that is shown. NO_LINE = there is none.
u64 next_line(u64 p)
{
    u64 e = line_end(p); if (e >= text_length) return NO_LINE;
    p = e + 1; for (u64 h = hidden(p); h; h = hidden(p)) { if (h > text_length) return NO_LINE; p = h; }
    return p;
}
// line_before: the beginning of the line before this one, leaving out lines that an extension has hidden (fold).
u64 line_before(u64 p) { while (p > 0) { p = line_start(p - 1); if (!hidden(p)) return p; } return NO_LINE; }

// the panels, the empty space beside a narrow text, and how many letters fit in a row
u64 left_wide, right_wide, pad, row_room;
enum { TEXT_LEAST = 12 };                                  // a row of the text is never narrower than this
// row_end: a row begins at p, its line ends at e: where does the row end?
u64 row_end(u64 p, u64 e)
{
    if (!live_wrap || e - p < row_room) return e;
    u64 b = p + row_room; if (live_wrap == 1) { u64 k = b; while (k > p && text[k - 1] != ' ') k--; if (k > p) return k; }
    return b;
}
// rows_of: over how many rows of the screen a line goes, when long lines are wrapped.
u64 rows_of(u64 p) { u64 e = line_end(p); u64 n = 1; u64 r = row_end(p, e); while (r < e) { r = row_end(r, e); n++; } return n; }

// draw_piece: show letters that all look the same.
void draw_piece(u8 *t, u64 n, u64 how)
{
    if (how == BOLD) color(BRIGHT);
    if (how == DIM) color(0x08);
    if (how == TURNED_ROUND) color(TURNED);
    show_n(t, n); if (how) color(NORMAL);
}
