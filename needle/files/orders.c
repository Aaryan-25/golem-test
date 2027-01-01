// needle/files/orders.c: files: the file manager itself: what each of its keys does
//
// The letters are orders (they stand at the bottom), / searches. Left goes to the tree of folders, right comes back. No key takes
// anything away for good, except out of the bin itself or on another part or pendrive, and then the question says so.

// ---- Several files at once: the space bar chooses them
// list_put: one path more in a list with one on each line. 0 = it doesn't fit.
u64 list_put(u8 *list, u8 *path, u64 room)
{
    if (length(list) + length(path) + 2 > room) return 0;
    add(list, path); add(list, (u8 *)"\n"); return 1;
}
// chosen_put: a list of all chosen files; if none is chosen, only the one you stand on ("path"). 0 = too many.
u64 chosen_put(u8 *list, u8 *path, u64 room)
{
    list[0] = 0; if (!chosen_many) return list_put(list, path, room);
    for (u64 i = pin_rows; i < pick_count; i++) if (pick_shown(i)[ROW_CHOSEN]) {
        u8 p[600]; path_of(p, pick_hidden(i)); if (!list_put(list, p, room)) return 0;
    }
    return 1;
}
// choose_row: the space bar: choose the row you stand on, or not any more, and go one down.
void choose_row()
{
    u64 i = pick_at; if (i < pin_rows || i >= pick_count || pick_shown(i)[ROW_KIND] == 'g') return;
    u8 *r = pick_shown(i); if (r[ROW_CHOSEN]) { r[ROW_CHOSEN] = 0; chosen_many--; } else { r[ROW_CHOSEN] = 1; chosen_many++; }
    if (pick_at + 1 < pick_count) pick_at++;
}

// ---- Copy and move
// hold_up: c or x: remember what is meant. v puts it down somewhere else.
void hold_up(u8 *path, u64 moves)
{
    u8 t[4000]; if (!chosen_put(t, path, 3900)) { say_note((u8 *)"that's too many at once", (u8 *)""); return; }
    u8 one[600]; for (u8 *p = pin_next(t, one); p; p = pin_next(p, one)) {
        if (length(one) >= PATH_MOST) { say_note((u8 *)"with all its folders its name is too long for that: ", one); return; }
        if (is_folder_(one)) {
            say_note((u8 *)"only files can be copied or moved here. A folder: type copy or move  ", one);
            return;
        }
        if (moves && golem_needs(one)) { say_note((u8 *)"Golem needs this one to start: ", one); return; }
    }
    copy(held, t, length(t) + 1); held_moves = moves;
    say_note((u8 *)"now go to the folder where it should be, and press v", (u8 *)"");
}
// put_down: one of the files you picked up comes into this folder. Moving is: write it here, look if it's really the same
// (write_file does that), and only then take the old one away. So it is never nowhere. 1 = done.
u64 put_down(u8 *from, u8 *want)
{
    u64 last = 0; for (u64 i = 0; from[i]; i++) if (from[i] == '\\') last = i + 1;
    u8 to[600]; path_of(to, from + last);
    if (same_path(to, from)) { if (held_moves) return 1; path_of(to, (u8 *)"copy-of-"); add(to, from + last); }
    if (length(to) > PATH_MOST) { say_note((u8 *)"that name gets too long", (u8 *)""); return 0; }
    if (golem_needs(to) && exists(to)) { say_note((u8 *)"Golem needs what is there: ", to); return 0; }
    if (exists(to) && !ask_yes((u8 *)"There is one already. Write over ", to)) return 0;
    if (held_moves && !may_go((u8 *)"Move ", from, 1)) return 0;
    u8 *t = read_file(from); u64 n = file_size; u64 good = 0;
    if (!t) { say_note((u8 *)"can't be read (folders can't be copied): ", from); return 0; }
    if (!write_file(to, t, n)) say_note((u8 *)"COULDN'T write ", to);
    else {
        good = 1; say_note((u8 *)"it's here: ", to); last = 0; for (u64 i = 0; to[i]; i++) if (to[i] == '\\') last = i + 1;
        put_short(want, to + last, 250); if (held_moves) { delete(from); pin_change(from, to, (u8 *)""); }
    }
    give(t); return good;
}
// put_all: v: all of them, one after the other. It stops at the first one that doesn't go.
void put_all(u8 *want)
{
    if (!held[0]) { say_note((u8 *)"first stand on a file and press c (copy) or x (move)", (u8 *)""); return; }
    u8 one[300]; for (u8 *p = pin_next(held, one); p; p = pin_next(p, one)) if (!put_down(one, want)) return;
    if (held_moves) held[0] = 0;
}

