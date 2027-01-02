// mantle/drives/cd.c: the room's CD drive, and the doors of both
// (It belongs to mantle/drives/ide.c, which says what all of it is about.)

// THE CD'S PACKETS. In them, numbers have their big end first.
// cd_big: a number of n bytes with its big end first.   cd_big_put: write one.
u64 cd_big(u8 *p) { return (u64)p[0] << 24 | (u64)p[1] << 16 | (u64)p[2] << 8 | p[3]; }
// cd_big_put: four bytes, big end first.
void cd_big_put(u8 *p, u64 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
// cd_says: the answer is ready: n bytes, but no more than asked for
void cd_says(u64 c, u64 n, u64 most)
{
    if (n > most) n = most;
    ide_put(c, I_FROM, 1); ide_put(c, I_FIRST, 0); ide_put(c, I_LEFT, n); cd_fill(c);
}
// cd_place: a place on a CD can also be said in minutes, seconds and 75ths of a second, as on a music CD. It begins two seconds
// in.
void cd_place(u8 *p, u64 n, u64 as_time)
{
    if (!as_time) {
        cd_big_put(p, n);
        return;
    }
    n = n + 150; p[0] = 0; p[1] = (u8)(n / 4500); p[2] = (u8)(n / 75 % 60); p[3] = (u8)(n % 75);
}
// cd_packet: an order to the CD: that is 12 bytes long.
void cd_packet(u64 c)
{
    u8 p[16]; copy(p, ide_box(c), 12); u8 *a = ide_answer(c); fill(a, 0, 512);
    u64 all = drive_(DRIVE_CD, D_SIZE) / CD_SECTOR; u64 what = p[0];
    u64 last_wrong = ide(c, I_SENSE);
    if (what != 3) ide_put(c, I_SENSE, 0);
    // (a CD that was changed: said once, with the first order that needs one. No CD in it: said each time)
    u64 needs = what == 0 || what == 0x1b || what == 0x2b || what == 0x25 || what == 0x28 || what == 0xa8 || what == 0x43;
    if (needs && ide(1, I_CHANGED)) { ide_put(1, I_CHANGED, 0); cd_wrong(c, 6, 0x28); return; }
    if (needs && !drive_(DRIVE_CD, D_AT)) { cd_wrong(c, 2, 0x3a); return; }
    // "are you there?", turn, lock the door, move the arm
    if (what == 0 || what == 0x1b || what == 0x1e || what == 0x2b) { cd_end(c); return; }
    // "what went wrong?"
    if (what == 3) {
        a[0] = 0x70; a[2] = (u8)(last_wrong >> 8); a[7] = 10; a[12] = (u8)last_wrong;
        ide_put(c, I_SENSE, 0); cd_says(c, 18, p[4]);
        return;
    }
    if (what == 0x12) {
        if (p[1] & 1) {
            cd_wrong(c, 5, 0x24);
            return;
        }
        a[0] = 5; a[1] = 0x80; a[3] = 0x21; a[4] = 31;
        copy(a + 8, (u8 *)"GENERIC CD-ROM 48X      1.05", 28);
        cd_says(c, 36, p[4] | (u64)p[3] << 8);
        return;
    }
    if (what == 0x25) { cd_big_put(a, all - 1); cd_big_put(a + 4, CD_SECTOR); cd_says(c, 8, 8); return; }      // how big?
    if (what == 0x28 || what == 0xa8) {                    // read. How many, and from where
        u64 first = cd_big(p + 2); u64 n = (u64)p[7] << 8 | p[8]; if (what == 0xa8) n = cd_big(p + 6);
        if (!n) { cd_end(c); return; }
        if (!drive_there(DRIVE_CD, first, n)) { cd_wrong(c, 5, 0x21); return; }
        ide_put(c, I_FROM, 0); ide_put(c, I_FIRST, first * CD_SECTOR); ide_put(c, I_LEFT, n * CD_SECTOR); cd_fill(c); return;
    }
    if (what == 0x43) {                                    // what's on it? One piece of data, from the beginning to the end
        u64 how = p[2] & 15;
        if (!how) how = p[9] >> 6;
        u64 most = (u64)p[7] << 8 | p[8]; u64 time_ = p[1] >> 1 & 1; a[2] = 1; a[3] = 1;
        a[5] = 0x14; a[6] = 1;
        if (how == 1) { a[1] = 10; cd_place(a + 8, 0, time_); cd_says(c, 12, most); return; }
        if (how || (p[6] > 1 && p[6] != 0xaa)) { cd_wrong(c, 5, 0x24); return; }
        u64 i = 4;
        if (p[6] < 2) {
            cd_place(a + 8, 0, time_); i = 12;
        }
        a[i] = 0; a[i + 1] = 0x14; a[i + 2] = 0xaa; a[i + 3] = 0; cd_place(a + i + 4, all, time_);
        a[1] = (u8)(i + 6); cd_says(c, i + 8, most);
        return;
    }
    if (what == 0x5a || what == 0x1a) {                    // its settings: how it handles mistakes (1), and what it can do (2a)
        u64 page = p[2] & 63; u64 i = 8; u64 most = (u64)p[7] << 8 | p[8]; if (what == 0x1a) { i = 4; most = p[4]; } u64 from = i;
        if (page == 1 || page == 63) { a[i] = 1; a[i + 1] = 6; a[i + 3] = 5; i = i + 8; }
        if (page == 0x2a || page == 63) {
            a[i] = 0x2a; a[i + 1] = 18; a[i + 2] = 3; a[i + 4] = 0x70; a[i + 6] = 0x29;
            a[i + 8] = 0x21; a[i + 9] = 0; a[i + 12] = 1; a[i + 14] = 0x21; i = i + 20;
        }
        if (i == from) { cd_wrong(c, 5, 0x24); return; }
        if (what == 0x1a) { a[0] = (u8)(i - 1); a[1] = 1; } else { a[1] = (u8)(i - 2); a[2] = 1; }
        cd_says(c, i, most); return;
    }
    cd_wrong(c, 5, 0x20);                                  // "I don't know that order"
}

// THE DOORS.
// ide_read_door: the room reads one of the doors.   ide_write_door: it writes to one.
u64 ide_read_door(u64 c, u64 door)
{
    // (as long as the system holds the restart button, it's busy)
    ide_settle(c); u64 s = ide(c, I_STATUS); if (ide(c, I_CONTROL) & 4) s = 128;
    if (ide_now(c) == NO_DRIVE) { if (door == 6) return ide(c, I_DRIVE) | 0xa0; return 0; }  // nobody at this end of the cable
    if (door == 7) { ide_put(c, I_WAITS, 0); return s; }   // (looking here lets go of the line. Door 8 is the same, without that)
    if (door == 8) return s;
    if (door == 1) return ide(c, I_ERROR);
    if (door == 6) return ide(c, I_DRIVE) | 0xa0;
    u64 v = ide(c, I_FEATURE + (door - 1) * 8); if (ide(c, I_CONTROL) & 128) v = v >> 8;
    return v & 255;
}
// ide_write_door: the room writes to one of the doors.
void ide_write_door(u64 c, u64 door, u64 v)
{
    if (door == 8) {  // 4 = the restart button, 2 = don't pull the line, 128 = show me the older half of the doors
        u64 was = ide(c, I_CONTROL); ide_put(c, I_CONTROL, v & 0x86);
        if (v & 4) { quick_stops(c); ide_put(c, I_DOES, DOES_NOTHING); ide_put(c, I_WAITS, 0); }
        if (was & 4 && !(v & 4)) { ide_put(c, I_NEW, 2); ide_put(c, I_DRIVE, 0); ide_put(c, I_SENSE, 0); }
        if (was & 2 && !(v & 2) && ide(c, I_WAITS)) pull(14 + c);
        return;
    }
    if (ide(c, I_CONTROL) & 4) return;
    // (in the middle of the quick way a real drive doesn't listen either. Or the room could choose the other drive meanwhile, and
    // the rest would come from there. Only "begin anew, just you" (8) gets through to a CD)
    if (ide(c, I_FLIES)) {
        if (door != 7 || v != 8 || ide_now(c) != DRIVE_CD) return;
        quick_stops(c);
    }
    ide_put(c, I_CONTROL, ide(c, I_CONTROL) & 0x7f);
    if (door == 6) { ide_put(c, I_DRIVE, v); return; }
    if (door == 7) { ide_order(c, v); return; }
    ide_settle(c); ide_put(c, I_NEW, 0);
    u64 at = I_FEATURE + (door - 1) * 8; ide_put(c, at, (ide(c, at) & 255) << 8 | v);  // each door remembers the byte before, too
}
// ide_in: the room reads from a door.
u64 ide_in(u64 port, u64 bytes)
{
    u64 quick = quick_door(port);
    if (quick < 16) {
        u64 r = 0;
        for (u64 i = 0; i < bytes && quick + i < 16; i++) r = r | quick_says((quick + i) >> 3, (quick + i) & 7) << i * 8;
        return r;
    }
    u64 c = ide_cable(port); u64 door = ide_door(port); u64 v = 0;
    if (door == 0) { u8 b[8]; fill(b, 0, 8); if (!ide_through(c, b, bytes, 1)) return 0xffffffff; return get32((u64)b); }
    for (u64 i = 0; i < bytes; i++) {
        u64 one = 255;
        if (door == 8) {
            if (!i) one = ide_read_door(c, 8);
        } else if (door + i < 8) one = ide_read_door(c, door + i);
        v = v | one << i * 8;
    }
    return v;
}
// ide_out: the room writes to one.
void ide_out(u64 port, u64 value, u64 bytes)
{
    u64 quick = quick_door(port);
    if (quick < 16) {
        for (u64 i = 0; i < bytes && quick + i < 16; i++) quick_told((quick + i) >> 3, (quick + i) & 7, value >> i * 8 & 255);
        return;
    }
    u64 c = ide_cable(port); u64 door = ide_door(port);
    if (door == 0) {
        u8 b[8]; put64((u64)b, value); ide_through(c, b, bytes, 0);
        return;
    }
    if (door == 8) { ide_write_door(c, 8, value & 255); return; }
    for (u64 i = 0; i < bytes && door + i < 8; i++) ide_write_door(c, door + i, value >> i * 8 & 255);
}
// ide_outside: the room reached for a place outside its memory. (This chip has none there.)
u64 ide_outside(u64 place_, u64 how) { (void)place_; (void)how; return 0; }
// ide_start: a new room, or it's switched on again: as after switching on. (16 sectors at a time for the "many" orders: every
// BIOS sets that, and Linux only looks at it. Without it, one interrupt for each sector)
void ide_start()
{
    fill((u8 *)extra(X_IDE), 0, 2 * I_SIZE); ide_put(0, I_NEW, 1); ide_put(1, I_NEW, 1);
    ide_put(0, I_MANY, 16); ide_put(0, I_MANY + 8, 16);
    if (may_shared() || drive_(DRIVE_CD, D_AT)) ide_put(1, I_THERE, 1);
}
// ide_wake: a room goes on. Nothing to do: everything lies in the extra memory, and came along.
void ide_wake() { }
// ide_beat: from time to time: a long wish goes on (mantle/drives/carry.c).
void ide_beat() { quick_beat(); }
