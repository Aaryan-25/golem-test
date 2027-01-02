// golem/filing/copy.c: copy and move
// (It belongs to golem/filing/paths.c, which says what all of it is about.)

// room_for: would this many bytes fit there, and still leave some for Golem? Without room Golem can't keep its own notes, no
// driver is tried, and no update comes in. So a copy never takes the last 6 MB.
enum { ROOM_KEPT = 6291456 };
u64 room_for(u8 *to, u64 size)
{
    u64 top = root; if (root_pc) top = root_pc;
    u64 kept_ = ROOM_KEPT; u8 t[1200]; u8 n[8]; put64((u64)n, 1200);
    if (starts(to, (u8 *)"2:")) top = two_find();
    // (another pendrive: that one may get full. It's closed again below)
    u64 three = starts(to, (u8 *)"3:"); if (three) { top = three_open(); kept_ = 0; }
    if (!top) return 0;
    u64 no = ask(top, 64, top, (u64)name_file_room, (u64)n, (u64)t, 0, 0); if (three) ask(top, 16, top, 0, 0, 0, 0, 0);
    if (no) return 1;                                      // (it doesn't say: then try it)
    return get64((u64)t + 24) >= size + kept_;
}
u64 filing_full;                                           // 1 = something wasn't copied, because there's no room
// copy_one: a file. It's read back and compared. 1 = it's there, whole.
u64 copy_one(u8 *from, u8 *to)
{
    if (exists(to)) return 0; u8 *t = read_file(from); if (!t) return 0; u64 n = file_size;
    if (!room_for(to, n)) { filing_full = 1; give(t); return 0; } u64 good = write_file(to, t, n);
    if (good) {
        u8 *b = read_file(to); good = b && file_size == n && same_bytes(t, b, n); give(b);
        if (!good) delete(to);
    }
    give(t);
    return good;
}
// copy_all: a file, or a folder and everything below it. The names of a folder are collected first: opening files in between
// would disturb the list.
void copy_all(u8 *from, u8 *to, u64 deep)
{
    if (filing_full) { filing_no++; return; }              // no room any more: it would only go on for nothing
    // A single file: copy it, and count.
    if (!is_folder(from)) { if (copy_one(from, to)) filing_many++; else filing_no++; return; }
    if (deep > FILING_DEEP || exists(to)) { filing_no++; return; }
    // A folder: make the new one, and collect all names in the old one first. (Copying opens more files, and the firmware can't
    // keep every folder open meanwhile.)
    make_folder(to); u64 f = open(from, 1, 0, 0); u8 *names_ = take(65536);
    if (!f || !names_) {
        filing_no++;
        if (f) close(f);
        give(names_);
        return;
    }
    u64 at = 0;
    while (next_in(f)) {
        u64 n = length(found);
        if (same(found, (u8 *)".") || same(found, (u8 *)"..")) continue;
        if (at + n + 2 > 65000) {
            filing_no++; break;
        }
        copy(names_ + at, found, n + 1); at = at + n + 1;
    }
    // Now one name after the other. A folder in it goes the same way again, one floor deeper.
    close(f); u64 i = 0;
    while (i < at) {
        u8 *n = names_ + i; i = i + length(n) + 1;
        if (length(from) + length(n) > PATH_LONG - 4 || length(to) + length(n) > PATH_LONG - 4) {
            filing_no++; continue;
        }
        u8 a[400]; u8 b[400]; path_join(a, from, n); path_join(b, to, n); copy_all(a, b, deep + 1);
    }
    give(names_);
}
// remove_all: a file, or a folder with everything in it. Only used after a good copy, and for the bin. 1 = it's gone.
u64 remove_all(u8 *name, u64 deep)
{
    if (is_folder(name)) for (u64 i = 0; i < 5000 && deep < REMOVE_DEEP; i++) {
        u64 f = open(name, 1, 0, 0);
        if (!f) return 0;
        u64 any = 0;
        while (!any && next_in(f)) any = !same(found, (u8 *)".") && !same(found, (u8 *)"..");
        close(f); if (!any) break;
        if (length(name) + length(found) > PATH_LONG - 4) return 0;
        u8 a[400]; path_join(a, name, found);
        if (!remove_all(a, deep + 1)) return 0;
    }
    return delete(name);
}
// two_names: "a b", or "a name" "another": the names with spaces stand in quotes.
u64 two_names(u8 *a, u8 *b, u8 *t)
{
    for (u64 k = 0; k < 2; k++) {
        u8 *to = a; if (k) to = b; u8 w[400]; u64 n = 0; while (*t == ' ') t++; u64 end = ' '; if (*t == '"') { end = '"'; t++; }
        while (*t && *t != end && n < PATH_LONG - 1) {
            w[n] = *t; n++; t++;
        }
        w[n] = 0;
        if (*t) t++;
        path_plain(to, w);
        if (!to[0]) return 0;
    }
    while (*t == ' ') t++; return !*t;
}
// last_part: the name at the end of a path, without its folders.
u8 *last_part(u8 *p) { u64 k = 0; for (u64 i = 0; p[i]; i++) if (p[i] == '\\') k = i + 1; return p + k; }
// filing_yours: may this be moved or deleted? Golem's own folders and files, and the first folder of everything, not. (The disks
// of the rooms, 2:\mantle\disks, have a word of their own: see into_bin.)
u64 filing_yours(u8 *p)
{
    u8 real[700]; if (!p[0] || starts(p, (u8 *)"2:") || starts(p, (u8 *)"3:")) return 0; path_true(real, p); p = real;
    u8 l[410]; lower_all(l, p); if (length(p) > 398 || !own_text(l) || same(l, (u8 *)"bin")) return 0;
    add(l, (u8 *)"\\"); if (!own_text(l)) return 0;
    return !starts(l, (u8 *)"efi\\") && !starts(l, (u8 *)"carapace\\") && !starts(l, (u8 *)"drivers\\")
        && !starts(l, (u8 *)"extensions\\") && !starts(l, (u8 *)"update\\") && !starts(l, (u8 *)"token")
        && !starts(l, (u8 *)"mine\\") && !same(l, (u8 *)"system volume information\\");
}
// copy_or_move: the commands copy and move. All refusals come first (Golem's own files, tokens, a folder into itself, too little
// room), and only then something is written. Moving is copying, and then taking the old one away.
void copy_or_move(u8 *t, u64 move_)
{
    u8 a[400]; u8 b[400];
    if (!two_names(a, b, t)) {
        show_line((u8 *)"write it like this: copy FROM TO. A name with spaces stands in quotes: copy \"my text.txt\" notes.txt");
        return;
    }
    if (!exists(a)) { show_line((u8 *)"there is no such file or folder"); return; }
    if (move_ && (starts(a, (u8 *)"2:") || starts(a, (u8 *)"3:"))) {
        show_line((u8 *)"from another pendrive or part things can only be copied");
        return;
    }
    if (move_ && !filing_yours(a) && !in_bin(a)) {
        show_line((u8 *)"that one belongs to Golem, so it can only be copied");
        return;
    }
    // into that folder
    // Into a folder: then it keeps its own name there.
    if (is_folder(b)) {
        u8 c[400];
        if (length(b) + length(last_part(a)) > PATH_LONG - 4) return;
        path_join(c, b, last_part(a)); copy(b, c, length(c) + 1);
    }
    // All reasons not to do it. Both paths are compared in small letters, with a \ at the end, so that "box" isn't taken for the
    // beginning of "boxes".
    if (exists(b)) { show(b); show_line((u8 *)" is there already. Nothing is written over"); return; }
    if (starts(last_part(a), (u8 *)"token")) {
        show_line((u8 *)"the files with your token and your Wi-Fi keys stay where they are: under another name nobody would know that they are secret");
        return;
    }
    u8 c[410]; lower_all(c, a); add(c, (u8 *)"\\"); u8 d[401]; lower_all(d, b);
    if (starts(d, c)) {
        show_line((u8 *)"a folder can't go into itself");
        return;
    }
    // Copy. If it didn't fit, what was copied goes away again.
    filing_many = 0; filing_no = 0; filing_full = 0; copy_all(a, b, 0);
    if (filing_full) {
        remove_all(b, 0);
        show_line((u8 *)"there isn't enough room there, so nothing was copied. (bin empty makes room)");
        return;
    }
    show_number(filing_many);
    if (filing_many == 1) show((u8 *)" file copied to "); else show((u8 *)" files copied to ");
    show_line(b);
    if (filing_no) { show_number(filing_no); show_line((u8 *)" could not be copied, so the old ones all stay"); return; }
    // Moving: only now, when everything has arrived, does the old one go.
    if (move_) {
        if (remove_all(a, 0)) show_line((u8 *)"moved");
        else show_line((u8 *)"but the old one couldn't be taken away completely");
    }
}
