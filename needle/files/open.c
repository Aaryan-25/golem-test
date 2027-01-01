// needle/files/open.c: what the file manager does with one file: open it, put it into the bin, and which ones are Golem's
// (The pages themselves: needle/files/shelf.c fills them, needle/files/panes.c draws them, needle/files/orders.c knows the keys.)

u8 here[300];                                              // the folder you are in: "" is the pendrive itself, or like golem\old

// path_of: the full name of something in this folder.
void path_of(u8 *to, u8 *name) { to[0] = 0; add(to, here); if (here[0]) add(to, (u8 *)"\\"); add(to, name); }

// golem_needs: may this never be deleted, moved or written over? Everything in EFI (the first Golem), every program that Golem
// starts, and the folders they are in. Your extensions are yours.
u64 golem_needs(u8 *path)
{
    u8 t[600]; u64 n = length(path); if (n > 590) return 1; for (u64 i = 0; i <= n; i++) t[i] = lower(path[i]);
    if (starts(t, (u8 *)"efi") && (!t[3] || t[3] == '\\')) return 1;
    if (ends(t, (u8 *)".efi") && !starts(t, (u8 *)"extensions\\")) return 1;
    return same(t, (u8 *)"golem") || same(t, (u8 *)"needle") || same(t, (u8 *)"lantern") || same(t, (u8 *)"eye")
        || same(t, (u8 *)"spider") || same(t, (u8 *)"mantle") || same(t, (u8 *)"carapace") || same(t, (u8 *)"drivers")
        || same(t, (u8 *)"guides");
}

// is_folder_: is this name a folder?
u64 is_folder_(u8 *path)
{
    u64 f = open(path, 1, 0, 0);
    if (!f) return 0;
    u8 size[8]; put64((u64)size, 1200);
    u64 good = ask(f, 64, f, (u64)name_file_info, (u64)size, (u64)info, 0, 0) == 0; close(f);
    return good && (get64((u64)info + 72) & 16) != 0;
}
// good_name: can a file have this name?
u64 good_name(u8 *t)
{
    if (!t[0] || t[0] == '.' || length(t) > 200) return 0;
    for (u64 i = 0; t[i]; i++) if (t[i] == '\\' || t[i] == '/' || t[i] == ':' || t[i] == '*' || t[i] == '?' || t[i] == '"'
        || t[i] == '<' || t[i] == '>' || t[i] == '|') return 0;
    return 1;
}

// open_file: open it in the editor, if it is text. A file with a 0 in it is something else (a program, a picture).
void open_file(u8 *path)
{
    if (length(path) > PATH_MOST) { say_note((u8 *)"with all its folders its name is too long to open it", (u8 *)""); return; }
    // A picture? Then the extension view shows it, if it's on.
    u64 z = length(path); if (z > 4) {
        u8 e[5]; copy(e, path + z - 4, 5); for (u64 i = 0; i < 4; i++) e[i] = lower(e[i]);
        if ((same(e, (u8 *)".bmp") || same(e, (u8 *)".png") || same(e, (u8 *)".jpg") || same(e, (u8 *)"jpeg"))
            && ext_on((u8 *)"view")) {
            u64 was = editing; editing = 0; heads_read(); pick_drawn = 0; clear(); cursor(0, 0);
            u64 row_ = cursor_row(); u8 *kept_t = text; u64 kept_l = text_length; u64 kept_a = at;
            ext_run((u8 *)"view", path); text = kept_t; text_length = kept_l; at = kept_a;
            editing = was;
            if (cursor_row() != row_) wait_key();          // (it said something, so it couldn't show it)
            return;
        }
    }
    u8 *t = read_file(path); u64 n = file_size; if (!t) { say_note((u8 *)"can't be read: ", path); return; }
    u64 is_text = n < 4000000; for (u64 i = 0; i < n && is_text; i++) if (!t[i]) is_text = 0;
    give(t); pick_drawn = 0; if (is_text) edit(path, 0); else say_note((u8 *)"this isn't text, so it can't be opened: ", path);
}

// into_bin: put it into the bin, as the command delete does (golem/filing/bin.c): first a copy there, and only if all of it is
// there, the old one goes. So no key in here takes anything away for good. 1 = it's in the bin. 0 = nothing changed, and a note
// says why.
u64 into_bin(u8 *path)
{
    u64 folder_ = is_folder_(path); u64 last = 0; for (u64 i = 0; path[i]; i++) if (path[i] == '\\') last = i + 1;
    // (only an empty folder. A full one can be big, and Golem's own command can carry it whole)
    if (folder_) {
        u64 f = open(path, 1, 0, 0); u64 any = f && next_in(f); if (f) close(f);
        if (any) { say_note((u8 *)"this folder isn't empty. To put all of it into the bin, type: delete ", path); return 0; }
    }
    u8 *t = 0; if (!folder_) t = read_file(path);
    u64 n = file_size; if (!folder_ && !t) { say_note((u8 *)"can't be read, so it stays: ", path); return 0; }
    // A free name in the bin: letter.txt, 2-letter.txt, 3-letter.txt ...
    make_folder((u8 *)"bin"); u8 to[600]; u64 k = 1;
    while (k < 1000) {
        to[0] = 0; add(to, (u8 *)"bin\\"); if (k > 1) { add_number(to, k, 0); add(to, (u8 *)"-"); }
        add(to, path + last); if (!exists(to)) break; k++;
    }
    u64 good = 0; if (k < 1000) { if (folder_) { make_folder(to); good = exists(to); } else good = write_file(to, t, n); }
    give(t); if (!good) { say_note((u8 *)"it doesn't fit into the bin, so it stays. More room: bin empty", (u8 *)""); return 0; }
    if (!delete(path)) { say_note((u8 *)"a copy is in the bin, but the old one can't be taken away: ", path); return 0; }
    say_note((u8 *)"in the bin: ", to); return 1;
}
// bin_far: does it lie in the bin already, or on another pendrive (3:) or part (2:)? The bin is only for Golem's own part, so
// from there it goes for good, and the question says so.
u64 bin_far(u8 *path)
{
    if (path[0] && path[1] == ':') return 1;
    return lower(path[0]) == 'b' && lower(path[1]) == 'i' && lower(path[2]) == 'n' && (path[3] == '\\' || !path[3]);
}
