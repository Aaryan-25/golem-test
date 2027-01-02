// mantle/making/uefi.c: rooms with a UEFI: its flash, its tables, its window
// (It goes on in mantle/making/golem.c.)
//
// A room with a UEFI, as every PC since about 2012 has one instead of the BIOS
//
// Golem itself is started by a UEFI, and so are new Windows and Linux. In a room with a BIOS (mantle/bios/tools.c) none of them
// finds what it needs. The firmware in this room isn't ours: it's an "unopened package", OVMF, the free UEFI that others made for
// pretend PCs (mantle\ovmf.fd, 3.5 MB; where it comes from: mantle/uefi/SOURCE.txt). It is nothing but a program, and it runs
// inside the room, behind the same walls as everything else there.
//
// WHAT IT WANTS, that a room with a BIOS doesn't have:
//   - itself at the very top of the first 4 GB (ffc00000 to ffffffff), where a real PC has the chip with the firmware. The processor's first order comes from fffffff0. In a room that's extra memory
//     (X_FLASH), so it's saved with the room. The room may write there: OVMF sees that it's no real chip, and keeps its settings in memory instead.
//   - the board it knows: Intel's 440FX, a little older than ours. The same parts, other numbers, and the bridge and its friends sit at place 1 instead of 7 (mantle/chips/pci.c asks "is_uefi")
//   - a picture card that it knows: the simple one of the pretend PC Bochs, a row of numbers behind the ports 1ce and 1cf: how wide, how high, how many bits, on
//   - the timer inside the processor with 1000 million beats a second. It doesn't measure, it believes that (mantle/chips/apic.c)
//   - to know how much memory there is: that stands in the clock's memory, as before (mantle/chips/parts.c)
//
//   - the tables that describe the PC (ACPI, mantle/chips/power.c). Golem doesn't miss them, but Windows and Linux can't do without. In a pretend PC they come through a little window, ports 510 and 511: into 510 goes
//     the number of what you want to know, and out of 511 come its bytes, one after the other ("fw_cfg")
//
// "mantle golem": a room with Golem in it: a disk with a copy of Golem on it (never the token), and this UEFI.
// (NOTE_UEFI: 1 = this room has a UEFI. X_DOTS: the numbers of the picture card)
enum { NOTE_UEFI = 496, X_FLASH = 0x800000, FLASH_SIZE = 0x400000, X_DOTS = 0x415000, X_TOLD = 0x416000, X_STEPS = 0x417000,
    OVMF_SIZE = 3653632 };
// flash_at: where the flash of this room lies.
u64 flash_at() { return 0xffc00000; }
// is_uefi: does this room start the new way, with UEFI?
u64 is_uefi() { return room_note && get64(room_note + NOTE_UEFI) == 1; }

// uefi_flash: where a place of that chip lies in our memory. 0 = it isn't one of them.
u64 uefi_flash(u64 p)
{
    if (!is_uefi() || p < flash_at() || p - flash_at() >= FLASH_SIZE) return 0;
    return extra(X_FLASH) + p - flash_at();
}

