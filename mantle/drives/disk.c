// mantle/drives/disk.c: the room's disk
//
// A pretend disk is a file on the pendrive, mantle\disks\NAME: one sector after the other, 512 bytes each, just as they'd lie on
// a real disk. It may lie on Golem's part of the pendrive or on the second one (carapace/disk/sectors.c). Mantle reads a small
// one (up to 64 MB) whole into memory; a big one it reads piece by piece: mantle/drives/big.c. The room reads and writes there.
// THE FILE ITSELF ISN'T CHANGED (only if a room's settings say "disk stays yes", and then when it stops: mantle/drives/back.c):
// what the room writes belongs to the room. When the room is saved, the pieces it has changed go into the save, with the disk's
// name and fingerprint.
// So each save has its own disk, as it was at that moment, and a room that's thrown away leaves nothing behind.
//
// A room can have three drives, as a PC has: 0 = its disk, 1 = a shared folder (mantle/drives/shared.c), 2 = a CD (a file whose
// name ends in .iso; nobody can write on that).
//
// In the room's note, from 1536 on, 160 bytes for each drive: 0 where the disk lies in memory   8 its size   16 the fingerprint
// of the file   24 1 = a floppy, 2 = a CD   32 its name.
// (For a big disk also: 96 how many boxes it has in memory, 104 how many pieces lie in its file of changes, 112 how long one of
// its files is at most.)
// Behind the disk in memory there's a list with one byte for each piece of 4096 bytes: 1 = the room has changed it.
// (The note itself is explained in mantle/keeping/note.c. Its places:)
u64 room_note, boxes, parts, chips;
enum { NOTE_MEMORY = 16, NOTE_SIZE = 24, NOTE_KIND = 32, NOTE_EXTRA = 40, NOTE_RAM = 48, NOTE_PARTS = 64, NOTE_BOOK = 512, NOTE_KEEP = 936, NOTE_KEPT = 944,
    NOTE_CHIPS = 1024, NOTE_BOXES = 2048 };
enum { NOTE_DISK = 1536, D_AT = 0, D_SIZE = 8, D_MARK = 16, D_FLOPPY = 24, D_NAME = 32, DISK_MOST = 0x20000000, SECTOR = 512 };
// from 64 MB on a disk counts as a big one. (Only tests change this: mantle/walls/tricks.c makes small ones that count as big)
u64 big_from = 0x4000000;
enum { DRIVE_DISK = 0, DRIVE_SHARED = 1, DRIVE_CD = 2, NO_DRIVE = 3, D_BOXES = 96, D_PLACES = 104, D_ONE = 112, D_OWN_END = 128,
    D_WAIT = 128, D_STEP = 160, IS_FLOPPY = 1, IS_CD = 2, CD_SECTOR = 2048 };
