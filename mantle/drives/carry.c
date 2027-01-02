// mantle/drives/carry.c: the room's disk chip: carrying what was read and written
// (It belongs to mantle/drives/ide.c, which says what all of it is about.)

// cd_end: a packet is done. Door 2 says 3 then: "this is no data, I'm finished".   cd_fill: the next piece of what the CD has to
// give. Doors 4 and 5 say how many bytes.
void cd_end(u64 c) { ide_put(c, I_COUNT, 3); ide_done(c); }
// cd_wrong: the CD couldn't do it. It's asked for the reason afterwards.
void cd_wrong(u64 c, u64 kind, u64 more)
{
    ide_put(c, I_SENSE, kind << 8 | more); ide_put(c, I_COUNT, 3);
    ide_wrong(c, kind << 4 | WRONG_ORDER);
}
void quick_moves(u64 c);                                   // further down
void cd_fill(u64 c)
{
    u64 n = ide(c, I_LEFT); if (!n) { cd_end(c); return; }
    // (all at once, as soon as "go" is said)
    if (ide(c, I_QUICK)) { ide_put(c, I_DOES, QUICK_READ); ide_put(c, I_STATUS, S_BYTES); quick_moves(c); return; }
    u64 most = ide(c, I_LIMIT) & 0xfffe; if (!most || most > I_BOX_SIZE) most = I_BOX_SIZE;
    if (most >= CD_SECTOR) most = most / CD_SECTOR * CD_SECTOR;
    if (n > most) n = most;
    u64 first = ide(c, I_FIRST); fill(ide_box(c), 0, n + 2);
    if (!ide(c, I_FROM)) {
        if (ide_now(c) != DRIVE_CD || !drive_there(DRIVE_CD, first / CD_SECTOR,
            (first % CD_SECTOR + n + CD_SECTOR - 1) / CD_SECTOR)) {
            cd_wrong(c, 5, 0x21);
            return;
        }
        if (!drive_out(DRIVE_CD, first, ide_box(c), n)) {
            cd_wrong(c, 3, 0x11);
            return;
        }
    }
    else { if (first + n > 4096) { cd_wrong(c, 5, 0x24); return; } copy(ide_box(c), ide_answer(c) + first, n); }
    ide_put(c, I_FIRST, first + n); ide_put(c, I_LEFT, ide(c, I_LEFT) - n); ide_put(c, I_AT, 0); ide_put(c, I_END, n);
    ide_put(c, I_MID, n & 255); ide_put(c, I_HIGH, n >> 8); ide_put(c, I_COUNT, 2);
    ide_put(c, I_DOES, GIVES_PACKET); ide_put(c, I_STATUS, S_BYTES); ide_line(c);
}
void cd_packet(u64 c);                                     // further down
// ide_through: n bytes went through door 0 (or are asked for): between the box and "p". Never more than the box holds. The
// answer: how many really.
// ide_ready: how many bytes may go through door 0 now? giving: 1 = the room wants to read, 0 = it wants to write.
u64 ide_ready(u64 c, u64 giving)
{
    u64 does = ide(c, I_DOES);
    u64 gives = does == GIVES_BOX || does == GIVES_DISK || does == GIVES_PACKET;
    if (!does || does >= QUICK_READ || gives != giving || ide(c, I_AT) >= ide(c, I_END) || ide(c, I_END) > I_BOX_SIZE) return 0;
    return (ide(c, I_END) - ide(c, I_AT) + 1) / 2 * 2;
}
// ide_through: data goes through the box, in either direction.
u64 ide_through(u64 c, u8 *p, u64 n, u64 giving)
{
    u64 ready = ide_ready(c, giving); if (n > ready) n = ready;
    if (!n) return 0;
    u64 at = ide(c, I_AT); if (giving) copy(p, ide_box(c) + at, n); else copy(ide_box(c) + at, p, n);
    at = at + n; ide_put(c, I_AT, at); if (at < ide(c, I_END)) return n;
    u64 does = ide(c, I_DOES); ide_put(c, I_DOES, DOES_NOTHING); ide_put(c, I_STATUS, S_FINE);  // the box is through. What now?
    if (does == GIVES_DISK) { if (ide(c, I_LEFT)) ide_fill(c); else ide_put(c, I_COUNT, 0); }
    if (does == TAKES_DISK) ide_store(c);
    if (does == GIVES_PACKET) cd_fill(c);
    if (does == TAKES_PACKET) cd_packet(c);
    return n;
}
// ide_many: "take all of this to door 0" (or fetch it), many bytes with one order. Going there one by one would stop the room 256
// times for each sector. So a whole piece at once, up to the end of a page of the room's memory; for the rest the order comes
// again by itself. 0 = nothing for me (then mantle/making/room.c does it the slow way). Where the row lies was worked out before:
// mantle/chips/row.c.
u64 room_place(u64 x); void step_over();                   // further down: mantle/making/room.c
u64 ide_many(u64 port, u64 bytes, u64 more)
{
    if ((port != 0x1f0 && port != 0x170) || !(more >> 5 & 1) || noted(R_FLAGS) >> 10 & 1 || !ide_has(port)) return 0;
    u64 c = ide_cable(port); u64 in_ = more >> 3 & 1; u64 mask = row_mask;
    u64 many = get64(boxes + 8) & mask; u64 p = room_place(row_from);
    u64 n = ide_ready(c, in_);
    if (!many || p >= room_size) return 0;
    if (n > PAGE - p % PAGE) n = PAGE - p % PAGE;
    if (n > row_fits) n = row_fits;
    if (many < n / bytes) n = many * bytes;
    n = n / bytes * bytes; if (!n || p + n > room_size) return 0;
    u64 went = ide_through(c, (u8 *)ram(p), n, in_); if (went != n) return 0;
    u64 box = boxes + 48 + in_ * 8; u64 is = get64(box); put64(box, (is & (mask ^ 0xffffffffffffffff)) | ((is + n) & mask));
    many = many - n / bytes; put64(boxes + 8, (get64(boxes + 8) & (mask ^ 0xffffffffffffffff)) | many); if (!many) step_over();
    return 1;
}

