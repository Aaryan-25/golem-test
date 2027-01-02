// mantle/drives/big.c: big disks, in pieces: where each piece lies
// (It goes on in mantle/drives/sweep.c.)
//
// A big disk, piece by piece from the pendrive
//
// A small disk (mantle/drives/disk.c) lies in memory as a whole. One of 1 GB would take a minute to read, and wouldn't fit. But a
// system only ever needs a little of its disk at a time. So here only what's needed is fetched, and what was fetched is kept for
// a while, because the same places are asked for again and again. Real disks do the same: that's their "cache".
//
// THE BOXES: the disk is cut into chunks of 64 KB. In memory there are 512 boxes (32 MB) for them. Is a chunk wanted that is in
// no box, then the box that wasn't used for the longest time is emptied, and the chunk goes in.
//
// WHAT THE ROOM WRITES doesn't go into the disk's file. It stays in its box; and when that box is needed for something else, the
// changed pieces (4 KB each) go into another file, the file of changes: 2:\mantle\saves\now-1234-0.changes (1234: where this
// room's note lies, so two rooms never get the same one; 0: the drive's number). A list in memory says where in it each piece
// lies. When the chunk is wanted again, it's put together from both files.
// A save takes the changed pieces from there (mantle/keeping/note.c), so it's as complete as before, and needs only the disk's
// file. When the room is thrown away, the file of changes goes too. If the power goes, the list is lost, and the file means
// nothing any
// more: then it's swept away later. (Only a room with "disk stays yes" gives its disk what it wrote, and only when it stops:
// mantle/drives/back.c.)
//
// SEVERAL FILES. The pendrive can't hold a file of 4 GB or more. So a bigger disk (up to 64 GB) lies in pieces of 2 GB: win.img,
// win.img.2, win.img.3 ... The room sees one disk.
// "mantle disk new win 20" makes an empty one: beside win.img lies win.img.size, with its size in bytes. A piece that isn't
// there, or is shorter, counts as zeros from there on; so the disk takes room on the pendrive only as it's written. Without a
// .size every piece but the last must have exactly 2 GB (2147483648 bytes: "split -b 2G" on Linux, then the names as above). CDs
// in the same way: win.iso, win.iso.2 ...
// The file of changes goes on in now-1234-0.changes.2, and so on, too.
//
// In memory, one after the other:  the boxes  |  24 bytes for each box: 0 the chunk's number + 1 (0 = empty), 8 which of its 16 pieces were changed (one bit each), 16 when it was last used
//                                  |  4 bytes for each chunk: its box + 1  |  4 bytes for each piece of 4 KB: its place in the file of changes + 1
//                                  |  a page about the files: 32 open files of the disk, from 256 on 32 open files of changes, from 512 on the size of each of the disk's files
//
// IS IT STILL THE SAME DISK? A save has to know (mantle/keeping/note.c). Reading all of a big disk just for that would take too
// long. So the fingerprint here is made of its size, when its files were last written, its first MB, its end, and 64 samples in
// between.
// Every ordinary program that writes into a file changes the time, so this is good enough against accidents, but no proof.

u64 marks_first(); u64 marks_on(u64 h, u8 *p, u64 n);      // further down: mantle/keeping/note.c
enum { BIG_CHUNK = 65536, BIG_MANY = 512, BIG_LEAST = 16, BIG_NOTE = 24, BIG_FILES = 32, BIG_NOW = 256, BIG_HAD = 512 };
// how many boxes a big disk gets, if there's enough memory (tests want few, so that they're emptied often)
u64 big_many = BIG_MANY;
// big_one: how big one file of a disk may get, if the disk is spread over several.
u64 big_one() { return 0x80000000; }                       // 2 GB: one file of a disk that has several
// big_most: how big a whole disk may be.
u64 big_most() { return BIG_FILES * big_one(); }           // 64 GB
u64 big_turn;  // counts up with every use, so the box with the smallest number wasn't used for the longest time
// big_chunks: how many pieces a disk of this size has.
u64 big_chunks(u64 size) { return (size + BIG_CHUNK - 1) / BIG_CHUNK; }
// big_pages: how many pages of memory a big disk needs: boxes for what is being used, and the lists that go with them.
u64 big_pages(u64 size, u64 boxes_)
{
    return boxes_ * (BIG_CHUNK / PAGE) + disk_pages(boxes_ * BIG_NOTE) + disk_pages(big_chunks(size) * 4) + disk_pages(disk_pages(size) * 4) + 1;
}
// big_box_at: where box number b lies.
u64 big_box_at(u64 d, u64 b) { return drive_(d, D_AT) + b * BIG_CHUNK; }
// big_note: the note of that box: which piece of the disk is in it, what was changed, and when it was last used.
u64 big_note(u64 d, u64 b) { return drive_(d, D_AT) + drive_(d, D_BOXES) * BIG_CHUNK + b * BIG_NOTE; }
// big_where: in which box a piece of the disk lies now. 0 = in none.
u64 big_where(u64 d, u64 chunk)
{
    return drive_(d, D_AT) + drive_(d, D_BOXES) * BIG_CHUNK + disk_pages(drive_(d, D_BOXES) * BIG_NOTE) * PAGE + chunk * 4;
}
// big_piece: where in the file of changes a page lies. 0 = it was never changed.
u64 big_piece(u64 d, u64 page) { return big_where(d, 0) + disk_pages(big_chunks(drive_(d, D_SIZE)) * 4) * PAGE + page * 4; }
// big_files: the open files of this disk.
u64 big_files(u64 d) { return big_piece(d, 0) + disk_pages(disk_pages(drive_(d, D_SIZE)) * 4) * PAGE; }
// big_had: how big number i of the disk's files is (0 = it isn't there)
u64 big_had(u64 d, u64 i) { return get64(big_files(d) + BIG_HAD + i * 8); }

