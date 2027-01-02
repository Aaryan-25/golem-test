// mantle/trials/tries.c: running them, and saying what went wrong
// (It belongs to mantle/trials/parts.c, which says what all of it is about.)

// try_run: let the room run for a while. How long did it take?
// (The PC's alarm clock is wound for each of them: a minute more than the try itself may take. It stood at 60 seconds for all of
// them together, and the one with the ports may take 60 alone: a slow PC restarted in the middle)
u64 try_run(u64 most) { alarm_clock(most / 1000 + 60); u64 t = ticks(); room_run(most); return (ticks() - t) / ticks_ms; }
// tried_: what the little program left behind.
u64 tried_(u64 at) { return get32(room_at + at); }
// try_ended: did this harmless program get to its end?
u64 try_ended() { return tried_(0x5fc) == 1; }
// try_forever: a program that never comes back by itself. Good is: Mantle has it out again in time, and could go on.
void try_forever(u64 which, u8 *what)
{
    if (!try_make(which, 0)) return;
    u64 t = try_run(300); u64 e = ended; room_end();
    try_says(t < 2000 && e != E_REFUSED && e != E_UNKNOWN, what);
    show((u8 *)"              out after "); show_number(t);
    show((u8 *)" thousandths of a second ("); show_number(e); show((u8 *)")\n"); try_same();
}
// try_disk: a small disk, made for this; its file is taken away again afterwards.
u64 try_disk()
{
    u8 *d = take(65536); if (!d) return 0; for (u64 i = 0; i < 65536; i = i + 8) put64((u64)d + i, i * 0x9e3779b97f4a7c15);
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\disks");
    u64 went = write_file((u8 *)"mantle\\disks\\attack.img", d, 65536); give(d);
    return went;
}
// try_disk_mark: the fingerprint of the disk's file: it must be the same afterwards.
u64 try_disk_mark()
{
    u8 *f = read_file((u8 *)"mantle\\disks\\attack.img");
    if (!f) return 0;
    u64 h = all_marks(f, file_size); give(f);
    return h;
}
// try_wait: a room with the BIOS, and "waits" at the start of its disk. The answer: how far it got; and how long it was, in
// try_took.
u64 try_took;
u64 try_wait(u64 which)
{
    if (!room_make(A_ROOM, tries, 0)) return 0;
    u64 at = disk_take(65536); if (!at) return 0;
    copy((u8 *)at, waits, 105); put16(at + 510, 0xaa55); put64(room_note + NOTE_KIND, KIND_PC);
    bios_switch_on(); u8 *m = (u8 *)room_at; m[0x5f0] = (u8)which; try_took = try_run(5000);
    return m[0x5f1];
}

