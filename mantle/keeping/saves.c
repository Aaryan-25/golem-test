// mantle/keeping/saves.c: saves: making one, the list, another name, a copy
// (It belongs to mantle/keeping/note.c, which says what all of it is about.)

// drive_piece: how many bytes piece number i of a disk has: 4096, but the last one may have less.
u64 drive_piece(u64 d, u64 i)
{
    u64 size = drive_(d, D_SIZE); u64 at = i * PAGE;
    if (at >= size) return 0;
    if (size - at < PAGE) return size - at;
    return PAGE;
}
u8 save_name[60]; u64 save_size;
// save_piece: one page with its number.
void save_piece(u64 number, u64 from) { u8 n[8]; put64((u64)n, number); pipe_put(n, 8); pipe_put((u8 *)from, PAGE); }
// save_first: how the names of this room's saves begin. A room without settings has no name, and its saves are only called by the
// date.
void save_first(u8 *to)
{
    u8 *n = may_name(); u64 i = 0;
    while (n[i] && i < 20) { to[i] = n[i]; if (to[i] == ' ') to[i] = '-'; i++; }
    to[i] = 0; if (i) add(to, (u8 *)".");
}
// save_room: write the room, which stands still, into a file with the date as its name. 1 = it's there.
u64 save_room()
{
    if (may_throw() || spoiled) return 0;                  // (a room to throw away leaves nothing; nor one that was caught)
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\saves"); saves_sweep(); shared_back();
    u8 *n = take(PAGE); if (!n) return 0;
    // (its name: the room's, and the date: winxp.2026-12-26_1705-33.room. Two in the same second, or a PC without a clock: -2
    // behind it)
    note_clean(n); u8 *date = n + NOTE_DATE;
    for (u64 k = 1; k < 10 && (k == 1 || exists(save_path(save_name))); k++) {
        save_first(save_name); add(save_name, date); if (k > 1) { add(save_name, (u8 *)"-"); add_number(save_name, k, 0); }
        add(save_name, (u8 *)".room");
    }
    u8 path[100]; path[0] = 0; add(path, save_path(save_name)); if (!pipe_write(path)) { give(n); return 0; }
    pipe_put(n, PAGE);
    for (u64 p = 0; p < room_size && !pipe_bad; p = p + PAGE) if (!empty_page_(ram(p))) save_piece(p, ram(p));
    u64 pieces = 0; if (disk_(D_AT)) pieces = disk_pages(disk_(D_SIZE));
    for (u64 i = 0; i < pieces && !pipe_bad; i++) if (drive_is_changed(DRIVE_DISK, i)) {
        fill(n, 0, PAGE);
        if (drive_out(DRIVE_DISK, i * PAGE, n, drive_piece(DRIVE_DISK, i))) save_piece(of_disk() + i * PAGE, (u64)n);
        else pipe_bad = 1;
    }
    give(n);
    for (u64 p = 0; p < extra_all() && !pipe_bad; p = p + PAGE)
        if (!empty_page_(extra_piece(p))) save_piece(of_extra() + p, extra_piece(p));
    u64 went = pipe_done(path); save_size = pipe_all;
    if (went) heard_room((u8 *)"saved");
    return went;
}

