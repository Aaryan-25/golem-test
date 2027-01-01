// mantle/bios/tools.c: the BIOS of a room: its small tools
// (It goes on in mantle/bios/screen.c, mantle/bios/disks.c, mantle/bios/pc.c, mantle/bios/keys.c, mantle/bios/bios.c.)
//
// Golem is the room's BIOS
//
// When you switch a PC on, the processor behaves as in 1978: 16 bits, one megabyte. Its very first order is always at the same
// place, ffff0, and there lies the BIOS. That wakes the parts, says a line or two, fetches the first sector of the disk to the
// place 7c00, and jumps there. From then on it's the disk's turn. But the BIOS stays, as a servant: "write a letter", "read that
// sector", "how much memory is there?". A program asks with the order INT and a number, with its wishes in its boxes.
//
// In a room, GOLEM ITSELF is that servant. In the room's memory there's only a row of tiny pieces, one for each of the 256
// numbers, at fe000: each is the order VMCALL ("call the one who made this room"), and then "back to the program". The order
// stops the room, Mantle does what was asked, and the room goes on. From any other place this order is a mistake, as on a PC
// without rooms.
//
// EVERY PLACE THE ROOM NAMES IS LOOKED AT FIRST: peek and poke only ever touch the room's own memory. If it names a place
// outside, it reads ones, and what it writes is lost.
//
// Which kind of room it is, is in its note: 2 = one with this BIOS.

// (D_WAIT: until when the room waits, mantle/drives/disk.c)
enum { ROOM_PC = 67108864, KIND_PC = 2, B_AX = 0, B_CX = 8, B_DX = 16, B_BX = 24, B_BP = 40, B_SI = 48, B_DI = 56, SEG_ES = 0,
    SEG_CS = 1, SEG_SS = 2, SEG_DS = 3, ROM = 0xfe000, BIOS_START = 256 };

// The room's memory, piece by piece.
u8 nothing_[8];
// spot: our place for a place of the room. 0 = it isn't in its memory.
u8 *spot(u64 x)
{
    u64 p = room_place(x & 0xffffffff);
    if (p == nowhere()) {
        fill(nothing_, 255, 8);
        return nothing_;
    }
    return (u8 *)ram(p);
}
// peek1: read one byte of the room's memory.
u64 peek1(u64 x) { u8 *p = spot(x); return p[0]; }
// peek2: two bytes.
u64 peek2(u64 x) { return peek1(x) | peek1(x + 1) << 8; }
// peek4: four bytes.
u64 peek4(u64 x) { return peek2(x) | peek2(x + 2) << 16; }
// poke1: write one byte into the room's memory.
void poke1(u64 x, u64 v) { u8 *p = spot(x); p[0] = (u8)v; }
// poke2: two bytes.
void poke2(u64 x, u64 v) { poke1(x, v); poke1(x + 1, v >> 8); }
// poke4: four bytes.
void poke4(u64 x, u64 v) { poke2(x, v); poke2(x + 2, v >> 16); }
// The BIOS's own notes in the room, where every program expects them: 256 bytes from 400 (hex) on.
// pad1: one byte of these notes.   pad2: two.   pad_put1, pad_put2: write them.
u64 pad1(u64 x) { u8 *p = (u8 *)room_at + 0x400 + (x & 255); return p[0]; }
// pad2: two bytes of the pad, the place at 0x400 where a BIOS writes its notes.
u64 pad2(u64 x) { return pad1(x) | pad1(x + 1) << 8; }
// pad_put1: write one byte there.
void pad_put1(u64 x, u64 v) { u8 *p = (u8 *)room_at + 0x400 + (x & 255); p[0] = (u8)v; }
// pad_put2: write two.
void pad_put2(u64 x, u64 v) { pad_put1(x, v); pad_put1(x + 1, v >> 8); }

// The room's boxes: 16 bits of them, or half of that (ah and al).
// low: the lower 16 bits of a box.   low_put: write them.
u64 low(u64 box) { return get64(boxes + box) & 0xffff; }
// low_put: write only the low 16 bits of a register. The rest stays as it is.
void low_put(u64 box, u64 v) { put64(boxes + box, (get64(boxes + box) & 0xffffffffffff0000) | (v & 0xffff)); }
// box32: the low 32 bits of a register.
u64 box32(u64 box) { return get64(boxes + box) & 0xffffffff; }
// ah: the upper half of AX: there stands what a program wants from the BIOS.
u64 ah() { return low(B_AX) >> 8; }
// al: the lower half.
u64 al() { return low(B_AX) & 255; }
// ah_put: write the upper half.
void ah_put(u64 v) { low_put(B_AX, (v & 255) << 8 | al()); }
// al_put: write the lower half.
void al_put(u64 v) { low_put(B_AX, ah() << 8 | (v & 255)); }
// part_at: where a segment begins in memory.
u64 part_at(u64 seg) { return noted(0x6806 + seg * 2); }
// place_in: a place that is given as segment and distance.
u64 place_in(u64 seg, u64 at) { return part_at(seg) + (at & 0xffff); }
// The answer "it went wrong" (1) or "there was none" (64) stands in the flags, and those lie on the room's stack until the
// program goes on.
// flag: set one of the flags that the room's program will see when it goes on.
void flag(u64 bit, u64 on)
{
    u64 at = place_in(SEG_SS, noted(R_RSP) + 4); u64 f = peek2(at) & (bit ^ 0xffff);
    if (on) f = f | bit;
    poke2(at, f);
}
// went_wrong: the carry flag says whether a call went wrong.
void went_wrong(u64 yes_) { flag(1, yes_); }

// part_real: in this old way of working, a memory part begins at 16 times its number.
void part_real(u64 seg, u64 n) { note_(0x0800 + seg * 2, n); note_(0x6806 + seg * 2, n * 16); }

// CALL 10: THE SCREEN. 80 by 25 letters. There are eight pages; one is shown.
// page_place: where the letters of a page of the screen lie.
u64 page_place(u64 page) { return 0xb8000 + (page & 7) * 4096; }
// screen_number: write one of the screen chip's numbers.
void screen_number(u64 n, u64 v) { u8 *s = (u8 *)parts + P_SCREEN; s[n] = (u8)v; }
// cursor_shows: put the cursor of the screen chip where the pad says.
void cursor_shows()
{
    u64 page = pad1(0x62) & 7; u64 c = pad2(0x50 + page * 2); u64 at = page * 2048 + (c >> 8) * 80 + (c & 255);
    screen_number(12, page * 8); screen_number(13, 0); screen_number(14, at >> 8); screen_number(15, at);
}