// big_beats: counts them, to wind up the PC's alarm clock (60 seconds, then it restarts) at every 64th that went well: a slow
// pendrive needs long for many small pieces, and as long as they go through, nothing hangs. (On 26 Dec 2026 the Dell restarted
// in the middle of a save of Windows XP.)
u64 big_beats;
// big_moves: n bytes from (or to) this place in a file. The answer: how many really.
u64 big_moves(u64 f, u64 at, u8 *p, u64 n, u64 writes)
{ cnt_[8 + 2 * (writes != 0)]++; cnt_[9 + 2 * (writes != 0)] += n; 
    if (!f || ask(f, 56, f, at, 0, 0, 0, 0)) return 0; u64 have = 0; u8 k[8];
    while (have < n) {
        put64((u64)k, n - have); u64 slot = 32; if (writes) slot = 40;
        if (ask(f, slot, f, (u64)k, (u64)p + have, 0, 0, 0)) return have;
        u64 now = get64((u64)k); if (!now || now > n - have) return have; have = have + now;
    }
    big_beats++; if (big_beats % 64 == 0) alarm_clock(60);
    return have;
}
// big_size_of: how big an open file is.
u64 big_size_of(u64 f) { if (get_info(f) && !(get64((u64)info + 72) & 16)) return get64((u64)info + 8); return 0; }
// big_size_at: how big the file at this path is.
u64 big_size_at(u8 *path) { u64 f = open(path, 1, 0, 0); if (!f) return 0; u64 n = big_size_of(f); close(f); return n; }

// THE NAMES.
// big_nth: number i of several files: nothing behind the first one's name, then .2, .3 ...
u8 *big_nth(u8 *name, u64 i) { if (i) { add(name, (u8 *)"."); add_number(name, i + 1, 0); } return name; }
u8 big_name[120];
// big_first_name: the beginning of the names of a running room's files, with a number that no other room has.
u8 *big_first_name(u8 *n, u64 note)
{
    n[0] = 0; add(n, (u8 *)"now-"); add_number(n, note / PAGE, 0); add(n, (u8 *)"-");
    return n;
}
// big_changes_name: the path of the file number i with the changes of this disk.
u8 *big_changes_name(u64 d, u64 i)
{
    u8 n[80]; big_first_name(n, room_note); add_number(n, d, 0); add(n, (u8 *)".changes");
    return path_put(big_name, two_find() != 0, (u8 *)"saves", big_nth(n, i));
}
// big_disk_name: the path of part number i of the disk itself. (FAT can't have files over 4 GB.)
u8 *big_disk_name(u8 *name, u64 i) { return big_nth(path_both(big_name, (u8 *)"disks", name), i); }

