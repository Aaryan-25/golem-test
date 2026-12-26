// beside: shows a second text next to this one
// touches: right, end
// key: show = F10  Show another text beside this one, or put it away
// key: down = none  Move the other text down
// key: up = none  Move the other text up
// key: swap = none  Write in the other one, and show this one's place in the list
// setting: wide = 60 [20..100]  How many letters wide it is
// info: The other text is only shown. To write in it: swap, or open it with Ctrl+N or F11 (the extension texts).
// info: While it's there, Page down with the other text: give down and up a key in Settings.

u8 *other; u64 other_size; u8 name[210]; u64 from; u64 on; u64 asked;
// end_of: where a line of the other text ends.
u64 end_of(u64 p) { while (p < other_size && other[p] != '\n') p++; return p; }
// load: read the other text. The one that stood there before goes.
void load(u8 *n)
{
    u8 *t = read_file(n); u64 size = file_size;
    if (!t) { u8 b[260]; b[0] = 0; add(b, (u8 *)"can't be read: "); add(b, n); tell(b); return; }
    give(other); other = t; other_size = size; if (n != name) put_short(name, n, 200);
    from = 0; on = 1; redraw();
}
// touch: draws the other text row by row at the right, and answers to its own keys: open one, move in it, close it.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(other); other = 0; on = 0; return; }
    if (when == WHEN_RIGHT) {
        if (!on) return;
        if (what == 0) { how_wide(setting_number((u8 *)"wide")); return; }
        if (what == 1) { panel(name, BOLD); return; }
        u64 p = from; for (u64 i = 2; i < what && p <= other_size; i++) p = end_of(p) + 1;      // go to the line of this row
        if (p > other_size) return;
        u8 t[302]; u64 n = end_of(p) - p; if (n > 300) n = 300;
        copy(t, other + p, n); t[n] = 0; for (u64 i = 0; i < n; i++) if (t[i] < 32) t[i] = ' ';
        panel(t, PLAIN); return;
    }
    if (when == WHEN_ACTION && what == 1) {
        if (on) { on = 0; redraw(); return; }
        u8 last[210]; u8 q[300]; recent(last, 0); q[0] = 0; add(q, (u8 *)"Show which text");
        if (last[0]) { add(q, (u8 *)" (Enter: "); add(q, last); add(q, (u8 *)")"); } add(q, (u8 *)": ");
        if (length(q) > 199) q[199] = 0; asked = 1; ask_words(q);
    }
    if (when == WHEN_ANSWER && asked) {
        asked = 0; u8 n[210]; if (what == 1) load(answer()); else if (what == 0 && recent(n, 0)) load(n);
    }
    if (when == WHEN_ACTION && on && what == 2) {
        for (u64 i = 0; i + 4 < lines_shown() && end_of(from) < other_size; i++) from = end_of(from) + 1; redraw();
    }
    if (when == WHEN_ACTION && on && what == 3) {
        for (u64 i = 0; i + 4 < lines_shown() && from > 0; i++) { from--; while (from > 0 && other[from - 1] != '\n') from--; }
        redraw();
    }
    if (when == WHEN_ACTION && what == 4 && name[0]) please_go(name, 0);
}
