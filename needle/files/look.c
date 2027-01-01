// needle/files/look.c: the look at a file, at the right, and what hangs on it
// (It belongs to needle/files/panes.c, which says what all of it is about.)

// ---- The look at the file, at the right
// look_line: one line of it.
void look_line(u64 y, u8 *t) { if (y < rows - 3) put_at(look_from, y, t, look_wide, 0); }
// look_empty: make all of the right part empty.
void look_empty()
{
    if (!look_wide) return;
    u64 y = list_top - 2; ink_box(look_from * 8, y * 19, look_wide * 8, (rows - 3 - y) * 19, 0);
}
// look_secret: may what's in this file not be shown just like that? The token and the Wi-Fi password never. And while a task
// presses keys, only Golem's files, because a photo of the screen goes to GitHub.
u64 look_secret(u8 *path)
{
    u64 last = 0; for (u64 i = 0; path[i]; i++) if (path[i] == '\\' || path[i] == '/') last = i + 1;
    u8 t[8]; for (u64 i = 0; i < 6; i++) t[i] = lower(path[last + i] * (length(path + last) > i)); t[5] = 0;
    if (same(t, (u8 *)"token")) return 1;
    if (!play) return 0;
    u8 first[300]; u64 n = 0; while (path[n] && path[n] != '\\' && n < 290) { first[n] = path[n]; n++; }
    first[n] = 0; return !golems_own(first);
}
// look_text: the first lines of a text, with their numbers.
void look_text(u8 *t, u64 n, u64 y, u64 end)
{
    u64 i = 0; for (u64 l = 1; y < end && i < n; l++) {
        u8 b[400]; b[0] = 0; add_number(b, l, 0); while (length(b) < 4) add(b, (u8 *)" ");
        u64 k = 4; while (i < n && t[i] != '\n') {
            u8 c = t[i]; if (c == 9) c = ' ';
            if (k < 300 && c != 13) { b[k] = c; k++; }
            i++;
        }
        b[k] = 0; i++; look_line(y, b); y++;
    }
}
// look_folder: what is in this folder: the first names.
void look_folder(u8 *path, u64 y, u64 end)
{
    u64 f = open(path, 1, 0, 0); if (!f) { look_line(y, (u8 *)"can't be opened"); return; }
    u64 many = 0; while (next_in(f)) {
        many++; if (y + 1 < end) { u8 t[300]; t[0] = 0; add(t, found);
            if (get64((u64)info + 72) & 16) add(t, (u8 *)"\\");
            look_line(y, t); y++; }
    }
    close(f); u8 t[60]; t[0] = 0; if (!many) add(t, (u8 *)"nothing is in it");
    else { add(t, (u8 *)"together: "); add_number(t, many, 0); }
    look_line(end - 1, t);
}
// panes_look: the first half: its name in big letters, and how it begins.
enum { LOOK_MOST = 300000 };                               // a bigger file isn't read just for a look
u64 look_end;                                              // the line under it, where "what hangs on it" begins
void panes_look(u8 *path, u64 kind)
{
    if (!look_wide) return;
    look_empty(); look_end = rows - 12; u64 y = list_top + 1; if (!path[0] && kind != 'g') return;
    u64 last = 0; for (u64 i = 0; path[i]; i++) if (path[i] == '\\') last = i + 1;
    u8 *name = path + last; if (kind == 'g') name = (u8 *)"GOLEM";
    if (!ink_word(look_from * 8, (list_top - 2) * 19, name, look_wide * 8)) look_line(list_top - 2, name);
    if (kind == 'g') {
        look_line(y, (u8 *)"The scripts and programs that Golem is made of.");
        look_line(y + 1, (u8 *)"Enter shows them. You can change every script;");
        look_line(y + 2, (u8 *)"what Golem needs to start can't be deleted."); return;
    }
    if (kind == 'f') { look_folder(path, y, look_end); return; }
    if (look_secret(path)) { look_line(y, (u8 *)"private, so it isn't shown here"); return; }
    u64 f = open(path, 1, 0, 0); if (!f) { look_line(y, (u8 *)"it isn't there any more"); return; }
    u8 size[8]; put64((u64)size, 1200); ask(f, 64, f, (u64)name_file_info, (u64)size, (u64)info, 0, 0); close(f);
    u64 big = get64((u64)info + 8); u8 b[100]; b[0] = 0;
    if (!big) { look_line(y, (u8 *)"empty"); return; }
    if (big > LOOK_MOST) { add(b, (u8 *)"too big for a look: "); size_say(b, big); look_line(y, b); return; }
    ear_hush++; u8 *t = read_file(path); ear_hush--; u64 n = file_size; if (!t) { look_line(y, (u8 *)"can't be read"); return; }
    u64 is_text = 1; for (u64 i = 0; i < n && is_text; i++) if (!t[i]) is_text = 0;
    if (is_text) look_text(t, n, y, look_end); else look_line(y, (u8 *)"no text: a program, a picture, or something else");
    give(t);
}
// panes_hangs: the second half: what hangs on this file: which programs and scripts couldn't do without it.
void panes_hangs(u8 *path, u64 kind)
{
    if (!look_wide || !path[0] || kind == 'g') return;
    if (!map_ready()) return;
    draw_bar(rows - 2, (u8 *)"", NORMAL);
    hang_to = take(HANG_ROOM); if (!hang_to) return;
    hangs(path); u8 *t = hang_to; hang_to = 0;
    ink_box(look_from * 8, look_end * 19 + 9, look_wide * 8, 1, 1); u64 y = look_end + 1;
    look_line(y, (u8 *)"What hangs on it"); y++;
    if (!hang_count) {
        if (golem_needs(path)) look_line(y, (u8 *)"  Golem needs it to start.");
        else look_line(y, (u8 *)"  nothing. Safe to move or delete.");
    }
    u64 many = 0; for (u8 *p = t; *p && many < 5; many++) {
        u8 b[400]; b[0] = ' '; b[1] = ' '; line_into(b + 2, p, 300); look_line(y, b); y++;
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    if (hang_count > many) {
        u8 b[60]; b[0] = 0; add(b, (u8 *)"  and "); add_number(b, hang_count - many, 0); add(b, (u8 *)" more"); look_line(y, b);
    }
    give(t);
}

// ---- Drawing it all, and waiting for a key
// tree_go: up or down in the tree, over the headlines.
void tree_go(u64 down)
{
    u64 i = tree_at; while (1) {
        if (down) { i++; if (i >= tree_count) return; } else { if (!i) return; i--; }
        if (tree_row(i)[TREE_KIND] != 'h') { tree_at = i; return; }
    }
}
// cursor_shown: the firmware's own blinking line: not on these pages, only where you type.
void cursor_shown(u64 yes_) { ask(screen, 64, screen, yes_, 0, 0, 0, 0); }
u64 guide(u8 *words, u8 *line);                            // further down: needle/guide/guide.c
enum { FILES_LEAVE = 2000 };                               // (no key has this number: the files close, files_line says why)
u8 files_line[256];  // a command that was chosen meanwhile, to do when the files have closed
// files_tell: the left button: what is this file? The guide tells about it. "" = Golem's own files, or the first page. 1 = a link
// there was a command: it stands in files_line, and the files close for it.
u64 files_tell(u8 *path)
{
    u8 w[300]; w[0] = 0; if (path[0]) { add(w, (u8 *)"about:file "); put_short(w + 11, path, 240); }
    else add(w, (u8 *)"about:word !files");
    ink_end(); cursor_shown(1); u64 went = guide(w, files_line); if (!went) files_line[0] = 0;
    ink_start(); cursor_shown(0); pick_drawn = 0; looked_at = 0; return went;
}
// panes_all: the whole page.
void panes_all()
{
    if (!pick_drawn) clear();
    panes_head(); panes_lines(); panes_keys(); draw_bar(rows - 2, pick_note, BRIGHT); pick_note[0] = 0;
    for (u64 y = 0; y < list_rows + 2; y++) tree_draw(y);
    for (u64 y = 0; y < list_rows; y++) list_draw(y);
    pick_drawn = 1; looked_at = 0;
}
// panes_wait_: show the page, let the arrow keys move, and give back the first key that means something else, as pick does. Where
// you stand is in pick_at, or in tree_at if in_tree is 1.
u64 panes_wait_()
{
    if (!pick_count) pick_at = 0; else if (pick_at >= pick_count) pick_at = pick_count - 1;
    u64 all = 1; u64 tree_lines = list_rows + 2;
    while (1) {
        // Do the rows you stand on lie inside of what is shown? Else move it.
        if (pick_at < pick_top) { pick_top = pick_at; all = 1; }
        if (pick_at >= pick_top + list_rows) { pick_top = pick_at - list_rows + 1; all = 1; }
        if (tree_at < tree_top) { tree_top = tree_at; if (tree_at < 3) tree_top = 0; all = 1; }
        if (tree_at >= tree_top + tree_lines) { tree_top = tree_at - tree_lines + 1; all = 1; }
        if (all) panes_all();
        all = 0;
        // First only the row; after a moment without a key the look at it; and then what hangs on it.
        u64 k = 0; u8 path[600]; path[0] = 0; u64 kind = 0;
        if (pick_count) {
            kind = pick_shown(pick_at)[ROW_KIND]; u8 *it = pick_hidden(pick_at);
            if (pick_at < pin_rows) put_short(path, it, 290); else if (kind != 'g') path_of(path, it);
        }
        if (looked_at < 1 && !in_tree) { k = pointer_wait(150); if (!k) { panes_look(path, kind); looked_at = 1; continue; } }
        if (!k && looked_at < 2 && !in_tree) {
            k = pointer_wait(600);
            if (!k) {
                panes_hangs(path, kind); looked_at = 2; continue;
            }
        }
        if (!k) k = pointer_wait(0);
        // The pointer goes to the row it's on. Then the left button tells about it, and the right one opens it, like Enter. The
        // wheel is three rows.
        k = button(k); if (k == P_CLICK || k == P_RIGHT) {
            u64 opens = k == P_RIGHT;
            u64 x = pointer_column(); u64 y = pointer_row(); if (y + 2 < list_top || y >= list_top + list_rows) continue;
            if (tree_wide && x + 2 < list_from) {
                u64 i = tree_top + y + 2 - list_top; if (i >= tree_count || tree_row(i)[TREE_KIND] == 'h') continue;
                tree_at = i; in_tree = 1; if (opens) return 13;
                // (0: the folder is read again, because a text that was opened there may have used the same memory)
                put_short(path, tree_row(i) + TREE_PATH, 250); if (files_tell(path)) return FILES_LEAVE;
                return 0;
            }
            if (y < list_top || pick_top + y - list_top >= pick_count || x >= list_from + list_wide) continue;
            in_tree = 0; pick_at = pick_top + y - list_top; if (opens) return 13;
            kind = pick_shown(pick_at)[ROW_KIND]; path[0] = 0; u8 *it = pick_hidden(pick_at);
            if (pick_at < pin_rows) put_short(path, it, 290); else if (kind != 'g') path_of(path, it);
            if (files_tell(path)) return FILES_LEAVE;
            return 0;
        }
        if (k == P_DRAG) continue;
        u64 last = 0; if (pick_count) last = pick_count - 1;
        if (in_tree) {
            u64 was = tree_at; if (k == UP || k == P_UP) tree_go(0); else if (k == DOWN || k == P_DOWN) tree_go(1); else return k;
            if (tree_at < tree_top + tree_lines && tree_at >= tree_top) {
                tree_draw(was - tree_top); tree_draw(tree_at - tree_top);
            }
            continue;
        }
        u64 was = pick_at; u64 step = 0; if (k == P_UP || k == P_DOWN) step = 3;
        if (k == UP || k == DOWN) step = 1;
        if (k == PAGE_UP || k == PAGE_DOWN) step = list_rows;
        if (k == UP || k == P_UP || k == PAGE_UP) { if (pick_at > step) pick_at = pick_at - step; else pick_at = 0; }
        else if (k == DOWN || k == P_DOWN || k == PAGE_DOWN) { pick_at = pick_at + step; if (pick_at > last) pick_at = last; }
        else if (k == HOME) pick_at = 0;
        else if (k == END) pick_at = last;
        else return k;
        if (pick_at == was) continue;
        looked_at = 0; if (pick_at < pick_top || pick_at >= pick_top + list_rows) continue;
        list_draw(was - pick_top); list_draw(pick_at - pick_top);
    }
}
// panes_wait: the same, for everybody: without the blinking line.
u64 panes_wait() { cursor_shown(0); u64 k = panes_wait_(); cursor_shown(1); return k; }
