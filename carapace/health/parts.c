// carapace/health/parts.c: the processor, the memory, the pendrive, the battery and the disk inside
// (It belongs to carapace/health/found.c, which says what all of it is about.)

// ---- The processor
// It can tell about itself (the order cpuid), and Intel ones keep notes about heat: is it too hot now, and was it since it was
// switched on?
// health_processor: which processor it is, how fast it runs, how hot it is, and whether it was ever too hot.
void health_processor()
{
    u8 t[64]; u8 *verdict = (u8 *)"fine"; fill(t, 0, 64); do_order(48, 0x80000000, (u64)t);
    if (get32((u64)t) >= 0x80000004) {
        for (u64 i = 0; i < 3; i++) do_order(48, 0x80000002 + i, (u64)t + i * 16); t[48] = 0; u8 *n = t; while (*n == ' ') n++;
        say_(n); say_((u8 *)". ");
    }
    u8 c[16]; fill(c, 0, 16); do_order(48, 0, (u64)c); u64 knows = get32((u64)c) >= 6; if (knows) do_order(48, 6, (u64)c);
    // its two counters: how fast does it really run, compared with its usual speed? Let it work for a tenth of a second
    if (knows && c[8] & 1) {
        u64 a = do_order(80, 0xe8, 0); u64 m = do_order(80, 0xe7, 0); u64 s = ticks(); u64 x = 1;
        while (since(s) < 100) for (u64 i = 0; i < 1000; i++) x = x * 31 + i;
        a = do_order(80, 0xe8, 0) - a; m = do_order(80, 0xe7, 0) - m + (x == 0);
        if (m > 1000) {
            say_((u8 *)"When it works it runs at "); say_number(ticks_each / 1000 * (a / 1000) / (m / 1000));
            say_((u8 *)" MHz (its usual speed is "); say_number(ticks_each / 1000); say_((u8 *)"). ");
        }
    }
    // Does it rest when Golem only waits for a key? One of the two counters stands still while the processor sleeps, the
    // stopwatch never does. So wait a second, and compare.
    if (knows && c[8] & 1) {
        u64 s = ticks(); u64 m = do_order(80, 0xe7, 0); if (!play) key_within(1000); m = do_order(80, 0xe7, 0) - m;
        s = ticks() - s;
        if (s / ticks_each > 500) {
            u64 busy = m / (s / 100 + 1); if (busy > 100) busy = 100; say_((u8 *)"While Golem only waits, it sleeps ");
            say_number(100 - busy); say_((u8 *)"% of the time. "); if (busy > 50) verdict = (u8 *)"look";
        }
    }
    u8 fast[300]; fast[0] = 0; speed_words(fast); say_(fast);
    if (!knows || !(c[0] & 1)) {
        say_((u8 *)"It doesn't tell how hot it is."); health_says((u8 *)"unknown", (u8 *)"Processor"); return;
    }
    u64 most = do_order(80, 0x1a2, 0) >> 16 & 127; u64 now = do_order(80, 0x19c, 0); u64 below = now >> 16 & 127;
    if (most >= 50) {
        say_number(most - below); say_((u8 *)" C; too hot is "); say_number(most); say_((u8 *)" C. ");
        if (below <= 10) verdict = (u8 *)"look";
    }
    if (now & 1) { say_((u8 *)"It's so hot now that it slows itself down. Is the air path free?"); verdict = (u8 *)"look"; }
    else if (now & 2) {
        say_((u8 *)"Since it was switched on it was too hot at least once, and slowed itself down."); verdict = (u8 *)"look";
    }
    else say_((u8 *)"It never had to slow down because of heat since it was switched on.");
    health_says(verdict, (u8 *)"Processor");
}

