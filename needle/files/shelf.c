// needle/files/shelf.c: what stands on the pages of the file manager: the rows of a folder, and the tree of folders beside them
//
// On the first page your own files and folders come first. Golem's are folded away behind one row, "Golem's own files", so you
// don't have to look past them. Folders come before files, both by name.
// A row of the folder lies in the list of needle/menu/pick.c: shown is its text, hidden its name. Behind the text are two signs:

// 'f' a folder, '-' a file, 'g' the row that opens Golem's own; and 1 = chosen (space)
enum { ROW_KIND = 255, ROW_CHOSEN = 254 };
u64 golem_view;                                            // 1 = the first page shows Golem's own files instead of yours
u8 files_find[60];                                         // what you search for (/): only names with this in them are shown
u64 tree_wide;  // how wide the tree is, in letters; 0 = the screen is too narrow for it
u64 name_room;                                             // how many letters of a name fit (needle/files/panes.c works it out)

// golems_own: does this file or folder of the first page belong to Golem? (Your token too: nobody needs to stumble over it.)
u64 golems_own(u8 *name)
{
    if (golem_needs(name)) return 1;
    u8 *t = (u8 *)"golem.c needle.c lantern.c eye.c spider.c mantle.c danger.c update tasks token.txt "; u64 n = length(name);
    for (u64 i = 0; t[i]; i++) {
        u64 k = 0; while (k < n && lower(name[k]) == t[i + k]) k++;
        if (k == n && t[i + k] == ' ' && (!i || t[i - 1] == ' ')) return 1;
    }
    return 0;
}
// letters_in: how many letters a text has on the screen. (One beyond English is two or three bytes, but one letter.)
u64 letters_in(u8 *t) { u64 n = 0; for (u64 i = 0; t[i]; i++) if ((t[i] & 0xc0) != 0x80) n++; return n; }
// put_wide: put a text behind "to", exactly so many letters wide: cut off with .. or filled up with spaces.
void put_wide(u8 *to, u8 *t, u64 wide_)
{
    u64 n = length(to); u64 k = 0; u64 i = 0; u64 all = letters_in(t); u64 most = wide_;
    if (all > wide_ && wide_ > 2) most = wide_ - 2;
    while (t[i] && (k < most || (t[i] & 0xc0) == 0x80)) { if ((t[i] & 0xc0) != 0x80) k++; to[n] = t[i]; n++; i++; }
    if (all > wide_) while (k < wide_) { to[n] = '.'; n++; k++; }
    while (k < wide_) { to[n] = ' '; n++; k++; }
    to[n] = 0;
}
// size_say: how big, short: 620, 1.2K, 38K, 4.1M.
void size_say(u8 *to, u64 n)
{
    if (n < 1000) { add_number(to, n, 0); return; }
    u8 *unit = (u8 *)"K"; u64 part_ = 1024; if (n >= 1000 * 1024) { unit = (u8 *)"M"; part_ = 1024 * 1024; }
    add_number(to, n / part_, 0);
    if (n / part_ < 10) { add(to, (u8 *)"."); add_number(to, n % part_ * 10 / part_, 0); }
    add(to, unit);
}
// date_say: when it was changed last, out of the firmware's note about it: "today 11:40", "24 Dec", or "24 Dec 2025".
u8 today[24];                                              // today's date, asked once for each folder
void date_say(u8 *to, u64 t)
{
    u64 year = get16(t); u64 month = get16(t + 2) & 255; u64 day = get16(t + 2) >> 8; u8 its[24]; its[0] = 0;
    if (!month || month > 12) return;
    add_number(its, year, 4); add(its, (u8 *)"-"); add_number(its, month, 2); add(its, (u8 *)"-"); add_number(its, day, 2);
    if (starts(today, its)) {
        add(to, (u8 *)"today "); add_number(to, get16(t + 4) & 255, 2); add(to, (u8 *)":"); add_number(to, get16(t + 4) >> 8, 2);
        return;
    }
    add_number(to, day, 0); u8 m[5]; m[0] = ' '; copy(m + 1, (u8 *)"JanFebMarAprMayJunJulAugSepOctNovDec" + (month - 1) * 3, 3);
    m[4] = 0; add(to, m);
    if (!starts(today, its) && !same_bytes(today, its, 4)) { add(to, (u8 *)" "); add_number(to, year, 0); }
}
// row_text: the text of a row: a star if it's pinned, the name, how big, and when it was changed. The firmware's note about the
// file ("info") has to be the one of this file.
void row_text(u8 *to, u8 *name, u64 star, u64 is_folder)
{
    u8 s[40]; to[0] = 0; if (star) add(to, (u8 *)"* "); else add(to, (u8 *)"  ");
    put_wide(to, name, name_room); s[0] = 0;
    if (is_folder) add(s, (u8 *)"folder"); else size_say(s, get64((u64)info + 8));
    for (u64 k = length(s); k < 8; k++) add(to, (u8 *)" ");
    add(to, s); add(to, (u8 *)"    "); s[0] = 0; date_say(s, (u64)info + 56); put_wide(to, s, 13);
}
// row_put: write row i of the list.
void row_put(u64 i, u8 *shown_, u8 *name, u64 kind)
{
    put_short(pick_shown(i), shown_, 250); pick_shown(i)[ROW_KIND] = (u8)kind; pick_shown(i)[ROW_CHOSEN] = 0;
    put_short(pick_hidden(i), name, 250);
}
// pins_show: the pins come on top of your first page. Behind one lies the whole path, not only the name.
void pins_show()
{
    u8 one[300];
    for (u8 *p = pin_next(pins_text, one); p && pick_count < PINS_MOST; p = pin_next(p, one)) {
        if (length(one) > 249) continue;
        u8 t[400]; u64 kind = '-';
        if (!exists(one)) { t[0] = 0; add(t, (u8 *)"* "); add(t, one); add(t, (u8 *)"   (not there any more)"); }
        else { u64 f = is_folder_(one); if (f) kind = 'f'; row_text(t, one, 1, f); }
        row_put(pick_count, t, one, kind); pick_count++;
    }
    pin_rows = pick_count;
}
// goes_before: is a new row to come before row i? A folder before a file; otherwise by name, letter by letter.
u64 goes_before(u8 *name, u64 is_folder, u64 i)
{
    u64 its = pick_shown(i)[ROW_KIND] == 'f'; if (is_folder != its) return is_folder;
    u8 *t = pick_hidden(i); u64 k = 0; while (name[k] && lower(name[k]) == lower(t[k])) k++;
    return lower(name[k]) < lower(t[k]);
}
// read_folder: fill the list. Each new name is put in at its place, and the rows behind it move down. 0 = it can't be opened.
u64 golem_many;                                            // how many files and folders of Golem's own the first page hides
u64 read_folder(u8 *want)                                  // want: the name to stand on afterwards
{
    if (!pick_begin()) return 0;
    mend_own(here); give(pins_text); pins_text = read_file(pin_file()); pin_rows = 0; golem_many = 0;
    today[0] = 0; add_date(today); today[10] = 0;
    if (!here[0] && !golem_view && !files_find[0]) pins_show();
    u8 *name = here; if (!*name) name = (u8 *)"\\";
    u64 folder = open(name, 1, 0, 0); if (!folder) return 0;
    while (next_in(folder)) {
        if (!here[0]) { u64 its = golems_own(found); golem_many = golem_many + its;
            // (the search looks into both; the bin stands in the tree already)
            if (its != golem_view && !files_find[0]) continue;
            if (tree_wide && same_path(found, (u8 *)"bin")) continue;
        }
        if (pick_count >= PICK_MOST - 1 || !has_in(found, files_find)) continue;
        u64 is_folder = (get64((u64)info + 72) & 16) != 0; u8 t[400]; u8 path[600]; path_of(path, found);
        row_text(t, found, pin_known(path), is_folder);
        u64 i = pick_count; while (i > pin_rows && goes_before(found, is_folder, i - 1)) i--;
        copy(pick_shown(i + 1), pick_shown(i), (pick_count - i) * PICK_WIDE);
        u64 kind = '-'; if (is_folder) kind = 'f';
        row_put(i, t, found, kind); pick_count++;
    }
    close(folder);
    // The last row of your first page: the way to Golem's files.
    if (!here[0] && !golem_view && !files_find[0]) {
        u8 t[80]; t[0] = 0; add(t, (u8 *)"  Golem's own files ("); add_number(t, golem_many, 0); add(t, (u8 *)")");
        row_put(pick_count, t, (u8 *)"", 'g'); pick_count++;
    }
    if (*want) for (u64 i = pin_rows; i < pick_count; i++) if (same(pick_hidden(i), want)) pick_at = i;
    return 1;
}