// ---- Away with it, another name, something new
// drop_one: d: one file into the bin. What lies there already, or on another part, goes for good. sure: 1 = you said yes to all
// of them already; then it's only asked about one that something hangs on. 0 = it stayed.
u64 drop_one(u8 *path, u64 sure)
{
    if (golem_needs(path)) { say_note((u8 *)"Golem needs this one to start: ", path); return 0; }
    u64 far = bin_far(path); u8 *ask_ = (u8 *)"Into the bin: "; if (far) ask_ = (u8 *)"Delete FOR GOOD: ";
    if (!may_go(ask_, path, sure)) return 0;
    u8 *none = (u8 *)""; if (!far) { if (!into_bin(path)) return 0; pin_change(path, none, none); return 1; }
    u64 f = is_folder_(path); if (delete(path)) { say_note((u8 *)"deleted: ", path); pin_change(path, none, none); return 1; }
    if (f) say_note((u8 *)"not deleted: this folder isn't empty: ", path); else say_note((u8 *)"COULDN'T delete ", path);
    return 0;
}
// drop: d: the chosen ones, or the one you stand on.
void drop(u8 *path, u8 *want)
{
    if (!chosen_many) { if (drop_one(path, 0)) want[0] = 0; return; }
    u8 *t = take(60000); if (!t) return;
    if (!chosen_put(t, path, 59000)) { give(t); say_note((u8 *)"that's too many at once", (u8 *)""); return; }
    u8 q[80]; q[0] = 0; if (bin_far(path)) add(q, (u8 *)"Delete FOR GOOD: "); else add(q, (u8 *)"Into the bin: ");
    add_number(q, chosen_many, 0); add(q, (u8 *)" files"); u64 many = 0; u64 all = 1;
    if (ask_yes(q, (u8 *)"")) {
        u8 one[600]; for (u8 *p = pin_next(t, one); p && all; p = pin_next(p, one)) { all = drop_one(one, 1); many = many + all; }
        if (all) {
            q[0] = 0; add_number(q, many, 0); add(q, (u8 *)" files are gone from here");
            say_note(q, (u8 *)""); want[0] = 0;
        }
    }
    give(t);
}
// new_one: n: a new file, f: a new folder.
void new_one(u64 folder_, u8 *want)
{
    u8 name[256]; u8 path[600]; name[0] = 0; u8 *q = (u8 *)"Name of the new file: ";
    if (folder_) q = (u8 *)"Name of the new folder: ";
    if (!ask_text(q, name, 200)) return;
    if (!good_name(name)) { say_note((u8 *)"a file can't have that name: ", name); return; }
    path_of(path, name);
    if (length(path) > PATH_MOST) {
        say_note((u8 *)"with all its folders that name gets too long", (u8 *)"");
        return;
    }
    if (exists(path)) { say_note((u8 *)"there is one already: ", path); return; }
    put_short(want, name, 250);
    if (folder_) make_folder(path); else { write_file(path, (u8 *)"", 0); pick_drawn = 0; edit(path, 0); }
}
// other_name: r: another name. Golem's own files keep theirs, and pins move along.
void other_name(u8 *path, u8 *it, u8 *want)
{
    if (golem_needs(path)) { say_note((u8 *)"Golem needs this name: ", path); return; }
    u8 name[256]; put_short(name, it, 199); if (!ask_text((u8 *)"New name: ", name, 200) || same(name, it)) return;
    u8 to[600]; path_of(to, name);
    if (!good_name(name)) say_note((u8 *)"a file can't have that name: ", name);
    else if (length(to) > PATH_MOST) say_note((u8 *)"with all its folders that name gets too long", (u8 *)"");
    else if (golem_needs(to)) say_note((u8 *)"that name belongs to Golem: ", to);
    else if (exists(to)) say_note((u8 *)"there is one already: ", to);
    else if (!may_go((u8 *)"Another name for ", path, 1)) say_note((u8 *)"it keeps its name: ", path);
    else if (rename(path, name)) { put_short(want, name, 250); pin_change(path, to, (u8 *)""); }
    else say_note((u8 *)"COULDN'T rename ", path);
}

