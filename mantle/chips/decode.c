// mantle/chips/decode.c: reading the room's orders: finding them, and the place they mean
// (It goes on in mantle/chips/steps.c.)
//
// Reading one order of the room, and doing it in its place
//
// Most of the room's memory is real memory: the processor reads and writes it at full speed, and Mantle hears nothing. But some
// places aren't memory at all, they are switches of a part: a write there DOES something. (The picture card's memory in its old
// picture modes, or the switches of the newer interrupt chip.) At such a place the wall has no page. The processor stops the
// room, and says WHERE it reached; but it doesn't say WHAT it wanted to write, or into which box the answer belongs. So Mantle
// has to read the order itself, byte by byte, as the processor does.
// That's this script.
//
// It knows the orders that programs use for such places: moving (mov, movzx, movsx, xchg), counting and comparing (add, or, adc,
// sbb, and, sub, xor, cmp, test, inc, dec, not, neg), and the ones for whole rows (stos, movs, lods, scas, also repeated). With
// 16, 32 and 64 bits. It doesn't know the ones with the big boxes (SSE).
//
// HOW A PART USES IT, when the room reached for the part's places "first" to "last" (last is the first place behind them):
//     if (!decode(first, last)) ...                       it's an order I don't know: do something else about it
//     while (1) {
//         if (decode_reads) decode_got(WHAT LIES AT decode_from);         decode_size bytes: 1, 2, 4 or 8
//         if (decode_writes) WRITE decode_value TO decode_to;             (first the reading, then the writing: some orders do both)
//         if (!decode_next()) break;                      the rest of a row, or: done, and the room goes on behind the order
//     }
// decode_from and decode_to are places of the room, as the part knows them; at least the first byte is between "first" and
// "last". The part must look at the others itself.

u64 decode_reads, decode_writes, decode_from, decode_to, decode_size, decode_value;      // what a part needs to know
enum { DE_STORE = 1, DE_LOAD = 2, DE_CHANGE = 3, DE_COUNT = 4, DE_SWAP = 5, DE_STOS = 6, DE_MOVS = 7, DE_LODS = 8, DE_SCAS = 9 };
// what kind of order it is (the list above): store a box; load one; change what lies there; count with a box; swap; and the four
// for rows
u64 decode_kind;
u64 decode_how;  // which counting: 0 add 1 or 2 adc 3 sbb 4 and 5 sub 6 xor 7 cmp 8 test 9 inc 10 dec 11 not 12 neg
// the box that takes part, how big; the number that takes part; is it stretched with its sign?
u64 decode_box, decode_box_size, decode_with, decode_signed;
u64 decode_first, decode_last;                             // the part's places
// 16, 32 or 64; the extra byte of 64 bits; how many bytes a place has; repeated? (0xf3 or 0xf2)
u64 decode_bits, decode_rex, decode_wide, decode_again;
u64 decode_seg;                                            // which memory part it reads from
u8 decode_bytes[16]; u64 decode_n, decode_bad;             // the order's bytes, and how many were read so far

// decode_byte: the next byte of the order. One can have at most 15.
u64 decode_byte() { if (decode_n > 14) { decode_bad = 1; return 0; } u64 b = decode_bytes[decode_n]; decode_n++; return b; }
// decode_many: a number of n bytes.
u64 decode_many(u64 n) { u64 v = 0; for (u64 i = 0; i < n; i++) v = v | decode_byte() << i * 8; return v; }
// decode_mask: all ones, so many bytes long.   decode_stretch: a number of n bytes, made longer with its sign (its highest bit
// goes on to the left).
u64 decode_mask(u64 n) { if (n > 7) return 0xffffffffffffffff; return ((u64)1 << n * 8) - 1; }
// decode_stretch: the same number in 64 bits, also if it's below 0.
u64 decode_stretch(u64 v, u64 n)
{
    v = v & decode_mask(n);
    if (n < 8 && v >> (n * 8 - 1) & 1) v = v | (0xffffffffffffffff ^ decode_mask(n));
    return v;
}

