// needle/menu/groups.c: Needle's menu: its pages, and the rows on each
// (It goes on in needle/menu/about.c.)
//
// What stands in Needle's menu: its pages (groups of extensions), the rows on each, and what each row means
//
// The rows aren't written here one by one: most come out of the extensions' own first lines (needle/extensions/keys.c). Behind
// each row lies a hidden word that says what it is; its first letter:
//   L a line, as if you had typed it (? = ask for the rest first)      C a command, by its name      Z check all      N a new one
//   A what an extension can do with the open text: a letter for the extension, a letter for its key
//   E an extension: on or off      G one that came along and that you deleted      O an order about the open extension (ext_do)
//   K a key, S a setting: a letter for the extension, a letter for which one      I about an extension      P a page of the guide, by its name

enum { G_WRITE = 0, G_FIND = 1, G_MOVE = 2, G_LOOK = 3, G_CODE = 4, G_SAVE = 5, G_MINE = 6, G_NEEDLE = 7, G_GO = 8, G_COMMANDS = 9,
    G_GUIDE = 10, GROUPS = 11 };
// group_name: the big word for a page.
u8 *group_name(u64 g)
{
    if (g == G_WRITE) return (u8 *)"WRITE";
    if (g == G_FIND) return (u8 *)"FIND";
    if (g == G_MOVE) return (u8 *)"MOVE";
    if (g == G_LOOK) return (u8 *)"LOOK";
    if (g == G_CODE) return (u8 *)"CODE";
    if (g == G_SAVE) return (u8 *)"SAVE";
    if (g == G_MINE) return (u8 *)"MINE";
    if (g == G_NEEDLE) return (u8 *)"NEEDLE";
    if (g == G_GO) return (u8 *)"GO";
    if (g == G_COMMANDS) return (u8 *)"COMMANDS";
    return (u8 *)"BASICS";
}
// group_of: where an extension belongs. It can say so itself, with a line "// group: look" among its first ones. The ones that
// came along stand in this list, with the number of their group. All others are yours: MINE.
u64 group_of(u64 i)
{
    if (!i) return G_NEEDLE;
    u8 w[40]; u8 *p = field(ext_heads[i], (u8 *)"group"); if (p) {
        next_word(p, w); for (u64 g = 0; g < G_MINE; g++) {
            u8 *t = group_name(g); u64 k = 0; while (t[k] && lower(t[k]) == lower(w[k])) k++;
            if (!t[k] && !w[k]) return g;
        }
    }
    u8 *t = (u8 *)" again0 count0 indent0 lines0 pairs0 redo0 select0 sums0 todo0 undo0 find1 replace1 search1 beside2 goto2 reopen2 start2 texts2 tree2 words2 bigspider3 brackets3 colours3 crt3 line3 numbers3 view3 wrap3 writing3 builder4 compare4 fold4 functions4 live4 tidy4 autosave5 save5 versions5 ";
    u8 *name = ext_called(i); u64 n = length(name);
    for (u64 a = 0; t[a]; a++) if (t[a] == ' ' && starts(t + a + 1, name) && t[a + n + 2] == ' ') return t[a + n + 1] - '0';
    return G_MINE;
}

u8 place_find[60];                                         // what you typed to search
u64 place_text;                                            // 1 = a text is open
u8 place_ext[40];                                          // the extension whose own page is open (right on it); "" = none
// place_add: one more row, if it has what you search for in it: a name, so many letters wide, and what it is.
void place_add(u8 *name, u64 wide_, u8 *what, u8 *hidden)
{
    u8 t[600]; t[0] = 0; add(t, name); while (length(t) < wide_) add(t, (u8 *)" ");
    u64 n = length(t); put_short(t + n, what, 250); if (has_in(t, place_find)) pick_add(t, hidden);
}
// hide_two: the hidden word of a row with an extension and a number in it.
void hide_two(u8 *h, u64 kind, u64 i, u64 k) { h[0] = (u8)kind; h[1] = (u8)('0' + i); h[2] = (u8)('0' + k); h[3] = 0; }