// THE LIST OF SAVES, for the command "mantle saves" and for a page in Lantern's menu.
//   saves_count: how many are there? (It goes through the folder once, and remembers up to 100 names.)
//   save_look(i): look at number i. Then save_is is its name (without .room), save_date when it was made, save_bytes its size, save_kind what ran in it. 0 = there's no such one
enum { SAVES_MOST = 100, SAVE_LETTERS = 60 };
// (save_kind: three names of 59 letters, and the words between them, are 198. A save written by hand can have all three that
// long)
u8 *saves_list; u64 saves_there; u8 save_is[60]; u8 save_date[24]; u8 save_kind[200]; u64 save_bytes;
// save_plain: words out of a file that somebody else may have written. Nothing of them may look like a line, or an answer, of
// ours:
// a space becomes -, and everything that isn't an ordinary letter or sign a ?. (As heard_name does it for Eye.)
void save_plain(u8 *to, u8 *from, u64 most)
{
    u64 i = 0; while (i < most && from[i]) {
        to[i] = from[i]; if (to[i] == ' ') to[i] = '-';
        if (to[i] < 33 || to[i] > 126 || to[i] == '|') to[i] = '?';
        i++;
    }
    to[i] = 0;
}
// save_kind_words: say in words what kind of room this save is. "n": its first page. 0 = it isn't a save.
u64 save_kind_words(u8 *n)
{
    save_kind[0] = 0; if (!same_bytes(n, note_mark(), 12)) return 0;
    u64 kind = get64((u64)n + NOTE_KIND);
    if (!kind) add(save_kind, (u8 *)"the little typing program");
    if (kind == 1) add(save_kind, (u8 *)"the small Linux");
    if (kind == 2) for (u64 d = 0; d < NO_DRIVE; d++) {
        u8 *t = n + NOTE_DISK + d * D_STEP + D_NAME; t[59] = 0;
        if (!t[0]) continue;
        if (save_kind[0]) add(save_kind, (u8 *)" + ");
        if (d == DRIVE_DISK) add(save_kind, (u8 *)"disk ");
        if (d == DRIVE_CD) add(save_kind, (u8 *)"CD ");
        if (d == DRIVE_SHARED) add(save_kind, (u8 *)"shared ");
        u8 plain_[60]; save_plain(plain_, t, 59); add(save_kind, plain_);
    }
    save_plain(save_date, n + NOTE_DATE, 23); return 1;
}
// save_open: look at the save in this file
u64 save_open(u8 *file)
{
    u64 f = open(save_path(file), 1, 0, 0); if (!f) return 0;
    save_bytes = 0; save_date[0] = 0; if (get_info(f)) save_bytes = get64((u64)info + 8);
    u8 *n = take(PAGE); u8 s[8]; put64((u64)s, PAGE);
    u64 fine = n && save_bytes > PAGE && !ask(f, 32, f, (u64)s, (u64)n, 0, 0, 0) && get64((u64)s) == PAGE && save_kind_words(n);
    u64 old_mark = !fine && n && save_bytes > PAGE && same_bytes(n, (u8 *)"GOLEMROOM-", 10) && !same_bytes(n, note_mark(), 12);
    give(n); close(f);
    copy(save_is, file, length(file) + 1); save_is[length(file) - 5] = 0;
    if (!fine) {
        save_kind[0] = 0;
        if (old_mark) add(save_kind, (u8 *)"from an older Mantle: this one can't open it");
        else add(save_kind, (u8 *)"damaged");
    }
    // (an older save: there its name was the date)
    if (!save_date[0]) save_plain(save_date, save_is, 23);
    return fine;
}
// saves_count: make a list of all saves, on both parts.
u64 saves_count()
{
    if (!saves_list) saves_list = take(SAVES_MOST * SAVE_LETTERS);
    saves_there = 0; if (!saves_list) return 0;
    for (u64 k = 0; k < 2; k++) {
        u64 folder = folder_both(k, (u8 *)"saves"); if (!folder) continue;
        while (saves_there < SAVES_MOST && next_in(folder)) if (length(found) > 5 && length(found) < 59
            && ends_with(found, (u8 *)".room") && !twice(k, (u8 *)"saves", found)) {
            copy(saves_list + saves_there * SAVE_LETTERS, found, length(found) + 1); saves_there++;
        }
        close(folder);
    }
    return saves_there;
}
// save_look: open number i, and read what it's about.
u64 save_look(u64 i) { if (i >= saves_there) return 0; save_open(saves_list + i * SAVE_LETTERS); return 1; }
// save_mine: does this save belong to the room that is there? Its name says so. An older one only has the date as its name: then
// it's this room's if it started from the same disk.
u64 save_mine(u8 *file)
{
    u8 first[30]; save_first(first); if (!room_note) return 1;
    if (!is_number(file[0]) || !first[0]) return starts(file, first) && is_number(file[length(first)]);
    u8 *n = take(PAGE); u64 f = open(save_path(file), 1, 0, 0); u64 mine = 0;
    if (n && f && big_moves(f, 0, n, PAGE, 0) == PAGE) mine = same_bytes(n + NOTE_DISK + D_NAME, drive_name(DRIVE_DISK), 59);
    if (f) close(f);
    give(n); return mine;
}
// newest_save: the one with the latest date, of the room that is there (without one: of all). Its name goes into save_name. 0 =
// there is none.
u64 newest_save()
{
    save_name[0] = 0; u8 best[24]; best[0] = 0; u64 n = saves_count();
    for (u64 k = 0; k < n; k++) {
        if (!save_mine(saves_list + k * SAVE_LETTERS) || !save_open(saves_list + k * SAVE_LETTERS)) continue;
        u64 i = 0; while (save_date[i] && save_date[i] == best[i]) i++;
        if (save_date[i] > best[i] || !save_name[0]) {
            copy(best, save_date, 24); copy(save_name, saves_list + k * SAVE_LETTERS, SAVE_LETTERS);
        }
    }
    return save_name[0] != 0;
}

