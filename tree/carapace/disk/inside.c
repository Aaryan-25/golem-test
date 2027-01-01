// carapace/disk/inside.c: the disk inside: finding it, and making it new
// (It goes on in carapace/disk/files.c, carapace/disk/firmware.c, carapace/disk/install.c, carapace/disk/stick.c, carapace/disk/backup.c.)
//
// Putting Golem on the disk inside the PC, and a backup onto a second pendrive
//
//   install          only looks: which disk, what is on it, how it would be divided, and what would go with it
//   install start    THE WHOLE DISK FOR GOLEM (his decision, 24 Dec 2026, 14:42). Windows and everything else on it is gone afterwards. Only by hand, and only after a whole sentence is typed
//   install copy     if it stopped after the disk was divided: the files again, and the rest
//   install pendrive a pendrive that has only Golem on it: carapace/disk/stick.c
//   backup           your files onto a second pendrive (a FAT one), into golem-backup\DATE. It asks what to take
//
// HOW THE DISK IS DIVIDED: a list of the new kind (GPT; carapace/disk/sectors.c explains it), and two parts:
//   1  GOLEM6        16 GB, FAT32. Golem, your texts, everything that is on the pendrive now. Its kind is "start-up", so the firmware looks into it for something to start: \EFI\BOOT\BOOTX64.EFI
//   2  GOLEM ROOMS   all the rest, FAT32: big disks and saves of the rooms. It's what 2:\ means (golem/files.c)
//
// THE ORDER, and what a power cut does:
//   1. The first MB of the disk and its last 33 blocks go into two files on the pendrive (golem\old-disk-front.bin and -end.bin): the old list of parts. Until step 2 nothing on the disk has changed.
//   2. Both new file systems, then the new list at the end, then the one at the front, and the first block last. From here on Windows can't start any more. If it stops: "install start" again.
//   3. The files, one by one. Each is read back from the disk and compared. If it stops: "install copy".
//   4. A line in the firmware's own list of what can be started, if you say y. (Without it most PCs find the file of step 3 by themselves.)
// The pendrive isn't changed, but for the two files. It stays as it is and goes on starting: that's the way back if the disk
// doesn't start.
//
// WHICH DISK? Exactly one may fit: it can't be pulled out, it can be written, it has blocks of 512 bytes and at least 24 GB, and
// Golem didn't come from it. If two fit, nothing is done.

// blocks at once; where part 1 begins; how big it is; the smallest disk (24 GB); bytes at once for files
enum { IN_PIECE = 128, IN_FIRST = 2048, IN_ONE = 33554432, IN_LEAST = 50331648, IN_COPY = 1048576 };
u64 in_disk, in_handle, in_media, in_last;  // the disk: its offers, the firmware's name for it, its number, its last block
u64 in_armed;                                              // 1 = the sentence was typed. in_write does nothing without it
u8 *in_room, *in_back;                                     // room for writing and for reading back
u64 in_two, in_two_end;                                    // part 2
u8 *in_why;

// in_places: the two places in memory for writing and reading back, taken once. 0 = there isn't enough memory.
u64 in_places()
{
    if (in_room) return 1;
    u64 p = 0; if (ask(boot, 40, 0, 4, 32, (u64)&p, 0, 0)) return 0;
    in_room = (u8 *)p; in_back = in_room + 65536; return 1;
}
// in_find: which disk? 0 = none, or not exactly one, and in_why says it.
u64 in_find()
{
    u64 count = 0; u64 all = 0; u64 many = 0; in_disk = 0; in_armed = 0;
    in_why = (u8 *)"the firmware shows no disks"; usb_look(0);
    if (!in_places()) { in_why = (u8 *)"there isn't enough memory"; return 0; }
    if (ask(boot, 312, 2, (u64)name_disk, 0, (u64)&count, (u64)&all, 0)) return 0;
    u64 mine = way_of(get64(me + 24)); u64 mine_long = way_last(mine);
    for (u64 i = 0; i < count; i++) {
        u64 h = get64(all + i * 8); u64 d = 0; if (ask(boot, 152, h, (u64)name_disk, (u64)&d, 0, 0, 0)) continue;
        // (4 can be pulled out, 5 something is in it, 6 it's only a part, 7 it can't be written)
        u8 *m = (u8 *)get64(d + 8);
        if (m[4] || !m[5] || m[6] || m[7] || get32((u64)m + 12) != 512 || get64((u64)m + 24) + 1 < IN_LEAST) continue;
        u64 w = way_of(h); u64 n = 0; u64 usb_ = 0;
        if (!w) continue;
        while (n < 1000 && !way_ends(w + n)) {
            if (get16(w + n) == 0x503) usb_ = 1;
            if (get16(w + n + 2) < 4) break;
            n = n + get16(w + n + 2);
        }
        // (at a USB socket, or the one Golem runs from)
        if (usb_ || !n || (n <= mine_long && same_bytes((u8 *)w, (u8 *)mine, n))) continue;
        many++; in_disk = d; in_handle = h; in_media = get32((u64)m); in_last = get64((u64)m + 24);
    }
    give((u8 *)all); in_why = (u8 *)"there is no disk inside this PC that Golem could go on";
    if (many > 1) in_why = (u8 *)"there are several disks inside this PC, and Golem won't guess which one";
    if (many != 1) {
        in_disk = 0;
        return 0;
    }
    // whole MB, and 34 blocks at the end for the second list. (FAT32 can't count further than 2 TB)
    in_two = IN_FIRST + IN_ONE; in_two_end = (in_last - 33) / 2048 * 2048 - 1;
    if (in_two_end - in_two > 0xf0000000) in_two_end = in_two + 0xf0000000 - 1;
    return 1;
}
// in_read: read blocks from the inside disk, through a place in memory that the firmware accepts. It refuses anything beyond the
// last block.
u64 in_read(u64 block, u8 *to, u64 n)
{
    if (!(n <= IN_PIECE && block <= in_last && n <= in_last + 1 - block
        && !ask(in_disk, 24, in_disk, in_media, block, n * 512, (u64)in_back, 0))) return 0;
    copy(to, in_back, n * 512); return 1;
}
// in_write: the only place that writes on the disk block by block. Each piece is read back at once.
u64 in_write(u64 block, u8 *from, u64 n)
{
    if (!in_armed || !in_disk || !n || n > IN_PIECE || block > in_last || n > in_last + 1 - block) return 0;
    copy(in_room, from, n * 512); if (ask(in_disk, 32, in_disk, in_media, block, n * 512, (u64)in_room, 0)) return 0;
    return !ask(in_disk, 24, in_disk, in_media, block, n * 512, (u64)in_back, 0) && same_bytes(in_back, in_room, n * 512);
}
// in_settled: tell the disk to really write what it still holds in its own memory. Until then a power cut could lose it.
u64 in_settled() { return !ask(in_disk, 40, in_disk, 0, 0, 0, 0, 0); }

