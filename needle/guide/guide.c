// needle/guide/guide.c: the guide on the screen: opening pages, following links, and the command guide
// (It belongs to needle/guide/words.c, which says what all of it is about.)
//
// Where a link can lead (builder/guides.py writes them, and refuses one that leads nowhere):
//   page:NAME#HEADLINE     another page, or a place in it
//   code:SCRIPT#NAME       a script, at the piece with this name. It's found by its name, because lines move
//   open:LINE              a command that only opens something: done at once
//   do:LINE                a command that does something: it's written on the line at the bottom first, and Enter does it. A ? at its end:
//                          something has to be added
//   last:                  the page you read last

// ---- Opening a page
enum { GD_BACK = 30, GD_BACK_WIDE = 272 };  // the pages before: a name (260), and at 260 the row, the column and the first row
u8 *gd_back; u64 gd_back_many;
// gd_push: remember this page and place, for Backspace.
void gd_push()
{
    if (!gd_page[0] || same(gd_page, (u8 *)"find")) return;
    if (gd_back_many == GD_BACK) { copy(gd_back, gd_back + GD_BACK_WIDE, (GD_BACK - 1) * GD_BACK_WIDE); gd_back_many--; }
    u8 *b = gd_back + gd_back_many * GD_BACK_WIDE; copy(b, gd_page, length(gd_page) + 1); put32((u64)b + 260, gd_row);
    put32((u64)b + 264, gd_col); put32((u64)b + 268, gd_top); gd_back_many++;
}
// gd_open: open the page with this name. "find": the one that gd_search made. "about:...": made now (needle/guide/about.c). 0 =
// there is no such page.
u64 gd_open(u8 *name)
{
    u8 *p = gd_made; u8 *end = p; if (same(name, (u8 *)"start")) gd_start_page();
    u64 about_ = starts(name, (u8 *)"about:"); u8 kept[260]; put_short(kept, name, GD_NAME - 2); if (about_) gd_about(kept + 6);
    if (about_ || same(name, (u8 *)"start") || same(name, (u8 *)"find")) end = gd_made + length(gd_made);
    else {
        p = guides_line(gd_text, (u8 *)"page ", name); if (!p) { say_note((u8 *)"the guide has no such page: ", name); return 0; }
        p = p + gd_line(p, gd_text + gd_text_size) + 1; end = gd_page_end(p);
    }
    copy(gd_page, kept, GD_NAME); gd_layout(p, end);
    gd_top = 0; gd_row = 0; gd_col = 0; gd_side_top = 0; return 1;
}
// gd_to_head: go to the headline that begins with these words.
void gd_to_head(u8 *head)
{
    if (!head[0]) return;
    for (u64 i = 0; i < gd_heads_many; i++) {
        u8 *h = gd_heads + i * GD_HEAD_WIDE; u64 k = 0; while (head[k] && h[k] && lower(h[k]) == lower(head[k])) k++;
        if (!head[k] || (!h[k] && k > 50)) { gd_row = gd_head_row[i] & 0xffffffff; gd_top = gd_row; return; }
    }
}
// gd_to_words: from here on, go to the first row that has the words of the last search. They may stand in two rows: then to the
// first word.
void gd_to_words()
{
    u8 one[100]; u64 n = 0; while (gd_words[n] && gd_words[n] != ' ' && n < 90) { one[n] = gd_words[n]; n++; }
    one[n] = 0; for (u64 round = 0; round < 2; round++) for (u64 r = gd_row; r < gd_many; r++) {
        u8 *what = gd_words; if (round) what = one;
        if (!gd_line_has(gd_letter(r), GD_WIDE, what)) continue;
        gd_row = r; if (r >= gd_top + gd_high) gd_top = r - 3;
        u8 *t = gd_letter(r); u64 c = 0;
        while (c < GD_WIDE - n) {
            u64 k = 0;
            while (k < n && lower(t[c + k]) == lower(one[k])) k++;
            if (k == n) break;
            c++;
        }
        gd_col = c; return;
    }
}
// gd_line_of: in which line of a script does the piece with this name begin? It's the line that begins with u64, u8 or void, has
// the name with a bracket behind it, and isn't only announced (;). Else a line outside of functions that has the name. 0 = it
// isn't there.
u64 gd_line_of(u8 *t, u8 *name)
{
    u64 n = length(name); u64 line = 0; u64 second = 0;
    while (*t) {
        line++; u64 k = 0; while (t[k] && t[k] != '\n') k++;
        if (k && (starts(t, (u8 *)"u64 ") || starts(t, (u8 *)"u8 ") || starts(t, (u8 *)"void ") || starts(t, (u8 *)"enum "))) {
            for (u64 i = 1; i + n <= k; i++) {
                if (t[i] == '/' && t[i + 1] == '/') break;
                u8 a = lower(t[i - 1]); u8 b = lower(t[i + n]);
                if ((a >= 'a' && a <= 'z') || a == '_' || is_number(a) || (b >= 'a' && b <= 'z') || b == '_' || is_number(b)
                    || !starts(t + i, name)) continue;
                if (b == '(' && t[k - 1] != ';') return line;
                if (!second) second = line;
            }
        }
        t = t + k; if (*t) t++;
    }
    return second;
}

