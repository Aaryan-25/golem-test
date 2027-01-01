// mantle/drives/orders.c: the room's disk chip: its orders
// (It belongs to mantle/drives/ide.c, which says what all of it is about.)

// "WHO ARE YOU?" The answer is 256 numbers of two bytes.
// ide_word: write one of these 256 numbers.   ide_text: write a text into them, two letters each, turned round.
void ide_word(u64 c, u64 i, u64 v) { put16((u64)ide_box(c) + i * 2, v); }
// ide_text: words in there have their letters in pairs the wrong way round. It has always been so.
void ide_text(u64 c, u64 i, u64 letters, u8 *t)
{
    u8 *to = ide_box(c) + i * 2; u64 l = length(t);
    for (u64 k = 0; k < letters; k++) {
        if (k < l) to[k ^ 1] = t[k]; else to[k ^ 1] = ' ';
    }
}
// ide_heads: how many heads the room believes this disk has.
u64 ide_heads(u64 c, u64 second) { u64 n = ide(c, I_HEADS + second * 8); if (!n || n > 16) return 16; return n; }
// ide_ring: how many sectors in a ring.
u64 ide_ring(u64 c, u64 second) { u64 n = ide(c, I_RING + second * 8); if (!n || n > 255) return 63; return n; }
// ide_who: the disk introduces itself: 512 bytes about what it is and can do.
void ide_who(u64 c, u64 d)
{
    // (its number: from its name, so it's always the same)
    fill(ide_box(c), 0, SECTOR); u8 number[24]; number[0] = 0;
    // (a CD drive stays the same one, whatever CD is in it)
    u8 *of = drive_name(d); if (d == DRIVE_CD) of = (u8 *)"cd"; add_number(number, all_marks(of, length(of)) % 100000000, 8);
    ide_text(c, 10, 20, number); ide_text(c, 23, 8, (u8 *)"1.05"); ide_word(c, 49, 0xa00);
    ide_word(c, 53, 2); ide_word(c, 64, 3); ide_word(c, 67, 120); ide_word(c, 68, 120);
    ide_word(c, 80, 0x7e); ide_word(c, 48, 1);
    if (d == DRIVE_CD) {
        ide_word(c, 0, 0x85c0); ide_text(c, 27, 40, (u8 *)"CD-ROM 48X"); ide_word(c, 82, 0x10);
        ide_word(c, 83, 0x4000); ide_word(c, 85, 0x10); ide_word(c, 87, 0x4000);
        ide_word(c, 49, 0xb00); ide_word(c, 53, 6); ide_word(c, 63, 7); ide_word(c, 88, 0x407);
    }
    else {
        u64 all = drive_(d, D_SIZE) / SECTOR; u64 rings_ = all / (16 * 63); if (rings_ > 16383) rings_ = 16383;
        if (!rings_) rings_ = 1;
        u64 second = ide_second(c); u64 h = ide_heads(c, second); u64 r = ide_ring(c, second);
        u64 now = all / (h * r);
        if (now > 65535) now = 65535;
        ide_text(c, 27, 40, (u8 *)"HARD DISK 7200"); ide_word(c, 0, 0x40); ide_word(c, 1, rings_);
        ide_word(c, 3, 16); ide_word(c, 6, 63); ide_word(c, 47, 0x8010); ide_word(c, 49, 0xb00);
        ide_word(c, 53, 7); ide_word(c, 63, 7); ide_word(c, 88, 0x407); ide_word(c, 54, now);
        ide_word(c, 55, h); ide_word(c, 56, r);
        put32((u64)ide_box(c) + 114, now * h * r);
        if (ide(c, I_MANY + second * 8)) ide_word(c, 59, 0x100 | ide(c, I_MANY + second * 8));
        put32((u64)ide_box(c) + 120, all); put64((u64)ide_box(c) + 200, all); ide_word(c, 65, 120); ide_word(c, 66, 120);
        ide_word(c, 82, 0x60); ide_word(c, 83, 0x7400); ide_word(c, 84, 0x4000);
        ide_word(c, 85, 0x60); ide_word(c, 86, 0x3400); ide_word(c, 87, 0x4000);
    }
    ide_put(c, I_AT, 0); ide_put(c, I_END, SECTOR); ide_put(c, I_DOES, GIVES_BOX); ide_put(c, I_STATUS, S_BYTES); ide_line(c);
}

