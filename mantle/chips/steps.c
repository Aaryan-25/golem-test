// mantle/chips/steps.c: reading the room's orders: which one it is, and doing it
// (It belongs to mantle/chips/decode.c, which says what all of it is about.)

// decode_sum: count, and set the room's flags as the processor would: carry (1), even (4), carry in the middle (16), zero (64),
// below zero (128), too big (2048).
u64 decode_sum(u64 how, u64 a, u64 b, u64 n)
{
    u64 m = decode_mask(n); u64 top = n * 8 - 1; u64 f = noted(R_FLAGS); u64 c = f & 1; u64 r = 0;
    u64 carry = 0; u64 over = 0; a = a & m; b = b & m;
    if (how == 11) return a ^ m;                           // (not: the only one that leaves the flags alone)
    if (how == 9 || how == 10) b = 1;
    if (how == 12) { b = a; a = 0; }
    u64 plus = how == 0 || how == 2 || how == 9;
    u64 minus = how == 3 || how == 5 || how == 7 || how == 10 || how == 12;
    if (how != 2 && how != 3) c = 0;
    if (plus) { r = (a + b + c) & m; carry = r < a || (c && r == a); over = (a ^ r) & (b ^ r); }
    if (minus) { r = (a - b - c) & m; carry = a < b || (c && a == b); over = (a ^ b) & (a ^ r); }
    if (how == 1) r = a | b;
    if (how == 4 || how == 8) r = a & b;
    if (how == 6) r = a ^ b;
    if (how == 9 || how == 10) carry = f & 1;              // (counting by one leaves the carry alone)
    u64 even = 1; for (u64 i = 0; i < 8; i++) even = even ^ (r >> i & 1);
    u64 zero = r == 0;
    f = (f & 0xfffffffffffff72a) | carry | even << 2 | zero << 6 | (r >> top & 1) << 7 | (over >> top & 1) << 11;
    if (plus || minus) f = f | ((a ^ b ^ r) >> 4 & 1) << 4;
    note_(R_FLAGS, f); return r;
}

// decode_over: does a piece at place x of the program go over the edge of its page? Then look up the next page as well, and
// whether the program may touch it. 0 = it may not, and the room was told so.
u64 decode_from_over, decode_to_over;                      // those next pages, for the two ends of a row
u64 decode_over(u64 x, u64 to_write, u64 *over)
{
    *over = 0;
    if (x % PAGE + decode_size <= PAGE) return 1;
    x = x - x % PAGE + PAGE; if (decode_bits < 64) x = x & 0xffffffff;
    *over = decode_find(x, to_write);
    if (*over == not_there()) { decode_no_page(x); return 0; }
    return 1;
}

// decode_row: get the next piece of a row ready: where from, where to. 0 = one of the two isn't there, and the room was told so.
u64 decode_page_from, decode_page_to;                      // the pages it's in now
u64 decode_row()
{
    decode_reads = 0; decode_writes = 0; u64 from = 0; u64 to = 0; u64 k = decode_kind;
    if (k == DE_MOVS || k == DE_LODS) {
        u64 x = decode_line(decode_seg, decode_whole(6)); from = decode_find(x, 0);
        if (from == not_there()) {
            decode_no_page(x);
            return 0;
        }
        if (!decode_over(x, 0, &decode_from_over)) return 0;
    }
    if (k != DE_LODS) {
        u64 x = decode_line(0, decode_whole(7)); to = decode_find(x, k != DE_SCAS);
        if (to == not_there()) {
            decode_no_page(x);
            return 0;
        }
        if (!decode_over(x, k != DE_SCAS, &decode_to_over)) return 0;
    }
    if (k == DE_SCAS) from = to;
    decode_from = from; decode_to = to; decode_page_from = from / PAGE; decode_page_to = to / PAGE;
    if (k != DE_STOS) decode_reads = decode_mine(from);
    if (k == DE_STOS || k == DE_MOVS) decode_writes = decode_mine(to);
    if (k == DE_STOS) decode_value = decode_whole(0) & decode_mask(decode_size);
    if (k == DE_MOVS && !decode_reads) decode_value = decode_ram(from, decode_from_over, decode_size);
    return 1;
}

