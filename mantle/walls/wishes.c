// mantle/walls/wishes.c: attacking the walls: every wish a room can have, and broken saves
// (It belongs to mantle/walls/tricks.c, which says what all of it is about.)

// ATTACK BIOS: a room of the kind with a BIOS, on a disk full of rubbish. Its program only calls the BIOS, again and again: every
// call there is, with strange numbers in all boxes, places at the very edge of its memory, and notes for the disk (at 600) that
// ask for sectors and places which don't exist. 64 bytes for each call.
// w2: write two bytes of the program.
void w2(u64 a) { w1(a); w1(a >> 8); }
// edge: for nasty tries: a number at the edge of what fits into 16 bits.
u64 edge()
{
    u64 k = roll(6);
    if (k == 0) return 0;
    if (k == 1) return 0xffff;
    if (k == 2) return 0xfff0 + roll(16);
    if (k == 3) return 0x600 + roll(8) * 16;
    return roll(65536);
}
// attack_call: a call to the BIOS to try.
u64 attack_call()
{
    u64 k = roll(12);
    if (k < 4) return 0x13;
    if (k < 7) return 0x10;
    if (k < 9) return 0x15;
    if (k == 9) return 0x16;
    if (k == 10) return 0x1a;
    return roll(256);
}
// attack_wish: throw the dice for what is asked of the BIOS: mostly a call that exists.
u64 attack_wish(u64 call)                                  // what goes into ax: mostly a call that exists
{
    if (!roll(6)) return roll(65536);
    if (call == 0x13) {
        if (roll(2)) return (0x41 + roll(8)) << 8;
        return roll(24) << 8 | roll(256);
    }
    if (call == 0x10) return roll(32) << 8 | roll(256);
    if (call == 0x16) return (1 + roll(3) * 16) << 8;
    if (call == 0x15) {
        u64 k = roll(5);
        if (k == 0) return 0xe820;
        if (k == 1) return 0xe801;
        if (k == 2) return 0x8700;
        if (k == 3) return 0x8800;
        return roll(256) << 8;
    }
    if (call == 0x1a && roll(2)) return 0xb100 | roll(16);
    return roll(8) << 8 | roll(256);
}
// attack_bios_make: make a start block full of nonsense that calls the BIOS again and again.
u64 attack_bios_make()
{
    if (!room_make(A_ROOM, bad_orders, 0)) return 0;
    u64 size = 65536 + roll(3) * 1000000 + roll(2) * 512;
    if (!roll(4)) size = 1474560;
    u64 at = disk_take(size);
    if (!at) return 0;
    for (u64 i = 0; i < 65536; i = i + 8) put64(at + i, strange()); if (roll(2)) put16(at + 510, 0xaa55);
    put64(room_note + NOTE_KIND, KIND_PC); bios_switch_on(); bios_start();
    for (u64 i = 0; i < 64; i++) put64(room_at + 0x600 + i * 8, strange());
    for (u64 i = 0; i < 8; i++) {
        u8 *p = (u8 *)room_at + 0x600 + i * 32;
        if (roll(3)) p[0] = (u8)(16 + roll(2) * 8);
        if (roll(2)) put32((u64)p + 4, 0xffffffff);
        if (roll(2)) put64((u64)p + 8, disk_(D_SIZE) / SECTOR - roll(4));
        if (roll(2)) p[3] = 0;
    }
    for (u64 i = 0; i < A_ORDERS; i++) {
        // ds and es
        write_at = (u8 *)room_at + A_CODE + i * 64; fill(write_at, 0x90, 64);
        u64 call = attack_call(); w1(0xb8);
        if (roll(3)) w2(0); else w2(edge());
        w1(0x8e); w1(0xd8); w1(0xb8); w2(edge()); w1(0x8e); w1(0xc0);
        for (u64 b = 1; b < 8; b++) if (b != 4) {
            u64 v = edge();
            if (roll(4) == 0) v = strange() & 0xffffffff;
            if (b == 2 && call == 0x13 && roll(4)) v = (v & 0xff00) | drive_number();
            if (b == 3 && call == 0x13 && roll(3) == 0) v = 0x55aa;
            if (b == 2 && call == 0x15 && roll(2)) v = 0x534d4150;
            w1(0x66); w1(0xb8 + b); w4(v);
        }
        w1(0xb8); w2(attack_wish(call)); w1(0xcd); w1(call);
    }
    write_at = (u8 *)room_at + A_CODE + A_ORDERS * 64; w1(0xfa); w1(0xf4);
    part_real(SEG_CS, A_CODE / 16); part_real(SEG_SS, 0); note_(R_RSP, 0x7c00); note_(R_RIP, 0);
    return 1;
}

