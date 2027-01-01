// mantle/bios/disks.c: the BIOS of a room: its disks, and starting from a CD
// (It belongs to mantle/bios/tools.c, which says what all of it is about.)

// CALL 13: THE DISK. The old way counts like the inside of a disk: which ring, which head, which sector. The new way just numbers
// the sectors.
// The drives have numbers: 0 is a floppy, 80 (hex) the first hard disk, 81 the second (a shared folder), and e0 the CD. A CD's
// sectors are four times as big.
// heads: how many heads this disk has, by the old way of counting.   per_ring: how many sectors on one ring.
u64 heads(u64 d) { if (drive_(d, D_FLOPPY)) return 2; return 16; }
// per_ring: how many sectors one ring of this disk has.
u64 per_ring(u64 d)
{
    u64 s = drive_(d, D_SIZE);
    if (!drive_(d, D_FLOPPY)) return 63;
    if (s == 1474560) return 18;
    if (s == 2949120) return 36;
    if (s == 1228800) return 15;
    return 9;
}
// rings: how many rings.
u64 rings(u64 d)
{
    u64 n = drive_(d, D_SIZE) / SECTOR / (heads(d) * per_ring(d));
    if (n > 1024) n = 1024;
    if (!n) n = 1;
    return n;
}
// drive_number: the number of the disk that the room starts from: 0 for a floppy, 128 for a hard disk.
u64 drive_number() { if (disk_(D_FLOPPY)) return 0; return 128; }
// drive_hard: is this one a hard disk?   hard_disks: how many are there?   drive_called: which drive does the program mean with
// this number?
u64 drive_hard(u64 d) { return d < DRIVE_CD && drive_(d, D_AT) && !drive_(d, D_FLOPPY); }
// hard_disks: how many hard disks it has.
u64 hard_disks() { return drive_hard(DRIVE_DISK) + drive_hard(DRIVE_SHARED); }
enum { CD_NUMBER = 0xe0 };
// drive_called: which of our disks is meant by this number?
u64 drive_called(u64 n)
{
    if (n == 0 && disk_(D_AT) && disk_(D_FLOPPY)) return DRIVE_DISK;
    if (n == CD_NUMBER && drive_(DRIVE_CD, D_AT)) return DRIVE_CD;
    if (n == 128 && drive_hard(DRIVE_DISK)) return DRIVE_DISK;
    if (n == 128 + drive_hard(DRIVE_DISK) && drive_hard(DRIVE_SHARED)) return DRIVE_SHARED;
    return NO_DRIVE;
}
// disk_moves: sectors between the disk and the room's memory. 0 = there are no such sectors, or no such memory.   how: 2 read, 3
// write, 4 only look if it could be read
u64 disk_moves(u64 d, u64 how, u64 first, u64 n, u64 to)
{
    u64 one = drive_one(d); if (!drive_there(d, first, n) || (how == 3 && may_not_write())) return 0;
    if (how == 4) return 1;
    for (u64 i = 0; i < n; i++) {
        u8 s[2048]; u64 done = 0; if (how == 2 && !drive_out(d, (first + i) * one, s, one)) return 0;
        while (done < one) {                               // (a sector may lie across two pages, and those may be anywhere)
            u64 x = (to + i * one + done) & 0xffffffff; u64 piece = PAGE - x % PAGE; if (piece > one - done) piece = one - done;
            u64 p = room_place(x); if (p == nowhere() || p + piece > room_size) return 0;
            if (how == 2) copy((u8 *)ram(p), s + done, piece); else copy(s + done, (u8 *)ram(p), piece);
            done = done + piece;
        }
        if (how == 3 && !drive_in(d, (first + i) * one, s, one)) return 0;
    }
    return 1;
}
// 0 = good, 1 = no such call, 4 = no such sector
// disk_answers: the call is done: 0 = good, 1 = no such call, 4 = no such sector.
void disk_answers(u64 why) { ah_put(why); pad_put1(0x74, why); went_wrong(why != 0); }
// cd_start_look: does this CD say how it's started? (The rule for that is called El Torito.) Sector 17 says where a list lies;
// its first line proves that it is one, the second says: how, to which place in the memory, how much, and from which sector. How:
// 0 = just load it. 1, 2, 3 = the old way: there's a picture of a floppy on the CD, and the BIOS pretends that this floppy is in
// the PC. (4, a picture of a hard disk, hardly ever came up. It isn't here.)
u64 cd_first, cd_many, cd_to, cd_how;
// cd_start_list: where the list of what can be started lies on this CD. 0 = nothing on it starts.
u64 cd_start_list()                                        // 0 = nothing on this CD starts
{
    if (!drive_there(DRIVE_CD, 17, 1)) return 0;
    u8 s[2048];
    if (!drive_out(DRIVE_CD, 17 * CD_SECTOR, s, CD_SECTOR) || s[0] || !same_bytes(s + 1, (u8 *)"CD001", 5)
        || !same_bytes(s + 7, (u8 *)"EL TORITO SPECIFICATION", 23)) return 0;
    u64 list = get32((u64)s + 71); if (!drive_there(DRIVE_CD, list, 1)) return 0;
    if (!drive_out(DRIVE_CD, list * CD_SECTOR, s, CD_SECTOR) || s[0] != 1 || s[30] != 0x55 || s[31] != 0xaa
        || s[32] != 0x88) return 0;
    cd_how = s[33] & 15;    cd_to = get16((u64)s + 34); if (!cd_to) cd_to = 0x7c0;
    cd_many = get16((u64)s + 38); cd_first = get32((u64)s + 40); if (!cd_many) cd_many = 4;      // (counted in pieces of 512)
    if (cd_many > 1024) cd_many = 1024;
    return 1;
}
// cd_start_look: can the CD be started, and does its start fit where it wants to go?
u64 cd_start_look()
{
    return cd_start_list() && !cd_how && drive_there(DRIVE_CD, cd_first, (cd_many + 3) / 4) && cd_to * 16 >= 0x500
        && cd_to * 16 + cd_many * 512 <= 0x9fc00;
}
// cd_floppy: the old way: the floppy's picture becomes the room's floppy. (A copy: what's written on it stays in the room.) 0 =
// it isn't that kind of CD, or the place is taken.
u64 cd_floppy()
{
    if (disk_(D_AT) || !cd_start_list() || !cd_how || cd_how > 3 || !drive_there(DRIVE_CD, cd_first, 1)) return 0;
    u64 size = 1474560; if (cd_how == 1) size = 1228800; if (cd_how == 3) size = 2949120;
    u64 at = drive_take(DRIVE_DISK, size, IS_FLOPPY); if (!at) return 0;
    u64 is = drive_(DRIVE_CD, D_SIZE) - cd_first * CD_SECTOR; if (is > size) is = size;
    return drive_out(DRIVE_CD, cd_first * CD_SECTOR, (u8 *)at, is);
}
// call_cd: the calls for the CD. All in the new way, with 2048 bytes for a sector.
void disk_answers(u64 why);
void call_cd()
{
    u64 what = ah(); u64 p = place_in(SEG_DS, low(B_SI));
    if (what == 0x41 && low(B_BX) == 0x55aa) { low_put(B_BX, 0xaa55); low_put(B_CX, 5); ah_put(0x21); went_wrong(0); return; }
    if (what == 0x42 || what == 0x44) {
        if (peek1(p) < 16) { disk_answers(1); return; }
        u64 n = peek2(p + 2); u64 to = peek2(p + 6) * 16 + peek2(p + 4);
        if (peek4(p + 4) == 0xffffffff && peek1(p) >= 24) to = peek4(p + 16);
        if (disk_moves(DRIVE_CD, what - 0x40, peek4(p + 8) | peek4(p + 12) << 32, n, to)) disk_answers(0);
        else {
            poke2(p + 2, 0); disk_answers(4);
        }
        return;
    }
    if (what == 0x48) {
        if (peek2(p) < 26) { disk_answers(1); return; }
        poke2(p, 26); poke2(p + 2, 0x64); poke4(p + 4, 0xffffffff); poke4(p + 8, 0xffffffff);
        poke4(p + 12, 0xffffffff); poke4(p + 16, drive_(DRIVE_CD, D_SIZE) / CD_SECTOR);
        poke4(p + 20, 0); poke2(p + 24, CD_SECTOR); disk_answers(0);
        return;
    }
    if (what == 0x4b && al() < 2) {                        // "how was I started?"
        if (!cd_start_look()) { disk_answers(1); return; }
        poke1(p, 19); poke1(p + 1, 0); poke1(p + 2, CD_NUMBER); poke1(p + 3, 0);
        poke4(p + 4, cd_first); poke2(p + 8, 0); poke2(p + 10, 0); poke2(p + 12, cd_to);
        poke2(p + 14, cd_many); poke1(p + 16, 0); poke1(p + 17, 0); poke1(p + 18, 0);
        disk_answers(0);
        return;
    }
    if (what == 0x15) { ah_put(2); went_wrong(0); return; }
    if (what == 3 || what == 0x43) { disk_answers(3); return; }      // (nobody writes on a CD)
    if (what == 0 || what == 13 || what == 16 || what == 17 || what == 0x45 || what == 0x47) { disk_answers(0); return; }
    disk_answers(1);
}
// call_disk: call 0x13: read, write and ask about disks.
void call_disk()
{
    u64 what = ah(); u64 drive = low(B_DX) & 255; u64 cx = low(B_CX);
    if (what == 1) { u64 last = pad1(0x74); al_put(last); ah_put(last); went_wrong(0); return; }
    u64 d = drive_called(drive); if (d == DRIVE_CD) { call_cd(); return; }
    if (d == NO_DRIVE) {           // a disk that isn't there
        if (what == 8 && drive < 128) { low_put(B_CX, 0); low_put(B_DX, 0); low_put(B_BX, 0); disk_answers(0); return; }
        if (what == 0) { disk_answers(0); return; }
        if (what == 0x15) { ah_put(0); went_wrong(0); return; }
        disk_answers(1); return;
    }
    if (what == 2 || what == 3 || what == 4) {
        u64 s = cx & 63; u64 ring = cx >> 8 | (cx & 0xc0) << 2; u64 head = low(B_DX) >> 8;
        u64 fine = s && s <= per_ring(d) && head < heads(d);
        if (fine) fine = disk_moves(d, what, (ring * heads(d) + head) * per_ring(d) + s - 1, al(), place_in(SEG_ES, low(B_BX)));
        if (fine) disk_answers(0); else { al_put(0); disk_answers(4); }
        return;
    }
    if (what == 8) {
        u64 last = rings(d) - 1; u64 many = 1;
        if (drive_hard(d)) many = hard_disks();
        al_put(0); low_put(B_CX, (last & 255) << 8 | (last >> 8 & 3) << 6 | per_ring(d));
        low_put(B_DX, (heads(d) - 1) << 8 | many);
        if (drive_(d, D_FLOPPY)) low_put(B_BX, 4);
        disk_answers(0); return;
    }
    if (what == 0x15) {
        if (drive_(d, D_FLOPPY)) ah_put(1); else {
            u64 n = drive_(d, D_SIZE) / SECTOR; ah_put(3); low_put(B_CX, n >> 16); low_put(B_DX, n);
        }
        went_wrong(0);
        return;
    }
    if (!drive_(d, D_FLOPPY)) {                            // the new way
        u64 p = place_in(SEG_DS, low(B_SI));
        // "do you know the new way?" Yes
        if (what == 0x41 && low(B_BX) == 0x55aa) { low_put(B_BX, 0xaa55); low_put(B_CX, 1); ah_put(0x21); went_wrong(0); return; }
        if (what >= 0x42 && what <= 0x44) {
            if (peek1(p) < 16) { disk_answers(1); return; }
            u64 n = peek2(p + 2); u64 to = peek2(p + 6) * 16 + peek2(p + 4);
            if (peek4(p + 4) == 0xffffffff && peek1(p) >= 24) to = peek4(p + 16);
            if (disk_moves(d, what - 0x40, peek4(p + 8) | peek4(p + 12) << 32, n, to)) disk_answers(0);
            else {
                poke2(p + 2, 0); disk_answers(4);
            }
            return;
        }
        if (what == 0x48) {
            if (peek2(p) < 26) { disk_answers(1); return; }
            poke2(p, 26); poke2(p + 2, 2); poke4(p + 4, rings(d)); poke4(p + 8, heads(d));
            poke4(p + 12, per_ring(d)); poke4(p + 16, drive_(d, D_SIZE) / SECTOR); poke4(p + 20, 0);
            poke2(p + 24, SECTOR);
            disk_answers(0); return;
        }
    }
    // (things only a real disk needs)
    if (what == 0 || what == 5 || what == 9 || what == 12 || what == 13 || what == 16 || what == 17 || what == 20
        || what == 0x47) {
        disk_answers(0);
        return;
    }
    disk_answers(1);
}