// The words behind "mantle save". A name may be said with .room or without.
// save_called: turn what you typed into the name of a save's file, in "to". 0 = a save can't be called that.
u64 save_called(u8 *to, u8 *name)
{
    if (!name_fine(name)) return 0;
    copy(to, name, length(name) + 1);
    if (!ends_with(to, (u8 *)".room")) {
        if (length(to) > 45) return 0;
        add(to, (u8 *)".room");
    }
    return length(to) > 5;
}
// save_pick: this is the save that load_room shall load.
u64 save_pick(u8 *name)
{
    u8 n[60];
    if (!save_called(n, name) || !exists(save_path(n))) return 0;
    copy(save_name, n, length(n) + 1);
    return 1;
}
// save_throw: delete one.
u64 save_throw(u8 *name) { u8 n[60]; return save_called(n, name) && delete(save_path(n)); }
// save_rename: give a save another name. 0 = there's no such save, or one with the new name already.
u64 save_rename(u8 *name, u8 *new_)
{
    u8 a[60]; u8 b[60]; u8 from[100]; if (!save_called(a, name) || !save_called(b, new_) || exists(save_path(b))) return 0;
    from[0] = 0; add(from, save_path(a)); return rename(from, save_path(b));
}
// save_copy: copy one under another name.
u64 save_copy(u8 *name, u8 *new_)
{
    u8 a[60]; u8 b[60]; u8 to[100]; if (!save_called(a, name) || !save_called(b, new_) || exists(save_path(b))) return 0;
    to[0] = 0; add(to, save_path(b)); u64 f = open(save_path(a), 1, 0, 0); if (!f) return 0;
    u64 size = 0; if (get_info(f)) size = get64((u64)info + 8);
    u8 *piece = take(65536); u64 fine = piece && size > PAGE + 8 && pipe_write(to);
    if (!fine) {
        give(piece); close(f);
        return 0;
    }
    u64 left = size - 8;  // (its fingerprint at the end is made anew, and must come out the same)
    while (left && !pipe_bad) {
        u8 s[8]; u64 k = 65536;
        if (k > left) k = left;
        put64((u64)s, k);
        if (ask(f, 32, f, (u64)s, (u64)piece, 0, 0, 0) || !get64((u64)s)) {
            pipe_bad = 1; break;
        }
        k = get64((u64)s); pipe_put(piece, k); left = left - k;
    }
    u8 last[8]; u8 s[8]; put64((u64)s, 8); if (ask(f, 32, f, (u64)s, (u64)last, 0, 0, 0)) pipe_bad = 1;
    close(f); give(piece); if (!pipe_bad) { pipe_empty(); if (pipe_mark != get64((u64)last)) pipe_bad = 1; }
    return pipe_done(to);
}
// saves_show: show them all.
void saves_show()
{
    // First the last moments, one for each room: when, how much of it there is, and how long the writing took the last time.
    u64 rooms_ = may_list(); u64 some = 0; u8 *h = take(PAGE);
    for (u64 i = 0; h && i < rooms_; i++) {
        last_mend(may_row(i)); if (!last_head(may_row(i), h, PAGE)) continue;
        if (!some) show_line((u8 *)"The last moment of each room, written by itself (mantle room go NAME):");
        some = 1; u8 when[24]; save_plain(when, h + L_DATE, 23); show((u8 *)"    "); show(may_row(i)); show((u8 *)"   ");
        show(when); show((u8 *)"   ");
        show_number(get64((u64)h + L_ALL) / 256); show((u8 *)" MB, the last time "); show_number(get64((u64)h + L_WROTE) / 1024);
        show((u8 *)" KB of it were new, in "); show_number(get64((u64)h + L_TOOK)); show_line((u8 *)" thousandths of a second");
    }
    give(h);
    u64 n = saves_count(); if (!n) { show_line((u8 *)"Nothing saved with F5 yet."); return; }
    show_line((u8 *)"Saved with F5 (mantle save load NAME):");
    for (u64 i = 0; i < n; i++) {
        save_look(i); u8 name[60]; save_plain(name, save_is, 59); show((u8 *)"    "); show(name);
        show((u8 *)"   "); show(save_date);
        show((u8 *)"   "); show_number(save_bytes / 1024); show((u8 *)" KB   ");
        show_line(save_kind);
    }
}
// save_words: "copy A B", "rename A B", "throw A". (load goes through mantle/view/typing.c, because a room comes up.)
void save_words(u8 *w)
{
    u8 a[60]; u8 b[60]; u8 *one = a; u64 i = 0; u64 way = 0;
    if (starts(w, (u8 *)"copy ")) way = 1;
    if (starts(w, (u8 *)"rename ")) way = 2;
    if (starts(w, (u8 *)"throw ")) way = 3;
    while (w[i] && w[i] != ' ') i++;
    a[0] = 0; b[0] = 0;
    for (u64 k = 0; k < 2; k++) {
        u64 n = 0;
        while (w[i] == ' ') i++;
        while (w[i] && w[i] != ' ' && n < 58) {
            one[n] = w[i]; n++; i++;
        }
        one[n] = 0; one = b;
    }
    if (!way || !a[0] || (way < 3 && !b[0])) {
        show_line((u8 *)"mantle saves   mantle save load NAME   save copy NAME NEW   save rename NAME NEW   save throw NAME");
        return;
    }
    u8 n[60];
    if (!save_called(n, a) || (way < 3 && !save_called(n, b))) {
        show_line((u8 *)"A save's name has only letters, numbers, - _ and points in it, at most 45.");
        return;
    }
    u64 went = 0;
    if (way == 1) went = save_copy(a, b);
    if (way == 2) went = save_rename(a, b);
    if (way == 3) went = save_throw(a);
    if (went) show_line((u8 *)"Done."); else if (way == 3) show_line((u8 *)"There's no such save.");
    else show_line((u8 *)"That didn't work: there's no such save, or the new name is taken, or the pendrive is full. Nothing was changed.");
}