// decode: read the order at which the room stands. 1 = understood. 0 = not, and nothing was changed.
// decode_code: where do the bytes of an order lie in our memory? In the room's memory, or in the chip with its firmware
// (mantle/making/uefi.c), which a UEFI runs from at the beginning. 0 = nowhere.
u64 uefi_flash(u64 p);                                     // further down: mantle/making/uefi.c
u64 decode_code(u64 p, u64 *piece)
{
    if (p < room_size) { if (piece[0] > room_size - p) piece[0] = room_size - p; return ram(p); }
    return uefi_flash(p);                                  // (it ends where a page ends, and a piece never goes over a page)
}
// decode_way: does the room run with 16, 32 or 64 bits now?
void decode_way()
{
    u64 cs = noted(0x4816); decode_bits = 16; if (cs >> 14 & 1) decode_bits = 32;
    if (cs >> 13 & 1 && noted(R_LONG) >> 10 & 1) decode_bits = 64;
}
// decode_fetch: the bytes of the order at which the room stands: at most 15, and they may lie across two pages. The answer: how
// many could be read.
u64 decode_fetch()
{
    u64 at = noted(R_RIP); if (decode_bits < 64) at = (noted(0x6808) + at) & 0xffffffff;
    u64 got = 0; decode_n = 0; decode_bad = 0;
    while (got < 15) {
        u64 p = decode_find(at + got, 0);
        if (p == not_there()) break;
        u64 piece = PAGE - (at + got) % PAGE;
        if (piece > 15 - got) piece = 15 - got;
        u64 lies = decode_code(p, &piece);
        if (!lies) break;
        copy(decode_bytes + got, (u8 *)lies, piece); got = got + piece;
    }
    return got;
}
// decode: read one order of the room, find out what it does with a place that isn't memory, and what the room expects next. This
// is needed because the processor only tells us where, not what.
u64 decode(u64 first, u64 last)
{
    decode_first = first; decode_last = last; decode_reads = 0; decode_writes = 0; decode_n = 0;
    decode_bad = 0; decode_rex = 0; decode_again = 0; decode_signed = 0; decode_later = 0;
    decode_how = 0; decode_with = 0; decode_kind = 0;
    // (it wasn't an order: the processor was just telling the room of something, and its stack lies there)
    if (noted(HALF_TOLD) >> 31 & 1) return 0;
    decode_way(); u64 got = decode_fetch();
    // the bytes that may stand in front: other size, other memory part, repeat, extra byte
    u64 other = 0; u64 other_place = 0; u64 seg = 9; u64 op = 0; u64 more = 1;
    while (more && !decode_bad) {
        op = decode_byte();
        if (op == 0x66) other = 1;
        else if (op == 0x67) other_place = 1;
        else if (op == 0xf2 || op == 0xf3) decode_again = op;
        else if (op == 0x26 || op == 0x2e || op == 0x36 || op == 0x3e) seg = op >> 3 & 3;
        else if (op == 0x64 || op == 0x65) seg = op & 7;
        else if (op != 0xf0) more = 0;
    }
    if (decode_bits == 64 && op >> 4 == 4) { decode_rex = op; op = decode_byte(); }
    u64 n = 4; u64 small_ = decode_bits == 16; if (small_ != other) n = 2;
    if (decode_rex & 8) n = 8;
    decode_wide = decode_bits / 8; if (other_place) { if (decode_bits == 32) decode_wide = 2; else decode_wide = 4; }
    u64 two = 0; if (op == 0x0f) { two = 1; op = decode_byte(); }
    decode_size = n; if (!(op & 1)) decode_size = 1;       // (nearly always: even number = one byte)
    decode_box_size = decode_size; u64 kind = 0;

    // the rows, and the few with the place right behind them
    if (!two && (op == 0xa4 || op == 0xa5 || (op >= 0xaa && op <= 0xaf))) {
        kind = DE_MOVS; if (op > 0xa9) kind = DE_STOS;
        if (op > 0xab) kind = DE_LODS;
        if (op > 0xad) kind = DE_SCAS;
        decode_kind = kind; decode_seg = 3; if (seg < 6) decode_seg = seg;
        if (decode_bad || decode_n > got || (decode_again && !(decode_whole(1) & decode_mask(decode_wide)))) return 0;
        // (the room was told of a page that isn't there: that's an answer too, and decode_next leaves it at that)
        if (!decode_row()) return 1;
        return decode_reads || decode_writes;
    }
    if (!two && op >= 0xa0 && op <= 0xa3) {
        kind = DE_LOAD; if (op > 0xa1) kind = DE_STORE;
        decode_box = 0; decode_seg = 3; if (seg < 6) decode_seg = seg;
        decode_from = decode_many(decode_wide); decode_with = decode_get(0, decode_size);
    } else {
        // all the others: the byte that says which box and which place, and sometimes a number behind it
        u64 with_number = 0; u64 way = 0;  // way: this order means different things, and the box's number says which
        if (two) {
            if (op == 0xb6 || op == 0xb7 || op == 0xbe || op == 0xbf) {
                kind = DE_LOAD; decode_box_size = n; decode_size = 1 + (op & 1);
                decode_signed = op > 0xb9;
            }
            if (op == 0xc3 && !other) { kind = DE_STORE; decode_size = n; }
        } else {
            if (op < 0x40 && (op & 7) < 4) { decode_how = op >> 3; kind = DE_CHANGE; if (op & 2) kind = DE_COUNT; }
            if (op == 0x84 || op == 0x85) { decode_how = 8; kind = DE_CHANGE; }
            if (op == 0x86 || op == 0x87) kind = DE_SWAP;
            if (op == 0x88 || op == 0x89) kind = DE_STORE;
            if (op == 0x8a || op == 0x8b) kind = DE_LOAD;
            if (op == 0xc6 || op == 0xc7) { kind = DE_STORE; with_number = decode_size; way = 1; }
            if (op == 0x63 && decode_bits == 64) { kind = DE_LOAD; decode_box_size = n; decode_size = 4; decode_signed = 1; }
            if (op == 0x80 || op == 0x81 || op == 0x83) {
                kind = DE_CHANGE; with_number = decode_size;
                if (op == 0x83) with_number = 1;
                way = 2;
            }
            if (op == 0xf6 || op == 0xf7) { kind = DE_CHANGE; way = 3; }
            if (op == 0xfe || op == 0xff) { kind = DE_CHANGE; way = 4; }
        }
        if (!kind) return 0;
        // (3 = no place at all, only boxes)
        u64 b = decode_byte(); u64 mod = b >> 6; u64 which = b >> 3 & 7; if (mod == 3) return 0;
        decode_from = decode_place(mod, b & 7, seg); decode_box = which | (decode_rex >> 2 & 1) << 3;
        if (way == 1 && which) return 0;
        if (way == 2) decode_how = which;
        if (way == 3) {
            if (which == 1 || which > 3) return 0;
            decode_how = 9 + which;
            if (!which) {
                decode_how = 8; with_number = decode_size;
            }
        }
        if (way == 4) { if (which > 1) return 0; decode_how = 9 + which; }
        if (with_number > 4) with_number = 4;
        if (with_number) decode_with = decode_stretch(decode_many(with_number), with_number) & decode_mask(decode_size);
        else decode_with = decode_get(decode_box, decode_size);
    }
    if (decode_bad || decode_n > got) return 0;
    if (decode_later) decode_from = decode_from + noted(R_RIP) + decode_n;
    decode_from = decode_find(decode_line(decode_seg, decode_from), 0);
    if (decode_from == not_there() || !decode_mine(decode_from)) return 0;
    decode_to = decode_from; decode_kind = kind; decode_reads = kind != DE_STORE;
    if (kind == DE_STORE) { decode_writes = 1; decode_value = decode_with; }
    return 1;
}