// ---- The memory
// Take the free memory in pieces of 16 MB. Write a number that belongs to its place into every place, and read all of it back;
// then the same with every bit turned round. So every bit has been 0 and 1 once, and two places that are mixed up are noticed
// too. 128 MB stay free for the firmware.
enum { PIECE = 16777216, PIECES_MOST = 2048 };
// health_memory: write into each free piece of memory and read it again: does it keep what it's told?
void health_memory()
{
    u64 *pieces_ = (u64 *)take(PIECES_MOST * 8); u64 spare = 0; ask(boot, 64, 2, PIECE * 8, (u64)&spare, 0, 0, 0); u64 n = 0;
    u64 bad = 0; u64 where_ = 0; u64 s = ticks(); u64 stopped = 0;
    if (!pieces_ || !spare) {
        give((u8 *)pieces_); give((u8 *)spare); say_((u8 *)"There wasn't enough free memory to test it.");
        health_says((u8 *)"unknown", (u8 *)"Memory"); return;
    }
    while (n < PIECES_MOST && !stopped) {
        u64 p = 0; if (ask(boot, 64, 2, PIECE, (u64)&p, 0, 0, 0)) break;
        pieces_[n] = p; n++; u64 *a = (u64 *)p; u64 all = PIECE / 8;
        for (u64 round = 0; round < 2; round++) {
            u64 turn = 0 - round;                          // 0, or all bits 1
            // Each place gets a number made of its own address, and is then read back. So it's also noticed if two places are in
            // truth the same.
            for (u64 i = 0; i < all; i++) a[i] = ((p + i * 8) * 0x9e3779b97f4a7c15) ^ turn;
            for (u64 i = 0; i < all; i++) if (a[i] != (((p + i * 8) * 0x9e3779b97f4a7c15) ^ turn)) {
                if (!bad) where_ = p + i * 8; bad++;
            }
        }
        // Show how far it is. Esc is enough to stop.
        if (tests_on && n % 16 == 0) {
            u8 m[80]; m[0] = 0; add_number(m, n * 16, 0); add(m, (u8 *)" of about "); add_number(m, memory_mb(), 0);
            add(m, (u8 *)" MB tested     Esc: enough"); test_row(2, (u8 *)"testing ...", m);
        }
        if (!play && !record) {
            if (key_now() == ESC) stopped = 1;
        }
    }
    // Give it all back, and say what was found.
    for (u64 i = 0; i < n; i++) give((u8 *)pieces_[i]);
    give((u8 *)pieces_); give((u8 *)spare);
    say_number(memory_mb()); say_((u8 *)" MB in all. "); say_number(n * 16);
    say_((u8 *)" MB of it, everything that was free, was written and read back twice, in "); say_number(since(s) / 1000);
    say_((u8 *)" seconds");
    if (stopped) say_((u8 *)" (you stopped it)");
    if (bad) {
        say_((u8 *)". "); say_number(bad); say_((u8 *)" places gave back something else! The first one is at ");
        say_number(where_ / 1048576); say_((u8 *)" MB. This memory can't be trusted."); health_says((u8 *)"look", (u8 *)"Memory");
        return;
    }
    say_((u8 *)", without one mistake. The rest is in use, and can't be tested while Golem runs.");
    health_says((u8 *)"fine", (u8 *)"Memory");
}

// ---- The pendrive
// health_pendrive: how much is free, how fast it writes and reads, and whether what comes back is the same.
void health_pendrive()
{
    u8 size[8]; put64((u64)size, 1200); u8 *verdict = (u8 *)"fine"; u64 top = root;
    if (root_pc) { top = root_pc; say_((u8 *)"Your files, on "); say_(lives_on()); say_((u8 *)": "); }
    if (ask(top, 64, top, (u64)name_file_room, (u64)size, (u64)info, 0, 0) == 0) {
        u64 free_ = get64((u64)info + 24) / 1048576; say_number(free_); say_((u8 *)" MB free of ");
        say_number(get64((u64)info + 16) / 1048576); say_((u8 *)". ");
        if (free_ < 6) { verdict = (u8 *)"look"; say_((u8 *)"That is nearly full. "); }
        if (info[8]) { verdict = (u8 *)"look"; say_((u8 *)"It can't be written to (locked?). "); }
    }
    u8 *t = take(1048576); if (t) {
        for (u64 i = 0; i < 1048576; i++) t[i] = (u8)(i * 7 + i / 256); u64 s = ticks();
        u64 went = write_file((u8 *)"golem\\check", t, 1048576); u64 ms = since(s) + 1; s = ticks();
        u8 *back = read_file((u8 *)"golem\\check"); u64 rs = since(s) + 1;
        if (went && back && file_size == 1048576 && same_bytes(back, t, 1048576)) {
            // (writing includes reading it back once to be sure, so that part is taken off)
            if (ms > rs) ms = ms - rs;
            say_((u8 *)"1 MB came back the same: "); say_number(1048576 / ms); say_((u8 *)" KB a second writing, ");
            say_number(1048576 / rs); say_((u8 *)" reading. ");
        } else { verdict = (u8 *)"look"; say_((u8 *)"What was written didn't come back the same! "); }
        delete((u8 *)"golem\\check"); give(back); give(t);
    }
    u64 good = 0; u64 broken = 0; ear_hush++;              // every program on it: is it whole? (golem/code/programs.c)
    for (u64 i = 0; i < PROGRAMS * 2 + 1; i++) {
        u8 *name = (u8 *)"EFI\\BOOT\\BOOTX64.EFI";
        if (i < PROGRAMS) name = in_folder(program(i), (u8 *)"newest.efi");
        else if (i < PROGRAMS * 2) name = in_folder(program(i - PROGRAMS), (u8 *)"before.efi");
        u8 *p = read_file(name); if (!p) continue;
        if (whole(p, file_size)) good++; else { broken++; say_(name); say_((u8 *)" is damaged! "); }
        give(p);
    }
    ear_hush--;
    if (broken) verdict = (u8 *)"look";
    else { say_((u8 *)"All "); say_number(good); say_((u8 *)" Golem programs on it are whole."); }
    if (on_disk()) health_says(verdict, (u8 *)"Golem's disk"); else health_says(verdict, (u8 *)"Pendrive");
}