// ---- The rows of each kind of page
// go_rows: where you can go from the screen where you type.
void go_rows()
{
    if (place_text) return;
    place_add((u8 *)"Lantern", 14, (u8 *)"the menu made of sand", (u8 *)"Llantern");
    place_add((u8 *)"Files", 14, (u8 *)"move around, open, copy, rename, delete", (u8 *)"Lfiles");
    place_add((u8 *)"New text", 14, (u8 *)"write something", (u8 *)"Ledit ?Name of the file: ");
    place_add((u8 *)"Build", 14, (u8 *)"make what you changed in the code run", (u8 *)"Lbuild");
    place_add((u8 *)"Eye", 14, (u8 *)"what is attached to what, and who talks to whom", (u8 *)"Leye");
    place_add((u8 *)"Health", 14, (u8 *)"how healthy every part of this PC is", (u8 *)"Lhealth");
}
// command_rows: the extensions that are commands.
void command_rows()
{
    u8 t[300]; u8 h[60]; for (u64 i = 1; i < ext_count; i++) if (ext_is_on[i] && ext_command[i]) {
        ext_says(t, i); h[0] = 'C'; h[1] = 0; add(h, ext_called(i)); place_add(ext_called(i), 14, t, h);
    }
}
// key_rows: every key of the extensions of this group. acts: 1 = to do it now, on the open text; 0 = to choose another key.
void key_rows(u64 g, u64 acts)
{
    u8 what[80]; u8 w[40]; u8 h[8]; if (acts && !place_text) return;
    for (u64 i = 0; i < ext_count; i++) {
        if (!ext_is_on[i] || group_of(i) != g || (acts && !i)) continue;
        for (u64 k = 1; k < 40; k++) {
            u64 its = key_of(i, k); if (!key_line_there) break;
            put_short(what, set_means, 48); key_text(w, its); if (acts && !its) w[0] = 0;
            while (length(w) < 10) add(w, (u8 *)" ");
            add(w, ext_called(i)); if (acts) hide_two(h, 'A', i, k); else hide_two(h, 'K', i, k);
            place_add(what, 50, w, h);
        }
    }
}
// set_rows: the settings of one extension: the name, how it is now, and a * if you changed it.
void set_rows(u64 i, u64 with_name)
{
    u8 now[60]; u8 t[100]; u8 h[8]; u64 k = 1;
    for (u8 *p = field(ext_heads[i], (u8 *)"setting"); p; p = field(p, (u8 *)"setting")) {
        if (!set_read(p)) { k++; continue; }
        set_now(now, i, 0); t[0] = 0; if (same(now, set_first)) add(t, (u8 *)" "); else add(t, (u8 *)"*");
        if (with_name) { add(t, ext_called(i)); add(t, (u8 *)": "); }
        add(t, set_name); while (length(t) < 22) add(t, (u8 *)" ");
        add(t, (u8 *)"["); add(t, now); add(t, (u8 *)"]"); hide_two(h, 'S', i, k); place_add(t, 36, set_means, h); k++;
    }
}
// ext_rows: the extensions of a group. On MINE also: a new one, looking at all of them, and the ones you deleted.
void ext_rows(u64 g)
{
    u8 *failed = read_file(failed_file()); u8 t[400]; u8 h[60];
    for (u64 i = 1; i < ext_count; i++) {
        if (group_of(i) != g) continue;
        u8 state[60]; state[0] = 0; if (ext_is_on[i]) add(state, (u8 *)"on   "); else add(state, (u8 *)"off  ");
        if (value_of(failed, ext_called(i))) state[3] = '!';
        add(state, ext_called(i)); ext_says(t, i); h[0] = 'E'; h[1] = 0; add(h, ext_called(i)); place_add(state, 17, t, h);
    }
    give(failed); if (g != G_MINE) return;
    u64 folder = open((u8 *)"extensions\\given", 1, 0, 0); if (folder) {
        while (next_in(folder)) {
            u64 n = length(found); if (n < 3 || n > 32 || !ends(found, (u8 *)".c")) continue;
            found[n - 2] = 0; if (!ext_name(found) || ext_find(found)) continue;
            t[0] = 0; add(t, (u8 *)"gone "); add(t, found); h[0] = 'G'; h[1] = 0; add(h, found);
            place_add(t, 17, (u8 *)"you deleted it. Enter brings it back", h);
        }
        close(folder);
    }
    place_add((u8 *)"New extension", 17, (u8 *)"make one of your own", (u8 *)"N");
    place_add((u8 *)"Check all", 17, (u8 *)"do they work, and does nothing clash?", (u8 *)"Z");
}
// one_rows: the page of one extension: its settings, its keys, and what can be done with it.
void one_rows(u64 i)
{
    u8 *name = ext_called(i); u8 h[60]; h[0] = 'E'; h[1] = 0; add(h, name);
    if (ext_is_on[i]) place_add((u8 *)" on or off", 22, (u8 *)"[on]", h);
    else place_add((u8 *)" on or off", 22, (u8 *)"[off]", h);
    set_rows(i, 0);
    for (u64 k = 1; k < 40; k++) {
        u8 w[40]; u8 t[80]; key_text(w, key_of(i, k)); if (!key_line_there) break;
        u8 b[60]; b[0] = 0; add(b, (u8 *)"["); add(b, w); add(b, (u8 *)"]"); while (length(b) < 14) add(b, (u8 *)" ");
        t[0] = 0; add(t, (u8 *)" key: "); add(t, set_name); add(b, set_means); hide_two(h, 'K', i, k); place_add(t, 22, b, h);
    }
    u8 *none = (u8 *)""; if (ext_command[i] && ext_is_on[i]) place_add((u8 *)" run it", 22, none, (u8 *)"Or");
    place_add((u8 *)" about it", 22, (u8 *)"everything it says about itself, and what failed", (u8 *)"Oi");
    place_add((u8 *)" change its script", 22, (u8 *)"it's built again by itself", (u8 *)"Oe");
    if (exists(given_path(name)) && !same_file(ext_path(name, (u8 *)".c"), given_path(name)))
        place_add((u8 *)" as it came", 22, (u8 *)"yours goes into the folder mine", (u8 *)"Oo");
    place_add((u8 *)" earlier", 22, (u8 *)"its turn comes before the others", (u8 *)"O-");
    place_add((u8 *)" later", 22, (u8 *)"its turn comes after the others", (u8 *)"O+");
    place_add((u8 *)" into the bin", 22, (u8 *)"switch it off, and put its script into the bin", (u8 *)"Od");
}
// guide_pages_read: the names and titles of the chapters, out of guides\guides.txt: a line NAME|TITLE for each. It stays in memory as long as
// Needle is open.
u8 *guide_pages;
void guide_pages_read()
{
    guide_pages = take(4000); u8 *t = read_file(guides_file());
    if (!guide_pages || !guides_whole(t, file_size)) {
        give(t);
        return;
    }
    u8 *p = t; while (*p && length(guide_pages) < 3700) {
        if (starts(p, (u8 *)"//#page user/")) {
            u8 name[90]; u8 title[100]; u64 n = 0; while (p[8 + n] != ' ' && p[8 + n] && n < 85) { name[n] = p[8 + n]; n++; }
            name[n] = 0; gd_title_of(title, p, 90); add(guide_pages, name); add(guide_pages, (u8 *)"|");
            add(guide_pages, title); add(guide_pages, (u8 *)"\n");
        }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    give(t);
}
// guide_rows: what there is to read.
void guide_rows(u64 g)
{
    if (g != G_GUIDE) {
        for (u64 i = 1; i < ext_count; i++) if (group_of(i) == g) {
            u8 t[200]; u8 h[60]; ext_says(t, i); h[0] = 'I'; h[1] = 0; add(h, ext_called(i)); place_add(ext_called(i), 14, t, h);
        }
        return;
    }
    u8 v[80]; v[0] = 0; add(v, (u8 *)"versions, memory, screen, clock. Needle "); add_number(v, VERSION, 0);
    place_add((u8 *)"This PC", 32, v, (u8 *)"P0");
    place_add((u8 *)"The guide", 32, (u8 *)"its first page: all chapters, and what is yours", (u8 *)"Pstart");
    // The chapters of the user's guide, as they stand in the file. (It's read once, when this tab opens first.)
    if (!guide_pages) guide_pages_read();
    for (u8 *p = guide_pages; p && *p;) {
        u8 t[200]; u8 h[100]; h[0] = 'P'; u64 n = 0; while (p[n] && p[n] != '|' && n < 90) { h[1 + n] = p[n]; n++; }
        h[1 + n] = 0; p = p + n; if (*p == '|') p++;
        n = 0; while (p[n] && p[n] != '\n' && n < 190) { t[n] = p[n]; n++; }
        t[n] = 0; p = p + n; if (*p) p++;
        place_add(t, 32, (u8 *)"a chapter of the guide", h);
    }
}
// group_rows: put the rows of this page of the open tab into the list.
void group_rows(u64 g)
{
    if (menu_tab == TAB_MENU) { if (g == G_GO) go_rows(); else if (g == G_COMMANDS) command_rows(); else key_rows(g, 1); }
    if (menu_tab == TAB_EXTENSIONS) { if (g == G_NEEDLE) set_rows(0, 0); else if (g < G_NEEDLE) ext_rows(g); }
    if (menu_tab == TAB_KEYS && g <= G_NEEDLE) key_rows(g, 0);
    if (menu_tab == TAB_GUIDE && (g < G_NEEDLE || g == G_GUIDE)) guide_rows(g);
}
// menu_pages: which pages does this tab have? Only those where something stands. want: the group to be on, if it's there.
void menu_pages(u64 want)
{
    u8 kept = place_find[0]; place_find[0] = 0; menu_words_many = 0; menu_page = 0;
    for (u64 k = 0; k < GROUPS; k++) {
        u64 g = (k + G_GO) % GROUPS;                       // (GO, COMMANDS and BASICS stand first)
        pick_count = 0; group_rows(g); if (!pick_count) continue;
        if (g == want) menu_page = menu_words_many;
        put_short(menu_words + menu_words_many * 20, group_name(g), 18); menu_group[menu_words_many] = g; menu_words_many++;
    }
    pick_count = 0; place_find[0] = kept;
}
// menu_fill: the rows that are shown now: one extension's own, or what the search finds on all pages, or those of your page.
void menu_fill()
{
    pick_count = 0; u64 i = 0; if (place_ext[0]) i = ext_find(place_ext); if (i) { one_rows(i); return; }
    place_ext[0] = 0; if (place_find[0]) { for (u64 p = 0; p < menu_words_many; p++) group_rows(menu_group[p]); return; }
    if (menu_words_many) group_rows(menu_group[menu_page]);
}