// drive_note: where in the room's note the numbers of drive d stand.
u64 drive_note(u64 d) { return room_note + NOTE_DISK + d * D_STEP; }
// drive_: one of the facts about disk d.
u64 drive_(u64 d, u64 at) { return get64(drive_note(d) + at); }
// (NOTE_KEEP: the table of its last moment, mantle/keeping/last.c. NOTE_KEPT: 1 = the moment on the pendrive is how it stands
// now)
u64 cnt_[16]; /* 0 quick reads 1 sectors 2 quick writes 3 sectors 4 slow reads 5 sectors 6 slow writes 7 sectors 8 firmware reads 9 bytes 10 firmware writes 11 bytes 12 cd reads 13 bytes 14 ticks in the firmware 15 ticks in quick_moves */
enum { NOTE_PIECES = 272 };                                 // (the room's memory in pieces, up to 496: mantle/walls/memory.c)
// piece_note: where in the room's note piece i of its memory is written down.
u64 piece_note(u64 i) { if (!i) return room_note + NOTE_RAM; return room_note + NOTE_PIECES + (i - 1) * 16; }
// disk_: the same for the first disk.
u64 disk_(u64 at) { return drive_(DRIVE_DISK, at); }
// drive_name: its name.
u8 *drive_name(u64 d) { return (u8 *)drive_note(d) + D_NAME; }
// disk_name: what this room started from: its disk, its CD, or both with a space between.
u8 disk_names[130];
u8 *disk_name()
{
    disk_names[0] = 0; add(disk_names, drive_name(DRIVE_DISK)); u8 *cd = drive_name(DRIVE_CD);
    if (cd[0]) {
        if (disk_names[0]) add(disk_names, (u8 *)" ");
        add(disk_names, cd);
    }
    return disk_names;
}
// disk_pages: how many pages are needed for so many bytes.
u64 disk_pages(u64 size) { return (size + PAGE - 1) / PAGE; }
// disk_all: how many pages a disk of this size takes, with the list behind it.
u64 disk_all(u64 size) { return disk_pages(size) + disk_pages(disk_pages(size)); }
// name_fine: may a file of ours be called that? Only letters, numbers, - _ and points inside: so no name can lead out of its
// folder. (What you type, and what a task says, comes through here.)
u64 name_fine(u8 *n)
{
    u64 l = length(n); if (!l || l > 50 || n[0] == '.' || n[l - 1] == '.') return 0;
    for (u64 i = 0; i < l; i++) {
        u8 c = lower(n[i]);
        if (!((c >= 'a' && c <= 'z') || is_number(c) || c == '-' || c == '_' || c == '.')) return 0;
    }
    return 1;
}
// disk_is_part: is this file only a piece of a disk (win.img.2, win.img.size)? Then it's no disk of its own. (name_is_part:
// mantle/walls/rights.c)
u64 name_is_part(u8 *n); u64 disk_is_part(u8 *n) { return name_is_part(n); }
// TWO PARTS: what belongs to Mantle may lie on Golem's part (mantle\saves\X) or on the pendrive's second part
// (2:\mantle\saves\X).
//   path_both: the whole name of mantle\FOLDER\NAME, wherever it is. If it's nowhere yet, that's where a new one goes: on the second part, if there is one.
//   folder_both: the two folders, one after the other: k = 0 the second part's, 1 Golem's. 0 = it isn't there.
// path_put: put such a name together: on the second part (two = 1), or on Golem's.
u8 *path_put(u8 *to, u64 two, u8 *folder, u8 *name)
{
    to[0] = 0;
    if (two) add(to, (u8 *)"2:\\");
    add(to, (u8 *)"mantle\\"); add(to, folder);
    if (name[0]) add(to, (u8 *)"\\");
    add(to, name);
    return to;
}
// path_both: a file that may lie on the second part or on the first: where it is, or where it should go.
u8 *path_both(u8 *to, u8 *folder, u8 *name)
{
    if (!two_find()) return path_put(to, 0, folder, name);
    if (!exists(path_put(to, 1, folder, name)) && exists(path_put(to, 0, folder, name))) return to;
    return path_put(to, 1, folder, name);
}
// folder_both: open this folder on one of the two parts.
u64 folder_both(u64 k, u8 *folder)
{
    u8 t[60];
    if (!k && !two_find()) return 0;
    return open(path_put(t, !k, folder, (u8 *)""), 1, 0, 0);
}
// twice: the second time through (k = 1), a name that was there already the first time.
u64 twice(u64 k, u8 *folder, u8 *name)
{
    u8 t[400];
    return k && root_two && length(name) < 256 && exists(path_put(t, 1, folder, name));
}
// ends_with: does this name end in these letters? (big or small)
u64 ends_with(u8 *n, u8 *end)
{
    u64 l = length(n); u64 e = length(end);
    if (l < e) return 0;
    for (u64 i = 0; i < e; i++) if (lower(n[l - e + i]) != end[i]) return 0;
    return 1;
}
// drive_big: is this a big disk? (mantle/drives/big.c, further down, has all about them.)
u64 drive_big(u64 d) { return drive_(d, D_BOXES) != 0; }
u64 big_pages(u64 size, u64 boxes_); u64 big_take(u64 d, u8 *path, u64 size, u64 kind, u64 several);
u64 big_long(u8 *path, u64 *size); u64 back_apply(u8 *name); void big_end(u64 d);
// drive_pages: how much memory the disk takes.
u64 drive_pages(u64 d)
{
    if (drive_big(d)) return big_pages(drive_(d, D_SIZE), drive_(d, D_BOXES));
    return disk_all(drive_(d, D_SIZE));
}
// drive_wipe: this drive is thrown away.   disk_wipe: all of them. (A shared folder is written back first.)
void drive_wipe(u64 d)
{
    u64 at = drive_(d, D_AT);
    if (at) {
        u64 n = drive_pages(d);
        if (drive_big(d)) big_end(d);
        fill((u8 *)at, 0, n * PAGE); ask(boot, 48, at, n, 0, 0, 0, 0);
        put64(drive_note(d) + D_AT, 0);
    }
}
u64 shared_back();                                         // further down: mantle/drives/shared.c
void disk_wipe() { shared_back(); for (u64 d = 0; d < NO_DRIVE; d++) drive_wipe(d); }
// drive_room: room for a disk of this size. 0 = not enough memory. Its last page and its list are empty; what lies in the rest is
// up to the caller, who must fill all of it.
// drive_take: the same, all empty.   disk_take: the same for the room's own disk.
u64 drive_room(u64 d, u64 size, u64 kind)
{
    u64 one = SECTOR; if (kind == IS_CD) one = CD_SECTOR;
    size = (size + one - 1) / one * one; u64 at = 0;
    if (!size || size > DISK_MOST || ask(boot, 40, 0, 2, disk_all(size), (u64)&at, 0, 0)) return 0;
    u64 full = size / PAGE * PAGE; fill((u8 *)at + full, 0, disk_all(size) * PAGE - full);
    u64 n = drive_note(d); put64(n + D_AT, at); put64(n + D_SIZE, size); put64(n + D_FLOPPY, kind);
    return at;
}
// drive_take: an empty disk of this size.
u64 drive_take(u64 d, u64 size, u64 kind)
{
    u64 at = drive_room(d, size, kind);
    if (at) fill((u8 *)at, 0, drive_(d, D_SIZE));
    return at;
}
// looks_like_floppy: is this one of the sizes that floppies had?
u64 looks_like_floppy(u64 size) { return size <= 2949120 && (size % 368640 == 0 || size == 1228800 || size == 1474560); }
// disk_take: an empty first disk.
u64 disk_take(u64 size) { return drive_take(DRIVE_DISK, size, looks_like_floppy(size)); }
u64 all_marks(u8 *p, u64 n);                               // further down: mantle/keeping/note.c
// disk_marks: the fingerprint of a disk. A disk of 500 MB has many bytes, so it's taken eight at a time (all_marks takes one by
// one: that would be seconds).
// disk_same: is this the disk with that fingerprint? (Saves from before 24 Dec have the slow kind.)
u64 disk_marks(u8 *p, u64 n)
{
    u64 h = 0xcbf29ce484222325; u64 i = 0;
    while (i + 8 <= n) {
        u64 *a = (u64 *)(p + i); h = (h ^ a[0]) * 0x100000001b3; h = h ^ h >> 32; i = i + 8;
    }
    while (i < n) { h = (h ^ p[i]) * 0x100000001b3; i++; }
    return h;
}
// (Never for a big disk: of that only some boxes lie in memory, and reading "all of it" there would run far behind them.)
u64 disk_same(u64 d, u64 mark)
{
    return drive_(d, D_MARK) == mark || (!drive_big(d) && all_marks((u8 *)drive_(d, D_AT), drive_(d, D_SIZE)) == mark);
}
// drive_read: read a file straight into a drive's memory, without a second copy on the way: a disk can be big. 0 = no such file,
// or it doesn't fit.
u64 drive_read(u64 d, u8 *path, u64 kind)
{
    if (d != DRIVE_SHARED) {
        u64 all = 0;
        if (big_long(path, &all)) {
            if (!all) {
                show((u8 *)"The files of this disk don't fit together (mantle/drives/big.c says how they must be): ");
                show_line(path);
                return 0;
            }
            if (kind == IS_FLOPPY) kind = 0;
            return big_take(d, path, all, kind, 1);
        }
    }
    u64 f = open(path, 1, 0, 0); if (!f) return 0;
    u64 size = 0; if (get_info(f) && !(get64((u64)info + 72) & 16)) size = get64((u64)info + 8);
    if (kind == IS_FLOPPY) kind = looks_like_floppy(size);
    if (size > big_from && d != DRIVE_SHARED) { close(f); return big_take(d, path, size, kind, 0); }
    u64 at = 0; if (size && size <= DISK_MOST) at = drive_take(d, size, kind); u64 have = 0; u8 n[8];
    while (at && have < size) {
        // (4 MB at a time, and each time "we're still alive": a big disk takes longer than the PC's alarm clock waits)
        alarm_clock(60); u64 piece = size - have; if (piece > 4194304) piece = 4194304; put64((u64)n, piece);
        if (ask(f, 32, f, (u64)n, at + have, 0, 0, 0) || !get64((u64)n)) {
            drive_wipe(d); at = 0;
        } else have = have + get64((u64)n);
    }
    close(f); if (at) ear_file((u8 *)"read", path, size); return at;
}
// disk_put: put the disk (or CD) with this name into the room that is there. 1 = done.   A disk called "linux" is made here:
// mantle/bios/tools.c. "golem" too: mantle/making/uefi.c.
void was_settle(u64 d);                                    // further down: mantle/drives/was.c
u64 disk_linux(); u64 disk_golem(); u8 *linux_words(); void drive_changed(u64 d, u64 n);
u64 disk_put(u8 *name)
{
    if (!name_fine(name)) return 0;
    u8 n[60]; copy(n, name, length(name) + 1); u64 d = DRIVE_DISK; u64 kind = IS_FLOPPY;
    if (ends_with(n, (u8 *)".iso")) {
        d = DRIVE_CD; kind = IS_CD;
    }
    if (drive_(d, D_AT) || disk_is_part(n)) return 0;      // (there's one in this drive already; or it's only a piece of one)
    if (!back_apply(n)) return 0;                          // (it was still to get what a room wrote: mantle/drives/back.c)
    copy(drive_name(d), n, length(n) + 1);
    u64 at = 0;
    if (same(n, (u8 *)"linux")) at = disk_linux();
    else if (same(n, (u8 *)"golem")) at = disk_golem(); else {
        u8 t[100]; at = drive_read(d, path_both(t, (u8 *)"disks", n), kind);
    }
    if (!at) {
        drive_name(d)[0] = 0;
        return 0;
    }
    if (!drive_big(d)) put64(drive_note(d) + D_MARK, disk_marks((u8 *)at, drive_(d, D_SIZE)));
    if (d == DRIVE_DISK) was_settle(d);
    // (its line of words says how fast this PC counts today. So it isn't in the fingerprint, and goes into each save)
    if (same(n, (u8 *)"linux")) { u8 *w = linux_words(); copy((u8 *)at + SECTOR, w, length(w)); drive_changed(d, 1); }
    return 1;
}
// disks_put: the same for one or two names: "a.img", "cd.iso", or "a.img cd.iso".
u64 disks_put(u8 *names)
{
    u64 i = 0; u64 some = 0;
    while (names[i]) {
        u8 one[60]; u64 n = 0; while (names[i] == ' ') i++;
        while (names[i] && names[i] != ' ') { if (n > 50) return 0; one[n] = names[i]; n++; i++; }
        one[n] = 0; if (n) { if (!disk_put(one)) return 0; some = 1; }
    }
    return some;
}
// drive_there: are there n sectors on this drive, from number "first" on? (A CD's sectors are bigger.)
// drive_one: how big one sector of this drive is: 2048 bytes on a CD, else 512.
u64 drive_one(u64 d) { if (drive_(d, D_FLOPPY) == IS_CD) return CD_SECTOR; return SECTOR; }
// drive_there: are these sectors on the disk?
u64 drive_there(u64 d, u64 first, u64 n)
{
    u64 all = drive_(d, D_SIZE) / drive_one(d);
    return drive_(d, D_AT) && first < all && n <= all - first;
}
// disk_there: the same for the first disk.
u64 disk_there(u64 first, u64 n) { return drive_there(DRIVE_DISK, first, n); }
// drive_sector: where a sector lies in memory.
u8 *drive_sector(u64 d, u64 n) { return (u8 *)drive_(d, D_AT) + n * drive_one(d); }
// disk_sector: the same for the first disk. (Nobody uses it now.)
u8 *disk_sector(u64 n) { return drive_sector(DRIVE_DISK, n); }
// drive_out: n bytes of the drive, from this byte on, into our memory.   drive_in: the other way round, and the pieces count as
// changed. 0 = it can't be read, or written. (Whether they're there at all, drive_there has said before.) These two work for both
// kinds of disk; drive_sector only for a small one.
u64 big_out(u64 d, u64 from, u8 *to, u64 n); u64 big_in(u64 d, u64 at, u8 *from, u64 n); u64 big_is_changed(u64 d, u64 page);
// drive_fits: do n bytes from this place on lie on the drive?
u64 drive_fits(u64 d, u64 at, u64 n) { u64 size = drive_(d, D_SIZE); return drive_(d, D_AT) && at <= size && n <= size - at; }
// drive_out: read from a disk. 0 = not all of it is on it.
u64 drive_out(u64 d, u64 from, u8 *to, u64 n)
{
    if (!drive_fits(d, from, n)) return 0;
    if (drive_big(d)) return big_out(d, from, to, n);
    copy(to, (u8 *)drive_(d, D_AT) + from, n);
    return 1;
}
// drive_changed: the room has written on this sector.   drive_is_changed: was this piece of 4096 bytes written on?
// drive_list: where the marks for changed pieces are: right behind the disk itself in memory.
u8 *drive_list(u64 d) { return (u8 *)drive_(d, D_AT) + disk_pages(drive_(d, D_SIZE)) * PAGE; }
// drive_changed: mark that this sector was changed, for the save.
void drive_changed(u64 d, u64 n) { u8 *list = drive_list(d); list[n * drive_one(d) / PAGE] = 1; }
void keep_touch(u64 page, u64 n);                          // further down: mantle/keeping/last.c
// drive_in: write onto a disk, and mark it.
u64 drive_in(u64 d, u64 at, u8 *from, u64 n)
{
    if (!n || !drive_fits(d, at, n)) return 0;
    if (d == DRIVE_DISK) keep_touch(at / PAGE, (at + n - 1) / PAGE - at / PAGE + 1);
    if (drive_big(d)) return big_in(d, at, from, n);
    copy((u8 *)drive_(d, D_AT) + at, from, n); u8 *list = drive_list(d);
    for (u64 i = at / PAGE; i <= (at + n - 1) / PAGE; i++) list[i] = 1;
    return 1;
}
// disk_changed: the same mark for the first disk.
void disk_changed(u64 n) { drive_changed(DRIVE_DISK, n); }
// drive_is_changed: was this page of the disk changed?
u64 drive_is_changed(u64 d, u64 page)
{
    if (drive_big(d)) return big_is_changed(d, page);
    u8 *list = drive_list(d);
    return list[page];
}
// disks_show: which disks are there?
void disks_show()
{
    u64 n = 0;
    for (u64 k = 0; k < 2; k++) {
        u64 folder = folder_both(k, (u8 *)"disks");
        if (!folder) continue;
        while (next_in(folder)) {
            if (found[0] == '.' || disk_is_part(found) || twice(k, (u8 *)"disks", found)) continue;
            if (!n) show_line((u8 *)"Disks (mantle disk NAME starts one; .iso is a CD; two names: a disk and a CD):");
            show((u8 *)"    "); show(found);
            if (!k) show((u8 *)"   (on the second part)");
            show((u8 *)"\n"); n++;
        }
        close(folder);
    }
    if (!n) show_line((u8 *)"No disks yet: they are files in the folder mantle\\disks on the pendrive.");
    show_line((u8 *)"mantle disk linux: a disk with the small Linux, which Mantle makes itself.");
    show_line((u8 *)"mantle disk new NAME 20: an empty disk of 20 GB. It takes room only as it's written.");
}
