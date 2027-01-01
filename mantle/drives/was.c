// mantle/drives/was.c: a disk that stays: what was there before, so that older saves still fit
// (It belongs to mantle/drives/back.c.)
//
// A save only has what was different from its disk at that moment. When a room with "disk stays yes" stops, its disk changes
// (mantle/drives/back.c), and then an older save wouldn't fit it any more: the pieces that the save doesn't name would be others
// now.
// So before a piece of the disk is written over, what stood there goes into a file of its own:
//   saves\win.img.was.1, .2, .3 ...   one for each time the disk was changed: 0 "GOLEMWAS-1"   16 the disk's fingerprint before   24 how
//                                     many pieces   32 the disk's size.   Then for each piece its number on the disk (8 bytes) and its 4096 bytes, as in a save
//   saves\win.img.was                 0 "GOLEMWAS-1"   16 the newest number   24 the disk's fingerprint since then. 0 = not known yet
// LOADING an older save: its fingerprint says before which change it was made. The newest pieces are put back first, then the
// older ones, and the save's own at last. All of that belongs only to the room; the disk itself stays as it is. (If that room
// stops later, its disk becomes what the room has then: you went back, and so did the disk.)
//
// It costs room on the pendrive, so it's only done if there is a save that needs it, and what no save needs any more is deleted.
// THE POWER CAN GO: the file is whole before the first piece of the disk changes. If the disk then doesn't change after all, the
// file says of some pieces what is there anyway, and that does no harm.

