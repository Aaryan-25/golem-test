// mantle/drives/back.c: a disk that stays: what the room wrote goes into the disk's own files, for good. And new, empty disks
//
// Normally a disk's file is never changed: what a room writes is gone with the room, or lies in its saves. But a system that you
// install must still be there tomorrow. So a room's settings can say "disk stays yes" (off by default; never for a room that's
// thrown away). Then, when the room STOPS (it switched itself off, F10, mantle room throw, mantle room new), what it wrote goes
// into the disk.
// Not when it only waits, and not when you go back to a save. "mantle room forget" throws it away without that.
// Saves that were made with this disk before still fit: what stood there is kept for them (mantle/drives/was.c). And the last
// moment of the room itself goes (mantle/keeping/last.c): the next time it starts from its disk, which has it all.
//
// THE POWER CAN GO AT ANY MOMENT, so never may there be a disk that is half old and half new, with nobody who knows it:
//   1. everything the room wrote goes into the file of changes, all of it, and that is closed. Its name becomes  saves\win.img.back  (.back.2 ... if it's long)
//   2. the note:  saves\win.img.back.list.  It says which piece of 4 KB belongs where, with a fingerprint for each. It's written under another name, read back, and only then gets its own (mantle/keeping/note.c, the pipe)
//   3. the pieces are copied into the disk's files. Then all of them are read again: is it the same?
//   4. the note goes, and then the changes
// The power goes before the note is there: the disk is as it was before (what the room wrote is lost, as when a room waits and
// the PC is switched off). After that: the next time somebody wants this disk, disk_put finds the note, and does step 3 once
// more, from the beginning. That can be done as often as you like, it always comes out the same. Only then does the disk start.
// The same if the pendrive was full in the middle: make room, and start the disk again.
//
// THE NOTE: 0 "GOLEMBACK-1"   16 the disk's size   24 how many pieces   32 how long one of its files is at most   256 the size of
// each of its files, as they were before.   64 the room whose last moment goes along with it (empty: none).   Behind these 4096
// bytes, 16 for each piece:
// 0 its number on the disk (4 bytes)   4 its number in the changes (4 bytes)   8 its fingerprint.   And the fingerprint of all of
// it, from the pipe.
//
// A file on the pendrive that is made longer has old rubbish in between. So where a file ended before, zeros are written up to
// the piece. (That's why the sizes stand in the note: after a power cut they may have grown.)
u64 number_in(u8 *words, u64 *at);                         // further down: mantle/begin.c
u64 last_goes;  // 1 = the room stops, and its last moment goes too (mantle/making/run.c)
u64 back_lost;                                             // 1 = what the room wrote couldn't be put into its disk
enum { BACK_ROOM = 64, BACK_LINE = 16, BACK_SIZES = 256, BACK_MOST = 256 };      // (so many pieces go at once: 1 MB)
u8 back_name_[130];
// back_name: a name that belongs to this disk: with .back.list or .back.N behind it.
u8 *back_name(u8 *disk, u8 *more, u64 i)
{
    u8 n[100]; n[0] = 0; add(n, disk); add(n, more);
    return path_put(back_name_, two_find() != 0, (u8 *)"saves", big_nth(n, i));
}
// back_list: the file that says which pieces of a disk were changed in place.
u8 *back_list(u8 *disk) { return back_name(disk, (u8 *)".back.list", 0); }
// back_data: the file with those pieces as they were before.
u8 *back_data(u8 *disk, u64 i) { return back_name(disk, (u8 *)".back", i); }