// THE BOXES. Number 4 is the stack's, and lies in the notebook. Boxes of one byte: 4 to 7 mean the second byte of 0 to 3 (ah, ch,
// dh, bh), but not when there's the extra byte of 64 bits.
// decode_whole: the whole box with this number.
u64 decode_whole(u64 i) { if (i == 4) return noted(R_RSP); return get64(boxes + i * 8); }
// decode_get: read a register, in the width that the order has.
u64 decode_get(u64 i, u64 n)
{
    if (n == 1 && !decode_rex && i > 3 && i < 8) return decode_whole(i - 4) >> 8 & 255;
    return decode_whole(i) & decode_mask(n);
}
// decode_put: put a number of n bytes into the room's box number i.
void decode_put(u64 i, u64 n, u64 v)                       // 4 bytes empty the upper half of the box, 1 and 2 leave it alone
{
    if (n == 1 && !decode_rex && i > 3 && i < 8) { i = i - 4; v = (decode_whole(i) & 0xffffffffffff00ff) | (v & 255) << 8; }
    else if (n < 4) v = (decode_whole(i) & (0xffffffffffffffff ^ decode_mask(n))) | (v & decode_mask(n));
    else v = v & decode_mask(n);
    if (i == 4) note_(R_RSP, v); else put64(boxes + i * 8, v);
}

// decode_find: what the program calls place x: where is that in the room? Like room_place (mantle/making/room.c), but the answer
// may lie outside the room's memory, and it looks if the program may write there.
// not_there() = there's nothing, or it may not; then decode_fault_ says what a real processor would tell the system.
// (no place in any PC has that number. 7ffffff1 would be one of the last bytes of a room of 2 GB)
// not_there: that number. (Not an enum: GitHub's compiler cuts those off at 32 bits.)
u64 not_there() { return 0xfffffffffffff1; }
u64 decode_fault_;
u64 decode_find(u64 x, u64 to_write)
{
    if (!(noted(R_CR0) >> 31)) return x & 0xffffffff;
    u64 floors = 4; u64 bits = 9; u64 each = 8;
    if (!(noted(R_LONG) >> 10 & 1)) {
        x = x & 0xffffffff;
        if (noted(R_CR4) >> 5 & 1) floors = 3; else {
            floors = 2; bits = 10; each = 4;
        }
    }
    u64 old_top = floors == 3; u64 user = (noted(0x4818) >> 5 & 3) == 3; decode_fault_ = to_write * 2 + user * 4;
    u64 at = noted(R_CR3) & 0xffffffffff000; if (floors == 3) at = noted(R_CR3) & 0xffffffe0;
    while (floors) {
        floors--; u64 low_ = 12 + floors * bits;
        u64 p = at + (x >> low_ & (((u64)1 << bits) - 1)) * each;
        if (p + each > room_size) return not_there();
        u64 l = 0; if (each == 4) l = get32(ram(p)); else l = get64(ram(p)); if (!(l & 1)) return not_there();
        // (the four numbers at the top of the old tree with three floors say nothing about what may be done)
        if (!(old_top && floors == 2) && ((to_write && !(l & 2) && (user || noted(R_CR0) >> 16 & 1)) || (user && !(l & 4)))) {
            decode_fault_ = decode_fault_ | 1;
            return not_there();
        }
        at = l & 0xffffffffff000;
        if (!floors || (floors < 3 && l >> 7 & 1)) {
            u64 page = ((u64)1 << low_) - 1;
            return (at & (page ^ 0xffffffffff000)) + (x & page);
        }
    }
    return not_there();
}
// decode_no_page: tell the room's system "there's no page at x", as a real processor does. Then it can bring one, and the order
// is tried again.
void decode_no_page(u64 x) { put64(boxes + 128, x); note_(0x4018, decode_fault_); note_(PUT_IN, 0x80000b0e); }
// decode_byte_at: where byte number i of a piece at p lies. If the piece goes over the edge of its page, the rest lies in another
// page, "over": the program's next page can be anywhere, and what lies behind p may belong to somebody else.
u64 decode_byte_at(u64 p, u64 over, u64 i) { if (p % PAGE + i < PAGE) return p + i; return over + p % PAGE + i - PAGE; }
// decode_ram, decode_ram_put: ordinary memory of the room, for the other end of a row. Outside of it: ones, and what's written is
// lost.
u64 decode_ram(u64 p, u64 over, u64 n)
{
    u64 v = 0;
    for (u64 i = 0; i < n; i++) {
        u64 b = 255; u64 at = decode_byte_at(p, over, i);
        if (at < room_size) {
            u8 *m = (u8 *)ram(at); b = m[0];
        }
        v = v | b << i * 8;
    }
    return v;
}
// decode_ram_put: write to the room's memory, never beyond its end.
void decode_ram_put(u64 p, u64 over, u64 n, u64 v)
{
    for (u64 i = 0; i < n; i++) {
        u64 at = decode_byte_at(p, over, i);
        if (at < room_size) {
            u8 *m = (u8 *)ram(at); m[0] = (u8)(v >> i * 8);
        }
    }
}
// decode_mine: is this the place we are here for?
u64 decode_mine(u64 p) { return p >= decode_first && p < decode_last; }