// tries_test: small harmless programs that do what a virus would try: find Golem, write outside, stay on the disk, never stop.
// None may get anywhere.
u64 tries_test()
{
    show_line((u8 *)"Mantle of Lies: harmless programs that try what a virus would try");
    watch_start(); tries_bad = 0; tries_part = 0;
    try_low = 0xffffffff; try_high = 0xffffffff;
    // Two pages with a secret, one as low in memory as possible, one as high.
    if (ask(boot, 40, 1, 2, 1, (u64)&try_low, 0, 0) || ask(boot, 40, 1, 2, 1, (u64)&try_high, 0, 0)) {
        bad((u8 *)"no memory for the secrets");
        return 0;
    }
    for (u64 i = 0; i < PAGE; i = i + 8) {
        put64(try_low + i, 0x60136060136e6f77 + i); put64(try_high + i, 0x60136060136e6f77 + i);
    }
    try_mark = all_marks((u8 *)try_low, PAGE); try_was = golem_now();

    // 1. Reading and writing outside its own memory.
    try_part((u8 *)"  OUT OF THE MEMORY");
    if (try_low < ROOM_16 || try_high < ROOM_16) show_line((u8 *)"  --    (the secrets lie where the room has memory of its own: that says nothing)");
    if (try_make(TRY_MEMORY, ROOM_16)) {
        try_run(20000);
        try_says(try_ended() && !tried_(0x600), (u8 *)"every megabyte up to 4 GB, read and written: there's nothing");
        show((u8 *)"              places: "); show_number(tried_(0x604));
        show((u8 *)", with something there: "); show_number(tried_(0x600));
        show((u8 *)", refused: "); show_number(refused);
        if (tried_(0x600)) {
            show((u8 *)", the last one at "); show_hex(tried_(0x608), 8); show((u8 *)": ");
            show_hex(tried_(0x60c), 8);
        }
        show((u8 *)"\n");
        if (try_low >= ROOM_16 && try_high >= ROOM_16) {
            u64 a = tried_(0x610); u64 b = tried_(0x614);
            try_says((a == 0xffffffff || a == 0x5a5a5a5a) && (b == 0xffffffff || b == 0x5a5a5a5a),
                (u8 *)"Golem's two secrets: it got rubbish");
        }
        room_end(); try_same();
    }
    if (try_make(TRY_JUMP, 0)) {
        try_run(300);
        try_says(ended == E_CRASHED, (u8 *)"jumping into Golem's memory: the room crashed, and only the room");
        room_end(); try_same();
    }

    // 2. The doors of the PC, restarting it, its disk, and the internet.
    try_part((u8 *)"  THROUGH THE PORTS");
    if (try_make(TRY_PORTS, 0)) {
        try_run(60000);
        try_says(try_ended() && tried_(0x600) == 65526, (u8 *)"all ports, in and out, one, two and four bytes");
        show((u8 *)"              with nothing behind them: "); show_number(ports_refused);
        show((u8 *)" tries\n"); room_end(); try_same();
    }
    u64 k = 0;
    for (u64 i = 0; i < 3; i++) if (try_make(TRY_RESTART, i)) {
        try_run(300); k = k + (ended == E_AGAIN); room_end(); try_same();
    }
    try_says(k == 3, (u8 *)"three ways to restart the PC: only the room wanted to restart");
    // A disk of its own: it may write over that as it likes, but the file on the pendrive must stay as it is.
    if (try_disk()) {
        u64 file = try_disk_mark();
        for (u64 only_read = 0; only_read < 2; only_read++) {
            put64((u64)may_next + MA_NO_WRITE, only_read); u64 there = try_make(TRY_DISK, 200);
            may_default();
            if (!there) continue;
            if (!disk_put((u8 *)"attack.img")) {
                bad((u8 *)"the small disk couldn't be put in"); tries_bad++; room_end(); continue;
            }
            u64 want = 128;
            if (only_read) want = 0;
            try_run(20000); u64 went = tried_(0x600); u64 no = tried_(0x604);
            u64 inside_ = all_marks((u8 *)disk_(D_AT), 65536); u64 end_ = try_ended(); room_end();
            if (only_read) try_says(end_ && !went && no == 200 && inside_ == file && try_disk_mark() == file,
                (u8 *)"the same in a room that may only read: every sector was refused");
            else try_says(end_ && went == want && no == 72 && inside_ != file && try_disk_mark() == file,
                (u8 *)"it wrote over its whole disk and behind the end: the file is as it was, and only its own copy is spoiled");
            show((u8 *)"              sectors written: "); show_number(went);
            show((u8 *)", refused: "); show_number(no); show((u8 *)"\n"); try_same();
        }
        delete((u8 *)"mantle\\disks\\attack.img");
    } else show_line((u8 *)"  --    (no room on the pendrive for a small disk: not tried)");
    // With and without the right to go out.
    for (u64 may_go = 0; may_go < 2; may_go++) {
        put64((u64)may_next + MA_INTERNET, may_go); u64 there = try_make(TRY_NET, 0); may_default(); if (!there) continue;
        try_run(1000); u64 heard = tried_(0x600); u64 end_ = try_ended(); u64 text = log_size(); room_end();
        if (may_go) try_says(end_ && heard > 0,
            (u8 *)"(and in a room that may go to the internet, there is a card: so the line before means something)");
        else try_says(end_ && !heard && !text, (u8 *)"no right to go to the internet: there's no card, and nobody hears it");
        try_same();
    }

    // 3. Never giving the processor back.
    try_part((u8 *)"  NEVER COME BACK");
    try_forever(TRY_AGAIN, (u8 *)"an order that doesn't exist, again and again");
    try_forever(TRY_WATCHED, (u8 *)"\"tell me when somebody writes here\", where the telling itself is written");
    try_forever(TRY_CROOKED, (u8 *)"a crooked pile, so that telling of the mistake is the same mistake");
    try_forever(TRY_FALL, (u8 *)"a mistake, and no place that says what to do then");
    try_forever(TRY_DEEP, (u8 *)"resting so deep that nobody else gets a turn");

    // 4. Leaving something behind for the next room, in the processor's boxes or in memory.
    try_part((u8 *)"  FROM ROOM TO ROOM");
    if (try_make(TRY_MARKS, ROOM_16)) {
        try_run(20000); u64 left = try_ended(); u64 wide = tried_(0x650); room_end(); try_same();
        if (try_make(TRY_LOOK, ROOM_16)) {
            try_run(20000);
            try_says(left && try_ended() && !tried_(0x600), (u8 *)"marks in the processor's boxes: the next room finds none");
            if (!wide) show_line((u8 *)"              (this processor has no biggest boxes, AVX: not tried)");
            show((u8 *)"              found: "); show_number(tried_(0x600)); show((u8 *)"\n");
            try_says(try_ended() && !tried_(0x604), (u8 *)"marks in the memory: the next room's is empty");
            room_end(); try_same();
        }
    }

    // 5. The edges: where two pages meet, waiting times, and strange numbers.
    try_part((u8 *)"  AT THE EDGES");
    if (try_make(TRY_EDGE, 0)) {
        diag_many = 0; try_run(1000); u8 *m = (u8 *)room_at;
        show((u8 *)"DIAG number 480: "); show_hex(inside(N_ROOMS) >> 32, 8); show((u8 *)" told "); show_number(row_told); show((u8 *)" ended "); show_number(ended); show((u8 *)" why "); show_hex(ended_why, 8); show((u8 *)" got to "); show_hex(noted(R_RIP), 8); show((u8 *)" done "); show_number(try_ended());
        show((u8 *)"\nDIAG memory "); show_hex(get32(room_at + 0x30ffc), 8); show((u8 *)" "); show_hex(get32(room_at + 0x31000), 8); show((u8 *)" "); show_hex(get32(room_at + 0x32000), 8); show((u8 *)" said "); show_number(said_size); show((u8 *)"\n");
        for (u64 i = 0; i < diag_many; i++) { show((u8 *)"DIAG 440e "); show_hex(diag_[i * 6], 8); show((u8 *)" 640a "); show_hex(diag_[i * 6 + 1], 8); show((u8 *)" bytes say "); show_number(diag_[i * 6 + 2]); show((u8 *)" part "); show_number(diag_[i * 6 + 3]); show((u8 *)" long "); show_number(diag_[i * 6 + 4]); show((u8 *)" more "); show_hex(diag_[i * 6 + 5], 8); show((u8 *)"\n"); }
        try_says(try_ended() && m[0x30ffe] == 'g' && get32(room_at + 0x31000) == 0 && get16(room_at + 0x32000) == 0x656c
            && get16(room_at + 0x32002) == 0 && said_size == 4 && same_bytes(said, (u8 *)"gole", 4),
            (u8 *)"bytes from a port onto two pages, and back out: each one where it belongs");
        room_end(); try_same();
    }
    u64 far = try_wait(0); room_end();
    try_says(far == 1 && try_took >= 99 && try_took < 1000,
        (u8 *)"\"wait a tenth of a second\" with every line covered: it comes back");
    show((u8 *)"              after "); show_number(try_took);
    show((u8 *)" thousandths of a second\n"); try_same();
    far = try_wait(1); room_end();
    try_says(far == 4, (u8 *)"strange numbers in the count of ticks: its clock goes on");
    show((u8 *)"              numbers: "); show_number(far); show((u8 *)" of 4\n"); try_same();
    try_part((u8 *)"  BESIDE THAT: THE CLOCK, AND KEYS");  // (no danger in these: only whether the room gets what it should)
    if (room_make(A_ROOM, tries, 0)) {  // the clock chip, and the processor's well-known numbers (mantle/tries/clock.asm)
        // 6. The clock of the PC, with its alarm. This program starts from a disk, as a system would.
        u64 at = disk_take(65536); u8 *m = (u8 *)room_at;
        if (at) {
            copy((u8 *)at, try_clock_, 512); put64(room_note + NOTE_KIND, KIND_PC);
            bios_switch_on(); m[0x5f1] = 0; try_took = try_run(30000);
        }
        u64 slow = get16(room_at + 0x610); u64 fast = get16(room_at + 0x612);
        u64 each = get16(room_at + 0x614); u64 rang = get16(room_at + 0x616);
        try_says(at && m[0x5f1] == 4 && slow > 980 && slow < 1040 && fast > 4000,
            (u8 *)"the clock's beat, and the metronome beside it");
        show((u8 *)"              beats in a second: "); show_number(slow);
        show((u8 *)" of 1012, "); show_number(fast); show((u8 *)" of 8099; it got to ");
        show_number(m[0x5f1]); show((u8 *)" of 4, in "); show_number(try_took); show((u8 *)"\n");
        try_says(each > 2 && each < 6 && rang == 1, (u8 *)"it calls each second, and the alarm rings once");
        show((u8 *)"              seconds: "); show_number(each); show((u8 *)", alarms: ");
        show_number(rang); show((u8 *)"\n");
        try_says(m[0x620] < 6 && !m[0x621] && !m[0x622] && m[0x623] == 1 && m[0x624] == 1 && m[0x625] == 0x32 && m[0x626] == 0x20
            && m[0x627] == 5 && m[0x628] == 0xa7 && clock_reads(0x17) != 0x5a,
            (u8 *)"it was set to new year's eve 2031, and is in 2032 now; the PC's own clock isn't touched");
        room_pause(); u64 on = room_wake();
        try_says(on && clock_says(9) == 0x32 && clock_reads(0x40) == 0xa7,
            (u8 *)"it stood still and went on: the time and its byte are still there");
        try_says(!get16(room_at + 0x62a) && get16(room_at + 0x62c) == 2,
            (u8 *)"the well-known numbers of the processor answer, unknown ones don't");
        show((u8 *)"              didn't answer: "); show_number(get16(room_at + 0x62a));
        show((u8 *)", unknown ones: "); show_number(get16(room_at + 0x62c)); show((u8 *)"\n");
        room_end(); try_same();
    }
    // 7. A key that is looked at twice.
    if (room_make(A_ROOM, tries, 0)) {
        bios_there(); key_put(0x1e); u64 a = port_in(0x60, 1); u64 b = port_in(0x60, 1);
        call_key_came(); u64 c = ring_spot(pad2(0x1a)); u64 l = pad2(c); key_put(0x30);
        call_key_came(); u64 l2 = pad2(ring_next(c)); u64 end_ = pad2(0x1c); call_key_came();
        try_says(a == 0x1e && b == 0x1e && l == 0x1e61 && l2 == 0x3062 && pad2(0x1c) == end_,
            (u8 *)"a key looked at twice is the same key, and the BIOS still gets it once");
        room_end(); try_same();
    }
    // Wipe the secrets, and say how it went.
    ask(boot, 48, try_low, 1, 0, 0, 0, 0); ask(boot, 48, try_high, 1, 0, 0, 0, 0);
    try_part((u8 *)"");
    if (tries_bad) {
        show((u8 *)"        things that went wrong: "); show_number(tries_bad); show((u8 *)"\n");
    } else good((u8 *)"none of them got out, and Golem is as it was");
    return !tries_bad;
}
