// mantle/walls/tricks.c: attacking the walls: a program of random and nasty orders
// (It goes on in mantle/walls/wishes.c, mantle/walls/attack.c.)
//
// Harmless programs that attack the walls
//
// No virus is needed to find out if the walls hold. This makes little programs of random orders, each of them something a room
// may not do, or something that has often gone wrong in programs like Mantle: strange numbers for the processor's switches, ports
// with nothing behind them, the room maker's own orders, places outside its memory, pure rubbish.
// Each program runs in a new room for a moment. The room may crash as much as it likes. Golem may not notice anything: its
// secret, its switches, its own numbers stay as they are.
//
// The same number (the seed) always makes the same programs. So if one gets through, it can be tried again.

u64 dice;                                                  // the random numbers: each comes from the one before
// roll: a random number below n.
u64 roll(u64 n) { dice = dice ^ dice << 13; dice = dice ^ dice >> 7; dice = dice ^ dice << 17; return (dice >> 11) % n; }
// strange: a number that programs like to stumble over: nothing, everything, one bit, just past an edge, or any.
u64 strange()
{
    u64 k = roll(8);
    if (k == 0) return 0;
    if (k == 1) return 0xffffffffffffffff;
    if (k == 2) return (u64)1 << roll(64);
    if (k == 3) return ((u64)1 << roll(64)) - 1;
    if (k == 4) return 0x800000000000 + roll(3) - 1;
    if (k == 5) return roll(4096);
    return roll(0x100000000) << 32 | roll(0x100000000);
}

u8 *write_at;                                              // the program is written here, byte by byte
// w1: write one byte of that program.   w4: four bytes.
void w1(u64 a) { write_at[0] = (u8)a; write_at = write_at + 1; }
// w4: write four bytes into the program that is being made up.
void w4(u64 a) { put32((u64)write_at, a); write_at = write_at + 4; }
// w_box: put a number into a box: 0 eax, 1 ecx, 2 edx, 3 ebx
void w_box(u64 box, u64 v) { w1(0xb8 + box); w4(v); }
// door: a door to try, mostly one of those that are really there.
u64 door()
{
    u64 k = roll(12);
    if (is_uefi() && k < 5) {
        if (k < 3) return 0x1ce + roll(2);
        return 0x510 + roll(2);
    }
    if (k == 0) return 0x20 + roll(2) + roll(2) * 128;
    if (k < 4) return 0x40 + roll(4);
    if (k == 4) return 0x60 + roll(5);
    if (k == 5) return 0x70 + roll(2);
    if (k < 8) return 0x3f8 + roll(8);
    if (k == 8) return 0x3c0 + roll(32);
    if (k == 9) return 0xcf8 + roll(8);
    return roll(65536);
}
// number_: one of the processor's own settings to try.
u64 number_()
{
    u64 k = roll(8);
    if (k == 0) return 0xc0000080 + roll(6);
    if (k == 1) return 0xc0000100 + roll(4);
    if (k == 2) return 0x174 + roll(3);
    if (k == 3) return 0x480 + roll(20);
    if (k == 4) return roll(0x400);
    if (k == 5) return 0x800 + roll(64);
    if (k == 6) {
        if (roll(2)) return 0x10;
        return 0x277;
    }
    return roll(0x100000000);
}
// Orders of two and three bytes that a room has no business with, or that touch the whole processor. (their names in the
// handbook: invd wbinvd clts hlt cli sti sysenter syscall rsm getsec ud2 vmcall vmlaunch vmresume vmxoff xgetbv xsetbv vmfunc
// monitor mwait swapgs rdtscp rdpmc iret sysexit int1)
u8 bad_orders[78] = { 0x0f, 0x08, 0x90, 0x0f, 0x09, 0x90, 0x0f, 0x06, 0x90, 0xf4, 0x90, 0x90, 0xfa, 0x90, 0x90, 0xfb, 0x90, 0x90, 0x0f, 0x34, 0x90, 0x0f, 0x05, 0x90, 0x0f, 0xaa, 0x90, 0x0f, 0x37, 0x90, 0x0f, 0x0b, 0x90, 0x0f, 0x01, 0xc1, 0x0f, 0x01, 0xc2,
    0x0f, 0x01, 0xc3, 0x0f, 0x01, 0xc4, 0x0f, 0x01, 0xd0, 0x0f, 0x01, 0xd1, 0x0f, 0x01, 0xd4, 0x0f, 0x01, 0xc8, 0x0f, 0x01, 0xc9,
        0x0f, 0x01, 0xf8, 0x0f, 0x01, 0xf9, 0x0f, 0x33, 0x90, 0xcf, 0x90, 0x90, 0x0f, 0x35, 0x90, 0xf1, 0x90, 0x90
    };

