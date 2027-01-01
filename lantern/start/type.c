// lantern/start/type.c: typing in the text box
// (It belongs to lantern/start/words.c, which says what all of it is about.)

// ---- The bar
// find_new: you typed or took away a letter: another list. (Tab and the older lines change what stands there too: then the list
// may stay.)
void find_new(u64 list_too)
{
    find[find_size] = 0;
    if (list_too) {
        copy(stem, find, find_size + 1); tabbed = 0; older = 0; tips_make();
    }
    say_all();
}
// find_fill: put this line into the bar, as if you had typed it.
void find_fill(u8 *t) { put_text(find, t, FIND_MOST); find_size = length(find); }
u64 letter_from_board;                                     // 1 = the letter was typed on the page SETTINGS
// find_open: open the bar, with the letter you typed already in it (0 = none).
void find_open(u64 letter)
{
    if (!tips) tips = take(TIPS * TIP_WIDE);
    if (!tips || !pool_make()) return;
    spider_gone(); leg_clock = 0; searching = 1; from_board = letter_from_board;
    letter_from_board = 0; find[0] = (u8)letter; find_size = letter != 0; older = 0; find_new(1);
}
// find_close: leave the bar: what was typed goes away, and so does its list.
void find_close() { searching = 0; from_board = 0; find[0] = 0; find_size = 0; tip_count = 0; say_all(); }
// name_of: a file's name without its folders.
u8 *name_of(u8 *t) { u8 *n = t; for (u64 i = 0; t[i]; i++) if (t[i] == '\\' || t[i] == '/') n = t + i + 1; return n; }
// find_enter: do it. 1 = Lantern has to close.
// A line whose first word is a command is run as it stands; else the marked row of the list is taken. If it isn't sure what you
// mean, the first Enter only writes the whole thing into the box, and the next one does it.
u64 find_enter()
{
    u8 w[64]; u8 line[260];
    if (!find_size) { u64 whole = answer_on && page_last(); find_close(); if (whole) open_page(); return 0; }
    // (an older line: what is it?)
    if (!tip_count && !tabbed) { u64 o = older; copy(stem, find, find_size + 1); tips_make(); older = o; }
    u64 rest = first_word(find, w); u64 whole_ = cmd_find(w); put_text(line, find, FIND_MOST);
    u8 *row_ = tip(tip_on, TIP_FILL); u8 *does_ = tip(tip_on, TIP_DOES);
    // (you're looking for a setting: Enter goes to the marked one, also if there's a command with that name)
    if (from_board && tip_count && does_[0] == '=') { u8 d[200]; copy(d, does_, length(does_) + 1); find_close(); return act(d); }
    // A script or a text. (So a word that's no command can't open one of Golem's scripts by mistake.)
    if (!whole_ && !tabbed && tip_count && starts(does_, (u8 *)"!edit ") && !same(line, row_)) {
        tabbed = 1; find_fill(row_); find_new(0);
        return 0;
    }
    // "edit no": the marked row says "edit notes.txt". Is it that? (With a dot in it, you wrote the whole name yourself.)
    if (whole_ && !tabbed && tip_count && find[rest] && !has(find + rest, (u8 *)".")
        && (starts(w, (u8 *)"edit") || starts(w, (u8 *)"show")) && begins(name_of(row_ + rest), find + rest)) {
        tabbed = 1; find_fill(row_); find_new(0);
        return 0;
    }
    if (!whole_ || (tabbed && does_[0])) {
        if (!tip_count) { pluck = 600; return 0; }         // nothing like that: the box shakes its head
        u8 does[200]; copy(does, does_, length(does_) + 1); put_text(line, row_, 60);
        if (does[0]) {
            if (starts(does, (u8 *)"!edit ")) older_add(does + 1); else older_add(line);
            find_close();
            return act(does);
        }
        rest = first_word(line, w); cmd_find(w);
    }
    // it needs to know something first
    if (cmd_args[0] && cmd_args[0] != '[' && !line[rest]) {
        find_fill(w); find[find_size] = ' '; find_size++; find_new(1);
        return 0;
    }
    older_add(line); u8 who = cmd_who[0]; for (u64 i = 0; line[i] && line[i] != ' '; i++) line[i] = lower(line[i]);
    find_close(); if (same(w, (u8 *)"alert")) { u8 a[80]; a[0] = '@'; put_text(a + 1, line, 60); return act(a); }
    if (same(w, (u8 *)"feel")) { u8 a[80]; a[0] = '@'; put_text(a + 1, line, 60); return act(a); }
    if (same(w, (u8 *)"needle")) { leave((u8 *)""); return 1; }
    if (who == 'n') { leave(line); return 1; }
    if (same(w, (u8 *)"off") || same(w, (u8 *)"restart")) return act(w);
    return golem_does(line, 1);
}
// find_key: a key, while you type. 1 = Lantern has to close.
u64 find_key(u64 k)
{
    if (k == ESC) { u64 back = from_board; find_close(); if (back) open_board(set_tab, from_on, from_line); return 0; }
    if (answer_key(k)) { say_all(); return 0; }
    if (k == 8) { if (!find_size) { find_close(); return 0; } find_size--; find_new(1); return 0; }
    if (k == 13) return find_enter();
    // Tab, up and down go through the list. In an empty box, or when an older line stands there, up and down bring older lines.
    u64 list_ = find_size && !older; if (k == 9 && tip_count) list_ = 1;
    if (list_ && tip_count && (k == 9 || k == UP || k == DOWN)) {
        if (k == UP) tip_on = (tip_on + tip_count - 1) % tip_count;
        else if (tabbed || k == DOWN || same(find, tip(tip_on, TIP_FILL))) tip_on = (tip_on + 1) % tip_count;
        tabbed = 1; find_fill(tip(tip_on, TIP_FILL)); find_new(0); return 0;
    }
    if (k == UP && history && older < older_most && history[older * 256]) {
        older++; find_fill(history + (older - 1) * 256); tip_count = 0; tabbed = 0; find_new(0);
        return 0;
    }
    if (k == DOWN && older) {
        older--;
        if (older) find_fill(history + (older - 1) * 256); else find_fill((u8 *)"");
        tip_count = 0; tabbed = 0; find_new(0);
        return 0;
    }
    if (k >= 32 && k < 127 && find_size < FIND_MOST) { find[find_size] = (u8)k; find_size++; find_new(1); }
    return 0;
}
