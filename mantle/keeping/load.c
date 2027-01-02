// mantle/keeping/load.c: saves: bringing a room back
// (It belongs to mantle/keeping/note.c, which says what all of it is about.)

void log_loaded();                                         // further down: mantle/web/log.c
u64 cd_floppy();                                           // further down: mantle/bios/disks.c
void cd_news();                                            // further down: mantle/drives/given.c
u64 was_from(u8 *disk, u64 mark, u64 now); u64 was_back(u8 *disk, u64 from);      // further down: mantle/drives/was.c
// load_room: make a room from the save called save_name. It stands still; room_wake lets it go on. The room there is now stays
// until the save is known to be whole.
// Its settings come along, but a save is only a file: the room gets only what they AND today's settings allow
// (mantle/walls/may.c).
// That is worked out before anything of it is plugged in.
// (parts_: how big that extra memory is, mantle/chips/extra.c)
// line_fits: may a line of the saved wall lead to this place? It must lie in the room's memory, its extra memory or its disk,
// and nowhere else.
u64 line_fits(u64 p, u64 size, u64 disk_size, u64 parts_)
{
    if (p % PAGE) return 0;
    if (p >= of_extra()) return p - of_extra() < parts_;
    if (p >= of_disk()) return p - of_disk() < disk_size;
    return p < size;
}
// load_from: the same from any file. No path (0): from the bytes at pipe_memory (mantle/walls/tricks.c gives it damaged ones that
// way).
u64 load_from(u8 *path)
{
    // First only look: is it whole? What's in its note? What may it do?
    u8 rights[MA_SIZE]; fill(rights, 0, MA_SIZE); if (!source_whole(path)) return 0;
    u8 *f = take(PAGE); u8 *line = take(SAVE_LINE);
    u64 good_ = f && line && source_open(path, f);
    if (!good_) { source_close(); give(f); give(line); return 0; }
    // (a room smaller than 2 MB wouldn't even have a screen, and Golem would look for it outside)
    u64 lines_ = source_lines; good_ = same_bytes(f, note_mark(), 12);
    u64 size = get64((u64)f + NOTE_SIZE);
    if (size < 0x200000 || size % PAGE || size > room_most()) good_ = 0;
    // (a floppy that came from a CD has no name)
    u64 disk_size = get64((u64)f + NOTE_DISK + D_SIZE); u8 *disk_is = f + NOTE_DISK + D_NAME;
    u64 from_cd = disk_size && !disk_is[0];
    // (pages of the big picture card only fit if the room has one. Its rights say so, and those may come last: so first note the
    // highest page, and ask at the end)
    u64 highest = 0;
    for (u64 i = 0; good_ && i < lines_; i++) {
        good_ = source_line(line, 1) && line_fits(get64((u64)line), size, disk_size, EXTRA_SIZE + PICTURE_MORE);
        if (good_ && get64((u64)line) > highest) highest = get64((u64)line);
        if (good_ && get64((u64)line) == of_extra() + X_MAY) copy(rights, line + 8, MA_SIZE);
    }
    source_close(); if (highest >= of_extra() + EXTRA_SIZE && get64((u64)rights + MA_BIG) != 1) good_ = 0;
    if (good_) good_ = may_fits(rights, size);
    if (!good_) { give(f); give(line); return 0; }
    // Its disk and its CD: the same files must still be there, and be the same. (They're put into a note of their own; if that
    // goes wrong, the room there is now goes on.)
    u64 word = may_by_word(); u64 old_note = room_note; room_note = 0; may_both(rights, word); good_ = note_new();
    // (before: the disk has gone on since. Then from this piece on what was there before is put back: mantle/drives/was.c)
    u64 before = 0; u64 cd_gone = 0;
    for (u64 d = 0; good_ && d < NO_DRIVE; d++) {
        u64 was = (u64)f + NOTE_DISK + d * D_STEP; u8 *name = (u8 *)was + D_NAME; name[59] = 0; if (!name[0]) continue;
        // (a CD is something you put in: a file you gave it, or one that isn't there any more. Then the drive is empty)
        if (d == DRIVE_CD && !from_cd && (name[0] == '+' || !disk_put(name) || drive_(d, D_SIZE) != get64(was + D_SIZE)
            || !disk_same(d, get64(was + D_MARK)))) { drive_wipe(d); fill((u8 *)drive_note(d), 0, D_STEP); cd_gone = 1; continue; }
        if (d == DRIVE_CD && !from_cd) continue;
        // (a shared folder has gone on without this room: mantle/drives/shared.c)
        // (and if it stays unplugged, its fingerprint stays in the note: or the next save of this room would no longer know that
        // the folder is another one now, and plug it in under a system that still remembers the old one)
        if (d == DRIVE_SHARED) {
            if (!shared_put(name, get64(was + D_MARK))) put64(drive_note(d) + D_MARK, get64(was + D_MARK));
            continue;
        }
        good_ = disk_put(name) && drive_(d, D_AT) && drive_(d, D_SIZE) == get64(was + D_SIZE)
            && !(from_cd && d == DRIVE_CD && !disk_same(d, get64(was + D_MARK)));
        if (good_ && d == DRIVE_DISK && !disk_same(d, get64(was + D_MARK))) {
            before = was_from(name, get64(was + D_MARK), drive_(d, D_MARK)); good_ = before != 0;
        }
    }
    if (good_ && from_cd) good_ = cd_floppy() && disk_(D_SIZE) == disk_size;
    if (!good_) { note_wipe(); if (old_note) note_open(old_note); may_default(); give(f); give(line); return 0; }
    // Now the old room goes, and the new one comes: its note is the one that has the drives already.
    u64 new_note = room_note; room_note = 0; if (old_note) note_open(old_note);
    memory_wipe(); note_wipe(); note_open(new_note); spoiled = 0;
    u8 drives[480]; copy(drives, (u8 *)room_note + NOTE_DISK, NO_DRIVE * D_STEP);
    // (where the disks lie, and how big they are, comes from the disks themselves, never from the save)
    copy((u8 *)room_note, f, PAGE);
    for (u64 d = 0; d < NO_DRIVE; d++) {
        u8 *new_ = drives + d * D_STEP; copy((u8 *)drive_note(d), new_, D_NAME);
        copy((u8 *)drive_note(d) + D_BOXES, new_ + D_BOXES, D_OWN_END - D_BOXES);
    }
    put64(room_note + NOTE_EXTRA, 0); put64(room_note + NOTE_MORE, 0); fill((u8 *)room_note + NOTE_KEEP, 0, 16); big_clean();
    good_ = extra_take() && memory_take(size);
    if (good_) put64(room_note + NOTE_MEMORY, room_at);
    // (first the older pieces, then the save's own over them. Both come through the same pipe, so one after the other)
    if (good_ && before) good_ = was_back(drive_name(DRIVE_DISK), before);
    if (good_) good_ = source_open(path, f);
    for (u64 i = 0; good_ && i < lines_; i++) {
        good_ = source_line(line, 0) && line_fits(get64((u64)line), size, disk_size, extra_all()); if (!good_) break;
        u64 p = get64((u64)line);
        if (p >= of_extra()) copy((u8 *)extra_piece(p - of_extra()), line + 8, PAGE);
        else if (p < of_disk()) copy((u8 *)ram(p), line + 8, PAGE);
        else good_ = drive_in(DRIVE_DISK, p - of_disk(), line + 8, drive_piece(DRIVE_DISK, (p - of_disk()) / PAGE));
    }
    source_close();
    // (the pendrive was pulled out in the middle, or there's no memory: then there's no room any more)
    if (good_) {
        may_put(); log_loaded();
        if (cd_gone) cd_news();
        if (source_last && !before) source_keeps();
    } else {
        memory_wipe(); note_wipe();
    }
    may_default(); give(f); give(line); if (good_) heard_room((u8 *)"loaded");
    return good_;
}
// load_room: load the save that is called save_name.
u64 load_room() { source_end(); u8 path[140]; path[0] = 0; add(path, save_path(save_name)); return load_from(path); }
// load_last: the last moment of the room with this name.
u64 load_last(u8 *name)
{
    copy(may_asked, name, length(name) + 1); u64 went = source_read(name) && load_from(0); source_end(); may_asked[0] = 0;
    return went;
}