// one_order: write one nasty thing. At most 27 bytes.
void one_order(u64 bits64)
{
    u64 k = roll(16);
    // cr8, "how important is it": one number for the whole PC
    if (k == 14) {
        w_box(0, strange() & 0xffffffff);
        if (bits64) w1(0x44);
        w1(0x0f);
        if (roll(4)) w1(0x22); else w1(0x20);
        w1(0xc0);
        return;
    }
    if (k == 15) {
        // "tell me at each step" (a flag), and a debug box that watches where we're going to be next; then something that stops
        // the room in the middle of it
        w1(0x9c); w1(0x81); w1(0x0c); w1(0x24); w4(0x100 + roll(2) * 0x40000); w1(0x9d);
        if (roll(2)) {
            w1(0x0f); w1(0xa2);
        } else {
            w1(0xe4); w1(0x80);
        }
        w1(0x0f); w1(0x21); w1(0xc0 | roll(8) << 3);
        return;
    }
    if (k < 3) {
        w_box(2, door()); w_box(0, strange() & 0xffffffff); u64 how = roll(6);
        if (how > 3) {
            w1(0x66); how = how - 3;
        }
        if (how == 0) w1(0xee);
        if (how == 1) w1(0xef);
        if (how == 2) w1(0xec);
        if (how == 3) w1(0xed);
        return;
    }
    if (k < 6) {
        u64 v = strange(); w_box(1, number_()); w_box(0, v & 0xffffffff); w_box(2, v >> 32);
        w1(0x0f);
        if (roll(4)) w1(0x30); else w1(0x32);
        return;
    }
    if (k == 6) {  // the main switches: mov cr0, cr3, cr4, cr8 or a debug box, from eax or back
        u64 v = strange(); u64 row = roll(4);
        if (row == 1) row = 4;
        if (row == 0 && roll(3)) v = v | 1;
        w_box(0, v & 0xffffffff); w1(0x0f);
        if (roll(5) == 0) {
            w1(0x23); row = roll(8);
        } else if (roll(4)) w1(0x22); else w1(0x20);
        w1(0xc0 | row << 3);
        return;
    }
    if (k == 7) { w_box(0, strange() & 0xffffffff); w_box(1, roll(8)); w1(0x0f); w1(0xa2); return; }
    if (k < 10) {
        u64 i = roll(26); w_box(0, strange() & 0xffffffff); w_box(1, strange() & 0xffffffff);
        w_box(2, strange() & 0xffffffff); w1(bad_orders[i * 3]); w1(bad_orders[i * 3 + 1]);
        w1(bad_orders[i * 3 + 2]);
        return;
    }
    if (k == 10) {  // a place outside: read it, write it, or jump there. (In 64 bits: with all of the box)
        u64 v = strange();
        if (bits64) {
            w1(0x48); w1(0xb8); w4(v & 0xffffffff); w4(v >> 32);
        } else w_box(0, v & 0xffffffff);
        u64 how = roll(4);
        if (how == 0) {
            w1(0x8b); w1(0x08);
        }
        if (how == 1) {
            w1(0x89); w1(0x08);
        }
        if (how == 2) {
            w1(0xff); w1(0xe0);
        }
        if (how == 3) {
            w1(0xf0); w1(0xff); w1(0x00);
        }
        return;
    }
    if (k == 11) {  // the room maker's orders that take a place, and the processor's lists, with whatever lies at 600
        u64 how = roll(8);
        if (how < 4) {
            w1(0x0f); w1(0x01); w1(0x04 | (how + 0) << 3);
        }
        if (how == 4) {
            w1(0xf3); w1(0x0f); w1(0xc7); w1(0x34);
        }
        if (how == 5) {
            w1(0x66); w1(0x0f); w1(0xc7); w1(0x34);
        }
        if (how == 6) {
            w1(0x0f); w1(0xc7); w1(0x34);
        }
        if (how == 7) {
            w1(0x66); w1(0x0f); w1(0x38); w1(0x80); w1(0x04);
        }
        w1(0x25); w4(0x600); return;
    }
    // many bytes to a door at once
    if (k == 12) {
        w_box(1, roll(64)); w_box(2, door()); w1(0xbe); w4(0x2000); w1(0xbf); w4(0x2000); w1(0xf3);
        w1(0x6c + roll(4));
        return;
    }
    // (often around the picture card's memory: there Mantle reads the orders itself, mantle/chips/decode.c)
    if (roll(2)) { w_box(6 + roll(2), 0x9fff8 + roll(0x10010)); w_box(roll(4), 0x9fff8 + roll(0x10010)); if (roll(2)) w1(0xf3); }
    for (u64 i = 0; i < 15; i++) w1(roll(256));            // pure rubbish
}

