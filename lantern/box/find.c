// lantern/box/find.c: looking: the list above the text box, and the older lines
// (It belongs to lantern/box/pool.c, which says what all of it is about.)

// ---- Looking
u64 searching;                                             // 1 = you are typing in the bar
u8 find[260]; u64 find_size;                               // what you typed: at most FIND_MOST letters
enum { FIND_MOST = 200 };

// bar_can: what the bar may run: 0 = nothing, 1 = Golem's commands, 2 = Needle's too. SETTINGS says it, and in your lantern.txt a
// line "bar" can only make it less.
// bar_line: what the line "bar" in lantern.txt allows. Without such a line: everything.
u64 bar_line()
{
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"bar");
        if (!w) continue;
        if (starts(w, (u8 *)"search")) return 0;
        if (starts(w, (u8 *)"golem")) return 1;
        return 2;
    }
    return 2;
}

// bar_can: the smaller one of the two.
u64 bar_can() { u64 n = bar_line(); if (bar_may < n) n = bar_may; return n; }

// THE LIST above the bar: at most TIPS rows, and list_rows of them (a setting) are seen at once; it scrolls. For each row: what
// Tab fills in, what Enter does ("" = run it as a command), and the explanation.
enum { TIPS = 60, TIP_FILL = 0, TIP_DOES = 100, TIP_SAYS = 300, TIP_WIDE = 500 };
u8 *tips; u64 tip_count, tip_on;                           // tip_on: the one that Tab or Enter takes
u64 tip_top;                                               // the first row you see
// tip_rows: how many rows are seen.
u64 tip_rows() { if (tip_count < list_rows) return tip_count; return list_rows; }
// tip_window: scroll, so that the row you're on is among them.
void tip_window()
{
    if (tip_on < tip_top) tip_top = tip_on;
    if (tip_on >= tip_top + list_rows) tip_top = tip_on - list_rows + 1;
    if (tip_top + tip_rows() > tip_count) tip_top = tip_count - tip_rows();
}
u64 from_board;                                            // 1 = the box was opened on the page SETTINGS: Esc goes back there
u8 stem[260];  // what you typed yourself: the list stays the same while Tab goes through it
u64 tabbed;                                                // 1 = what stands in the bar was filled in by Tab
// tip: one piece of row i of the list: what it fills in, what it does, or what it says.
u8 *tip(u64 i, u64 what) { return tips + i * TIP_WIDE + what; }
// tip_put: put one line into the list above the bar, unless it stands there already.
void tip_put(u8 *fill_, u8 *does, u8 *says)
{
    if (tip_count >= TIPS) return;
    // Two texts can have the same name (golem\\screen.c, spider\\screen.c ...): then the second one stands there with its folder.
    if (starts(does, (u8 *)"!edit ")) for (u64 i = 0; i < tip_count; i++) if (same(tip(i, TIP_FILL), fill_)) fill_ = does + 6;
    for (u64 i = 0; i < tip_count; i++) if (same(tip(i, TIP_FILL), fill_) || (does[0] && same(tip(i, TIP_DOES), does))) return;
    put_text(tip(tip_count, TIP_FILL), fill_, 60); put_text(tip(tip_count, TIP_DOES), does, 190);
    put_text(tip(tip_count, TIP_SAYS), says, 190); tip_count++;
}
// first_word: the first word of a line, in small letters. The answer: where the rest begins.
u64 first_word(u8 *line, u8 *w)
{
    u64 n = 0;
    while (line[n] && line[n] != ' ' && n < 60) {
        w[n] = lower(line[n]); n++;
    }
    w[n] = 0;
    while (line[n] == ' ') n++;
    return n;
}
// cmd_find: is this word a command? Then its three pieces are in cmd_who, cmd_args and cmd_says.
u8 cmd_who[8]; u8 cmd_args[80]; u8 cmd_says[200];
// cmd_read: cut a command's line into its name and those three pieces.
u64 cmd_read(u8 *w, u8 *name)
{
    w = piece_of(name, w, 60); w = piece_of(cmd_who, w, 6); w = piece_of(cmd_args, w, 70);
    piece_of(cmd_says, w, 190);
    if (cmd_who[0] == 'l') return 1;
    if (cmd_who[0] == 'n') return bar_can() == 2;
    return bar_can() > 0;
}
// cmd_find: is this a command? Then cmd_who, cmd_args and cmd_says are filled in.
u64 cmd_find(u8 *word)
{
    u8 name[64];
    for (u8 *p = pool; *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"cmd");
        if (w && cmd_read(w, name) && same(name, word)) return 1;
    }
    cmd_who[0] = 0; cmd_args[0] = 0;
    return 0;
}

