// mantle/bios/bios.c: the BIOS of a room: switching on, and which call is which
// (It belongs to mantle/bios/tools.c, which says what all of it is about.)

// THE START.
// rom_bytes: what lies at the place of call n: VMCALL and "back" (cf). For the lines of the interrupt chip also "done" to the
// chip (20 into port 20, or a0). Call 8 also calls 1c, for programs.
u8 *rom_bytes(u64 n)
{
    if (n == 8) return (u8 *)"\x0f\x01\xc1\xcd\x1c\x50\xb0\x20\xe6\x20\x58\xcf";
    if (n > 8 && n < 16) return (u8 *)"\x0f\x01\xc1\x50\xb0\x20\xe6\x20\x58\xcf";
    if (n >= 0x70 && n < 0x78) return (u8 *)"\x0f\x01\xc1\x50\xb0\x20\xe6\xa0\xe6\x20\x58\xcf";
    return (u8 *)"\x0f\x01\xc1\xcf";
}
// bios_switch_on: the BIOS's pieces into the memory, and the processor as it is when a PC is switched on.
void bios_switch_on()
{
    for (u64 i = 0; i < 256; i++) { u8 *b = rom_bytes(i); copy((u8 *)room_at + ROM + i * 16, b, length(b)); }
    // the start; and behind it (f003): rest for ever
    u8 *start_ = (u8 *)room_at + 0xff000; copy(start_, (u8 *)"\x0f\x01\xc1\xfb\xf4\xeb\xfc", 7);
    // (behind a program's own mouse piece: the message off the stack, "done" to both interrupt chips, back)
    letters_rom(); copy(start_ + 16, (u8 *)"\x83\xc4\x08\x50\xb0\x20\xe6\xa0\xe6\x20\x58\xcf", 12);
    // the very first order: go to f000:f000
    u8 *top = (u8 *)room_at + 0xffff0; top[0] = 0xea; top[1] = 0; top[2] = 0xf0; top[3] = 0;
    top[4] = 0xf0; copy(top + 5, (u8 *)"12/24/26", 8); top[14] = 0xfc;
    write_room(0xfff0); for (u64 i = 0; i < 6; i++) write_part(i, 0, 0xffff, 0x93);
    write_part(1, 0xf0000, 0xffff, 0x9b); note_(0x0802, 0xf000); write_part(7, 0, 0xffff, 0x8b);
    note_(R_CR0, 0x30); note_(0x6004, 0x10); note_(0x4810, 0xffff); note_(0x4812, 0xffff);
    note_(ENTER_, noted(ENTER_) & 0xfffffdff); note_(PUT_IN, 0); chip_put(C_PUT, 0); chip_put(C_RESTS, 0);
    fill((u8 *)chips + C_LINES, 0, C_FAST - C_LINES); fill((u8 *)parts, 0, P_SIZE);
    fill((u8 *)boxes, 0, 128); put64(room_note + NOTE_DISK + D_WAIT, 0); chip_put(C_HELD, 0);
    plugs_start();
}
// bios_first_sector: fetch the start of the disk, and go there. If there's nothing to start, say so and rest.
void bios_first_sector()
{
    u64 fine = disk_there(0, 1); u8 *to = (u8 *)room_at + 0x7c00; u64 number = drive_number(); u64 seg = 0;
    if (fine) { fine = drive_out(DRIVE_DISK, 0, to, SECTOR) && to[510] == 0x55 && to[511] == 0xaa; }
    // no disk, or an empty one: then the CD
    if (!fine && cd_start_look() && drive_out(DRIVE_CD, cd_first * CD_SECTOR, (u8 *)room_at + cd_to * 16, cd_many * 512)) {
        number = CD_NUMBER; seg = cd_to;
        if (seg == 0x7c0) seg = 0;
        fine = 1;
    }
    if (!fine) {
        bios_says((u8 *)"This disk has nothing that could be started.\n");
        part_real(SEG_CS, 0xf000); note_(R_RIP, 0xf003);
        return;
    }
    for (u64 i = 0; i < 6; i++) part_real(i, 0);
    note_(R_RIP, 0x7c00);
    if (seg) {
        part_real(SEG_CS, seg); note_(R_RIP, 0);
    }
    note_(R_RSP, 0x7c00); note_(R_FLAGS, 0x202); fill((u8 *)boxes, 0, 128);
    put64(boxes + B_DX, number); put64(boxes + B_AX, 0xaa55);
}
u8 bios_line[200];
// bios_start: the room's first order has led here. Wake the parts, as every BIOS does.
void bios_start()
{
    // where each of the 256 calls is
    u8 *list = (u8 *)room_at; for (u64 i = 0; i < 256; i++) put32((u64)list + i * 4, 0xf0000000 + 0xe000 + i * 16);
    note_(0x4812, 0x3ff);
    fill((u8 *)room_at + 0x400, 0, 256); pad_put2(0, 0x3f8); pad_put2(0x0e, 0x9fc0);
    pad_put2(0x13, 639); pad_put2(0x1a, 0x1e); pad_put2(0x1c, 0x1e); pad_put2(0x80, 0x1e);
    pad_put2(0x82, 0x3e); pad_put1(0x96, 16);
    u64 parts_there = 0x226; if (disk_(D_FLOPPY)) parts_there = parts_there | 1; pad_put1(0x75, hard_disks());
    pad_put2(0x10, parts_there); u8 *more = (u8 *)room_at + 0x9fc00; more[0] = 1;
    u64 s = from_two(clock_says(4)) * 3600 + from_two(clock_says(2)) * 60 + from_two(clock_says(0));
    beats_today_put(s * 1193182 / 65536);
    // (two of the 256 aren't calls: they say where the letters' shapes lie)
    put32(room_at + 0x1f * 4, 0xf0000000 + SHAPES_8 + 1024 - 0xf0000);
    put32(room_at + 0x43 * 4, 0xf0000000 + SHAPES_16 - 0xf0000);
    // the interrupt chips: line 0 is call 8, line 8 is call 70
    lines_told(0, 0, 0x11); lines_told(0, 1, 8); lines_told(0, 1, 4); lines_told(0, 1, 1); lines_told(0, 1, 0xb8);
    lines_told(1, 0, 0x11); lines_told(1, 1, 0x70); lines_told(1, 1, 2); lines_told(1, 1, 1); lines_told(1, 1, 0xff);
    // the metronome at 18.2 beats a second; the keyboard pulls its line
    beats_told(0x43, 0x36); beats_told(0x40, 0); beats_told(0x40, 0); chip_put(C_KEYS, 0x45);
    screen_new(); screen_empty(); bios_line[0] = 0;
    add(bios_line, (u8 *)"Golem is the BIOS of this room.\n");
    add_number(bios_line, room_size / 1048576, 0); add(bios_line, (u8 *)" MB of memory");
    if (disk_(D_AT) || drive_(DRIVE_CD, D_AT)) {
        add(bios_line, (u8 *)", disk "); add(bios_line, disk_name()); add(bios_line, (u8 *)", ");
        u8 *n = drive_name(DRIVE_DISK); u64 size = drive_(DRIVE_CD, D_SIZE);
        if (n[0]) size = size + disk_(D_SIZE);
        add_number(bios_line, size / 1024, 0); add(bios_line, (u8 *)" KB");
    }
    else add(bios_line, (u8 *)", no disk");
    add(bios_line, (u8 *)"\n\n"); bios_says(bios_line); bios_first_sector();
}
// bios_again: the room wants to restart (or fell over its own mistakes, and a real PC restarts then too). 0 = it isn't that kind
// of room.
u64 restarts; void uefi_switch_on();                       // (further down: mantle/making/uefi.c)
u64 bios_again()
{
    if (get64(room_note + NOTE_KIND) != KIND_PC) return 0;
    restarts++; heard_room((u8 *)"restarted"); shared_again();
    if (is_uefi()) uefi_switch_on(); else bios_switch_on();
    return 1;
}