// THE ORDERS FOR A DISK.
// ide_wish: which sector, and how many? "big" orders use each door twice, and so can count much further. A wrong sector gives a
// number that no disk has.
u64 ide_wish(u64 c, u64 big)
{
    u64 l = ide(c, I_LOW); u64 m = ide(c, I_MID); u64 h = ide(c, I_HIGH); u64 dr = ide(c, I_DRIVE); u64 second = dr >> 4 & 1;
    if (big) {
        ide_put(c, I_LEFT, ide(c, I_COUNT) & 0xffff);
        if (!ide(c, I_LEFT)) ide_put(c, I_LEFT, 65536);
        return (l & 255) | (m & 255) << 8 | (h & 255) << 16 | (l >> 8 & 255) << 24 | (m >> 8 & 255) << 32 | (h >> 8 & 255) << 40;
    }
    ide_put(c, I_LEFT, ide(c, I_COUNT) & 255); if (!ide(c, I_LEFT)) ide_put(c, I_LEFT, 256);
    l = l & 255; m = m & 255; h = h & 255; if (dr & 64) return l | m << 8 | h << 16 | (dr & 15) << 24;
    if (!l || l > ide_ring(c, second) || (dr & 15) >= ide_heads(c, second)) return 0xffffffffffff;
    return ((h << 8 | m) * ide_heads(c, second) + (dr & 15)) * ide_ring(c, second) + l - 1;
}
// ide_moves: the room wants sectors moved. way: 2 read, 3 write, 4 only look if they're there.
void ide_moves(u64 c, u64 d, u64 big, u64 many, u64 way)
{
    u64 first = ide_wish(c, big); u64 block = 1; if (many) block = ide(c, I_MANY + ide_second(c) * 8);
    if (!block || block > 16) { ide_wrong(c, WRONG_ORDER); return; }
    if (!drive_there(d, first, ide(c, I_LEFT))) { ide_wrong(c, WRONG_SECTOR); return; }
    if (way == 3 && may_not_write()) { ide_wrong(c, WRONG_ORDER); return; }      // (its settings say: only reading)
    ide_put(c, I_FIRST, first); ide_put(c, I_BLOCK, block);
    if (way == 2) ide_fill(c); else if (way == 3) ide_wants(c); else { ide_put(c, I_COUNT, 0); ide_done(c); }
}
// ide_last: answer the question "which is your last sector?"
void ide_last(u64 c, u64 d, u64 big)
{
    u64 n = drive_(d, D_SIZE) / SECTOR - 1; u64 b = 0; if (big) b = n >> 24 & 255;
    ide_put(c, I_LOW, (n & 255) | b << 8); ide_put(c, I_MID, n >> 8 & 255);
    ide_put(c, I_HIGH, n >> 16 & 255);
    if (!big) ide_put(c, I_DRIVE, (ide(c, I_DRIVE) & 0xf0) | (n >> 24 & 15));
    ide_done(c);
}
// ide_order: an order to a disk: read, write, who are you, and so on.
void ide_order(u64 c, u64 v)
{
    u64 d = ide_now(c); u64 second = ide_second(c); ide_settle(c); ide_put(c, I_NEW, 0); ide_put(c, I_WAITS, 0);
    // "test yourselves", for both drives
    if (v == 0x90) { ide_put(c, I_DRIVE, 0); ide_put(c, I_NEW, 1); ide_put(c, I_DOES, DOES_NOTHING); ide_line(c); return; }
    if (d == NO_DRIVE) return;
    ide_put(c, I_ERROR, 0); ide_put(c, I_STATUS, S_FINE); ide_put(c, I_DOES, DOES_NOTHING);
    // rest a little, and the like
    if (v == 0xe1 || v == 0xe0 || v == 0xe2 || v == 0xe3 || v == 0xe6 || (v >= 0x94 && v <= 0x97) || v == 0x99) {
        ide_done(c);
        return;
    }
    if (v == 0xe5 || v == 0x98) { ide_put(c, I_COUNT, 255); ide_done(c); return; }      // "do you sleep?" No
    if (v == 0xef) {  // settings. 3: how fast. Door 0's speeds (8 to 12), and the quick way's (20 to 22 and 40 to 42 hex)
        u64 f = ide(c, I_FEATURE) & 255; u64 n = ide(c, I_COUNT) & 255;
        u64 fine = f == 2 || f == 0x82 || f == 0xaa || f == 0x55 || f == 0x66 || f == 0xcc
            || (f == 3 && (n < 2 || (n >= 8 && n <= 12) || (n >= 32 && n < 35) || (n >= 64 && n < 67)));
        if (fine) ide_done(c); else ide_wrong(c, WRONG_ORDER);
        return;
    }
    if (d == DRIVE_CD) {
        if (v == 0xa1) { ide_who(c, d); return; }
        if (v == 0xa0) {                                   // a packet is coming: twelve bytes
            ide_put(c, I_LIMIT, (ide(c, I_HIGH) & 255) << 8 | (ide(c, I_MID) & 255));
            ide_put(c, I_COUNT, 1); ide_put(c, I_QUICK, ide(c, I_FEATURE) & 1);
            ide_put(c, I_AT, 0); ide_put(c, I_END, 12); ide_put(c, I_DOES, TAKES_PACKET); ide_put(c, I_STATUS, S_BYTES); return;
        }
        if (v == 8) { ide_put(c, I_NEW, 2); return; }      // "begin anew, just you"
        if (v == 0xec || v == 0x20) ide_says_kind(c);      // (asked as if it were a disk, it says that it's a CD)
        ide_wrong(c, WRONG_ORDER); return;
    }
    if (v == 0xec) { ide_who(c, d); return; }
    if (v == 0x20 || v == 0x21) { ide_moves(c, d, 0, 0, 2); return; }
    if (v == 0x24) { ide_moves(c, d, 1, 0, 2); return; }
    if (v == 0xc4) { ide_moves(c, d, 0, 1, 2); return; }
    if (v == 0x29) { ide_moves(c, d, 1, 1, 2); return; }
    if (v == 0x30 || v == 0x31) { ide_moves(c, d, 0, 0, 3); return; }
    if (v == 0x34) { ide_moves(c, d, 1, 0, 3); return; }
    if (v == 0xc5) { ide_moves(c, d, 0, 1, 3); return; }
    if (v == 0x39) { ide_moves(c, d, 1, 1, 3); return; }
    if (v == 0xc8 || v == 0xc9 || v == 0x25 || v == 0xca || v == 0xcb || v == 0x35) {
        // the quick way: read (c8, 25), write (ca, 35). It waits for "go", if that wasn't said yet
        u64 first = ide_wish(c, v == 0x25 || v == 0x35);
        if (!drive_there(d, first, ide(c, I_LEFT))) {
            ide_wrong(c, WRONG_SECTOR);
            return;
        }
        ide_put(c, I_FIRST, first);
        if (v == 0xc8 || v == 0xc9 || v == 0x25) ide_put(c, I_DOES, QUICK_READ);
        else ide_put(c, I_DOES, QUICK_WRITE);
        ide_put(c, I_STATUS, S_BYTES); quick_moves(c); return;
    }
    if (v == 0x40 || v == 0x41) { ide_moves(c, d, 0, 0, 4); return; }
    if (v == 0x42) { ide_moves(c, d, 1, 0, 4); return; }
    if (v == 0xf8 || v == 0x27) { ide_last(c, d, v == 0x27); return; }
    // sectors at a time: 1, 2, 4, 8, 16
    if (v == 0xc6) {
        u64 n = ide(c, I_COUNT) & 255;
        if (n > 16 || n & (n - 1)) {
            ide_wrong(c, WRONG_ORDER);
            return;
        }
        ide_put(c, I_MANY + second * 8, n); ide_done(c);
        return;
    }
    if (v == 0x91) {
        u64 n = ide(c, I_COUNT) & 255;
        if (!n) {
            ide_wrong(c, WRONG_ORDER);
            return;
        }
        ide_put(c, I_RING + second * 8, n);
        ide_put(c, I_HEADS + second * 8, (ide(c, I_DRIVE) & 15) + 1); ide_done(c);
        return;
    }
    // move the arm; "is everything really written?" Yes
    if (v >> 4 == 1 || v >> 4 == 7 || v == 0xe7 || v == 0xea) { ide_done(c); return; }
    ide_wrong(c, WRONG_ORDER);                             // all others don't exist here
}