// tips_make: the list for what you typed. Commands come first, then what begins with it, then what has it anywhere.
void tips_make()
{
    tip_count = 0; tip_on = 0; tip_top = 0; u8 w[64]; u64 rest = first_word(stem, w); u8 name[64]; u8 b[200];
    u8 c[200]; u8 t[140];
    if (!stem[0]) return;
    if (has(stem, (u8 *)" ")) {                            // a command, and something behind it: what could that be?
        u64 texts = same(w, (u8 *)"edit") || same(w, (u8 *)"show"); if (!cmd_find(w)) return;
        if (texts && stem[rest]) for (u64 round = 0; round < 2; round++) for (u8 *p = pool; *p; p = line_after(p)) {
            u8 *q = word_here(p, (u8 *)"word"); if (!q) continue;
            q = piece_of(name, q, 40); q = piece_of(b, q, 180); if (!starts(b, (u8 *)"!edit ")) continue;
            if ((!round && begins(name, stem + rest)) || (round && has(b + 6, stem + rest))) {
                t[0] = 0; add(t, w); add(t, (u8 *)" "); put_text(t + length(t), b + 6, 50);
                tip_put(t, (u8 *)"", cmd_says);
            }
        }
        if (!texts && cmd_args[0] == '[') for (u8 *p = cmd_args + 1; *p && *p != ']';) {      // [on, off, now]: these words
            u64 n = 0;
            while (*p && *p != ',' && *p != ']' && n < 30) {
                name[n] = *p; n++; p++;
            }
            name[n] = 0;
            while (*p == ',' || *p == ' ') p++;
            if (name[0] >= 'a' && name[0] <= 'z' && begins(name, stem + rest)) {
                t[0] = 0; add(t, w); add(t, (u8 *)" "); add(t, name);
                // (each choice has an explanation of its own)
                if (how_find(t)) tip_put(t, (u8 *)"", how_short()); else tip_put(t, (u8 *)"", cmd_says);
            }
        }
        return;
    }
    // From the page SETTINGS you look for a setting: those come first, by their key, and by what they mean.
    if (from_board) for (u64 round = 0; round < 3; round++) for (u8 *p = pool; *p && tip_count < TIPS; p = line_after(p)) {
        u8 *q = word_here(p, (u8 *)"word"); if (!q) continue;
        q = piece_of(name, q, 40); q = piece_of(b, q, 180); piece_of(c, q, 180); if (b[0] != '=' || !b[1]) continue;
        if ((!round && begins(name, stem)) || (round == 1 && has(name, stem)) || (round == 2 && has(c, stem))) tip_put(name, b,
            c);
    }
    for (u8 *p = pool; *p; p = line_after(p)) {
        u8 *q = word_here(p, (u8 *)"cmd");
        if (q && cmd_read(q, name) && begins(name, stem)) tip_put(name, (u8 *)"", cmd_says);
    }
    u64 tip_count_before = 0;                              // (the explanations are only looked through if no name fits)
    for (u64 round = 0; round < 3; round++) {
        if (round == 2) tip_count_before = tip_count;
        for (u8 *p = pool; *p && tip_count < TIPS; p = line_after(p)) {
        u8 *q = word_here(p, (u8 *)"word"); if (!q) continue;
        q = piece_of(name, q, 40); q = piece_of(b, q, 180); piece_of(c, q, 180);
        if ((!round && begins(name, stem)) || (round == 1 && has(name, stem))
            || (round == 2 && !tip_count_before && has(c, stem))) {
            for (u64 k = 0; name[k]; k++) name[k] = lower(name[k]);
            if (b[0] != '!' || bar_can() == 2) tip_put(name, b, c);
        }
    } }
}

// OLDER LINES: the same 16 that Golem and Needle keep on the desk ("history", golem/screen.c). They're also in a file, so they're
// there after a restart.
u64 older;                                                 // 0 = the line you're typing, 1 = the last one, and so on
// older_file: the file with the older lines.
u8 *older_file() { return (u8 *)"lantern\\lines.txt"; }
// older_read: read the lines that you typed before, from the last time.
void older_read()
{
    if (!history || history[0]) return;
    u8 *t = read_file(older_file()); u8 *p = t;
    for (u64 i = 0; p && *p && i < 16; i++) {
        piece_line(history + i * 256, p, 250); p = line_after(p);
    }
    give(t);
}
// older_add: remember a typed line: it goes to the front, the others move back, the oldest falls out.
void older_add(u8 *line)
{
    if (!history || !line[0]) return;
    if (!same(line, history)) { copy(history + 256, history, 3840); put_text(history, line, 250); }
    u8 *t = take(4400); if (!t) return;
    for (u64 i = 0; i < 16 && history[i * 256]; i++) {
        add(t, history + i * 256); add(t, (u8 *)"\n");
    }
    write_file(older_file(), t, length(t)); give(t);
}