// back_flush: everything that was written into this file is really on the pendrive. 0 = no.
// (a slow pendrive may take minutes for it, and says nothing meanwhile)
u64 back_flush(u64 f) { alarm_clock(300); return ask(f, 80, f, 0, 0, 0, 0, 0) == 0; }
// The open files, while it's copied: 32 of the disk, and behind them 32 of the changes.   back_open: number i of them.
// back_shut: close all; the disk's own are flushed first. 0 = that didn't work.
u64 back_open(u64 *files_, u8 *disk, u64 i, u64 writes)
{
    if (i >= 2 * BIG_FILES) return 0;
    if (files_[i]) return files_[i];
    if (i >= BIG_FILES) files_[i] = open(back_data(disk, i - BIG_FILES), 1, 0, 0);
    else files_[i] = open(big_disk_name(disk, i), 1 + writes * 2, writes && i, 0);
    return files_[i];
}
// back_shut: close all of them. What was written is made sure of first.
u64 back_shut(u64 *files_, u64 writes)
{
    u64 fine = 1;
    for (u64 i = 0; i < 2 * BIG_FILES; i++) {
        if (files_[i] && writes && i < BIG_FILES && !back_flush(files_[i])) fine = 0;
        if (files_[i]) close(files_[i]);
        files_[i] = 0;
    }
    return fine;
}
// back_zeros: this file ended at "from"; zeros up to "to".
u64 back_zeros(u64 f, u64 from, u64 to)
{
    u8 *z = take(1048576); if (!z) return 0; fill(z, 0, 1048576); u64 fine = 1;
    while (fine && from < to) {
        alarm_clock(60); u64 k = to - from;
        if (k > 1048576) k = 1048576;
        fine = big_moves(f, from, z, k, 1) == k; from = from + k;
    }
    give(z); return fine;
}
// back_round: once through the note. writes = 1: copy each piece onto the disk; 0: look if the disk has it.   0 = something
// didn't work.
u64 back_round(u8 *disk, u64 writes, u8 *box)
{
    u8 h[4096]; u8 line[16]; u64 files_[64]; u64 long_[32]; fill((u8 *)files_, 0, 512); if (!pipe_read(back_list(disk))) return 0;
    u64 fine = pipe_get(h, PAGE); u64 size = get64((u64)h + 16); u64 many = get64((u64)h + 24);
    u64 one = get64((u64)h + 32); copy((u8 *)long_, h + BACK_SIZES, 256);
    // (have: so many pieces, side by side on the disk and in the changes, are waiting to be moved together)
    u64 done = 0; u64 have = 0; u64 next = 0; u64 where_ = 0; u64 marks_[256];
    while (fine && (done < many || have)) {
        u64 more = done < many; if (more && !next) { fine = pipe_get(line, BACK_LINE); next = 1; if (!fine) break; }
        u64 page = get32((u64)line); u64 place_ = get32((u64)line + 4);
        if (more && have < BACK_MOST && (!have
            || (page == (where_ & 0xffffffff) + have && place_ == (where_ >> 32) + have && page * PAGE % one
            && place_ * PAGE % big_one()))) {
            if (!have) where_ = page | place_ << 32;
            marks_[have] = get64((u64)line + 8); have++; done++; next = 0; continue;
        }
        alarm_clock(60); u64 at = (where_ & 0xffffffff) * PAGE; u64 from = (where_ >> 32) * PAGE;
        u64 n = have * PAGE;
        if (at >= size) {
            fine = 0; break;
        }
        if (n > size - at) { fill(box, 0, n); n = size - at; }
        u64 i = at / one; u64 f = back_open(files_, disk, i, writes); u64 x = at % one; u64 c = from / big_one();
        if (!f) { fine = 0; break; }
        if (writes) fine = big_moves(back_open(files_, disk, BIG_FILES + c, 0), from % big_one(), box, n, 0) == n;
        else fine = big_moves(f, x, box, n, 0) == n;
        for (u64 k = 0; fine && k < have; k++) fine = disk_marks(box + k * PAGE, PAGE) == marks_[k];
        if (fine && writes) {
            if (x > long_[i]) fine = back_zeros(f, long_[i], x);
            if (fine) fine = big_moves(f, x, box, n, 1) == n;
            if (x + n > long_[i]) long_[i] = x + n;
        }
        have = 0;
    }
    pipe_close(); if (!back_shut(files_, writes)) fine = 0;
    return fine;
}
// back_fits: is the note whole, and is it about the disk that is there?
u64 back_fits(u8 *disk)
{
    u8 h[4096]; u64 all = 0;
    if (!pipe_whole(back_list(disk))) return 0;
    u64 n = pipe_all;
    if (!pipe_read(back_list(disk))) return 0;
    u64 fine = pipe_get(h, PAGE); pipe_close();
    if (!fine || !same_bytes(h, (u8 *)"GOLEMBACK-1", 12) || n != PAGE + get64((u64)h + 24) * BACK_LINE + 8) return 0;
    u64 one = 0x100000000; if (big_long(big_disk_name(disk, 0), &all)) one = big_one();
    return get64((u64)h + 32) == one && (all + CD_SECTOR - 1) / CD_SECTOR * CD_SECTOR >= get64((u64)h + 16)
        && get64((u64)h + 16) <= big_most() && big_size_at(big_disk_name(disk, 0));
}
// back_room: which room's last moment goes along with this change? 0 = none.
u64 back_room(u8 *disk, u8 *to)
{
    u64 f = open(back_list(disk), 1, 0, 0); if (!f) return 0;
    u64 fine = big_moves(f, BACK_ROOM, to, 48, 0) == 48; close(f); to[47] = 0; return fine && to[0] && may_good_name(to);
}
// back_apply: is there a note for this disk? Then steps 3 and 4. 1 = done, or there was none. 0 = it's not done, and the disk may
// not be used.
// back_does: do what the note says: put all pieces in, read them all again, and only then throw the note and the pieces away.
u64 back_does(u8 *disk)
{
    if (!back_fits(disk)) {
        show((u8 *)"That can't be done: its note is damaged, or the disk is another one now: ");
        show_line(back_list(disk));
        show_line((u8 *)"The disk doesn't start as long as that file is there.");
        return 0;
    }
    // (from here on its last moment would be a step back, and wouldn't fit: it goes first. Everything is in the note and the
    // changes)
    u8 who[48]; if (back_room(disk, who)) last_delete(who);
    u8 *box = take(BACK_MOST * PAGE); if (!box) { show_line((u8 *)"Not enough memory for that."); return 0; }
    u64 fine = back_round(disk, 1, box); if (fine) fine = back_round(disk, 0, box); give(box);
    if (!fine) {
        show_line((u8 *)"It couldn't all be written: is the pendrive full? Nothing is lost: make room, and start this disk again, then it goes on.");
        return 0;
    }
    if (!delete(back_list(disk))) {
        show_line((u8 *)"The note couldn't be taken away: is the pendrive write-protected?");
        return 0;
    }
    for (u64 i = 0; i < BIG_FILES; i++) delete(back_data(disk, i));
    ear_file((u8 *)"wrote", big_disk_name(disk, 0), 0); show((u8 *)"It's done: "); show(disk);
    show_line((u8 *)" has it all.");
    return 1;
}
void note_trying();                                        // further down: mantle/begin.c
u64 back_apply(u8 *disk)
{
    if (!exists(back_list(disk))) return 1;
    show((u8 *)"What a room wrote goes into the disk "); show(disk);
    show_line((u8 *)" now. Don't switch off (if you do, it goes on the next time).");
    // (no room runs now, so nothing can hang. With that note, a power cut here would look like a hang)
    u64 noted_ = delete((u8 *)"mantle\\trying"); u64 done = back_does(disk); if (noted_) note_trying(); return done;
}