// THE QUICK WAY.
// The list: 8 bytes for each piece: the place, how many bytes (0 = 65536), and in the last one the highest bit is on. It has at
// most 8192 lines, so this comes to an end whatever the room writes there.
//
// NEVER TOO LONG IN ONE GO. 8192 lines of 65536 bytes are 512 MB, and from a CD on a slow pendrive that takes many seconds. In
// that time no key would get through, not even Esc. So after a hundredth of a second the chip lets go. It notes how far it came,
// the room runs on, the keys get their turn, and ide_beat carries on. The room sees what it would see on a real PC: the chip is
// at work. Most wishes are small, and are done in one go as ever.
// Each time it goes on, everything is looked at anew, as if it had never been looked at: the room may have changed its list
// meanwhile, and the notes may come from a save that somebody wrote by hand.
enum { QUICK_TURN = 10 };                                  // thousandths of a second
// quick_stops: the room broke it off in the middle (or the chip is done): nothing of it is remembered.
void quick_stops(u64 c) { for (u64 at = I_FLIES; at <= I_MOVED; at = at + 8) ide_put(c, at, 0); }
// quick_flies: is one of the two cables in the middle of something? Then the room is asked more often (mantle/making/run.c).
u64 quick_flies() { return ide(0, I_FLIES) || ide(1, I_FLIES); }
// quick_moves: everything is said: the order, the list, and "go". So do it, or the next part of it.
void quick_moves(u64 c)
{
    // (not everything is said yet. The last one: may the chip reach into the memory at all?)
    // (a save written by hand can say that it's doing something that doesn't exist: neither reading nor writing. Then the
    // question whether the room may write would never be asked)
    u64 does = ide(c, I_DOES); if (does != QUICK_READ && does != QUICK_WRITE) return;
    if (!(ide(c, I_GO) & 1) || !(pci_byte(2, 4) & 4)) return;
    u64 until = ticks() + QUICK_TURN * ticks_ms; u64 rests = 0;
    u64 d = ide_now(c); u64 first = ide(c, I_FIRST); u64 n = ide(c, I_LEFT);
    if (!ide(c, I_FLIES)) { u64 k_ = 0; if (d == DRIVE_CD) k_ = 12; else if (does == QUICK_WRITE) k_ = 2; cnt_[k_]++; cnt_[k_ + 1] += n; quick_stops(c); ide_put(c, I_NEXT, ide(c, I_LIST)); }
    u64 at = ide(c, I_NEXT); u64 lines = ide(c, I_LINES); u64 part = ide(c, I_PART); u64 moved = ide(c, I_MOVED);
    u64 fine = d != NO_DRIVE && d != DRIVE_CD && drive_there(d, first, n) && (ide(c, I_GO) >> 3 & 1) == (does == QUICK_READ)
        && !(does == QUICK_WRITE && may_not_write());
    u64 left = n * SECTOR; u64 disk = first * SECTOR; u64 answer_ = 0;
    if (d == DRIVE_CD) {
        // here both numbers are bytes: from the CD, or from an answer. (They may come from a save that somebody wrote by hand)
        u64 end = drive_(d, D_SIZE); answer_ = ide(c, I_FROM); if (answer_) end = 4096; left = n; disk = first;
        fine = does == QUICK_READ && ide(c, I_GO) >> 3 & 1 && n <= end && first <= end - n;
    }
    if (moved > left) fine = 0;
    left = left - moved; disk = disk + moved;
    while (fine && left && lines < 8192 && !rests) {
        // (a line may begin 4 bytes before the end of a piece of the room's memory. Its second half is on the next piece then,
        // and what lies right behind this one isn't the room's)
        u8 line[8]; if (!ram_out(at, line, 8)) { fine = 0; break; }
        u64 l = get64((u64)line); u64 p = l & 0xfffffffe; u64 k = l >> 32 & 0xfffe; if (!k) k = 65536;
        // (what of this line is done already)
        if (part >= k) { fine = 0; break; }
        p = p + part; k = k - part; u64 whole = 1;
        if (k > left) k = left;
        if (p >= room_size || k > room_size - p) { fine = 0; break; }
        while (fine && k) {  // (one piece of the list may lie across two pieces of the room's memory)
            u64 one = ram_run(p); if (one > k) one = k;
            if (answer_) copy((u8 *)ram(p), ide_answer(c) + disk, one);
            else if (does == QUICK_READ) fine = drive_out(d, disk, (u8 *)ram(p), one);
            else fine = drive_in(d, disk, (u8 *)ram(p), one);
            if (!fine) break;
            disk = disk + one; left = left - one; moved = moved + one; part = part + one; p = p + one; k = k - one;
            if (left && is_over(ticks(), until)) { rests = 1; if (k) whole = 0; break; }
        }
        if (!fine || !whole) break;
        at = at + 8; lines++; part = 0;
        if (l >> 63) { rests = 0; break; }                 // (the last line. If something is left now, the list was too short)
    }
    if (fine && left && rests) {
        ide_put(c, I_FLIES, 1); ide_put(c, I_NEXT, at); ide_put(c, I_LINES, lines); ide_put(c, I_PART, part);
        ide_put(c, I_MOVED, moved);
        return;
    }
    quick_stops(c);
    if (left) fine = 0;
    ide_put(c, I_STANDS, (ide(c, I_STANDS) & 0x60) | 4 | (fine ^ 1) << 1);
    if (d == DRIVE_CD) { ide_put(c, I_LEFT, 0); if (fine) cd_end(c); else cd_wrong(c, 4, 0); return; }
    if (fine) {
        ide_put(c, I_FIRST, first + n); ide_put(c, I_LEFT, 0); ide_put(c, I_COUNT, 0); ide_done(c);
    } else ide_wrong(c, WRONG_ORDER);
}
// quick_beat: from time to time: carry on with what isn't done yet.
void quick_beat() { for (u64 c = 0; c < 2; c++) if (ide(c, I_FLIES)) quick_moves(c); }
// quick_says: the room reads from the part that brings data into its memory by itself (DMA).
u64 quick_says(u64 c, u64 door)
{
    if (door == 0) return ide(c, I_GO);
    if (door == 2) return ide(c, I_STANDS) | (ide(c, I_DOES) >= QUICK_READ && ide(c, I_GO) & 1);
    if (door > 3) return ide(c, I_LIST) >> (door - 4) * 8 & 255; return 0;
}
// quick_told: the room writes to it.
void quick_told(u64 c, u64 door, u64 v)
{
    if (door == 0) {
        // (in the middle of it "go" can only be taken back. Then the order is broken off: what was carried stays, and the drive
        // says that it went wrong. Saying "go" once more changes nothing: ide_beat carries on anyway)
        if (ide(c, I_FLIES)) {
            if (v & 1) return;
            quick_stops(c); ide_put(c, I_DOES, DOES_NOTHING); ide_put(c, I_STATUS, S_WRONG);
            ide_put(c, I_ERROR, WRONG_ORDER);
        }
        ide_put(c, I_GO, v & 9); quick_moves(c);
    }
    // (a 1 means: "I know, forget it")
    if (door == 2) { u64 is = ide(c, I_STANDS); ide_put(c, I_STANDS, (v & 0x60) | (is & 6 & (v ^ 0xff))); }
    if (door > 3) {
        u64 up = (door - 4) * 8;
        ide_put(c, I_LIST, ((ide(c, I_LIST) & (0xffffffff ^ (u64)255 << up)) | v << up) & 0xfffffffc);
    }
}