// NOT THERE YET. A bigger system (ReactOS, Windows) calls the BIOS from a program with pages of its own, and promises it memory
// that is only really given when it's first touched. If a real BIOS writes there, the processor says "nothing is here" (mistake
// 14), the system gives the page, and the same order runs once more. So before a call writes a long answer, all of its pages are
// looked at, and if one isn't there, or may not be written, the room is told the same way. (Found with ReactOS: its picture
// driver asked 4f00, and our answer went nowhere.) page_says: what the room's tree of pages says about this place: 1 = it's
// there, 2 = it may be written, 4 = ordinary programs may use it; all together 7. The processor also makes a cross at a page that
// was used or written (32 and 64), and the system goes by that, so it's done here too. Only for 32 bits: nobody calls this BIOS
// with 64.
// page_says: may the room itself write or read here, as its own tree of pages has it?
u64 page_says(u64 x, u64 writes)
{
    if (!(noted(R_CR0) >> 31)) return 7;
    x = x & 0xffffffff; u64 pae = noted(R_CR4) >> 5 & 1; u64 at = noted(R_CR3) & 0xfffff000;
    u64 says = 7; u64 floors = 2; u64 bits = 10; u64 wide = 4;
    if (pae) {
        floors = 3; bits = 9; wide = 8; at = noted(R_CR3) & 0xffffffe0;
    }
    while (floors) {
        floors--; u64 low_ = 12 + floors * bits;
        u64 p = at + (x >> low_ & ((1 << bits) - 1)) * wide;
        if (p + wide > room_size) return 0;                // (a line of the old tree has 4 bytes, of the newer one 8)
        u64 l = 0; if (pae) l = get64(ram(p)); else l = get32(ram(p)); if (!(l & 1)) return 0;
        if (floors < 2) {
            says = says & l; u64 last_ = !floors || l >> 7 & 1; u64 cross = 32;
            if (last_ && writes && says & 2) cross = 96;
            if (says == 7) {
                u8 *e = (u8 *)ram(p); e[0] = (u8)(l | cross);
            }
            if (last_) return says;
        }
        at = l & 0xffffffffff000;
    }
    return says;
}
// page_missing: are these n bytes all there, and may they be written? 1 = no, and the room was told. Then nothing else is done,
// and the same order comes again.
u64 page_missing(u64 at, u64 n)
{
    if (!(noted(R_CR0) >> 31) || !n) return 0;
    for (u64 x = at; x < at + n; x = (x & 0xfffff000) + PAGE) {
        u64 says = page_says(x, 1); if ((says & 7) == 7) continue;
        // (6: "an ordinary program wanted to write")
        put64(boxes + 128, x & 0xffffffff); note_(0x4018, 6 | (says & 1)); note_(PUT_IN, 0x80000b0e); return 1;
    }
    return 0;
}
// big_needs: how many bytes does this call for big pictures write to es:di?
u64 big_needs()
{
    u64 what = al();
    if (what == 0) return 512;
    if (what == 1) return 256;
    if (what == 9 && low(B_CX) <= 256) return low(B_CX) * 4;
    return 0;
}
// bios_called: the room gave the order VMCALL. Was that one of the BIOS's pieces? Then do it. 0 = no, it was somewhere else.
u64 bios_called()
{
    if (is_uefi() || get64(room_note + NOTE_KIND) != KIND_PC || (noted(R_CR0) & 1 && !(noted(R_FLAGS) >> 17 & 1))) return 0;
    u64 at = part_at(SEG_CS) + (noted(R_RIP) & 0xffff); if (at < ROM || at > 0xff000 || at & 15) return 0;
    u64 n = (at - ROM) / 16; u64 done = 1; tried_bios++;
    if (n == 0x10 && ah() == 0x4f && page_missing(place_in(SEG_ES, low(B_DI)), big_needs())) return 1;
    if (n == BIOS_START) { bios_start(); return 1; }
    if (n == 0x19) { bios_first_sector(); return 1; }
    if (n == 0x18) { bios_says((u8 *)"\nThe disk gave up.\n"); part_real(SEG_CS, 0xf000); note_(R_RIP, 0xf003); return 1; }
    if (n == 8) call_beat();
    if (n == 9) call_key_came();
    if (n == 0x70) clock_reads(12);  // (the clock called, and no program of the room's looks after it: then it may call again)
    if (n == 0x74 && call_mouse_came()) return 1;
    if (n == 0x10) call_screen();
    if (n == 0x11) low_put(B_AX, pad2(0x10));
    if (n == 0x12) low_put(B_AX, pad2(0x13));
    if (n == 0x13) call_disk();
    if (n == 0x14) {
        if (ah() == 1) {
            serial_say(al()); ah_put(0x60);
        } else if (ah() == 2) ah_put(0x80); else low_put(B_AX, 0x6030);
    }
    if (n == 0x15) done = call_pc();
    if (n == 0x16) done = call_keys();
    if (n == 0x17) ah_put(1);
    if (n == 0x1a) call_clock();
    // (not yet: the room rests until the next interruption, or until its wait is over, and then the same order asks again)
    if (done) step_over(); else { note_(R_FLAGS, noted(R_FLAGS) | 512); chip_put(C_RESTS, 1); }
    return 1;
}