u64 back_open(u64 *files_, u8 *disk, u64 i, u64 writes);   // further down: mantle/drives/back.c
u8 was_path_[130];
// was_file: the path of file number i of this disk. 0 = the small one that says which is the newest.
u8 *was_file(u8 *disk, u64 i)
{
    u8 n[90]; n[0] = 0; add(n, disk); add(n, (u8 *)".was"); if (i) { add(n, (u8 *)"."); add_number(n, i, 0); }
    return path_put(was_path_, two_find() != 0, (u8 *)"saves", n);
}
// was_start: 64 bytes from the beginning of such a file. 0 = it isn't there, or something else.
u64 was_start(u8 *disk, u64 i, u8 *to)
{
    u64 f = open(was_file(disk, i), 1, 0, 0); if (!f) return 0;
    u64 fine = big_moves(f, 0, to, 64, 0) == 64 && same_bytes(to, (u8 *)"GOLEMWAS-1", 11); close(f); return fine;
}
// was_says: write the small file: the newest number, and the disk's fingerprint since then.
u64 was_says(u8 *disk, u64 last, u64 now)
{
    u8 t[64]; fill(t, 0, 64); copy(t, (u8 *)"GOLEMWAS-1", 11); put64((u64)t + 16, last); put64((u64)t + 24, now);
    return write_file(was_file(disk, 0), t, 64);
}
// was_settle: this disk was just plugged in. Was it changed the last time, and nobody wrote down yet which fingerprint it has
// since? Now it's known.
void was_settle(u64 d)
{
    u8 t[64]; u8 *disk = drive_name(d); if (!was_start(disk, 0, t) || get64((u64)t + 24)) return;
    was_says(disk, get64((u64)t + 16), drive_(d, D_MARK));
}
// was_from: a save was made when this disk had the fingerprint "mark"; today it has "now". From which file on must the older
// pieces be put back? 0 = nobody knows how it was then: the save doesn't fit.
u64 was_from(u8 *disk, u64 mark, u64 now)
{
    u8 t[64]; if (!was_start(disk, 0, t) || get64((u64)t + 24) != now) return 0;
    u64 last = get64((u64)t + 16); u64 k = 0;
    // (from the newest back to the oldest there is. If one is missing in between, the way ends there)
    for (u64 i = last; i && was_start(disk, i, t); i--) if (get64((u64)t + 16) == mark) k = i;
    return k;
}
// was_back: put these pieces back, for the room that is just made from an older save.
u64 was_back(u8 *disk, u64 from)
{
    u8 t[64]; if (!was_start(disk, 0, t)) return 0;
    u8 name[60]; copy(name, disk, 59); name[59] = 0; u8 *line = take(SAVE_LINE); u64 fine = line != 0; u64 size = disk_(D_SIZE);
    for (u64 i = get64((u64)t + 16); fine && i >= from; i--) {
        u8 path[130]; path[0] = 0; add(path, was_file(name, i)); fine = pipe_whole(path) && pipe_read(path); if (!fine) break;
        fine = pipe_get(line, PAGE); u64 many = get64((u64)line + 24); if (get64((u64)line + 32) != size) fine = 0;
        for (u64 k = 0; fine && k < many; k++) {
            fine = pipe_get(line, SAVE_LINE); u64 at = get64((u64)line);
            if (fine) fine = at < disk_pages(size) && drive_in(DRIVE_DISK, at * PAGE, line + 8, drive_piece(DRIVE_DISK, at));
        }
        pipe_close();
    }
    give(line); return fine;
}
// was_drop: delete all of it: nobody needs it, or it doesn't fit this disk any more.
void was_drop(u8 *disk)
{
    u8 t[64]; if (!was_start(disk, 0, t)) return;
    u64 last = get64((u64)t + 16); for (u64 i = last; i && delete(was_file(disk, i)); i--) { }
    delete(was_file(disk, 0));
}
// was_needs: does this note (of a save, or of a last moment) belong to this disk? Then the lowest file that it needs; else
// "least".
u64 was_needs(u8 *n, u8 *disk, u64 now, u64 last, u64 least)
{
    u64 d = (u64)n + NOTE_DISK + DRIVE_DISK * D_STEP; if (!same_bytes((u8 *)d + D_NAME, disk, length(disk) + 1)) return least;
    u64 mark = get64(d + D_MARK); if (mark == now) return least;
    u8 t[64]; u64 k = 0; for (u64 i = last; i && was_start(disk, i, t); i--) if (get64((u64)t + 16) == mark) k = i;
    if (k && k < least) return k;
    return least;
}
// was_least: go through all saves and all last moments (not that of the room "but"): the lowest number that one of them needs.
// next: one of them fits the disk as it is now. 0 = nobody needs anything.
u64 was_least(u8 *disk, u64 now, u64 last, u8 *but)
{
    u64 least = last + 2; u8 *n = take(2 * PAGE); if (!n) return 1; u64 many = saves_count();
    for (u64 i = 0; i < many; i++) {
        u64 f = open(save_path(saves_list + i * SAVE_LETTERS), 1, 0, 0); if (!f) continue;
        if (big_moves(f, 0, n, PAGE, 0) == PAGE) {
            least = was_needs(n, disk, now, last, least);
            u8 *d = n + NOTE_DISK + D_NAME; if (least > last + 1 && same_bytes(d, disk, length(disk) + 1)
                && get64((u64)d - D_NAME + D_MARK) == now) least = last + 1;
        }
        close(f);
    }
    many = may_list();
    for (u64 i = 0; i < many; i++) {
        if (same(may_row(i), but) || !last_head(may_row(i), n, 2 * PAGE)) continue;
        least = was_needs(n + PAGE, disk, now, last, least); u8 *d = n + PAGE + NOTE_DISK + D_NAME;
        if (least > last + 1 && same_bytes(d, disk, length(disk) + 1) && get64((u64)d - D_NAME + D_MARK) == now) least = last + 1;
    }
    give(n); if (least > last + 1) return 0; return least;
}
// was_keep: the disk in drive d is going to change. Write down what stands there now, if a save needs it. "files_": its open
// files, "one": how long one of them may be, "but": the room whose last moment goes along with this change. 0 = it's needed, and
// couldn't be written.
u64 was_keep(u64 d, u64 *files_, u64 one, u8 *but)
{
    u8 *disk = drive_name(d); u64 now = drive_(d, D_MARK); u8 t[64]; u64 last = 0;
    if (was_start(disk, 0, t)) { last = get64((u64)t + 16); if (get64((u64)t + 24) != now) { was_drop(disk); last = 0; } }
    u64 least = was_least(disk, now, last, but); if (!least) { was_drop(disk); return 1; }
    for (u64 i = least - 1; i && delete(was_file(disk, i)); i--) { }      // (older than what anybody needs)
    u64 all = disk_pages(drive_(d, D_SIZE)); u64 many = 0; for (u64 i = 0; i < all; i++) if (drive_is_changed(d, i)) many++;
    u8 path[130]; path[0] = 0; add(path, was_file(disk, last + 1)); u8 *p = take(PAGE); if (!p) return 0;
    delete(path); if (!pipe_write(path)) { give(p); return 0; }
    fill(p, 0, PAGE); copy(p, (u8 *)"GOLEMWAS-1", 11); put64((u64)p + 16, now); put64((u64)p + 24, many);
    put64((u64)p + 32, drive_(d, D_SIZE)); pipe_put(p, PAGE);
    for (u64 i = 0; i < all && !pipe_bad; i++) if (drive_is_changed(d, i)) {
        // (where a file ends, or isn't there at all, the disk is zeros)
        fill(p, 0, PAGE); u64 f = back_open(files_, disk, i * PAGE / one, 0); if (f) big_moves(f, i * PAGE % one, p, PAGE, 0);
        u8 number[8]; put64((u64)number, i); pipe_put(number, 8); pipe_put(p, PAGE);
    }
    give(p); return pipe_done(path) && was_says(disk, last + 1, 0);
}
