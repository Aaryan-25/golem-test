// mantle/making/golem.c: rooms with a UEFI: Golem in a room, on a disk made for it
// (It belongs to mantle/making/uefi.c, which says what all of it is about.)

// THE DISK "golem", made by Mantle: a copy of Golem as it is on the pendrive now: its programs, and its raw code, so that it can
// build itself in there. ONLY files that end in .c and the newest programs go along: no token, no Wi-Fi keys, no notes, no saves.
// What the Golem in the room changes, belongs to the room; the real one never hears of it.
//
// It's a FAT, the way every PC knows to keep files (the first sector says how it's built; mantle/drives/shared.c has the same
// kind). The disk is cut into pieces of 2048 bytes. The FAT is a list with 2 bytes for each piece: which piece comes next in the
// same file, or "this was the last one" (ffff). A folder is a file too: 32 bytes for each name: 8 letters and 3, where it begins,
// how long it is. Longer names came later: they lie in front of the short one, 13 letters in each 32 bytes, the last part first.
// 48 MB. In sectors: the list, how long it is, the top folder behind its two copies, the first piece. A folder gets 16 pieces:
// 1024 lines
enum { FAT_SIZE = 50331648, FAT_PIECE = 2048, FAT_LIST = 1, FAT_LONG = 96, FAT_TOP = 193, FAT_FIRST = 225, FAT_FOLDER = 16 };
u64 fat_at, fat_next;                                      // where the disk lies in our memory; the next free piece
// fat_place: where sector n of the disk that is being made lies.
u64 fat_place(u64 piece) { return fat_at + FAT_FIRST * SECTOR + (piece - 2) * FAT_PIECE; }
// fat_take: so many pieces in a row, and their lines in both lists. 0 = the disk is full.
u64 fat_take(u64 n)
{
    u64 first = fat_next; if (fat_place(first + n) > fat_at + FAT_SIZE || !n) return 0;
    for (u64 i = 0; i < n; i++) {
        u64 next = first + i + 1;
        if (i + 1 == n) next = 0xffff;
        for (u64 k = 0; k < 2; k++) put16(fat_at + (FAT_LIST + k * FAT_LONG) * SECTOR + (first + i) * 2, next);
    }
    fat_next = first + n; return first;
}
// fat_name: a line in a folder, with the long name in front of it. The short one is only a number (G0000012), because nobody
// looks at it; but the names on the way to the start must be right in both ways.
u64 fat_count;
u64 fat_name(u64 folder, u64 lines_, u8 *name, u64 kind, u64 first, u64 size)
{
    u64 at = folder; u64 end = folder + lines_ * 32; while (at < end && get64(at)) at = at + 32;
    u8 s[12]; fill(s, ' ', 11); u64 l = length(name); u64 dot_ = l; for (u64 i = 0; i < l; i++) if (name[i] == '.') dot_ = i;
    u64 short_ = dot_ < 9 && l - dot_ < 5; u64 n = (l + 12) / 13; if (at + (n + 1) * 32 > end) return 0;
    if (short_) for (u64 i = 0; i < dot_; i++) s[i] = name[i]; else {
        fat_count++; s[0] = 'G'; u64 c = fat_count;
        for (u64 i = 7; i > 0; i--) {
            s[i] = (u8)('0' + c % 10); c = c / 10;
        }
    }
    for (u64 i = dot_ + 1; i < l && i < dot_ + 4; i++) s[8 + i - dot_ - 1] = name[i];
    for (u64 i = 0; i < 11; i++) if (s[i] >= 'a' && s[i] <= 'z') s[i] = (u8)(s[i] - 32);
    // (each long part says to which short name it belongs)
    u64 sum = 0; for (u64 i = 0; i < 11; i++) sum = ((sum >> 1 | (sum & 1) << 7) + s[i]) & 255;
    for (u64 k = n; k > 0; k--) {
        u8 *b = (u8 *)at; b[0] = (u8)k; if (k == n) b[0] = (u8)(k | 64); b[11] = 15; b[13] = (u8)sum;
        for (u64 i = 0; i < 13; i++) {
            u64 to = 1 + i * 2;
            if (i > 4) to = 14 + (i - 5) * 2;
            if (i > 10) to = 28 + (i - 11) * 2;
            u64 j = (k - 1) * 13 + i; u64 c = 0xffff;
            if (j < l) c = name[j];
            if (j == l) c = 0;
            put16(at + to, c);
        }
        at = at + 32;
    }
    // (5d98: 24 December 2026)
    u8 *b = (u8 *)at; copy(b, s, 11); b[11] = (u8)kind; put16(at + 24, 0x5d98);
    put16(at + 16, 0x5d98); put16(at + 18, 0x5d98); put16(at + 26, first); put32(at + 28, size);
    return 1;
}
// fat_folder: make a new folder in the disk that Mantle writes.
u64 fat_folder(u64 in, u64 lines_, u8 *name)               // a new folder. The answer: where its lines are. 0 = no room
{
    u64 first = fat_take(FAT_FOLDER); if (!first || !fat_name(in, lines_, name, 16, first, 0)) return 0;
    u64 at = fat_place(first); u8 *b = (u8 *)at; fill(b, ' ', 11); fill(b + 32, ' ', 11);
    b[0] = '.'; b[32] = '.'; b[33] = '.'; b[11] = 16; b[43] = 16; put16(at + 26, first); u64 up = 0;
    if (lines_ != 512) up = (in - fat_place(2)) / FAT_PIECE + 2;
    put16(at + 58, up);
    return at;
}
// fat_file: copy a file of the pendrive. 0 = it isn't there, or doesn't fit.
u64 fat_file(u64 folder, u64 lines_, u8 *name, u8 *path)
{
    u8 *f = read_file(path); u64 size = file_size; if (!f) return 0; u64 first = fat_take((size + FAT_PIECE - 1) / FAT_PIECE);
    u64 fine = first != 0;
    if (fine) {
        copy((u8 *)fat_place(first), f, size);
        fine = fat_name(folder, lines_, name, 32, first, size);
    }
    give(f); return fine;
}
// golem_folder: the folders on the disk of a Golem inside a room.
u8 *golem_folder(u64 i)
{
    if (i == 0) return (u8 *)"golem";
    if (i == 1) return (u8 *)"needle";
    if (i == 2) return (u8 *)"lantern";
    if (i == 3) return (u8 *)"eye";
    if (i == 4) return (u8 *)"spider";
    if (i == 5) return (u8 *)"mantle";
    if (i == 6) return (u8 *)"carapace";
    if (i == 7) return (u8 *)"drivers";
    return 0;
}
// golem_has_code: is there a script right in this folder? (Others, such as reports and saves, stay where they are.)
u64 golem_has_code(u8 *folder_)
{
    u64 h = open(folder_, 1, 0, 0); u64 yes_ = 0; if (!h) return 0;
    while (!yes_ && next_in(h)) yes_ = !(get64((u64)info + 72) & 16) && ends_with(found, (u8 *)".c");
    close(h); return yes_;
}
// golem_tree: everything in this folder of the pendrive that belongs along, and in the folders inside it. (First the files. Then
// one folder after the other, and each time from the beginning: so never more than one is open.) no_new: 1 = without its
// newest.efi: that one lies on the disk already, where the firmware looks. 0 = the disk is full.
u64 golem_tree(u64 to, u8 *from, u64 no_new)
{
    u64 h = open(from, 1, 0, 0); if (!h) return 1;
    u8 path[320]; u8 name[256]; if (length(from) > 120) { close(h); return 1; }
    while (next_in(h)) {
        u64 dir_ = get64((u64)info + 72) & 16; if (length(found) > 100) continue;
        if (dir_ || !(ends_with(found, (u8 *)".c") || (!no_new && same(found, (u8 *)"newest.efi")))) continue;
        copy(name, found, length(found) + 1); path[0] = 0; add(path, from); add(path, (u8 *)"\\"); add(path, name);
        if (!fat_file(to, 1024, name, path)) { close(h); return 0; }
    }
    close(h);
    for (u64 k = 0; k < 40; k++) {
        h = open(from, 1, 0, 0); if (!h) return 1;
        u64 n = 0; name[0] = 0;
        while (!name[0] && next_in(h)) if (get64((u64)info + 72) & 16 && length(found) < 60) {
            if (n == k) copy(name, found, length(found) + 1);
            n++;
        }
        close(h); if (!name[0]) return 1;
        path[0] = 0; add(path, from); add(path, (u8 *)"\\"); add(path, name);
        if (!golem_has_code(path)) continue;
        u64 in = fat_folder(to, 1024, name); if (!in || !golem_tree(in, path, 1)) return 0;
    }
    return 1;
}
// golem_disk: make a disk with this very Golem on it, so that Golem can run in a room of Golem.
u64 golem_disk()
{
    if (!disk_put((u8 *)"golem")) return 0;
    // The head of the disk (FAT16), and its two empty lists.
    fat_at = drive_(DRIVE_DISK, D_AT);
    fat_next = 2; fat_count = 0; u8 *b = (u8 *)fat_at; copy(b, (u8 *)"\xeb\x3c\x90MSDOS5.0", 11);
    put16(fat_at + 11, SECTOR); b[13] = FAT_PIECE / SECTOR; put16(fat_at + 14, FAT_LIST); b[16] = 2;
    put16(fat_at + 17, 512); b[21] = 0xf8; put16(fat_at + 22, FAT_LONG);
    put16(fat_at + 24, 63); put16(fat_at + 26, 16); put32(fat_at + 32, FAT_SIZE / SECTOR);
    b[36] = 128; b[38] = 0x29; put32(fat_at + 39, 0x20261224);
    copy(b + 43, (u8 *)"GOLEM      FAT16   ", 19); put16(fat_at + 510, 0xaa55);
    for (u64 k = 0; k < 2; k++) put32(fat_at + (FAT_LIST + k * FAT_LONG) * SECTOR, 0xfffffff8);
    // The folders in which the firmware looks for something to start, and Golem in there.
    u64 top = fat_at + FAT_TOP * SECTOR; u64 efi = fat_folder(top, 512, (u8 *)"EFI");
    u64 start_ = 0;
    if (efi) start_ = fat_folder(efi, 1024, (u8 *)"BOOT");
    if (!start_) return 0;
    if (!fat_file(start_, 1024, (u8 *)"BOOTX64.EFI", (u8 *)"golem\\newest.efi")
        && !fat_file(start_, 1024, (u8 *)"BOOTX64.EFI", (u8 *)"EFI\\BOOT\\BOOTX64.EFI")) return 0;
    // Then the folders of all programs, with their scripts, as on the pendrive.
    for (u64 i = 0; golem_folder(i); i++) {
        u8 *who = golem_folder(i); u8 path[320]; u64 to = fat_folder(top, 512, who);
        if (!to) return 0;
        if (!golem_tree(to, who, !i)) return 0;
        path[0] = 0; add(path, who); add(path, (u8 *)".c"); fat_file(top, 512, path, path);
    }
    // (all of it counts as "changed", so it goes into a save as a whole)
    for (u64 i = 0; fat_at + i < fat_place(fat_next); i = i + SECTOR) disk_changed(i / SECTOR);
    return 1;
}