// THE DISK "linux", made by Mantle: a starter of ours (mantle/linux/starter.asm), Linux's line of words, and then Linux as it is.
// The starter uses only BIOS calls, so this disk tries everything here: screen, disk, memory; and then Linux's own old beginning
// asks a few things more.
u8 starter[332] = {
    0xfa, 0x31, 0xc0, 0x8e, 0xd8, 0x8e, 0xc0, 0x8e, 0xd0, 0xbc, 0x00, 0x7c, 0xfb, 0xfc, 0x88, 0x16, 0x19, 0x7d, 0xbe, 0xe1, 0x7c,
        0xe8, 0xb6, 0x00, 0xb4, 0x41, 0xbb, 0xaa, 0x55, 0xcd, 0x13, 0x0f, 0x82, 0xa2, 0x00, 0x81, 0xfb, 0x55, 0xaa, 0x0f,
    0x85, 0x9a, 0x00, 0xc7, 0x06, 0x20, 0x7d, 0x00, 0xe0, 0xc7, 0x06, 0x22, 0x7d, 0x00, 0x90, 0xc7, 0x06, 0x1e, 0x7d, 0x01, 0x00,
        0xe8, 0x6b, 0x00, 0xa1, 0xf4, 0x7d, 0xa3, 0x1e, 0x7d, 0xc7, 0x06, 0x20, 0x7d, 0x00, 0x00, 0xe8, 0x5c, 0x00, 0xc7,
    0x06, 0x22, 0x7d, 0x00, 0x10, 0xc7, 0x06, 0x1e, 0x7d, 0x40, 0x00, 0xb0, 0x2e, 0xe8, 0x79, 0x00, 0xe8, 0x48, 0x00, 0xb4, 0x87,
        0xb9, 0x00, 0x40, 0xbe, 0x2c, 0x7d, 0xcd, 0x15, 0x72, 0x56, 0x81, 0x06, 0x46, 0x7d, 0x00, 0x80, 0x80, 0x16, 0x48,
    0x7d, 0x00, 0xff, 0x0e, 0xf6, 0x7d, 0x75, 0xdb, 0xb8, 0x00, 0x90, 0x8e, 0xd8, 0x8e, 0xc0, 0xc6, 0x06, 0x10, 0x02, 0xff, 0x80,
        0x0e, 0x11, 0x02, 0x80, 0xc7, 0x06, 0x24, 0x02, 0x00, 0xde, 0x66, 0xc7, 0x06, 0x28, 0x02, 0x00, 0xe0, 0x09, 0x00,
    0xfa, 0x8e, 0xd0, 0xbc, 0x00, 0xe0, 0xea, 0x00, 0x00, 0x20, 0x90, 0xb4, 0x42, 0x8a, 0x16, 0x19, 0x7d, 0xbe, 0x1c, 0x7d, 0xcd,
        0x13, 0x72, 0x0d, 0xa1, 0x1e, 0x7d, 0x01, 0x06, 0x24, 0x7d, 0x83, 0x16, 0x26, 0x7d, 0x00, 0xc3, 0xbe, 0xff, 0x7c,
    0xe8, 0x03, 0x00, 0xf4, 0xeb, 0xfd, 0xac, 0x08, 0xc0, 0x74, 0x05, 0xe8, 0x03, 0x00, 0xeb, 0xf6, 0xc3, 0xb4, 0x0e, 0xbb, 0x07,
        0x00, 0xcd, 0x10, 0xc3, 0x4c, 0x6f, 0x61, 0x64, 0x69, 0x6e, 0x67, 0x20, 0x4c, 0x69, 0x6e, 0x75, 0x78, 0x20, 0x66,
    0x72, 0x6f, 0x6d, 0x20, 0x74, 0x68, 0x69, 0x73, 0x20, 0x64, 0x69, 0x73, 0x6b, 0x20, 0x00, 0x0d, 0x0a, 0x54, 0x68, 0x65, 0x20,
        0x64, 0x69, 0x73, 0x6b, 0x20, 0x63, 0x61, 0x6e, 0x27, 0x74, 0x20, 0x62, 0x65, 0x20, 0x72, 0x65, 0x61, 0x64, 0x2e,
    0x00, 0x00, 0x90, 0x90, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00,
    0x01, 0x93, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x10, 0x93, 0x00, 0x00
};
// disk_linux: a Linux is started without a start block: its core is put into memory right away.
u64 disk_linux()
{
    u8 *f = read_file((u8 *)"mantle\\linux.bin"); u64 n = file_size; if (!f) return 0;
    if (n < 0x10000 || n > 0x1000000 || !same_bytes(f + 0x202, (u8 *)"HdrS", 4)) { give(f); return 0; }
    u64 old = f[0x1f1]; if (!old) old = 4;
    old++;
    if (old * 512 >= n) {
        give(f);
        return 0;
    }
    u64 pieces = (n - old * 512 + 32767) / 32768;
    u64 at = disk_take((2 + old) * 512 + pieces * 32768);
    if (!at) {
        give(f);
        return 0;
    }
    u8 *d = (u8 *)at; copy(d, starter, 332); put16(at + 500, old); put16(at + 502, pieces);
    put16(at + 510, 0xaa55); copy(d + 1024, f, n); give(f);
    return at;
}
// bios_there: the BIOS into the room that is there, without a disk to start from.
u64 bios_there() { put64(room_note + NOTE_KIND, KIND_PC); bios_switch_on(); bios_start(); return 1; }
// disk_start: a new PC with this disk in it, switched on.
u64 room_wants;                                            // so much memory (0 = 64 MB)
// memory_words: the words "memory 256" behind a disk's name: a room with 256 MB. They're taken off the name.
void memory_words(u8 *t)
{
    u64 i = 0; while (t[i] && !starts(t + i, (u8 *)" memory ")) i++;
    if (!t[i]) return;
    t[i] = 0; i = i + 8; u64 n = 0; while (is_number(t[i]) && n < 10000) { n = n * 10 + t[i] - '0'; i++; }
    if (n < 16) n = 16;
    if (n > 2048) n = 2048;
    room_wants = n / 2 * PAGE_BIG;
}
// disk_start: make a room for this disk, and start it.
u64 disk_start(u8 *name)
{
    // how much memory: what its settings say; or the words behind its name; or 64 MB
    u64 size = ROOM_PC; if (may_memory()) size = may_memory() * 1048576; else if (room_wants) size = room_wants;
    if (!room_make(size, starter, 0)) {
        show_line((u8 *)"The room can't be started: not enough memory, or the processor refused.");
        return 0;
    }
    if (!disks_put(name)) {
        show((u8 *)"There's no such disk, or it can't be read, or there's not enough memory: ");
        show_line(name); disks_show();
        return 0;
    }
    put64(room_note + NOTE_KIND, KIND_PC); restarts = 0; cd_floppy();
    if (!shared_plug()) return 0;
    bios_switch_on(); return 1;
}
// disk_test: start this disk, look for so many seconds, and show the screen. With Linux on it: until Linux says that it's up;
// then type something, save, go back, and restart.
u64 disk_test(u8 *name, u64 seconds)
{
    // Start from the disk, and wait until Linux says that it's up.
    show((u8 *)"Mantle of Lies, step 4: Golem as a BIOS, disk "); show_line(name); watch_start();
    u64 t = ticks();
    if (!disk_start(name)) {
        room_end();
        return 0;
    }
    u64 up = 0;
    for (u64 i = 0; i < seconds * 10 && !up; i++) {
        room_run(100);
        if (ended != E_HUNG) break;
        alarm_clock(60); up = linux_said((u8 *)"LINUX IS UP");
    }
    how_it_ended(); if (restarts) { show((u8 *)"        (restarted "); show_number(restarts); show_line((u8 *)" times)"); }
    // It didn't come: show its screen, so one can see how far it got.
    if (!up) { u64 fine = ended == E_HUNG; show_line((u8 *)"        Its screen now:"); show_screen(); room_end(); return fine; }
    show((u8 *)"  ok    Linux came up from the disk, after ");
    show_number((ticks() - t) / ticks_ms); show_line((u8 *)" thousandths of a second");
    room_run(1000);
    // Does it answer the keys? Let it work something out.
    type_in((u8 *)"a=before; echo $((6*7))is\r"); room_run(500); u64 went = on_screen((u8 *)"42is");
    if (went) good((u8 *)"it answers the keys"); else {
        bad((u8 *)"it doesn't answer the keys. Its screen:"); show_screen();
    }
    // Save it, load it again: does it still know what it knew?
    alarm_clock(180); room_pause(); if (save_room() && load_room() && room_wake()) {
        type_in((u8 *)"echo $a$((2+3))\r"); room_run(500);
        if (on_screen((u8 *)"before5")) good((u8 *)"saved, with its disk, and back again"); else {
            bad((u8 *)"after the save it isn't as it was"); went = 0;
        }
    } else { bad((u8 *)"the save didn't work"); went = 0; }
    if (save_name[0]) delete(save_path(save_name));
    // Restart it from inside: the BIOS has to begin again.
    if (went) {
        u64 before = restarts; type_in((u8 *)"reboot -f\r"); room_run(3000);
        if (restarts > before) good((u8 *)"it restarted, and the BIOS came again"); else {
            bad((u8 *)"the restart didn't come. Its screen:"); show_screen(); went = 0;
        }
    }
    room_end(); if (went) good((u8 *)"Golem is a BIOS: this room started from its disk"); return went;
}
