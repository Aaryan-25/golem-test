// mantle/drives/shared.c: shared folders
//
// Rooms share nothing with each other. If a file has to go from one to another, there's one way: a shared folder. It is a small
// disk of its own, a file on the pendrive:
// mantle\shared\NAME.img. A room gets it only if its settings say so (mantle/walls/may.c), and then finds it as its second disk,
// beside the one it started from.
//
// This is the only disk whose file changes: when the room stands still or ends, what it wrote goes into the file. So the next
// room that may see it finds it there. The new file is complete before the old one goes (golem/files.c: write_safe). If that
// fails, because the pendrive is full, the old one stays, and shared_trouble says so.
//
// Inside is an ordinary FAT file system, which every system knows. (In Linux: mount /dev/sdb1 /mnt. Before you leave the room:
// umount /mnt, or sync. As with a real pendrive, what a system still keeps in its memory isn't on the disk yet.)
//
// SAVES: a save only remembers which shared folder it had. If other rooms have changed it since, the old system would mix up what
// it remembers with what is there now, and break the files. So then it's unplugged, until that room restarts: after a start every
// system reads its disks anew.
enum { SHARED_MOST = 64 };
u64 shared_trouble;                                        // 1 = something written in a shared folder couldn't be kept
u8 shared_path_[100];
// (on whichever part it is)
// shared_path: the file in which this shared folder lies.
u8 *shared_path(u8 *name)
{
    u8 n[70];
    if (length(name) > 60) return (u8 *)"mantle\\shared";
    n[0] = 0; add(n, name);
    if (!ends_with(n, (u8 *)".img")) add(n, (u8 *)".img");
    return path_both(shared_path_, (u8 *)"shared", n);
}
// shared_put: plug it in. "mark": only if its fingerprint is still this one (0 = in any case). If it can't be plugged in now, its
// name stays in the note.
u64 shared_put(u8 *name, u64 mark)
{
    if (!name_fine(name) || drive_(DRIVE_SHARED, D_AT)) return 0;
    // (only the one that its settings name: mantle/walls/may.c)
    u8 *may_ = may_shared(); if (!may_ || !same(may_, name)) return 0;
    u8 n[60]; copy(n, name, length(name) + 1); fill((u8 *)drive_note(DRIVE_SHARED), 0, D_STEP);
    copy(drive_name(DRIVE_SHARED), n, length(n) + 1);
    u64 at = drive_read(DRIVE_SHARED, shared_path(n), 0); if (!at) return 0;
    u64 is = all_marks((u8 *)at, drive_(DRIVE_SHARED, D_SIZE)); if (mark && is != mark) { drive_wipe(DRIVE_SHARED); return 0; }
    put64(drive_note(DRIVE_SHARED) + D_MARK, is); return 1;
}
// shared_again: the room restarts. If its shared folder was unplugged, it comes back now.
void shared_again() { u8 *n = drive_name(DRIVE_SHARED); if (n[0] && !drive_(DRIVE_SHARED, D_AT)) shared_put(n, 0); }
// shared_back: write into the file what the room has changed. Nothing changed: nothing to do. 0 = it didn't work; it's tried
// again at the next chance.
u64 shared_back()
{
    u64 at = drive_(DRIVE_SHARED, D_AT); if (!at || !may_shared() || spoiled) return 1;
    u64 size = drive_(DRIVE_SHARED, D_SIZE); u64 pieces = disk_pages(size); u64 some = 0;
    for (u64 i = 0; i < pieces; i++) if (drive_is_changed(DRIVE_SHARED, i)) some = 1;
    if (!some) return 1;
    // (up to 64 MB, written and read back, on a slow pendrive)
    alarm_clock(300); u64 went = write_file(shared_path(drive_name(DRIVE_SHARED)), (u8 *)at, size); alarm_clock(60);
    if (!went) { shared_trouble = 1; return 0; }
    shared_trouble = 0; fill(drive_list(DRIVE_SHARED), 0, pieces);
    put64(drive_note(DRIVE_SHARED) + D_MARK, all_marks((u8 *)at, size));
    return 1;
}
// shared_new: make an empty shared folder of so many MB: a disk with one part on it, and in that an empty FAT.
//   sector 0: the list of parts. The part begins at sector 63. There: its first sector, which says how it's built; then two lists of which piece belongs to which file (the FAT itself,
//   twice, in case one gets damaged); then the top folder with room for 512 names; then the pieces, 4 sectors each.
u64 shared_new(u8 *name, u64 mb)
{
    // (smaller than 9 MB: then this kind of FAT, with 16 bits, doesn't exist)
    if (!name_fine(name) || length(name) > 45 || mb < 9 || mb > SHARED_MOST) return 0; if (exists(shared_path(name))) return 0;
    u64 size = mb * 1048576; u8 *d = take(size); if (!d) return 0;
    u64 part = size / SECTOR - 63; u64 list = (part / 4 + 2) * 2 / SECTOR + 1; u64 p = (u64)d;
    d[450] = 6; d[447] = 1; d[448] = 1; d[449] = 0; d[451] = 15; d[452] = 255; d[453] = 255;
    put32(p + 454, 63); put32(p + 458, part); put16(p + 510, 0xaa55);
    u8 *b = d + 63 * SECTOR; p = (u64)b; b[0] = 0xeb; b[1] = 0x3c; b[2] = 0x90;
    copy(b + 3, (u8 *)"MSDOS5.0", 8); put16(p + 11, SECTOR); b[13] = 4; put16(p + 14, 1); b[16] = 2;
    put16(p + 17, 512);
    if (part < 65536) put16(p + 19, part); else put32(p + 32, part);
    b[21] = 0xf8; put16(p + 22, list); put16(p + 24, 63); put16(p + 26, 16); put32(p + 28, 63);
    b[36] = 128; b[38] = 0x29; put32(p + 39, 0x20261224);
    copy(b + 43, (u8 *)"SHARED     FAT16   ", 19); put16(p + 510, 0xaa55);
    put32(p + SECTOR, 0xfffffff8); put32(p + (1 + list) * SECTOR, 0xfffffff8);
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\shared");
    make_folder((u8 *)"2:\\mantle\\shared"); u64 went = write_file(shared_path(name), d, size);
    give(d);
    return went;
}
// shared_plug: a room starts: if it may share, its folder is plugged in. The one for all is made when the first room wants it: 16
// MB. 0 = it isn't there, and it's said.
u64 shared_plug()
{
    if (!may_shared()) return 1;
    if (same(may_shared(), may_box()) && !exists(shared_path(may_box()))) shared_new(may_box(), 16);
    if (shared_put(may_shared(), 0)) return 1;
    show((u8 *)"The shared folder of its settings isn't there: "); show_line(may_shared()); return 0;
}
// shared_words: "mantle shared" lists them, "mantle shared new NAME 16" makes one of 16 MB.
void shared_words(u8 *w)
{
    if (starts(w, (u8 *)"new ")) {
        u8 n[60]; u64 i = 4; u64 k = 0;
        while (w[i] == ' ') i++;
        while (w[i] && w[i] != ' ' && k < 58) {
            n[k] = w[i]; i++; k++;
        }
        n[k] = 0;
        u64 mb = 0;
        while (w[i] == ' ') i++;
        while (is_number(w[i]) && mb < 1000) {
            mb = mb * 10 + w[i] - '0'; i++;
        }
        if (!mb) mb = 16;
        if (shared_new(n, mb)) {
            show((u8 *)"Made: the shared folder "); show_line(n);
        }
        else show_line((u8 *)"That didn't work: it's there already, or the name isn't just letters and numbers, or it isn't 9 to 64 MB, or the pendrive is full.");
        return;
    }
    u64 some = 0;
    for (u64 k = 0; k < 2; k++) {
        u64 folder = folder_both(k, (u8 *)"shared");
        if (!folder) continue;
        while (next_in(folder)) {
            if (!ends_with(found, (u8 *)".img") || twice(k, (u8 *)"shared", found)) continue;
            show((u8 *)"    "); show_line(found); some = 1;
        }
        close(folder);
    }
    if (!some) show_line((u8 *)"No shared folders yet. mantle shared new NAME 16   makes one of 16 MB.");
}