// ---- An empty FAT32 on the disk (carapace/disk/fat.c says how one looks)
// in_fat: write an empty FAT32 between these two blocks, with this name. 1 = all of it is written.
u64 in_fat(u64 first, u64 end, u8 *label, u64 rooms, u64 number)
{
    // How big have the pieces to be, and where does everything go?
    u64 all = end + 1 - first; fat_plan(all); u8 *b = take(65536);
    if (!b) return 0;
    u64 p = (u64)b; u64 reserved = fat_data - 2 * fat_long; u64 good_ = 1; u64 told = 0;
    u64 clear_ = fat_data + 4 * fat_each;
    // Wipe the beginning: the list of pieces (twice), and the first folders.
    for (u64 at = 0; good_ && at < clear_; at = at + IN_PIECE) {
        u64 n = clear_ - at;
        if (n > IN_PIECE) n = IN_PIECE;
        good_ = in_write(first + at, b, n);
        if (at * 4 / clear_ > told) {
            told++; show((u8 *)".");
        }
    }
    // The list of pieces: the first folder is taken, and for the rooms' part also its folders.
    put32(p, 0x0ffffff8); put32(p + 4, 0x0fffffff); put32(p + 8, 0x0fffffff);
    if (rooms) for (u64 i = 3; i < 6; i++) put32(p + i * 4, 0x0fffffff);
    if (good_) good_ = in_write(first + reserved, b, 1) && in_write(first + reserved + fat_long, b, 1);
    // The name of the part, as the first line of its first folder.
    u64 day = 0x5d98; fill(b, 0, 512); fat_row(b, label, 8, 0, day, 0);
    if (rooms) fat_row(b + 32, (u8 *)"MANTLE     ", 16, 3, day, 0);
    if (good_) good_ = in_write(first + fat_data, b, 1);
    // For the rooms' part: the folders mantle, mantle\disks and mantle\saves.
    if (rooms) {
        fill(b, 0, 512); fat_row(b, (u8 *)".          ", 16, 3, day, 0);
        fat_row(b + 32, (u8 *)"..         ", 16, 0, day, 0);
        fat_row(b + 64, (u8 *)"DISKS      ", 16, 4, day, 0);
        fat_row(b + 96, (u8 *)"SAVES      ", 16, 5, day, 0);
        if (good_) good_ = in_write(first + fat_data + fat_each, b, 1);
        for (u64 i = 2; i < 4; i++) {
            fill(b, 0, 512); fat_row(b, (u8 *)".          ", 16, i + 2, day, 0);
            fat_row(b + 32, (u8 *)"..         ", 16, 3, day, 0);
            if (good_) good_ = in_write(first + fat_data + i * fat_each, b, 1);
        }
    }
    // A note with how much is free, and its copy.
    u64 used = 1; if (rooms) used = 4;
    fill(b, 0, 512); put32(p, 0x41615252); put32(p + 484, 0x61417272);
    put32(p + 488, fat_pieces - used); put32(p + 492, used + 2); put32(p + 508, 0xaa550000);
    if (good_) good_ = in_write(first + 7, b, 1) && in_write(first + 1, b, 1);
    // The head comes last: before it's there, nobody takes this for a file system, so a power cut leaves nothing half done.
    fill(b, 0, 512); b[0] = 0xeb; b[1] = 0x58; b[2] = 0x90; copy(b + 3, (u8 *)"MSDOS5.0", 8);
    put16(p + 11, 512); b[13] = (u8)fat_each; put16(p + 14, reserved); b[16] = 2; b[21] = 0xf8;
    put16(p + 24, 63); put16(p + 26, 255); put32(p + 28, first); put32(p + 32, all);
    put32(p + 36, fat_long); put32(p + 44, 2); put16(p + 48, 1); put16(p + 50, 6); b[64] = 0x80;
    b[66] = 0x29; put32(p + 67, number); copy(b + 71, label, 11); copy(b + 82, (u8 *)"FAT32   ", 8);
    b[90] = 0xf4; b[91] = 0xeb; b[92] = 0xfd; put16(p + 510, 0xaa55);
    if (good_) good_ = in_write(first + 6, b, 1) && in_write(first, b, 1); give(b); show((u8 *)" "); return good_;
}