// back_keep: steps 1 and 2, for the room that stands still. The answer: how many pieces. 0 = it didn't work, and the disk is as
// before.
u64 back_keep(u64 d)
{
    u8 *disk = drive_name(d); u64 size = drive_(d, D_SIZE); u64 all = disk_pages(size);
    u64 big_ = drive_big(d); u8 path[130]; u64 count = 0; u64 fine = 1;
    u8 *p = take(PAGE);
    if (!p) return 0;
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\saves");
    for (u64 i = 0; i < BIG_FILES; i++) delete(back_data(disk, i));
    if (big_) {
        for (u64 b = 0; fine && b < drive_(d, D_BOXES); b++) { alarm_clock(60); fine = big_put_away(d, b); }
        for (u64 i = 0; fine && i < BIG_FILES; i++) {
            u64 f = get64(big_files(d) + BIG_NOW + i * 8);
            if (f) fine = back_flush(f);
        }
        big_close(d);
        for (u64 i = 0; fine && i * big_one() < drive_(d, D_PLACES) * PAGE; i++) {
            path[0] = 0; add(path, big_changes_name(d, i)); fine = rename(path, back_data(disk, i));
        }
        put64(drive_note(d) + D_PLACES, 0);                // (that file is no longer the room's)
    } else {
        u64 f = open(back_data(disk, 0), 3, 1, 0); if (!f) fine = 0;
        for (u64 i = 0; fine && i < all; i++) if (drive_is_changed(d, i)) {
            fill(p, 0, PAGE);
            fine = drive_out(d, i * PAGE, p, drive_piece(d, i)) && big_moves(f, count * PAGE, p, PAGE, 1) == PAGE;
            count++;
            if (count % 256 == 0) alarm_clock(60);
        }
        if (f) { if (!back_flush(f)) fine = 0; close(f); }
        count = 0;
    }
    // The note.
    u64 files_[64]; fill((u8 *)files_, 0, 512); u8 h[4096]; fill(h, 0, PAGE);
    copy(h, (u8 *)"GOLEMBACK-1", 12); path[0] = 0; add(path, back_list(disk));
    for (u64 i = 0; i < all; i++) if (drive_is_changed(d, i)) count++;
    u64 one = big_one(); u64 long_ = 0; if (!big_long(big_disk_name(disk, 0), &long_)) one = 0x100000000;
    put64((u64)h + 16, size); put64((u64)h + 24, count); put64((u64)h + 32, one);
    for (u64 i = 0; i < BIG_FILES && (!i || one == big_one()); i++) put64((u64)h + BACK_SIZES + i * 8,
        big_size_at(big_disk_name(disk, i)));
    u8 *mine = (u8 *)""; if (last_goes) mine = may_name(); copy(h + BACK_ROOM, mine, length(mine) + 1);
    if (fine && !was_keep(d, files_, one,
        mine)) show_line((u8 *)"(What stood on the disk before couldn't be kept: is it full? Older saves with this disk won't load.)");
    for (u64 i = 0; i < 64; i++) { if (files_[i]) close(files_[i]); files_[i] = 0; }
    if (fine) fine = pipe_write(path); if (!fine) { give(p); return 0; }
    pipe_put(h, PAGE); u64 n = 0;
    for (u64 i = 0; fine && i < all; i++) {
        if (!drive_is_changed(d, i)) continue;
        // (the note has 16 bytes for each piece, so the pipe winds the alarm clock up only once in 256 MB: here it must be done
        // too)
        if (n % 256 == 0) alarm_clock(60);
        u64 place_ = n; if (big_) place_ = get32(big_piece(d, i)) - 1; u64 at = place_ * PAGE; n++;
        fine = big_moves(back_open(files_, disk, BIG_FILES + at / big_one(), 0), at % big_one(), p, PAGE, 0) == PAGE;
        u8 line[16]; put32((u64)line, i); put32((u64)line + 4, place_);
        put64((u64)line + 8, disk_marks(p, PAGE)); pipe_put(line, BACK_LINE);
        if (pipe_bad) fine = 0;
    }
    back_shut(files_, 0); give(p); if (!fine) pipe_bad = 1;
    if (!pipe_done(path)) return 0; return count;
}
// disk_new_mark: the disk has just been changed: look which fingerprint it has now, by plugging it in for a moment.
void disk_new_mark(u8 *disk)
{
    u8 name[60]; copy(name, disk, 59); name[59] = 0; u64 old = room_note; room_note = 0;
    if (note_new()) { disk_put(name); note_wipe(); }
    if (old) note_open(old);
}
// disk_goes_back: the room stops for good. If its disk stays, what it wrote goes into it now.
void watch_ends();                                         // further down: mantle/watch/tell.c (danger mode: mantle/web/nodoor.c)
void disk_goes_back()
{
    back_lost = 0; if (spoiled) return;                    // (Mantle was caught at the second wall: nothing of it is kept)
    watch_ends();                                          // (what did it change? Now is the last moment to see it)
    u64 d = DRIVE_DISK; if (!room_note || !get64(room_note + NOTE_EXTRA) || !may_stays() || !drive_(d, D_AT)) return;
    // (those two have no file)
    u8 *disk = drive_name(d); if (!disk[0] || same(disk, (u8 *)"linux") || same(disk, (u8 *)"golem")) return;
    u64 some = 0; u64 all = disk_pages(drive_(d, D_SIZE)); for (u64 i = 0; i < all && !some; i++) some = drive_is_changed(d, i);
    if (!some) return;
    u64 n = back_keep(d);
    if (!n) {
        back_lost = 1; show((u8 *)"What the room wrote couldn't be kept (is the pendrive full?). The disk is as it was before: ");
        show_line(disk);
        return;
    }
    show_number(n * 4); show((u8 *)" KB: "); if (back_apply(disk) && exists(was_file(disk, 0))) disk_new_mark(disk);
}