// THE PICTURE CARD'S NUMBERS: 0 "who are you?" (b0c5)   1 wide   2 high   3 bits   4 on (1), as one big picture (64), leave the
// memory (128)   5 which piece at a0000   6 how wide the memory's lines are   7 the same, high   8, 9 where the picture begins
// 10 how much memory, in pieces of 64 KB
// dots_is: one of these numbers of the picture card.
u64 dots_is(u64 n) { return get16(extra(X_DOTS + 8 + n * 2)); }
// dots_put: write one of the numbers of the simple screen.
void dots_put(u64 n, u64 v) { put16(extra(X_DOTS + 8 + n * 2), v); }
u64 window_in(); void window_out(u64 v);                   // further down: the little window
// (170 to 177: the second disk cable, if nothing hangs on it (mantle/drives/ide.c comes first). An empty cable says 0; if it said
// ones, OVMF would wait half a minute)
// uefi_has: is this port one that only a room with a UEFI has?
u64 uefi_has(u64 port)
{
    return is_uefi() && (port == 0x510 || port == 0x511 || port == 0x1ce || port == 0x1cf || port == 0x1d0
        || (port >= 0x170 && port < 0x178) || port == 0x376);
}
// uefi_in: the room reads the doors that only a UEFI room has.
u64 uefi_in(u64 port, u64 bytes)
{
    if (port == 0x510) return 0;
    if (port == 0x511) {
        u64 v = 0;
        for (u64 i = 0; i < bytes; i++) v = v | window_in() << i * 8;
        return v;
    }
    if (port < 0x1ce || port == 0x376) return 0; u64 n = get16(extra(X_DOTS)); (void)bytes; if (port == 0x1ce) return n;
    // (3 MB: so the biggest picture is 1024 by 768. With the big card 141 pieces, just enough for 1920 by 1200. Why not all 256:
    // OVMF has a list of sizes, and offers every one for which there's memory, up to 2560 by 1600. Those would be refused here)
    if (n == 0) return 0xb0c5;
    if (n == 10) { if (extra_more()) return 141; return 48; }
    if (n > 10) return 0;
    // (2: "what is the most you can?")
    if (dots_is(4) & 2) { if (n == 1) return picture_widest(); if (n == 2) return picture_highest(); if (n == 3) return 32; }
    return dots_is(n);
}
// uefi_out: and writes to them.
void uefi_out(u64 port, u64 v, u64 bytes)
{
    if (port == 0x510) { if (bytes == 2) window_out(v); return; }
    if (port < 0x1ce || port == 0x376 || port == 0x511) return;
    u64 n = get16(extra(X_DOTS)); (void)bytes; v = v & 0xffff;
    if (port == 0x1ce) {
        put16(extra(X_DOTS), v);
        return;
    }
    if (!n || n > 9) return; dots_put(n, v);
    u64 w = dots_is(1); u64 h = dots_is(2); u64 bits = dots_is(3); u64 on = dots_is(4) & 1;
    if (n == 4 && !on) { card_big_put(V_BIG, 0); picture_wall(); picture_all = 1; return; }
    if (n == 4) {
        if (!picture_fits(w, h, bits)) {
            // (refused: what was there stays. "On" is only said if there is a big picture)
            dots_put(4, (v & 0xfffe) | (card_big(V_BIG) != 0)); return;
        }
        if (!(v & 128)) picture_empty(w * h * bits / 8);
        dots_put(6, w); dots_put(8, 0); dots_put(9, 0); card_big_put(V_WIDE, w);
        card_big_put(V_HIGH, h); card_big_put(V_BITS, bits); card_big_put(V_FROM, 0);
        card_big_put(V_BANK, 0); card_big_put(V_BIG, 0x1ff); picture_all = 1;
    }
    if (!on) return;
    if (n == 5 && v < picture_banks()) card_big_put(V_BANK, v);
    u64 line_ = dots_is(6);
    if (line_ < card_big(V_WIDE) || line_ * card_big(V_HIGH) * card_big(V_BITS) / 8 > picture_memory()) line_ = card_big(V_WIDE);
    line_ = line_ * card_big(V_BITS) / 8; card_big_put(V_LINE, line_);
    u64 from = dots_is(9) * line_ + dots_is(8) * card_big(V_BITS) / 8;
    if (from + line_ * card_big(V_HIGH) <= picture_memory()) card_big_put(V_FROM, from);
    picture_wall();
}
// THE LITTLE WINDOW. What there is behind which number: 0 "QEMU", 1 "only the simple way", 5 and 15 how many processors, 25 the
// list of files; and three files: 32 the first table, which leads to the others, 33 all others, 34 what to do with them. Our
// tables are written for a fixed place (mantle/chips/power.c); OVMF wants to choose the place itself. So here their places are
// counted from the first one, and file 34 tells OVMF, step by step, 128 bytes each:
// 1 = put this file into memory; 2 = in this file, at this byte, stands a place in that file: make it a real one; 3 = count this
// table's bytes together again, now that the places in it are others. (All numbers of the file list have their biggest part
// first.)
enum { FW_FIRST = 32, FW_ALL = 33, FW_STEPS = 34, FW_LIST = 25, FW_FILES = 196, STEP_LONG = 128, STEPS = 9 };
// step_put: write one step of the list that tells the firmware how to put the tables together.
void step_put(u64 i, u64 what, u8 *file, u8 *other, u64 at, u64 n)
{
    u64 s = extra(X_STEPS + i * STEP_LONG); fill((u8 *)s, 0, STEP_LONG); put32(s, what); copy((u8 *)s + 4, file, length(file));
    // (at: a number the place can be divided by; n: 1 = anywhere, 2 = below 1 MB)
    if (what == 1) { put32(s + 60, at); u8 *z = (u8 *)s; z[64] = (u8)n; return; }
    // (at: where the table begins; n: how long it is. The number that makes the sum right is always at 9)
    if (what == 3) { put32(s + 60, at + 9); put32(s + 64, at); put32(s + 68, n); return; }
    // (n: how many bytes the place has)
    copy((u8 *)s + 60, other, length(other)); put32(s + 116, at); u8 *z = (u8 *)s; z[120] = (u8)n;
}
// tables_all: how long all tables are together.
u64 tables_all() { return T_WORDS + T_LONG - T_LIST; }
// uefi_tables: our tables, written so that the room's own firmware can put them where it likes.
void uefi_tables()
{
    u64 from = room_at + T_FIRST; u64 t = extra(X_TOLD); copy((u8 *)t, (u8 *)from, PAGE);
    fill((u8 *)from, 0, PAGE); u8 *b = (u8 *)t; b[15] = 0; put32(t + 16, 0);
    // this board's switch-off chip answers from b000 on (OVMF puts it there), and the second chip sits at place 1
    u64 p = t + T_PARTS - T_FIRST; put32(p + 56, 0xb000); put32(p + 64, 0xb004);
    put32(p + 76, 0xb008); put64(p + 152, 0xb000); put64(p + 176, 0xb004); put64(p + 212, 0xb008);
    u8 *d = (u8 *)t + T_WORDS - T_FIRST;
    for (u64 i = 0; i + 8 < T_LONG; i++) {
        if (d[i] == 0x0c && d[i + 1] < 2 && !d[i + 2] && d[i + 3] == 7 && !d[i + 4]) d[i + 3] = 1;
        if (d[i] == 0x47 && d[i + 1] == 1 && !d[i + 2] && d[i + 3] == 6 && !d[i + 4] && d[i + 5] == 6) {
            d[i + 3] = 0xb0; d[i + 5] = 0xb0;
        }
    }
    d[9] = 0; u64 s = 0; for (u64 i = 0; i < T_LONG; i++) s = s + d[i]; d[9] = (u8)(256 - (s & 255));
    u64 l = t + T_LIST - T_FIRST; put32(l + 36, T_PARTS - T_LIST); put32(l + 40, T_CHIPS - T_LIST);
    put32(p + 36, T_LOCK - T_LIST); put32(p + 40, T_WORDS - T_LIST);
    put64(p + 140, T_WORDS - T_LIST); u8 *c = (u8 *)p; c[9] = 0;
    u8 *first = (u8 *)"etc/acpi/rsdp"; u8 *all = (u8 *)"etc/acpi/tables"; u64 at = T_PARTS - T_LIST;
    step_put(0, 1, first, 0, 16, 2); step_put(1, 1, all, 0, 64, 1);
    step_put(2, 2, all, all, at + 36, 4); step_put(3, 2, all, all, at + 40, 4);
    step_put(4, 2, all, all, at + 140, 8);
    step_put(5, 3, all, 0, at, 244); step_put(6, 2, all, all, 36, 4);
    step_put(7, 2, all, all, 40, 4); step_put(8, 2, first, all, 16, 4);
}
// big_first: byte number i of a number, big end first.
u64 big_first(u64 v, u64 bytes, u64 i) { return v >> (bytes - 1 - i) * 8 & 255; }
// window_byte: the firmware asks through a small window what this PC is like: how much memory, which files.
u64 window_byte(u64 what, u64 at)
{
    if (what == 0 && at < 4) { u8 *q = (u8 *)"QEMU"; return q[at]; }
    if (what == 1) return at == 0; if (what == 5 || what == 15) return at == 0;
    if (what == FW_FIRST && at < 20) { u8 *t = (u8 *)extra(X_TOLD); return t[at]; }
    if (what == FW_ALL && at < tables_all()) { u8 *t = (u8 *)extra(X_TOLD) + T_LIST - T_FIRST; return t[at]; }
    if (what == FW_STEPS && at < STEPS * STEP_LONG) { u8 *t = (u8 *)extra(X_STEPS); return t[at]; }
    if (what != FW_LIST || at >= FW_FILES) return 0;
    if (at < 4) return big_first(3, 4, at);
    u64 i = (at - 4) / 64; u64 k = (at - 4) % 64; u64 size = 20; u8 *name = (u8 *)"etc/acpi/rsdp";
    if (i == 1) {
        size = tables_all(); name = (u8 *)"etc/acpi/tables";
    }
    if (i == 2) {
        size = STEPS * STEP_LONG; name = (u8 *)"etc/table-loader";
    }
    if (k < 4) return big_first(size, 4, k);
    if (k < 6) return big_first(FW_FIRST + i, 2, k - 4);
    if (k < 8 || k - 8 >= length(name)) return 0;
    return name[k - 8];
}
// window_in: the next byte of that answer.
u64 window_in()
{
    u64 n = extra(X_DOTS + 48); u64 v = window_byte(get64(n), get64(n + 8));
    put64(n + 8, get64(n + 8) + 1);
    return v;
}
// window_out: which answer it wants.
void window_out(u64 v) { put64(extra(X_DOTS + 48), v & 0xffff); put64(extra(X_DOTS + 56), 0); }