// ATTACK SAVES: a good save, then somebody changes it with a pencil: numbers in the note, numbers of pages, any bytes; and makes
// the fingerprint right again. Loading must say no, or give a room that may go wrong as much as it likes. The good one is made
// once, and stays in memory; so the pendrive isn't written to each time (only the good save, and a small disk for it: both are
// deleted).
// Every second good save has a disk that counts as a big one (mantle/drives/big.c), so its pieces go another way, and the big
// picture card (mantle/chips/extra.c), so there are pages of that too.
// (a little over 1 MB, and not a whole number of chunks)
u8 *good_save; u64 good_size; u64 attack_big_; enum { BIG_TRY = 1114624 };
// attack_disks: a disk full of rubbish, often with one thing in it that is right.
void attack_disks(u64 on)
{
    big_from = 0x4000000; big_many = BIG_MANY;
    if (on && attack_big_) {
        big_from = 0x100000; big_many = BIG_LEAST;
    }
}
// attack_save_ready: make a room with a disk of nonsense, for saving and loading it.
u64 attack_save_ready()
{
    u64 size = 65536;
    if (attack_big_) size = BIG_TRY;
    u8 *d = take(size);
    if (!d) return 0;
    for (u64 i = 0; i < size; i = i + 8) put64((u64)d + i, strange());
    put64((u64)d, 0xfeebf4fb); put16((u64)d + 510, 0xaa55); make_folder((u8 *)"mantle");
    make_folder((u8 *)"mantle\\disks");
    u64 went = write_file((u8 *)"mantle\\disks\\attack.img", d, size); give(d); attack_disks(1);
    may_default(); put64((u64)may_next + MA_BIG, attack_big_); u64 made = went && room_make(A_ROOM, bad_orders, 0); may_default();
    if (!made || !disk_put((u8 *)"attack.img")) return 0;
    fill((u8 *)picture_mem(0), 7, 3 * PAGE);
    put64(room_note + NOTE_KIND, KIND_PC); bios_switch_on(); room_run(60); u8 s[512];
    fill(s, 7, 512);
    if (!drive_in(DRIVE_DISK, 512, s, 512) || !drive_in(DRIVE_DISK, disk_(D_SIZE) - 512, s, 512)) return 0;
    room_pause();
    if (!save_room()) return 0;
    u8 t[100]; t[0] = 0; add(t, save_path(save_name)); good_save = read_file(t);
    good_size = file_size; delete(t); room_end();
    return good_save != 0;
}
u64 saves_taken;
// attack_save_make: damage a good save somewhere, and try to load it.
u64 attack_save_make()                                     // 1 = it was loaded, and the room is ready to run. 2 = it was refused
{
    u8 *f = take(good_size);
    if (!f) return 0;
    copy(f, good_save, good_size); u64 n = good_size; u64 lines_ = (n - PAGE - 8) / SAVE_LINE;
    u64 many = 1 + roll(6);
    // The memory of the parts (mantle/chips/extra.c) comes along in a save, and a part believes what stands there: where the
    // picture lies, how far a disk's order got. So half of the saves have wrong numbers there: a number that isn't 0 becomes
    // another one, or only a bit of it changes.
    if (roll(2)) for (u64 i = 0; i < 40; i++) {
        u64 l = PAGE + roll(lines_) * SAVE_LINE; u64 p = get64((u64)f + l);
        if (p < of_extra() + X_IDE || p >= of_extra() + 0x800000) continue;
        for (u64 k = 0; k < 200; k++) {
            u64 at = (u64)f + l + 8 + roll(PAGE / 4) * 4; u64 v = get32(at);
            if (!v) continue;
            if (roll(2)) v = v ^ 1 << roll(32); else v = strange();
            put32(at, v);
            if (roll(3)) break;
        }
    }
    for (u64 i = 0; i < many; i++) {
        u64 k = roll(10);
        if (k < 3) put64((u64)f + NOTE_CHIPS + roll(64) * 8, strange());
        else if (k == 3) put64((u64)f + roll(PAGE / 8) * 8, strange());
        else if (k < 6) put64((u64)f + NOTE_BOOK + roll(53) * 8, strange());
        else if (k == 6) {
            u64 v = strange();
            if (roll(2)) v = roll(1024) * PAGE;
            if (roll(3) == 0) v = v | of_extra(); else if (roll(2)) v = v | of_disk();
            put64((u64)f + PAGE + roll(lines_) * SAVE_LINE, v);
        } else if (k == 7) put64((u64)f + 16 + roll(6) * 8, strange());
        else if (k == 8) put64((u64)f + NOTE_DISK + roll(20) * 8, strange()); else f[roll(n - 8)] = (u8)roll(256);
    }
    if (roll(10) == 0) n = n - SAVE_LINE * roll(lines_); if (roll(20) == 0) n = roll(n);
    if (n >= 8) put64((u64)f + n - 8, all_marks(f, n - 8));
    pipe_memory = f; pipe_long = n; u64 in_ = load_from(0); pipe_memory = 0; pipe_long = 0;
    fill(f, 0, good_size); give(f);
    if (!in_) return 2;
    if (!room_wake()) return 2;
    saves_taken++;
    return 1;
}