// big_long: how big is this disk, with all its files? Into "size"; 0 = it isn't as it should be.   The answer: 1 = it has several
// files (or could have), 0 = one, as ever.
u64 big_long(u8 *path, u64 *size)
{
    u8 t[130]; u64 n = length(path); copy(t, path, n + 1); add(t, (u8 *)".size"); u64 all = 0;
    u64 one = big_size_at(path); size[0] = 0;
    u64 said_ = exists(t); u64 last = 0; u64 sum = one; u64 fine = one <= big_one();
    for (u64 i = 1; i < BIG_FILES; i++) {                  // the other files: how many are there?
        t[n] = 0; big_nth(t, i); u64 is = big_size_at(t); if (!is) continue;
        if (is > big_one()) fine = 0;
        if (!said_ && (last != i - 1 || sum != i * big_one())) fine = 0;      // (one is missing in between, or too short)
        last = i; sum = sum + is;
    }
    if (!said_ && !last) { size[0] = one; return 0; }
    if (said_) {
        t[n] = 0; add(t, (u8 *)".size"); u8 *f = read_file(t); u64 i = 0; if (!f) return 1;
        while (is_number(f[i]) && i < 12) { all = all * 10 + f[i] - '0'; i++; }
        if (f[i] && f[i] != 13 && f[i] != '\n') fine = 0; give(f); if (last && last * big_one() >= all) fine = 0;
    } else all = sum;
    if (fine && one && all % CD_SECTOR == 0 && all >= BIG_CHUNK && all <= big_most() && one <= all) size[0] = all;
    return 1;
}

// THE FILES. They're opened when they're needed, and closed when Mantle closes (drives_rest).
// big_file: open file number i of this disk, or give the one that is open.
u64 big_file(u64 d, u64 i)                                 // one of the disk's own files: only for reading
{
    u64 h = big_files(d) + i * 8; u64 f = get64(h); if (f) return f;
    f = open(big_disk_name(drive_name(d), i), 1, 0, 0); if (!f) return 0;
    if (big_size_of(f) != big_had(d, i)) { close(f); return 0; }      // (another one has its name now)
    put64(h, f); return f;
}
// big_reads: n bytes of the disk as its own files have them. What no file has, is zeros. 0 = a file can't be read.
u64 big_reads(u64 d, u64 at, u8 *p, u64 n)
{
    u64 one = drive_(d, D_ONE);
    while (n) {
        u64 i = at / one; u64 x = at % one; u64 k = one - x; if (k > n) k = n;
        u64 is = big_had(d, i); u64 there = 0; if (x < is) there = is - x;
        if (there > k) there = k;
        if (there && big_moves(big_file(d, i), x, p, there, 0) != there) return 0;
        fill(p + there, 0, k - there); at = at + k; p = p + k; n = n - k;
    }
    return 1;
}
void big_sweep();                                          // further down
// big_changes: number i of the files of changes. If nothing is in them yet: new ones.   big_changed: n bytes from (or to) there.
// 0 = it didn't work.
u64 big_changes(u64 d, u64 i, u64 writes)
{
    u64 h = big_files(d) + BIG_NOW + i * 8; u64 f = get64(h); if (f) return f;
    if (!drive_(d, D_PLACES) && !i) {
        make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\saves"); big_sweep();
        for (u64 k = 0; k < BIG_FILES; k++) delete(big_changes_name(d, k));
    }
    f = open(big_changes_name(d, i), 3, writes, 0); put64(h, f); return f;
}
// big_changed: read or write the file of changes, across its parts.
u64 big_changed(u64 d, u64 at, u8 *p, u64 n, u64 writes)
{
    while (n) {
        u64 i = at / big_one(); u64 x = at % big_one(); u64 k = big_one() - x; if (k > n) k = n;
        if (i >= BIG_FILES || big_moves(big_changes(d, i, writes), x, p, k, writes) != k) return 0;
        at = at + k; p = p + k; n = n - k;
    }
    return 1;
}
// big_close: close the disk's files.
void big_close(u64 d)
{
    u64 h = big_files(d);
    for (u64 i = 0; i < 2 * BIG_FILES; i++) {
        u64 f = get64(h + i * 8);
        if (f) close(f);
        put64(h + i * 8, 0);
    }
}
// drives_rest: the room waits: close all files, so that the pendrive could be pulled out.
void drives_rest() { for (u64 d = 0; d < NO_DRIVE; d++) if (drive_(d, D_AT) && drive_big(d)) big_close(d); }
// big_end: the drive is thrown away.   big_sweep: files that were left behind when the power went: files of changes (not those of
// the room here, and not those of a room that waits), and those of mantle/drives/back.c that have no list. "win.img.back" belongs
// to a disk that is still to get what is in there, if win.img.back.list is there: then nobody touches it.
void big_end(u64 d)
{
    u64 some = drive_(d, D_PLACES) || get64(big_files(d) + BIG_NOW);
    u64 many = drive_(d, D_PLACES) * PAGE / big_one() + 1; big_close(d);
    if (some) for (u64 i = 0; i <= many; i++) delete(big_changes_name(d, i));
    put64(drive_note(d) + D_PLACES, 0); put64(drive_note(d) + D_BOXES, 0);
}