// disk_new: "mantle disk new NAME 20": an empty disk of 20 GB. Only its first piece is there, and a file that says how big it is;
// the rest comes when a room writes it.
void disk_new(u8 *w)
{
    while (*w == ' ') w++;
    u8 n[60]; u64 k = 0;
    while (w[k] && w[k] != ' ' && k < 45) {
        n[k] = w[k]; k++;
    }
    n[k] = 0; u64 i = k; u64 gb = number_in(w, &i);
    if (!ends_with(n, (u8 *)".img")) add(n, (u8 *)".img");
    if (!k || (w[k] && w[k] != ' ') || !name_fine(n) || disk_is_part(n) || !gb || gb > 64) {
        show_line((u8 *)"mantle disk new NAME 20: an empty disk of 20 GB. (1 to 64. A name has only letters, numbers, - _ and points.)");
        return;
    }
    u8 path[130]; path[0] = 0; add(path, big_disk_name(n, 0)); u8 size[140]; size[0] = 0;
    add(size, path); add(size, (u8 *)".size");
    u64 there = exists(path) || exists(size) || exists(back_list(n));
    for (u64 j = 1; j < BIG_FILES; j++) if (exists(big_disk_name(n, j))) there = 1;
    if (there) { show((u8 *)"There's a disk of that name already, or a piece of one: "); show_line(path); return; }
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\disks"); u8 t[24]; t[0] = 0;
    add_number(t, gb * 1073741824, 0); add(t, (u8 *)"\r\n"); u8 *z = take(PAGE);
    if (!z) return;
    fill(z, 0, PAGE);
    u64 went = write_file(size, t, length(t)); if (went) { went = write_file(path, z, PAGE); if (!went) delete(size); }
    give(z); if (!went) { show_line((u8 *)"It couldn't be written: is the pendrive full?"); return; }
    show((u8 *)"Made: "); show(path); show((u8 *)", "); show_number(gb);
    show_line((u8 *)" GB, empty. It takes room only as it's written.");
    if (!two_find()) show_line((u8 *)"(It lies on Golem's own part of the pendrive, and that is small. A second part has plenty: part look)");
    show_line((u8 *)"So that a system installed on it stays: mantle may new, and in that room's settings the line: disk stays yes");
}
