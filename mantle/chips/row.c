// mantle/chips/row.c: a row of bytes to a port, or from one: which place in memory does the order mean?
//
// Most orders for a port carry one number in a box. Two of them (ins and outs, mostly repeated) carry bytes straight between the
// port and the memory: from the place in rdi on, or the one in rsi. So disks and old network cards are read. The processor stops
// the room and says which port. But which place?
//
// SOME PROCESSORS WRITE THAT DOWN, SOME DON'T. Whether they do says bit 54 of their number 480 (row_told, set in
// mantle/keeping/notebook.c). Before 1 January 2027 Mantle never asked. Where the bit is 0, the two lines hold leftovers, and the
// bytes went to a wrong place in the room (seen on GitHub's computers, where somebody else's room maker lies below ours).
//
// SO THE PLACE IS ALWAYS WORKED OUT HERE, the same way for both kinds: out of the box, and the memory part it counts from. Only
// two small things come from the processor if it tells them, and from the order's own bytes if it doesn't: how wide a place is
// (16, 32 or 64 bits), and which memory part is meant.
//
// AND THE QUESTIONS OF A REAL PROCESSOR ARE ASKED. The room is stopped before the processor asks whether the place is inside that
// memory part, and whether the program may read or write there. (If the part isn't there at all, no place is written down either,
// whatever bit 54 says.) So that's asked here. The pages are asked afterwards, in mantle/making/room.c.
//
// Nothing is ever guessed: if the bytes don't fit to what the processor said about the stop, the room ends.

// how wide a place is, as a number of ones; the memory part (0 es, 1 cs, 2 ss, 3 ds, 4 fs, 5 gs); where the row begins, for the
// program; and how many bytes from there on are still in that part, without beginning at 0 again
u64 row_mask, row_seg, row_from, row_fits;

// row_bytes: how wide, and which part, out of the order's own bytes. The answer: how many bytes a place has. 0 = this isn't the
// order that the processor spoke of.
u64 row_bytes(u64 bytes, u64 more)
{
    u64 got = decode_fetch(); u64 other = 0; u64 short_ = 0; u64 again = 0; u64 op = 0; u64 on = 1; row_seg = 3;
    while (on && !decode_bad) {
        op = decode_byte();
        if (op == 0x66) other = 1;
        else if (op == 0x67) short_ = 1;
        else if (op == 0xf2 || op == 0xf3) again = 1;
        else if (op == 0x64 || op == 0x65) row_seg = op & 7;
        // (in 64 bits these four mean nothing any more, and neither does the extra byte of 64 bits: no port is that wide)
        else if (op == 0x26 || op == 0x2e || op == 0x36 || op == 0x3e) { if (decode_bits < 64) row_seg = op >> 3 & 3; }
        else if (decode_bits < 64 || op >> 4 != 4) on = 0;
    }
    // 6c, 6d: from the port. 6e, 6f: to it. An even number: one byte each
    u64 n = 1; u64 small_ = decode_bits == 16;
    if (op & 1) { n = 4; if (small_ != other) n = 2; }
    if (decode_bad || decode_n > got || decode_n != noted(ORDER_LENGTH) || op >> 2 != 0x1b) return 0;
    if (n != bytes || (op < 0x6e) != (more >> 3 & 1) || again != (more >> 5 & 1)) return 0;
    if (!short_) return decode_bits / 8;
    if (decode_bits == 32) return 2;
    return 4;
}
// row_read: how wide a place is, and which memory part: row_mask and row_seg. "more" is what the processor said about the stop. 0
// = it can't be known.
u64 diag_[72]; u64 diag_many;
u64 row_read(u64 bytes, u64 more)
{
    decode_way(); u64 wide = 0;
    if (diag_many < 12) { u64 k = diag_many * 6; diag_[k] = noted(0x440e); diag_[k + 1] = noted(0x640a); diag_[k + 2] = row_bytes(bytes, more); diag_[k + 3] = row_seg; diag_[k + 4] = noted(ORDER_LENGTH); diag_[k + 5] = more; diag_many++; }
    if (row_told) {
        u64 says = noted(0x440e); u64 kind = says >> 7 & 7;
        if (kind < 3) wide = 2 << kind;
        row_seg = says >> 15 & 7;
    } else wide = row_bytes(bytes, more);
    if (more >> 3 & 1) row_seg = 0;                        // (what comes from a port always goes to es)
    if (!wide || row_seg > 5) return 0;
    row_mask = decode_mask(wide); return 1;
}
// row_place: where does the row begin? row_from and row_fits. 0 = a real processor wouldn't do it, and the room was told so.
void fault(u64 n);                                         // further down: mantle/making/room.c
u64 row_place(u64 bytes, u64 in_)
{
    u64 x = get64(boxes + 48 + in_ * 8) & row_mask; u64 no = 0; row_fits = row_mask - x;
    row_from = decode_base(row_seg) + x;
    if (decode_bits == 64) {
        // (no edges any more. But the upper 17 bits must all be the same)
        u64 a = row_from >> 47; u64 z = (row_from + bytes - 1) >> 47;
        if (a != z || (a && a != 0x1ffff)) { fault(13); return 0; }
    } else {
        u64 kind = noted(0x4814 + row_seg * 2); u64 most = noted(0x4800 + row_seg * 2) & 0xffffffff;
        u64 code = kind >> 3 & 1; u64 whole = most == 0xffffffff;
        // it isn't there at all; or only to be read; or only to be run. (As in 1981, or as a program of that time inside a newer
        // system, code may be written on too)
        no = kind >> 16 & 1; u64 old = !(noted(R_CR0) & 1) || noted(R_FLAGS) >> 17 & 1;
        if (!(kind & 2) && (in_ || code)) no = 1;
        if (in_ && code && !old) no = 1;
        // a part that grows downwards: everything ABOVE its edge belongs to it
        if (!code && kind >> 2 & 1) {
            if (x <= most) no = 1;
            most = 0xffff; if (kind >> 14 & 1) most = 0xffffffff;
        }
        // (4 GB long: there's no edge, and behind the last byte comes the first one)
        if (!whole && (x > most || bytes - 1 > most - x)) no = 1;
        if (no) { fault(13 - (row_seg == 2)); return 0; }
        if (most - x < row_fits) row_fits = most - x;
        row_from = row_from & 0xffffffff;
    }
    if (row_fits + 1) row_fits++;                          // (the number of bytes, not the last one)
    return 1;
}
// row_byte: where byte number i of a piece lies, for the program.
u64 row_byte(u64 i) { u64 at = row_from + i; if (decode_bits < 64) at = at & 0xffffffff; return at; }
