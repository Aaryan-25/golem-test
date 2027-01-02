// mantle/making/name.c: another name for a room
//
//   mantle room name OLD NEW        Lantern: MANTLE OF LIES, SAVES, the room, RENAME
//
// A room's name is the name of its files: its settings (mantle\rooms\NAME.txt), and its last moment (mantle\saves\NAME.last and
// the pages that belong to it). Also the saves that F5 made begin with it, so that F9 finds them. All of them get the new name.
// Its disk keeps its own: other rooms, and older saves, may need it.
//
// THE OLD NAME STANDS INSIDE ITS SAVES TOO, and those aren't written anew. So its settings remember it, with a line
//   was OLD
// and a save that says OLD belongs to that room from then on (may_today, mantle/walls/rights.c).
//
// IF IT STOPS IN THE MIDDLE: every file that has its new name already gets the old one back. The settings come last, so as long
// as they have the old name, the room has it. (If the power goes in just that moment, its last moment may be left under the new
// name. Then the room starts from its disk. Nothing is deleted here, ever.)

// name_end: how the files of a room end. The last one is the settings, in another folder.
enum { NAME_ENDS = 5 };
u8 *name_end(u64 i)
{
    if (i == 0) return (u8 *)".pages1";
    if (i == 1) return (u8 *)".pages2";
    if (i == 2) return (u8 *)".last.new";
    if (i == 3) return (u8 *)".last";
    return (u8 *)".txt";
}
// name_path: where file i of this room lies. two: on the second part of the disk. (The settings are only on the first.)
void name_path(u8 *to, u8 *name, u64 i, u64 two)
{
    u8 n[80]; n[0] = 0; add(n, name); add(n, name_end(i)); u8 *folder = (u8 *)"saves";
    if (i == 4) {
        folder = (u8 *)"rooms"; two = 0;
    }
    path_put(to, two, folder, n);
}
// name_alike: the same name, only big and small letters are different? For the disk that's one and the same.
u64 name_alike(u8 *a, u8 *b) { u64 i = 0; while (a[i] && lower(a[i]) == lower(b[i])) i++; return !a[i] && !b[i]; }
// name_move: file k (of ten: five on each part) from one name to the other. 1 = done, or there's no such file.
u64 name_move(u8 *from, u8 *to, u64 k)
{
    u8 a[150]; u8 n[80]; if (k == 9) return 1;             // (the settings aren't on the second part)
    name_path(a, from, k % 5, k > 4); if (!exists(a)) return 1;
    n[0] = 0; add(n, to); add(n, name_end(k % 5)); return rename(a, n);
}
// name_row: the order: first what lies in "saves", on both parts, the settings last.
u64 name_row(u64 i) { if (i < 4) return i; if (i < 8) return i + 1; return 4; }
// name_remembers: write the line "was OLD" into the settings. 1 = it stands there.
u64 name_remembers(u8 *name)
{
    if (may_was(may_file(name), name)) return 1;
    u8 *f = read_file(may_file(name)); u64 n = file_size; if (!f) return 0;
    // (zeros in it: an editor wrote two bytes for each letter)
    u64 fine = n < 8000; for (u64 i = 0; fine && i < n; i++) if (!f[i]) fine = 0;
    u8 *t = 0; if (fine) t = take(n + 100); if (!t) { give(f); return 0; }
    copy(t, f, n); t[n] = 0; if (n && t[n - 1] != '\n') add(t, (u8 *)"\r\n");
    add(t, (u8 *)"was "); add(t, name); add(t, (u8 *)"\r\n");
    fine = write_file(may_file(name), t, length(t)); give(t); give(f); return fine;
}
// name_first: how the names of a room's F5 saves begin: as save_first does it (mantle/keeping/saves.c).
void name_first(u8 *to, u8 *name)
{
    u64 i = 0; while (name[i] && i < 20) { to[i] = name[i]; if (to[i] == ' ') to[i] = '-'; i++; }
    to[i] = 0; add(to, (u8 *)".");
}
// name_saves: the saves that F5 made for this room, and that still have the name it gave them (NAME.2026-12-26_1705-33.room).
// Ones that you named yourself stay as they are. The answer: how many got the new name.
u64 name_saves(u8 *from, u8 *to)
{
    u8 a[30]; u8 b[30]; name_first(a, from); name_first(b, to); u64 l = length(a); u64 done = 0;
    u64 many = may_list();  // (another room whose name begins with the same twenty letters: whose saves are they?)
    for (u64 i = 0; i < many; i++) {
        u8 c[30]; name_first(c, may_row(i)); if (name_alike(c, a) && !name_alike(may_row(i), to)) return 0;
    }
    for (u64 two = 0; two < 2; two++) for (u64 k = 0; k < 200; k++) {
        // (one at a time: a name that changes would spoil the place in the folder's list)
        u8 folder_[40]; path_put(folder_, two, (u8 *)"saves", (u8 *)""); u64 folder = open(folder_, 1, 0, 0); if (!folder) break;
        u8 was[80]; was[0] = 0;
        while (!was[0] && next_in(folder)) {
            u64 n = length(found); if (n < l + 23 || n > 60 || !ends_with(found, (u8 *)".room")) continue;
            u64 fine = 1; for (u64 i = 0; i < l; i++) if (lower(found[i]) != lower(a[i])) fine = 0;
            for (u64 i = 0; i < 18; i++) {
                u8 c = found[l + i]; if (i == 4 || i == 7 || i == 15) fine = fine && c == '-';
                else if (i == 10) fine = fine && c == '_'; else fine = fine && is_number(c);
            }
            if (fine) copy(was, found, n + 1);
        }
        close(folder); if (!was[0]) break;
        u8 new_[100]; new_[0] = 0; add(new_, b); add(new_, was + l); u8 path[140]; path_put(path, two, (u8 *)"saves", new_);
        if (exists(path)) break;
        path_put(path, two, (u8 *)"saves", was); if (!rename(path, new_)) break;
        done++;
    }
    return done;
}
// name_room: "OLD NEW": give this room another name. A name may have spaces in it, so the longest one that fits is the old one.
void name_room(u64 waiting, u8 *w)
{
    u8 from[60]; u8 to[60]; from[0] = 0; u64 many = may_list(); u64 best = 0; while (*w == ' ') w++;
    for (u64 i = 0; i < many; i++) {
        u8 *r = may_row(i); u64 l = length(r); u64 k = 0; while (k < l && lower(r[k]) == lower(w[k])) k++;
        if (k == l && l > best && (!w[l] || w[l] == ' ')) { best = l; copy(from, r, l + 1); }
    }
    if (!best) { show_line((u8 *)"There's no such room. mantle may: which ones are there?"); return; }
    w = w + best; while (*w == ' ') w++;
    u64 n = length(w); while (n && w[n - 1] == ' ') n--;
    if (!n) { show_line((u8 *)"And the new name? mantle room name OLD NEW"); return; }
    if (n > MA_LONGEST) { show_line((u8 *)"That's too long: a room's name has 40 letters at most."); return; }
    copy(to, w, n); to[n] = 0;
    if (!may_good_name(to)) {
        show_line((u8 *)"A name has only letters, numbers, spaces, - _ and points in it, and no point at its beginning or end.");
        return;
    }
    if (name_alike(from, to)) { show_line((u8 *)"That's its name already. (Big and small letters are the same here.)"); return; }
    // Nothing may have the new name already: not a room, and not what was left of one.
    for (u64 k = 0; k < 10; k++) {
        u8 a[150]; name_path(a, to, k % 5, k > 4);
        if (exists(a)) { show_line((u8 *)"There's a room of that name already, or something that was left of one."); return; }
    }
    if (!may_read(from)) { show_line((u8 *)"Its settings can't be read, so it keeps its name."); return; }
    // Its disk isn't finished yet (the PC was switched off while what it wrote went in): that note says the old name.
    u8 disk[60]; u64 i = 0; u8 *d = may_disk(); while (d[i] && d[i] != ' ' && i < 50) { disk[i] = d[i]; i++; } disk[i] = 0;
    may_default(); u8 who[60]; who[0] = 0;
    if (disk[0] && back_room(disk, who) && name_alike(who, from)) {
        show_line((u8 *)"What it wrote still has to go into its disk. Start it once, and then give it the new name."); return;
    }
    if (!name_remembers(from)) {
        show_line((u8 *)"Its settings couldn't be written: is the disk full, or locked? Nothing was changed.");
        return;
    }
    u64 k = 0; while (k < 9 && name_move(from, to, name_row(k))) k++;
    if (k < 9) {
        while (k) { k--; name_move(to, from, name_row(k)); }
        show_line((u8 *)"That didn't work: is the disk full, or locked? The room has its old name."); return;
    }
    // It waits in memory: there it gets the new name too, so its next last moment goes to the right place.
    if (note_find(waiting) && name_alike(may_name(), from)) copy(may_name(), to, length(to) + 1);
    u64 more = name_saves(from, to); show((u8 *)"The room is called "); show(to); show((u8 *)" now.");
    if (more) show((u8 *)" Its F5 saves too.");
    show((u8 *)"\n");
}
