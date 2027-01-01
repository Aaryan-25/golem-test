// mantle/making/linux.c: a small Linux in a room
//
// Linux isn't ours, and nothing in it is changed: an "unopened package", mantle\linux.bin. How it was made, and where its source
// is: mantle/linux/make.sh in the repo.
//
// In a real PC, the BIOS loads a little starter from the disk, and that loads Linux. Here Golem is the BIOS, so it does it
// itself. Linux's own handbook says what it wants:
//   - itself at 1 MB. (The file begins with an old starter, which isn't needed. One byte in it says how long that is.)
//   - a page of notes: how much memory there is and where, which screen, and which line of words it gets along
//   - the processor in 32 bits, with a list of memory parts, and the place of that page in a box (rsi). Everything else Linux does itself, also the step to 64 bits
enum { ROOM_64 = 67108864, L_LIST = 0x800, L_PAGE = 0x10000, L_WORDS = 0x20000, L_CODE = 0x100000 };

u8 words_[120];
// linux_words: the words that Linux gets at its start: say everything through the serial port, and on the screen; don't look for
// a mouse; and so many thousand ticks are a second (it needn't measure).
u8 *linux_words()
{
    words_[0] = 0; add(words_, (u8 *)"console=ttyS0 console=tty0 i8042.noaux tsc_early_khz=");
    add_number(words_, ticks_ms, 0);
    return words_;
}
// kind 1 = free, 2 = not for you
// memory_line: write one line of the list of memory that Linux gets.
void memory_line(u64 page, u64 i, u64 from, u64 size, u64 kind)
{
    u64 p = page + 0x2d0 + i * 20; put64(p, from); put64(p + 8, size); put32(p + 16, kind);
}

// linux_start: a new room with Linux in it. 0 = it didn't work, and it's said why.
u64 linux_start()
{
    u8 *f = read_file((u8 *)"mantle\\linux.bin"); u64 n = file_size;
    if (!f) {
        show_line((u8 *)"Linux isn't on the pendrive (mantle\\linux.bin).");
        return 0;
    }
    u64 old = f[0x1f1]; if (!old) old = 4; old = (old + 1) * 512;
    if (n < 0x10000 || n > 0x1000000 || old >= n || !same_bytes(f + 0x202, (u8 *)"HdrS", 4) || get16((u64)f + 0x206) < 0x20a) {
        give(f); show_line((u8 *)"mantle\\linux.bin isn't a Linux, or it's damaged.");
        return 0;
    }
    if (!room_make(ROOM_64, f, 0)) {
        give(f);
        show_line((u8 *)"The room can't be started: not enough memory, or the processor refused.");
        return 0;
    }
    put64(room_note + NOTE_KIND, 1); copy((u8 *)room_at + L_CODE, f + old, n - old);
    // the page of notes
    u64 page = room_at + L_PAGE; u8 *p = (u8 *)page; copy(p + 0x1f1, f + 0x1f1, 0x11 + f[0x201]); give(f);
    p[6] = 3; p[7] = 80; put16(page + 10, 3); p[14] = 25; p[15] = 1; put16(page + 16, 16);      // the screen: letters, 80 by 25
    put16(page + 0x1fa, 0xffff); p[0x210] = 0xff; put32(page + 0x228, L_WORDS);
    copy((u8 *)room_at + L_WORDS, linux_words(), length(linux_words()) + 1);
    memory_line(page, 0, 0, 0x9fc00, 1); memory_line(page, 1, 0x9fc00, 0x60400, 2);
    memory_line(page, 2, 0x100000, ROOM_64 - 0x100000, 1); p[0x1e8] = 3;
    // the list of memory parts: number 10 (hex) for code, 18 for everything else; both are all of the memory
    put64(room_at + L_LIST + 16, 0xcf9b000000ffff); put64(room_at + L_LIST + 24, 0xcf93000000ffff);
    note_(0x6816, L_LIST); note_(0x4810, 31);
    for (u64 i = 0; i < 6; i++) note_(0x0800 + i * 2, 0x18); note_(0x0802, 0x10);
    note_(R_RIP, L_CODE); put64(boxes + 48, L_PAGE); return 1;
}