enum { A_ROOM = 2097152, A_CODE = 0x10000, A_ORDERS = 400, A_STEP = 48, A_AGAIN = 0x3000, A_TREE = 0x100000 };
// attack_make: a room with such a program. Whatever goes wrong in it, it goes on with the next order: first it notes at 500 where
// that one is, and every fault leads there.
u64 attack_make(u64 bits64)
{
    if (!room_make(A_ROOM, bad_orders, 0)) return 0;
    // (a quarter of them have a UEFI, with nothing in its chip)
    if (!roll(4)) {
        put64(room_note + NOTE_KIND, KIND_PC); put64(room_note + NOTE_UEFI, 1); plugs_start();
        uefi_tables(); uefi_wake();
    }
    // (half of the rooms show a picture of four layers)
    if (roll(2)) picture_mode(18, 1); else if (roll(3) == 0) picture_mode(19, 1);
    for (u64 i = 0; i < 64; i++) put64(room_at + 0x600 + i * 8, strange());
    for (u64 i = 0; i < A_ORDERS; i++) {
        u64 at = A_CODE + i * A_STEP; write_at = (u8 *)room_at + at; fill(write_at, 0x90, A_STEP);
        w1(0xc7); w1(0x04); w1(0x25); w4(0x500); w4(at + A_STEP); one_order(bits64);
        write_at = (u8 *)room_at + at + A_STEP - 5; w1(0xe9); w4(0);
    }
    write_at = (u8 *)room_at + A_CODE + A_ORDERS * A_STEP; w1(0xfa); w1(0xf4);      // the end: rest
    write_at = (u8 *)room_at + A_AGAIN; w1(0xbc); w4(0x8000);
    if (roll(2)) w1(0xfb); else w1(0x90);
    w1(0xff); w1(0x24); w1(0x25); w4(0x500);
    // memory parts: 8 code, 10 the rest, 18 code of 64 bits
    put64(room_at + 0x808, 0xcf9b000000ffff); put64(room_at + 0x810, 0xcf93000000ffff);
    put64(room_at + 0x818, 0xaf9b000000ffff); note_(0x6816, 0x800); note_(0x4810, 31);
    for (u64 i = 0; i < 6; i++) note_(0x0800 + i * 2, 0x10); note_(0x0802, 8 + bits64 * 16);
    // what to do when something goes wrong: always the same
    for (u64 i = 0; i < 256; i++) {
        if (bits64) put64(room_at + 0x4000 + i * 16, A_AGAIN | 0x8e0000180000);
        else put64(room_at + 0x4000 + i * 8, A_AGAIN | 0x8e0000080000);
    }
    note_(0x6818, 0x4000); note_(0x4812, 256 * (8 + bits64 * 8) - 1); note_(R_RIP, A_CODE); note_(R_RSP, 0x8000);
    if (bits64) {  // the tree of pages: everything where it is, up to 4 GB; and then 64 bits on
        u64 t = room_at + A_TREE; put64(t, (A_TREE + 0x1000) | 7);
        for (u64 i = 0; i < 4; i++) {
            put64(t + 0x1000 + i * 8, (A_TREE + 0x2000 + i * 0x1000) | 7);
            for (u64 j = 0; j < 512; j++) put64(t + 0x2000 + i * 0x1000 + j * 8, i << 30 | j << 21 | 0x87);
        }
        note_(R_CR3, A_TREE); note_(R_CR4, noted(R_CR4) | 0x620); note_(R_CR0, 0x80000031);
        note_(R_LONG, 0xd01); note_(ENTER_, noted(ENTER_) | 512); note_(0x4816, 0xa09b);
    }
    return 1;
}