// ---- Following a link
// gd_follow: do what the link with this target says. 1 = the guide closes: "line" holds a command to do now.
u64 gd_follow(u8 *to, u8 *line)
{
    // its kind stands in front of the :, and a headline or a name behind the #
    u8 b[260]; u8 sharp[100]; u64 n = 0; sharp[0] = 0; u8 *p = to;
    while (*p && *p != ')' && *p != '#' && *p != '\n' && n < 250) { b[n] = *p; n++; p++; }
    b[n] = 0; n = 0; if (*p == '#') { p++; while (*p && *p != ')' && *p != '\n' && n < 90) { sharp[n] = *p; n++; p++; } }
    sharp[n] = 0;
    if (starts(b, (u8 *)"page:")) {
        // (out of a search: go on to the very line that has the words)
        u64 found_ = same(gd_page, (u8 *)"find"); gd_push(); u64 many = gd_back_many;
        if (!gd_open(b + 5)) { if (!found_) gd_back_many = many - 1; }
        else { gd_to_head(sharp); if (found_) gd_to_words(); gd_keep(); }
        gd_draw(1); return 0;
    }
    if (starts(b, (u8 *)"last:")) {
        u8 name[90]; u64 r = gd_kept(name); if (!name[0]) return 0;
        gd_push(); gd_open(name); if (r < gd_many) { gd_row = r; gd_top = r; if (r > 3) gd_top = r - 3; }
        gd_draw(1); return 0;
    }
    if (starts(b, (u8 *)"code:")) {
        if (!exists(b + 5)) { say_note((u8 *)"this script isn't on the pendrive: ", b + 5); gd_draw(0); return 0; }
        u64 at_ = 0; if (sharp[0]) { u8 *t = read_file(b + 5); if (t) at_ = gd_line_of(t, sharp); give(t); }
        cursor_shown(1); u8 note_[300]; put_short(note_, pick_note, 240); edit(b + 5, at_); pick_note[0] = 0;
        if (sharp[0] && !at_) say_note((u8 *)"it has another name there now: ", sharp);
        cursor_shown(0); ink_start(); gd_draw(1); return 0;
    }
    if (!line) { say_note((u8 *)"for that one, first leave the text", (u8 *)""); gd_draw(0); return 0; }
    if (starts(b, (u8 *)"open:")) { copy(line, b + 5, length(b + 5) + 1); return 1; }
    if (starts(b, (u8 *)"do:")) {
        u8 l[250]; put_short(l, b + 3, 240); n = length(l); if (n && l[n - 1] == '?') l[n - 1] = 0;
        cursor_shown(1); u64 yes_ = ask_text((u8 *)" Enter does it, Esc doesn't: ", l, 240); cursor_shown(0);
        if (yes_) { copy(line, l, length(l) + 1); return 1; }
        gd_draw(1);
    }
    return 0;
}
// gd_next_link: go to the next link behind the place where you stand; behind the last one, to the first.
void gd_next_link()
{
    if (!gd_links_many) return;
    u64 best = GD_LINKS; u64 first = 0; u64 now = 0; u64 i = gd_link_at(gd_row, gd_col); if (i) now = gd_links[(i - 1) * 4 + 3];
    for (i = 0; i < gd_links_many; i++) {
        u64 *l = gd_links + i * 4; u64 *f = gd_links + first * 4; if (l[0] < f[0] || (l[0] == f[0] && l[1] < f[1])) first = i;
        if (l[3] == now || l[0] < gd_row || (l[0] == gd_row && l[1] <= gd_col)) continue;
        if (best == GD_LINKS) { best = i; continue; }
        u64 *o = gd_links + best * 4; if (l[0] < o[0] || (l[0] == o[0] && l[1] < o[1])) best = i;
    }
    if (best == GD_LINKS) best = first;
    gd_go(gd_links[best * 4], gd_links[best * 4 + 1]);
}
// gd_ask: a search: what you typed already stands there. Enter shows what was found.
void gd_ask(u8 *words)
{
    cursor_shown(1); u64 yes_ = ask_text((u8 *)" Search in the whole guide: ", words, 100); cursor_shown(0);
    if (yes_) {
        gd_push(); gd_search(words); gd_open((u8 *)"find"); gd_draw(1);
        if (gd_links_many) gd_go(gd_links[0], gd_links[1]);
    }
    else gd_draw(0);
}