// disk_golem: the empty disk for it. A save has everything that was on it, so when one is loaded, this is all it needs. (It can't
// be made anew then: Golem on the pendrive may be a newer one by now.)
u64 disk_golem() { return drive_take(DRIVE_DISK, FAT_SIZE, 0); }

// uefi_start: a new PC with a UEFI, and this disk in it.
u64 uefi_start(u8 *name)
{
    if (room_wants < 0x8000000) room_wants = 0x8000000;    // (128 MB at least)
    if (!exists((u8 *)"mantle\\ovmf.fd")) {
        show_line((u8 *)"The UEFI for rooms isn't on the pendrive (mantle\\ovmf.fd).");
        return 0;
    }
    if (!room_make(room_wants, starter, 0)) {
        show_line((u8 *)"The room can't be started: not enough memory, or the processor refused.");
        return 0;
    }
    u8 *f = read_file((u8 *)"mantle\\ovmf.fd");
    if (!f || file_size != OVMF_SIZE || !same_bytes(f + 40, (u8 *)"_FVH", 4)) {
        give(f);
        show_line((u8 *)"mantle\\ovmf.fd isn't what it should be (OVMF_CODE_4M.fd, 3653632 bytes).");
        return 0;
    }
    // (in front of it a real chip keeps the settings: empty here)
    copy((u8 *)extra(X_FLASH) + FLASH_SIZE - OVMF_SIZE, f, OVMF_SIZE); give(f);
    if (same(name, (u8 *)"golem")) {
        if (!golem_disk()) {
            show_line((u8 *)"The disk with Golem on it couldn't be made: not enough memory, or Golem's own files can't be read.");
            return 0;
        }
    }
    else if (!disks_put(name)) {
        show((u8 *)"There's no such disk, or it doesn't fit into memory: "); show_line(name);
        disks_show();
        return 0;
    }
    if (!shared_plug()) return 0;
    put64(room_note + NOTE_KIND, KIND_PC); put64(room_note + NOTE_UEFI, 1); restarts = 0; uefi_switch_on(); return 1;
}
// uefi_test: start it without a screen, for so many seconds, and say how far it came.
u64 uefi_test(u8 *name, u64 seconds)
{
    show((u8 *)"Mantle of Lies: a room with a UEFI, disk "); show_line(name); watch_start();
    u64 t = ticks();
    if (!uefi_start(name)) {
        room_end();
        return 0;
    }
    u64 up = 0;
    for (u64 i = 0; i < seconds * 10 && !up; i++) {
        room_run(100);
        if (ended != E_HUNG) break;
        alarm_clock(60); up = linux_said((u8 *)"or just type") || linux_said((u8 *)"LINUX IS UP");
    }
    how_it_ended(); show((u8 *)"        after "); show_number((ticks() - t) / ticks_ms);
    show((u8 *)" ms, restarted "); show_number(restarts); show((u8 *)" times, at ");
    show_hex(noted(0x6808) + noted(R_RIP), 16); show((u8 *)", picture ");
    show_number(picture_kind()); show((u8 *)" "); show_number(card_big(V_WIDE)); show((u8 *)" by ");
    show_number(card_big(V_HIGH)); show((u8 *)", refused places "); show_number(refused);
    show((u8 *)" (last "); show_hex(refused_at, 10);
    show((u8 *)"), ports with nothing behind them "); show_number(ports_refused); show((u8 *)"\n");
    if (said_size) { show((u8 *)"        it said:\n"); show_n(said, said_size); show((u8 *)"\n"); }
    u64 fine = ended == E_HUNG; room_end(); return fine;
}