// ---- The list of parts
// "start-up"
u8 kind_start[16] = { 0x28, 0x73, 0x2a, 0xc1, 0x1f, 0xf8, 0xd2, 0x11, 0xba, 0x4b, 0x00, 0xa0, 0xc9, 0x3e, 0xc9, 0x3b };
u8 in_number[16];                                          // the long number of part 1
// 16 bytes that nobody else has: from the clock, the ticks and the disk's old beginning, through the same mill that seals the
// internet
// in_dice: 16 bytes that nobody else has, for the name of the disk and of its part.
void in_dice(u8 *to, u64 which)
{
    u8 t[64]; u8 h[32]; fill(t, 0, 64); ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0);
    put64((u64)t + 16, ticks()); put64((u64)t + 24, which); copy(t + 32, in_back, 32);
    sha256(h, t, 64); copy(to, h, 16);
    to[7] = (u8)((to[7] & 15) | 0x40); to[8] = (u8)((to[8] & 0x3f) | 0x80);
}
// in_line: one row of the list of parts: what kind, a number of its own, from which block to which, and its name (two bytes for
// each letter).
void in_line(u64 r, u8 *kind, u64 first, u64 end, u8 *name, u64 which)
{
    copy((u8 *)r, kind, 16); in_dice((u8 *)r + 16, which); put64(r + 32, first); put64(r + 40, end);
    for (u64 i = 0; name[i]; i++) put16(r + 56 + i * 2, name[i]);
}
// in_head: the head of such a list: where it lies, where its copy lies, and a checksum over the list and over itself, so the
// firmware can see that it's whole.
void in_head(u8 *h, u64 at, u64 other, u64 list_at, u8 *list_, u8 *number)
{
    u64 p = (u64)h; fill(h, 0, 512); copy(h, (u8 *)"EFI PART", 8); put32(p + 8, 0x10000);
    put32(p + 12, 92); put64(p + 24, at); put64(p + 32, other); put64(p + 40, 34);
    put64(p + 48, in_last - 33); copy(h + 56, number, 16);
    put64(p + 72, list_at); put32(p + 80, 128); put32(p + 84, 128);
    put32(p + 88, check32(list_, 16384)); put32(p + 16, check32(h, 92));
}
// in_lists: write the list of parts twice, at the end and at the front, as the rules for such disks want it. The copy goes first:
// if the power fails between the two, one good list is there.
u64 in_lists()
{
    u8 *l = take(17408); if (!l) return 0; u8 *h = l + 16384; u8 *n = l + 16896; in_dice(n, 7);
    // (a pendrive of Golem's own has only one part: carapace/disk/stick.c)
    u64 one = IN_FIRST + IN_ONE - 1; if (!in_two) one = in_two_end;
    in_line((u64)l, kind_start, IN_FIRST, one, (u8 *)"GOLEM6", 1);
    if (in_two) in_line((u64)l + 128, kind_data, in_two, in_two_end, part_name(), 2);
    copy(in_number, l + 16, 16);
    u64 good_ = in_write(in_last - 32, l, 32); in_head(h, in_last, 1, in_last - 32, l, n);
    good_ = good_ && in_write(in_last, h, 1) && in_settled();
    good_ = good_ && in_write(2, l, 32); in_head(h, 1, in_last, 2, l, n); good_ = good_ && in_write(1, h, 1);
    // block 0, the note for old PCs: "all of this belongs to GPT"
    fill(h, 0, 512); u64 all = in_last;
    if (all > 0xffffffff) all = 0xffffffff;
    h[447] = 0; h[448] = 2; h[450] = 0xee; h[451] = 0xff; h[452] = 0xff; h[453] = 0xff;
    put32((u64)h + 454, 1); put32((u64)h + 458, all); put16((u64)h + 510, 0xaa55);
    good_ = good_ && in_write(0, h, 1) && in_settled(); give(l); return good_;
}