// decode_got: this lay at decode_from. Put it where it belongs, or count with it (then decode_value is what goes back).
void decode_got(u64 v)
{
    u64 k = decode_kind; u64 n = decode_size; v = v & decode_mask(n);
    if (k == DE_LOAD) { if (decode_signed) v = decode_stretch(v, n); decode_put(decode_box, decode_box_size, v); }
    if (k == DE_LODS) decode_put(0, n, v);
    if (k == DE_CHANGE) {
        decode_value = decode_sum(decode_how, v, decode_with, n);
        decode_writes = decode_how != 7 && decode_how != 8;
    }
    if (k == DE_COUNT) { u64 r = decode_sum(decode_how, decode_with, v, n); if (decode_how != 7) decode_put(decode_box, n, r); }
    if (k == DE_SWAP) { decode_value = decode_with; decode_writes = 1; decode_put(decode_box, n, v); }
    if (k == DE_MOVS) { decode_value = v; if (!decode_writes) decode_ram_put(decode_to, decode_to_over, n, v); }
    if (k == DE_SCAS) decode_sum(7, decode_whole(0), v, n);
}
// decode_step: one of the two boxes that walk along a row: forward, or back if the room's switch for that (1024 in the flags) is
// on.
void decode_step(u64 i)
{
    u64 v = decode_whole(i); u64 x = v + decode_size; if (noted(R_FLAGS) >> 10 & 1) x = v - decode_size;
    decode_put(i, decode_wide, x);
}
// decode_next: this piece is done. 1 = there's another one, and it's ready. 0 = nothing more to do now: the room goes on. (A long
// row ends here at the edge of each page, and the room begins the rest itself. So nobody can keep Golem busy with a row that
// never ends.)
u64 decode_next()
{
    if (noted(PUT_IN) == 0x80000b0e) return 0;             // the room was told that a page is missing: it tries this order again
    if (decode_kind >= DE_STOS) {
        if (decode_kind == DE_MOVS || decode_kind == DE_LODS) decode_step(6);
        if (decode_kind != DE_LODS) decode_step(7);
        if (decode_again) {
            decode_put(1, decode_wide, decode_whole(1) - 1);
            u64 on = (decode_whole(1) & decode_mask(decode_wide)) != 0;
            u64 equal = noted(R_FLAGS) >> 6 & 1; u64 want = decode_again == 0xf3;
            if (decode_kind == DE_SCAS && equal != want) on = 0;      // (searching ends when it's found)
            if (on) {
                // still in the same pages? Then the places only go on by one piece, and nothing has to be looked up again
                u64 d = decode_size; if (noted(R_FLAGS) >> 10 & 1) d = 0 - d;
                if (decode_from) {
                    decode_from = decode_from + d;
                    if (decode_from / PAGE != decode_page_from || decode_from % PAGE + decode_size > PAGE) return 0;
                }
                if (decode_to) {
                    decode_to = decode_to + d;
                    if (decode_to / PAGE != decode_page_to || decode_to % PAGE + decode_size > PAGE) return 0;
                }
                // (with 16 bits, a place begins again at 0 behind its last one)
                if (!(decode_whole(6 + (decode_kind != DE_LODS)) & decode_mask(decode_wide) & 0xfff)) return 0;
                if (decode_kind == DE_MOVS && !decode_reads) decode_value = decode_ram(decode_from, decode_from_over,
                    decode_size);
                return 1;
            }
            if ((decode_whole(1) & decode_mask(decode_wide)) && decode_kind != DE_SCAS) return 0;
        }
    }
    u64 r = noted(R_RIP) + decode_n; if (decode_bits < 64) r = r & 0xffffffff;
    note_(R_RIP, r); u64 not_now = noted(NOT_NOW); if (not_now & 3) note_(NOT_NOW, not_now & 0xfffffffc);
    return 0;
}