// ---- The tree of folders
// Each row has room for 400 bytes: 0 its text, 100 which folder it opens, 399 what it is: 'h' a headline (nobody can stand on
// it), 'f' a folder, 'g' Golem's own files. Only the way to the folder you're in is unfolded.
enum { TREE_MOST = 160, TREE_WIDE = 400, TREE_PATH = 100, TREE_KIND = 399, TREE_LONG = 290 };
u8 *tree_rows; u64 tree_count, tree_at, tree_top;          // tree_at: the row of the folder you're in, or the one you stand on
// tree_row: row i of the tree.
u8 *tree_row(u64 i) { return tree_rows + i * TREE_WIDE; }
// tree_put: one row: its text comes in as deep as the folder lies.
void tree_put(u64 i, u8 *name, u8 *path, u64 deep, u64 kind)
{
    u8 *r = tree_row(i); r[0] = 0; if (deep > 12) deep = 12;
    for (u64 k = 0; k < deep; k++) add(r, (u8 *)"  ");
    u64 n = length(r); put_short(r + n, name, 60); put_short(r + TREE_PATH, path, TREE_LONG - 1); r[TREE_KIND] = (u8)kind;
}
// tree_add: one more row at the end.
void tree_add(u8 *name, u8 *path, u64 deep, u64 kind)
{
    if (tree_count < TREE_MOST) { tree_put(tree_count, name, path, deep, kind); tree_count++; }
}
// is_way: is this folder the one you're in, or on the way to it?
u64 is_way(u8 *path)
{
    u64 n = length(path); u8 t[300]; if (length(here) < n || (here[n] && here[n] != '\\')) return 0;
    copy(t, here, n); t[n] = 0; return same_path(t, path);
}
// tree_level: put the folders inside of "path" into the tree, from row "to" on, by name. If one is on the way to where you are,
// the ones inside of it follow. whose: on the first page, 0 = only yours, 1 = only Golem's.
void tree_level(u8 *path, u64 to, u64 deep, u64 whose)
{
    u8 *name = path; if (!*name) name = (u8 *)"\\";
    u64 folder = open(name, 1, 0, 0); if (!folder) return;
    u64 many = 0; while (next_in(folder) && tree_count < TREE_MOST) {
        if (!(get64((u64)info + 72) & 16) || found[0] == '.' || length(path) + length(found) + 2 > TREE_LONG) continue;
        if (!path[0] && (golems_own(found) != whose || same_path(found, (u8 *)"bin"))) continue;
        u8 p[600]; p[0] = 0; add(p, path); if (path[0]) add(p, (u8 *)"\\"); add(p, found);
        u8 t[300]; t[0] = 0; if (is_way(p)) add(t, (u8 *)"v "); else add(t, (u8 *)"> "); add(t, found);
        // (where does it belong, by name? Only its own neighbours are looked at)
        u64 i = to + many; while (i > to) {
            u8 *o = tree_row(i - 1) + TREE_PATH; u64 k = 0; while (p[k] && lower(p[k]) == lower(o[k])) k++;
            if (lower(p[k]) >= lower(o[k])) break;
            i--;
        }
        copy(tree_row(i + 1), tree_row(i), (tree_count - i) * TREE_WIDE); tree_put(i, t, p, deep, 'f'); many++; tree_count++;
    }
    close(folder);
    for (u64 i = to; i < to + many; i++) if (is_way(tree_row(i) + TREE_PATH)) {
        u8 p[300]; copy(p, tree_row(i) + TREE_PATH, 299); tree_level(p, i + 1, deep + 1, whose); break;
    }
}
// tree_read: make the whole tree anew: yours, Golem's, the bin, and the pendrive's second part, if there is one.
void tree_read()
{
    if (!tree_rows) tree_rows = take((TREE_MOST + 1) * TREE_WIDE);
    if (!tree_rows) return;
    u8 *none = (u8 *)""; tree_count = 0; u8 first[300]; u64 n = 0; while (here[n] && here[n] != '\\') { first[n] = here[n]; n++; }
    first[n] = 0; u64 in_golem = golem_view; if (first[0]) in_golem = golems_own(first);
    tree_add((u8 *)"YOURS", none, 0, 'h'); tree_add((u8 *)"first page", none, 0, 'f'); tree_level(none, tree_count, 0, 0);
    tree_add(none, none, 0, 'h'); tree_add((u8 *)"GOLEM", none, 0, 'h');
    if (in_golem) { tree_add((u8 *)"v its own files", none, 0, 'g'); tree_level(none, tree_count, 1, 1); }
    else tree_add((u8 *)"> its own files", none, 0, 'g');
    tree_add(none, none, 0, 'h'); u64 many = 0; u64 b = open((u8 *)"bin", 1, 0, 0);
    if (b) { while (next_in(b)) many++; close(b); }
    u8 t[60]; t[0] = 0; add(t, (u8 *)"BIN  ("); add_number(t, many, 0); add(t, (u8 *)")"); tree_add(t, (u8 *)"bin", 0, 'f');
    if (two_find()) tree_add((u8 *)"SECOND PART  2:", (u8 *)"2:", 0, 'f');
    // where are you in it?
    tree_at = 1; for (u64 i = 1; i < tree_count; i++) {
        u8 *r = tree_row(i); if (r[TREE_KIND] == 'f' && r[TREE_PATH] && same_path(r + TREE_PATH, here)) tree_at = i;
        if (r[TREE_KIND] == 'g' && !here[0] && golem_view) tree_at = i;
    }
}
