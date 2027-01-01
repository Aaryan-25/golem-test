// needle/files/panes.c: how the file manager looks: the head, the tree and the list
// (It goes on in needle/files/look.c.)
//
// How the file manager looks: at the left the tree of folders, in the middle the folder you're in, at the right a
// look at the file you stand on, and what hangs on it. (The drawing: notes/audit-25dec, 4.)
//
// Everything stands in letters of the firmware's text, so it fits every screen: a narrow one leaves out the right part, a very
// narrow one the tree too. The look at the file comes a moment after you stop on it, and what hangs on it a moment later, so the
// arrow keys stay quick.

u64 list_from, list_wide, look_from, look_wide;  // in letters; a width of 0 = that part isn't there (and tree_wide, in shelf.c)
u64 list_top, list_rows;                                    // the first line of the lists, and how many lines they have
u64 in_tree;                                                // 1 = the arrow keys move in the tree
u64 finding;                                                // 1 = letters go into the search
u8 held[4000]; u64 held_moves;                              // what you picked up with c (copy) or x (move), one path on each line
u64 chosen_many;                                            // how many you chose with the space bar
u64 looked_at;                                              // how far the right side is: 0 nothing yet, 1 the look, 2 all of it

// panes_place: work out where everything stands.
void panes_place()
{
    tree_wide = 0; look_wide = 0; list_from = 1;
    if (columns >= 100) { tree_wide = 31; list_from = 39; }
    list_wide = columns - 3 - list_from;
    if (columns >= 150) { list_wide = 69; look_from = list_from + list_wide + 4; look_wide = columns - 2 - look_from; }
    list_top = 6; list_rows = rows - 3 - list_top; name_room = list_wide - 2 - 8 - 4 - 13 - 1;
}
// path_say: where you are, in words: Golem > mine > notes.
void path_say(u8 *to)
{
    to[0] = 0; add(to, (u8 *)"Golem"); if (!here[0] && golem_view) add(to, (u8 *)"  >  its own files");
    if (!here[0]) return;
    add(to, (u8 *)"  >  "); u64 n = length(to);
    for (u64 i = 0; here[i] && n < 380; i++) {
        if (here[i] == '\\') { copy(to + n, (u8 *)"  >  ", 5); n = n + 5; } else { to[n] = here[i]; n++; }
    }
    to[n] = 0;
}
// key_cap: a key in black on white, and behind it what it does. The answer: where the next one begins.
u64 key_cap(u64 column, u8 *key_, u8 *does)
{
    u64 n = length(key_); u64 m = length(does); if (column + n + m + 2 >= columns) return column;
    put_at(column, rows - 1, key_, n, 1); put_at(column + n + 1, rows - 1, does, m, 0);
    // (a little white at both sides, so a single letter looks like a key)
    ink_box(column * 8 - 3, rows * 19 - 19, 3, 19, 1); ink_box((column + n) * 8, rows * 19 - 19, 3, 19, 1);
    return column + n + m + 4;
}
// panes_keys: the line at the bottom: which key does what. In the tree and in the search there are only a few.
void panes_keys()
{
    draw_bar(rows - 1, (u8 *)"", NORMAL); u64 x = 1;
    if (finding) {
        x = key_cap(x, (u8 *)"letters", (u8 *)"part of the name"); x = key_cap(x, (u8 *)"Enter", (u8 *)"that one");
        key_cap(x, (u8 *)"Esc", (u8 *)"all files again"); return;
    }
    if (in_tree) {
        x = key_cap(x, (u8 *)"Enter", (u8 *)"show this folder"); x = key_cap(x, (u8 *)"right", (u8 *)"back to the files");
        key_cap(x, (u8 *)"Esc", (u8 *)"back to the files"); return;
    }
    x = key_cap(x, (u8 *)"Enter", (u8 *)"open"); x = key_cap(x, (u8 *)"n", (u8 *)"new");
    x = key_cap(x, (u8 *)"f", (u8 *)"folder"); x = key_cap(x, (u8 *)"c", (u8 *)"copy"); x = key_cap(x, (u8 *)"x", (u8 *)"move");
    if (held[0]) x = key_cap(x, (u8 *)"v", (u8 *)"put it here");
    x = key_cap(x, (u8 *)"r", (u8 *)"rename"); x = key_cap(x, (u8 *)"d", (u8 *)"into the bin");
    x = key_cap(x, (u8 *)"p", (u8 *)"pin"); x = key_cap(x, (u8 *)"space", (u8 *)"choose several");
    if (tree_wide) x = key_cap(x, (u8 *)"left", (u8 *)"folders");
    x = key_cap(x, (u8 *)"/", (u8 *)"search"); key_cap(x, (u8 *)"Ctrl+E", (u8 *)"menu");
}
// panes_head: the top: the big word, where you are, and what you search for (or what you hold).
void panes_head()
{
    u8 t[500]; if (!pick_drawn) {
        if (!ink_word(28, 8, (u8 *)"FILES", 300)) put_at(1, 1, (u8 *)"FILES", 6, 0);
        ink_box(20, 60, columns * 8 - 40, 1, 1);
    }
    u64 right_ = columns - 45; path_say(t); put_at(22, 1, t, right_ - 24, 0); t[0] = 0;
    if (finding || files_find[0]) { add(t, (u8 *)"search: "); add(t, files_find); if (finding) add(t, (u8 *)"_"); }
    else if (held[0]) {
        if (held_moves) add(t, (u8 *)"moving: "); else add(t, (u8 *)"copying: ");
        u64 many = 0; for (u64 i = 0; held[i]; i++) many = many + (held[i] == '\n');
        if (many == 1) { u64 n = length(t); line_into(t + n, held, 200); }
        else { add_number(t, many, 0); add(t, (u8 *)" files"); }
    }
    else if (chosen_many) { add_number(t, chosen_many, 0); add(t, (u8 *)" chosen"); }
    put_at(right_, 1, t, 43, 0);
}
// panes_lines: the thin lines, and the headlines over the three parts.
void panes_lines()
{
    if (pick_drawn) return;
    u64 up = list_top * 19 - 38; u64 down = (rows - 3) * 19 - up; u64 under_ = list_top * 19 - 8;
    if (tree_wide) ink_box(list_from * 8 - 16, up, 1, down, 1);
    if (look_wide) ink_box(look_from * 8 - 16, up, 1, down, 1);
    u8 t[300]; t[0] = 0; put_wide(t, (u8 *)"  NAME", name_room + 2); add(t, (u8 *)"    SIZE    CHANGED");
    put_at(list_from, list_top - 2, t, list_wide, 0); ink_box(list_from * 8, under_, list_wide * 8, 1, 1);
}
// tree_draw: row y of the tree. The one you are in (or stand on) is white.
void tree_draw(u64 y)
{
    if (!tree_wide) return;
    u64 i = tree_top + y; u8 *t = (u8 *)""; if (i < tree_count) t = tree_row(i);
    put_at(3, list_top - 2 + y, t, tree_wide, i < tree_count && i == tree_at);
}
// list_draw: row y of the folder. The one you stand on is white, a chosen one has a + in front.
void list_draw(u64 y)
{
    u64 i = pick_top + y; u8 t[300]; t[0] = 0;
    if (i < pick_count) { add(t, pick_shown(i)); if (pick_shown(i)[ROW_CHOSEN]) t[0] = '+'; }
    else if (!i) { if (files_find[0]) add(t, (u8 *)"  no name with that in it"); else add(t, (u8 *)"  nothing in here"); }
    put_at(list_from, list_top + y, t, list_wide, i < pick_count && i == pick_at && !in_tree);
}