// ---- The guide itself
// gd_take: get the memory, and read the file. 0 = something is missing, and it was said.
u64 gd_take()
{
    gd_text = read_file(guides_file()); gd_text_size = file_size;
    if (!guides_whole(gd_text, gd_text_size)) {
        say_note((u8 *)"the guide isn't here yet. Type update: it comes along with it", (u8 *)""); return 0;
    }
    gd_room = 12000; gd_rows = take(gd_room * GD_ROW); gd_links = (u64 *)take(GD_LINKS * 32); gd_flat = take(GD_FLAT);
    gd_look = take(GD_FLAT); gd_leads = (u64 *)take(GD_FLAT * 8); gd_heads = take(GD_HEADS * GD_HEAD_WIDE);
    gd_head_row = (u64 *)take(GD_HEADS * 8); gd_made = take(GD_MADE + 8); gd_back = take(GD_BACK * GD_BACK_WIDE);
    if (gd_rows && gd_links && gd_flat && gd_look && gd_leads && gd_heads && gd_head_row && gd_made && gd_back) return 1;
    say_note((u8 *)"not enough memory for the guide", (u8 *)""); return 0;
}
// gd_give: give all of it back.
void gd_give()
{
    give(gd_text); give(gd_rows); give((u8 *)gd_links); give(gd_flat); give(gd_look); give((u8 *)gd_leads); give(gd_heads);
    give((u8 *)gd_head_row); give(gd_made); give(gd_back); gd_text = 0; gd_rows = 0; gd_links = 0; gd_flat = 0; gd_look = 0;
    gd_leads = 0; gd_heads = 0; gd_head_row = 0; gd_made = 0; gd_back = 0; gd_page[0] = 0;
}
// gd_before: the page before this one. 0 = there is none.
u64 gd_before()
{
    if (!gd_back_many) return 0;
    gd_back_many--; u8 *b = gd_back + gd_back_many * GD_BACK_WIDE; gd_open(b); gd_row = get32((u64)b + 260);
    gd_col = get32((u64)b + 264); gd_top = get32((u64)b + 268); gd_draw(1); return 1;
}
// gd_tell: the left button on a link: the page about what it leads to. A link to another page simply leads there: that is its
// page in the guide.
u64 gd_tell(u8 *to, u8 *line)
{
    u8 b[260]; u64 n = 0; u8 *p = to; while (*p && *p != ':') p++;
    b[0] = 0; if (starts(to, (u8 *)"code:")) {
        add(b, (u8 *)"about:file "); n = length(b); u64 sharp = 0; p++;
        while (*p && *p != ')' && *p != '\n' && n < 240) {
            if (*p == '#') { sharp = 1; b[n] = ' '; } else b[n] = *p;
            n++; p++;
        }
        b[n] = 0; if (sharp) copy(b + 6, (u8 *)"name", 4);
    }
    else if (starts(to, (u8 *)"open:") || starts(to, (u8 *)"do:")) {
        add(b, (u8 *)"about:word "); n = length(b); p++; while (*p && *p != ')' && *p != '?' && n < 240) { b[n] = *p; n++; p++; }
        b[n] = 0;
    }
    else return gd_follow(to, line);
    gd_push(); gd_open(b); gd_draw(1); return 0;
}
// gd_click: a button. At the left it goes to that headline, whichever it is. At the right you stand there; and if there is a
// link, the left button tells about it, and the right one follows it.
u64 gd_click(u8 *line, u64 opens)
{
    u64 x = pointer_column(); u64 y = pointer_row(); if (y < GD_TOP || y >= GD_TOP + gd_high) return 0;
    y = y - GD_TOP; if (x < gd_from) {
        if (x < gd_side + gd_side_wide && gd_side_top + y < gd_heads_many) gd_show_from(gd_head_row[gd_side_top + y] & 0xffffffff);
        return 0;
    }
    if (gd_top + y >= gd_many) return 0;
    gd_go(gd_top + y, x - gd_from); u64 l = gd_link_at(gd_row, gd_col);
    if (l && !opens) return gd_tell((u8 *)gd_links[(l - 1) * 4 + 3], line);
    if (l) return gd_follow((u8 *)gd_links[(l - 1) * 4 + 3], line);
    return 0;
}
// gd_enter: Enter: the link you stand on, or the first one in this row.
u64 gd_enter(u8 *line)
{
    u64 l = gd_link_at(gd_row, gd_col); for (u64 c = 0; c < gd_text_wide && !l; c++) l = gd_link_at(gd_row, c);
    if (l) return gd_follow((u8 *)gd_links[(l - 1) * 4 + 3], line);
    say_note((u8 *)"there's no link in this row. Tab goes to the next one", (u8 *)""); gd_draw(0); return 0;
}
// gd_head_go: to the next headline, or to the one before.
void gd_head_go(u64 back)
{
    u64 n = gd_head_now(); if (back) { if (n < 2) { gd_show_from(0); return; } n = n - 2; }
    if (n < gd_heads_many) gd_show_from(gd_head_row[n] & 0xffffffff);
}
// guide: read the guide. words: "" the first page (or where you were, a setting), the name of a page, about:... (a page about one
// thing: needle/guide/about.c; Esc leaves from there), or words to look for. line:
// a command that a link asked for comes back in it, then the answer is 1. line = 0: a text is open, so no command can be done.
u64 guide(u8 *words, u8 *line)
{
    u64 went = 0;
    if (!gd_take()) {
        gd_give(); show_line(pick_note); pick_note[0] = 0;
        if (page_on || !line) wait_key();
        return 0;
    }
    gd_back_many = 0; gd_place_all(); ink_start(); cursor_shown(0); u8 name[100]; name[0] = 0;
    u64 r = 0; u8 one[260]; one[0] = 0; if (starts(words, (u8 *)"about:")) put_short(one, words, GD_NAME - 2);
    if (one[0]) { draw_bar(rows - 2, (u8 *)"one moment ...", BRIGHT); gd_open(one); } else gd_open((u8 *)"start");
    if (one[0]) { }
    else if (words[0] && guides_line(gd_text, (u8 *)"page ", words)) put_short(name, words, 88);
    else if (words[0]) { gd_push(); gd_search(words); gd_open((u8 *)"find"); }
    else if (same(needle_set((u8 *)"guide"), (u8 *)"last")) r = gd_kept(name);
    if (name[0]) { gd_push(); gd_open(name); if (r < gd_many) { gd_row = r; gd_top = r; } }
    gd_draw(1);
    while (1) {
        // the blinking cursor stands where you are, but not on a link: that one is white already
        cursor(gd_from + gd_col, GD_TOP + gd_row - gd_top); u64 on = !gd_link_at(gd_row, gd_col); if (on) cursor_shown(1);
        u64 k = pointer_wait(0); if (on) cursor_shown(0);
        if (play_over()) break;
        if (k == ESC) {
            // (to the page it began with; and from there, out)
            u8 *home = (u8 *)"start"; if (one[0]) home = one;
            if (same(gd_page, home)) break;
            gd_keep(); gd_back_many = 0; gd_open(home); gd_draw(1); continue;
        }
        if (k == 8) { gd_keep(); gd_before(); continue; }
        k = button(k); if (k == P_CLICK || k == P_RIGHT) { if (gd_click(line, k == P_RIGHT)) { went = 1; break; } continue; }
        if (k == 13) { if (gd_enter(line)) { went = 1; break; } continue; }
        if (k == 5) {                                      // Ctrl+E: Needle's menu, as everywhere
            if (!line) continue;
            pick_drawn = 0; ink_end(); if (menu_open(line)) { went = 1; break; }
            ink_start(); cursor_shown(0); gd_draw(1); continue;
        }
        u64 row_ = gd_row; u64 step = 1; if (k == PAGE_UP || k == PAGE_DOWN) step = gd_high - 1;
        if (k == P_UP || k == P_DOWN) step = 3;
        if (k == UP || k == PAGE_UP || k == P_UP) { if (row_ > step) row_ = row_ - step; else row_ = 0; }
        if (k == DOWN || k == PAGE_DOWN || k == P_DOWN) {
            row_ = row_ + step;
            if (row_ >= gd_many && gd_many) row_ = gd_many - 1;
        }
        // a page, or the wheel: the page moves, and you stay at the same height of the screen
        if (step > 1 && row_ != gd_row) {
            u64 high = gd_row - gd_top; if (row_ > high) gd_top = row_ - high; else gd_top = 0;
            gd_row = row_; gd_draw(0); continue;
        }
        if (k == UP || k == DOWN) gd_go(row_, gd_col);
        if (k == HOME) gd_go(0, 0);
        if (k == END && gd_many) gd_go(gd_many - 1, 0);
        if (k == 9) gd_next_link();
        if (k == RIGHT || k == LEFT) gd_head_go(k == LEFT);
        if (k > 32 && k < 127) { u8 t[110]; t[0] = 0; if (k != '/') { t[0] = (u8)k; t[1] = 0; } gd_ask(t); }
    }
    gd_keep(); gd_give(); ink_end(); cursor_shown(1); clear(); return went;
}