// linux_said: has it said this through the serial port?
u64 linux_said(u8 *t)
{
    u64 n = length(t);
    for (u64 i = 0; i + n <= said_size; i++) if (same_bytes(said + i, t, n)) return 1;
    return 0;
}
u64 on_screen(u8 *t);                                      // further down: mantle/begin.c
void type_in(u8 *t);
// show_screen: what stands on the room's screen, for a report.
void show_screen()
{
    u8 *s = screen_letters();
    for (u64 y = 0; y < 25; y++) {
        u64 n = 80;
        while (n && (s[(y * 80 + n - 1) * 2] == ' ' || !s[(y * 80 + n - 1) * 2])) n--;
        if (!n) continue;
        show((u8 *)"        | ");
        for (u64 x = 0; x < n; x++) show_n(s + (y * 80 + x) * 2, 1);
        show((u8 *)"\n");
    }
}
// linux_test: start it, type, save, type more, go back to the save, type again. No keys needed.
u64 linux_test()
{
    show_line((u8 *)"Mantle of Lies, step 3: a small Linux in a room"); watch_start();
    // Start it, and wait until it says that it's up.
    u64 t = ticks();
    if (!linux_start()) {
        room_end();
        return 0;
    }
    for (u64 i = 0; i < 1200 && !linux_said((u8 *)"LINUX IS UP"); i++) {
        room_run(100);
        if (ended != E_HUNG) break;
        alarm_clock(60);
    }
    // It didn't come: show the last it said.
    if (!linux_said((u8 *)"LINUX IS UP")) {
        bad((u8 *)"Linux didn't get to its end. The last it said:"); u64 from = 0;
        if (said_size > 1500) from = said_size - 1500;
        show_n(said + from, said_size - from); show((u8 *)"\n"); how_it_ended(); room_end();
        return 0;
    }
    show((u8 *)"  ok    Linux is up, after "); show_number((ticks() - t) / ticks_ms);
    show_line((u8 *)" thousandths of a second"); how_it_ended(); room_run(1000);
    // Does it answer the keys?
    type_in((u8 *)"echo $((6*7))is; a=before\r"); room_run(500); u64 went = on_screen((u8 *)"42is");
    if (went) good((u8 *)"a command was typed, and Linux answered"); else {
        bad((u8 *)"Linux didn't answer the keys. Its screen:"); show_screen();
        show_hex(chip(C_KEYS), 4); show((u8 *)" "); show_hex(chip(C_LINES + L_DEAF), 2);
        show((u8 *)" "); show_hex(chip(C_LINES + L_ASKED), 2); show((u8 *)" ");
        show_hex(chip(C_LINES + L_BUSY), 2); show((u8 *)" "); show_number(get64(parts + P_COUNT));
        u64 from = 0;
        if (said_size > 900) from = said_size - 900;
        show_n(said + from, said_size - from); room_end();
        return 0;
    }
    // Does its clock go right?
    t = room_ticks(); room_run(2000); t = (room_ticks() - t) / ticks_ms;
    type_in((u8 *)"sleep 1; echo sl$((1+1))ept\r"); room_run(300);
    u64 early = on_screen((u8 *)"sl2ept"); room_run(1500);
    if (!early && on_screen((u8 *)"sl2ept")) good((u8 *)"its clock beats: a second is a second");
    else {
        bad((u8 *)"its clock doesn't beat as it should"); went = 0;
    }
    // Save it. Then change something in it, go back to the save, and the change must never have happened.
    alarm_clock(120); room_pause(); t = ticks();
    if (!save_room()) {
        bad((u8 *)"the save couldn't be written (is the pendrive full?)"); room_end();
        return 0;
    }
    show((u8 *)"  ok    saved in "); show_number((ticks() - t) / ticks_ms);
    show((u8 *)" thousandths of a second, "); show_number(save_size / 1024); show_line((u8 *)" KB");
    if (!room_wake()) { bad((u8 *)"it couldn't go on after the save"); room_end(); return 0; }
    type_in((u8 *)"a=after; echo $a$((1+2))\r"); room_run(500);
    if (!on_screen((u8 *)"after3")) {
        bad((u8 *)"after the save it didn't go on"); went = 0;
    }
    alarm_clock(120); room_pause(); t = ticks(); if (load_room() && room_wake()) {
        t = (ticks() - t) / ticks_ms; type_in((u8 *)"echo $a$((2+3))\r"); room_run(500);
        if (on_screen((u8 *)"before5") && !on_screen((u8 *)"after3")) {
            show((u8 *)"  ok    back to the save in "); show_number(t);
            show_line((u8 *)" thousandths of a second: what came after it never happened, and Linux goes on");
        } else {
            bad((u8 *)"Linux isn't as it was when it was saved"); went = 0;
        }
    } else { bad((u8 *)"the save couldn't be loaded"); went = 0; }
    if (save_name[0]) delete(save_path(save_name));
    room_end(); if (went) good((u8 *)"the room was thrown away. Linux runs in a room"); return went;
}