// ---- Going about
// shelf_go: into this folder ("" is the first page; golem_: 1 = with Golem's own files).
void shelf_go(u8 *path, u64 golem_)
{
    if (length(path) > 250) { say_note((u8 *)"too deep", (u8 *)""); return; }
    u8 p[300]; copy(p, path, length(path) + 1); copy(here, p, length(p) + 1); golem_view = golem_; files_find[0] = 0; finding = 0;
    pick_at = 0; pick_top = 0;
}
// shelf_up: Backspace: one folder up. You stand on the one you came from.
void shelf_up(u8 *want)
{
    u64 i = length(here); pick_top = 0; if (!i) { golem_view = 0; return; }
    while (i > 0 && here[i - 1] != '\\') i--;
    put_short(want, here + i, 250); if (i > 0) i--;
    here[i] = 0; files_find[0] = 0; if (!i) golem_view = golems_own(want);
}
// shelf_begin: which folder is meant by the word behind "files"? No detours ("box\..\golem"): everything that protects Golem's
// own folders goes by their plain names. Then it begins on the first page.
void shelf_begin(u8 *start)
{
    put_short(here, start, 250); u64 n = length(here); for (u64 i = 0; i < n; i++) if (here[i] == '/') here[i] = '\\';
    for (u64 i = 0; i + 1 < n; i++) if (here[i] == '.' && here[i + 1] == '.' && (!i || here[i - 1] == '\\')
        && (i + 2 == n || here[i + 2] == '\\')) {
        n = 0; here[0] = 0;
    }
    while (n > 0 && here[n - 1] == '\\') { n--; here[n] = 0; }
    golem_view = 0; files_find[0] = 0; finding = 0; in_tree = 0; pick_at = 0; pick_top = 0; tree_top = 0; pick_drawn = 0;
}
// find_key: a key while you search. 1 = it belonged to the search. The list becomes shorter with every letter.
u64 find_key(u64 k)
{
    u64 n = length(files_find); if (k == ESC) { files_find[0] = 0; finding = 0; return 1; }
    if (k == 8) { if (n) files_find[n - 1] = 0; else finding = 0; return 1; }
    if (k >= 32 && k < 127) { if (n < 40) { files_find[n] = (u8)k; files_find[n + 1] = 0; pick_at = 0; } return 1; }
    finding = 0; return 0;
}

u64 menu_open(u8 *line);                                   // further down: needle/menu/place.c
// files: show the folder, wait for a key, do it, and show the folder again.
void files(u8 *start)
{
    files_line[0] = 0; u8 want[256]; u8 path[600]; want[0] = 0; shelf_begin(start); panes_place(); ink_start();
    while (1) {
        if (!read_folder(want)) { if (!here[0]) break; say_note((u8 *)"no such folder: ", here); here[0] = 0; continue; }
        u64 stood = tree_at; tree_read(); if (in_tree && stood < tree_count) tree_at = stood;
        want[0] = 0; chosen_many = 0; u64 k = 0;
        // (choosing with the space bar needn't read the folder again)
        while (1) { k = panes_wait(); if (k != ' ' || finding || in_tree) break; choose_row(); }
        if (k == FILES_LEAVE) break;                       // (a command was chosen on a page of the guide)
        // The tree: Enter goes into the folder, right (and Esc) back to the files.
        if (in_tree) {
            u8 *r = tree_row(tree_at); if (k == 13) { in_tree = 0; shelf_go(r + TREE_PATH, r[TREE_KIND] == 'g'); continue; }
            if (k != LEFT && k != 0) in_tree = 0;
            if (k == 5) { pick_drawn = 0; if (menu_open(files_line)) break; files_line[0] = 0; }
            continue;
        }
        if (finding && find_key(k)) continue;
        u8 *it = (u8 *)""; u64 kind = 0; path[0] = 0; if (k < 256) k = lower(k);
        if (pick_count) {
            it = pick_hidden(pick_at); kind = pick_shown(pick_at)[ROW_KIND];
            if (kind != 'g') {
                path_of(path, it); put_short(want, it, 250);
            }
        }
        // On a pin: its hidden name is the whole path. Only open, copy and "take the pin off" work there, so nobody deletes a
        // file by taking it for its pin.
        u64 on_pin = pick_count && pick_at < pin_rows; if (on_pin) { put_short(path, it, 290); want[0] = 0; }
        if (on_pin && !chosen_many && (k == 'x' || k == 'r' || k == 'd' || k == DELETE)) {
            say_note((u8 *)"this is only the pin (p takes it off). The file itself: ", path); continue;
        }
        if (k == ESC) { if (!files_find[0] || play_over()) break; files_find[0] = 0; continue; }
        if (k == '/') { finding = 1; files_find[0] = 0; continue; }
        if (k == LEFT) { if (tree_wide) in_tree = 1; else shelf_up(want); continue; }
        // Ctrl+E: Needle's menu, as everywhere else. A command chosen there is done after the files have closed.
        if (k == 5) { pick_drawn = 0; if (menu_open(files_line)) break; files_line[0] = 0; continue; }
        if (k == 8) { shelf_up(want); continue; }
        if (k == 13 && kind == 'g') { want[0] = 0; shelf_go((u8 *)"", 1); continue; }
        if (k == 13 && path[0]) { if (kind == 'f') { want[0] = 0; shelf_go(path, 0); } else open_file(path); continue; }
        if (k == 'n' || k == 'f') { if (!here[0]) golem_view = 0; new_one(k == 'f', want); continue; }
        if (k == 'v') { put_all(want); continue; }
        if (!path[0]) continue;
        if (k == 'p') { u64 stay = pick_at; pin_or_not(path, on_pin); if (on_pin) pick_at = stay; }
        if (k == 'c' || k == 'x') hold_up(path, k == 'x');
        if (k == 'r') other_name(path, it, want);
        if (k == 'd' || k == DELETE) drop(path, want);
    }
    give(tree_rows); tree_rows = 0; give(pins_text); pins_text = 0; ink_end(); pick_end();
}