// uefi_wake: the wall is new: show the room its firmware again.
void uefi_wake()
{
    if (!is_uefi()) return;
    for (u64 i = 0; i < FLASH_SIZE; i = i + PAGE) {
        u64 l = wall_line(flash_at() + i);
        if (!l) return;
        put64(l, extra(X_FLASH + i) | MAY_READ | MAY_WRITE | MAY_RUN | ORDINARY);
    }
    wall_forget();
}
// uefi_switch_on: the processor as it is when a PC is switched on: 16 bits, and the first order at fffffff0.
void uefi_switch_on()
{
    write_room(0xfff0); for (u64 i = 0; i < 6; i++) write_part(i, 0, 0xffff, 0x93);
    write_part(1, 0xffff0000, 0xffff, 0x9b); note_(0x0802, 0xf000); write_part(7, 0, 0xffff, 0x8b);
    note_(R_CR0, 0x30); note_(0x6004, 0x10); note_(0x4810, 0xffff); note_(0x4812, 0xffff);
    note_(ENTER_, noted(ENTER_) & 0xfffffdff); note_(R_LONG, 0); note_(PUT_IN, 0); chip_put(C_PUT, 0); chip_put(C_RESTS, 0);
    fill((u8 *)chips + C_LINES, 0, C_FAST - C_LINES); fill((u8 *)parts, 0, P_SIZE);
    fill((u8 *)boxes, 0, 128); put64(boxes + 16, 0x306c3); put64(room_note + NOTE_DISK + D_WAIT, 0);
    chip_put(C_HELD, 0);
    fill((u8 *)extra(X_DOTS), 0, 64); plugs_start(); uefi_tables(); uefi_wake();
}