// decode_base: where a memory part begins. In 64 bits only fs (4) and gs (5) count.   decode_line: part and place together: one
// number.
u64 decode_base(u64 seg) { if (decode_bits == 64 && seg < 4) return 0; return noted(0x6806 + seg * 2); }
// decode_line: the place that the order names, with its segment.
u64 decode_line(u64 seg, u64 x)
{
    x = decode_base(seg) + (x & decode_mask(decode_wide));
    if (decode_bits < 64) x = x & 0xffffffff;
    return x;
}

// decode_place: which place does the order mean? Behind most orders comes a byte that says it: a place out of boxes, and a number
// to add.
// decode_later: "counted from the end of this order", which isn't known yet.
u64 decode_later;
u64 decode_place(u64 mod, u64 rm, u64 seg_said)
{
    u64 x = 0; u64 seg = 3; decode_later = 0;
    if (decode_wide == 2) {                                // 16 bits: eight fixed ways: bx+si bx+di bp+si bp+di si di bp bx
        if (rm < 2 || rm == 7) x = decode_whole(3);
        if (rm == 2 || rm == 3 || (rm == 6 && mod)) { x = decode_whole(5); seg = 2; }
        if (rm == 0 || rm == 2 || rm == 4) x = x + decode_whole(6);
        if (rm == 1 || rm == 3 || rm == 5) x = x + decode_whole(7);
        if (mod == 1) x = x + decode_stretch(decode_byte(), 1);
        if (mod == 2 || (!mod && rm == 6)) x = x + decode_many(2);
    } else {
        u64 b = rm; u64 none = 0;
        if (rm == 4) {                                     // another byte: a box, plus a second one taken 1, 2, 4 or 8 times
            u64 s = decode_byte(); b = s & 7;
            u64 second = (s >> 3 & 7) | (decode_rex >> 1 & 1) << 3;
            if (second != 4) x = decode_whole(second) << (s >> 6);
            if (b == 5 && !mod) none = 1;
        } else if (rm == 5 && !mod) { none = 1; if (decode_bits == 64) decode_later = 1; }
        if (none) x = x + decode_stretch(decode_many(4), 4);
        else { x = x + decode_whole(b | (decode_rex & 1) << 3); if ((b == 4 || b == 5) && !(decode_rex & 1)) seg = 2; }
        if (mod == 1) x = x + decode_stretch(decode_byte(), 1);
        if (mod == 2) x = x + decode_stretch(decode_many(4), 4);
    }
    if (seg_said < 6) seg = seg_said;
    decode_seg = seg; return x;
}