// ---- The battery
// (further down: drivers/power/battery.c)
u64 battery_try();
u64 battery_worn();
void battery_words(u8 *to);
u8 *battery_seen();
// health_battery: ask the battery, but only if it answered well once before.
void health_battery()
{
    u8 *part_ = (u8 *)"Battery";
    if (!exists(battery_seen())) {
        say_((u8 *)"It wasn't asked. Type battery once; if that goes well, it's asked here too.");
        health_says((u8 *)"unknown", part_); return;
    }
    battery_try(); u8 *verdict = (u8 *)"fine"; battery_words(h);
    if (starts(h, (u8 *)"Can't tell")) verdict = (u8 *)"unknown"; else if (battery_worn() < 40) verdict = (u8 *)"look";
    health_says(verdict, part_);
}

// ---- The disk inside
// Disks keep a record about themselves (it's called SMART). The firmware can pass on a question to the disk. Three are asked, and
// all three only read:
// who are you (236), what is in your record (176, 208), and what do you think of yourself (176, 218).
u8 name_ata[16] = { 0xf0, 0xe7, 0x3d, 0x1d, 0x07, 0x08, 0x4f, 0x42, 0xaa, 0x69, 0x11, 0xa5, 0x4e, 0x19, 0xa4, 0x6f };
// 4096 bytes: 0 the question, 256 the packet, 512 what the disk says about how it went, 1024 the answer (512 bytes)
u8 *disk_room;
// disk_ask: ask the disk one of these three things, through the firmware. 0 = no answer.
u64 disk_ask(u64 way, u64 port, u64 under_, u64 order_, u64 kind, u64 reads)
{
    u64 a = ((u64)disk_room + 511) / 512 * 512; fill((u8 *)a, 0, 2048); u8 *q = (u8 *)a; q[2] = (u8)order_; q[3] = (u8)kind;
    if (order_ == 176) { q[5] = 0x4f; q[6] = 0xc2; }
    u64 p = a + 256; put64(p, a + 512); put64(p + 8, a); put64(p + 16, 50000000); put64(p + 24, a + 1024);
    if (reads) { q[12] = 1; put32(p + 40, 512); }
    // 2 = nothing comes back, 4 = data comes in; 0xa0 = it's counted in bytes
    u8 *how = (u8 *)p; how[48] = 2; if (reads) { how[48] = 4; how[49] = 0xa0; }
    return ask(way, 8, way, port, under_, p, 0, 0) == 0;
}
// health_disk: the disks inside the PC: ask each one for its own notes about its health (S.M.A.R.T.), and read a piece of it to
// see how fast it is. It only reads.
void health_disk()
{
    u64 count = 0; u64 all = 0; u64 seen = 0; disk_room = take(4096); if (!disk_room) return;
    u64 a = ((u64)disk_room + 511) / 512 * 512; u8 *data_ = (u8 *)(a + 1024);
    if (ask(boot, 312, 2, (u64)name_ata, 0, (u64)&count, (u64)&all, 0)) count = 0;
    for (u64 i = 0; i < count; i++) {
        u64 way = 0; if (ask(boot, 152, get64(all + i * 8), (u64)name_ata, (u64)&way, 0, 0, 0)) continue;
        u8 port_[8]; put64((u64)port_, 0xffff);
        while (ask(way, 16, way, (u64)port_, 0, 0, 0, 0) == 0) {
            u8 under_[8]; put64((u64)under_, 0xffff);
            for (u64 tries = 0; tries < 16 && ask(way, 24, way, get16((u64)port_), (u64)under_, 0, 0, 0) == 0; tries++) {
                u64 p = get16((u64)port_); u64 u = get16((u64)under_);
                if (!disk_ask(way, p, u, 236, 0, 1)) { if (u == 0xffff) break; continue; }
                // (each two letters stand the wrong way round)
                u8 *verdict = (u8 *)"fine"; seen++; u8 name[44]; u64 n = 40;
                for (u64 k = 0; k < 40; k++) name[k] = data_[54 + (k ^ 1)]; while (n > 0 && name[n - 1] == ' ') n--; name[n] = 0;
                for (u64 k = 0; k < n; k++) if (name[k] < 32 || name[k] > 126 || name[k] == '|') name[k] = '?'; say_(name);
                say_((u8 *)". ");
                u64 told = 0; if (disk_ask(way, p, u, 176, 208, 1)) {
                    // 30 numbers of 12 bytes: which one, 2 flags, how good it is now and at its worst (100 = new), and the number
                    // itself
                    // The disk's record has 30 rows. Four of them are worth a sentence.
                    for (u64 k = 0; k < 30; k++) {
                        u64 e = (u64)data_ + 2 + k * 12; u8 *b = (u8 *)e; if (!b[0]) continue;
                        u64 v = get32(e + 5) | get16(e + 9) << 32; told++; u8 r[120]; r[0] = 0; add(r, (u8 *)"raw|disk number ");
                        add_number(r, b[0], 0); add(r, (u8 *)"|now "); add_number(r, b[3], 0); add(r, (u8 *)"|worst ");
                        add_number(r, b[4], 0); add(r, (u8 *)"|"); add_number(r, v, 0); add(r, (u8 *)"\n"); found_put(r);
                        if (b[0] == 9) { say_((u8 *)"It was on for "); say_number(get32(e + 5)); say_((u8 *)" hours. "); }
                        if (b[0] == 5) {
                            u64 z = get32(e + 5);
                            if (z) {
                                say_number(z); say_((u8 *)" bad places were found and replaced by spare ones. ");
                                if (b[3] < 50) verdict = (u8 *)"look";
                            }
                            else say_((u8 *)"It never had to replace a bad place. ");
                        }
                        if (b[0] == 232 && b[3] <= 100) {
                            say_number(b[3]); say_((u8 *)"% of its spare room is left. "); if (b[3] < 20) verdict = (u8 *)"look";
                        }
                        if (b[0] == 194 && b[5] > 0 && b[5] < 100) { say_number(b[5]); say_((u8 *)" C. "); }
                    }
                }
                // Ask it what it thinks of itself: "I'm going to fail" or "I'm fine".
                if (disk_ask(way, p, u, 176, 218, 0)) {
                    u8 *z = (u8 *)(a + 512);
                    if (z[5] == 0xf4 && z[6] == 0x2c) {
                        verdict = (u8 *)"look"; say_((u8 *)"IT SAYS ITSELF THAT IT WILL FAIL SOON: save what is on it!");
                    }
                    else if (z[5] == 0x4f && z[6] == 0xc2) say_((u8 *)"It says itself that it's healthy.");
                    else if (told) say_((u8 *)"It doesn't say what it thinks of itself.");
                    else verdict = (u8 *)"unknown";
                } else if (!told) verdict = (u8 *)"unknown";
                if (same(verdict, (u8 *)"unknown")) say_((u8 *)"It doesn't tell its record.");
                say_((u8 *)" (Only asked, nothing on it was touched.)"); health_says(verdict, (u8 *)"Disk inside");
                if (u == 0xffff) break;
            }
        }
    }
    if (all) give((u8 *)all);
    give(disk_room);
    if (!seen) {
        say_((u8 *)"This PC's firmware doesn't let us ask a disk for its record, or there is none of that kind.");
        health_says((u8 *)"unknown", (u8 *)"Disk inside");
    }
}
