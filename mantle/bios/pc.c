// mantle/bios/pc.c: the BIOS of a room: how much memory there is, and questions about the PC
// (It belongs to mantle/bios/tools.c, which says what all of it is about.)

// CALL 15: MEMORY, and other questions about the PC.
u64 memory_from, memory_long, memory_kind;
// memory_row: one line of the list of memory: from where, how much, and whether it's free.
void memory_row(u64 i)                                     // the list of memory: which pieces are free (1), and which aren't (2)
{
    memory_kind = 2;
    if (i == 0) { memory_from = 0; memory_long = 0x9fc00; memory_kind = 1; }
    if (i == 1) { memory_from = 0x9fc00; memory_long = 0x400; }
    if (i == 2) { memory_from = 0xf0000; memory_long = 0x10000; }
    if (i == 3) { memory_from = 0x100000; memory_long = room_size - 0x100000; memory_kind = 1; }
}
// list_place: in call 87's list a place is written in three pieces.
u64 list_place(u64 l) { return peek2(l) | peek1(l + 2) << 16 | peek1(l + 5) << 24; }
// call_pc: the BIOS's part about the PC itself (call 15): how much memory, copying, waiting, the mouse.
u64 call_pc()                                              // 0 = not done yet: ask again after the next interruption
{
    u64 what = ah(); u64 ax = low(B_AX); u64 above = (room_size - 0x100000) / 1024;
    if (ax == 0xe820 && box32(B_DX) == 0x534d4150) {
        u64 i = box32(B_BX); if (i > 3 || box32(B_CX) < 20) { ah_put(0x86); went_wrong(1); return 1; }
        memory_row(i); u64 to = place_in(SEG_ES, low(B_DI)); poke4(to, memory_from);
        poke4(to + 4, 0); poke4(to + 8, memory_long); poke4(to + 12, 0);
        poke4(to + 16, memory_kind);
        i++; if (i > 3) i = 0;
        put64(boxes + B_AX, 0x534d4150); put64(boxes + B_BX, i); put64(boxes + B_CX, 20); went_wrong(0); return 1;
    }
    if (ax == 0xe801) {
        u64 a = above;
        if (a > 0x3c00) a = 0x3c00;
        u64 b = (above - a) / 64; low_put(B_AX, a); low_put(B_CX, a); low_put(B_BX, b);
        low_put(B_DX, b); went_wrong(0);
        return 1;
    }
    if (what == 0x88) { if (above > 0xfc00) above = 0xfc00; low_put(B_AX, above); went_wrong(0); return 1; }
    // an old switch for the memory above 1 MB: here it's always on
    if (what == 0x24 && al() < 4) {
        if (al() == 2) al_put(1);
        if (al() == 3) low_put(B_BX, 3);
        ah_put(0); went_wrong(0);
        return 1;
    }
    if (what == 0x87) {  // "copy this for me", from anywhere to anywhere. A list says from where (16) and to where (24)
        u64 l = place_in(SEG_ES, low(B_SI)); u64 n = low(B_CX) * 2; u64 from = list_place(l + 18); u64 to = list_place(l + 26);
        u64 fine = low(B_CX) <= 0x8000 && from + n <= room_size && to + n <= room_size;
        if (fine) {
            u8 t[256];
            for (u64 i = 0; i < n; i = i + 256) {
                u64 k = n - i;
                if (k > 256) k = 256;
                ram_out(from + i, t, k); ram_in(to + i, t, k);
            }
            ah_put(0);
        } else ah_put(2);
        went_wrong(!fine); return 1;
    }
    if (what == 0x86) {                                    // "wait so long" (millionths of a second)
        u64 now = room_ticks(); u64 end = disk_(D_WAIT);
        if (!end) {
            end = now + (low(B_CX) << 16 | low(B_DX)) * ticks_ms / 1000 + 1;
            put64(room_note + NOTE_DISK + D_WAIT, end);
        }
        if (!is_over(now, end)) return 0;
        put64(room_note + NOTE_DISK + D_WAIT, 0); went_wrong(0); return 1;
    }
    if (what == 0xc2) {                                    // the mouse (mantle/chips/mouse.c)
        u64 bh_ = low(B_BX) >> 8; u64 r = mouse_bios(al(), bh_); ah_put(r); went_wrong(r != 0);
        if (al() == 1) low_put(B_BX, 0xaa);
        if (al() == 4) low_put(B_BX, low(B_BX) & 255);
        if (al() == 6 && !bh_) {
            low_put(B_BX, (low(B_BX) & 0xff00) | mouse_(M_ON) << 5 | mouse_(M_TWICE) << 4);
            low_put(B_CX, mouse_(M_FINE)); low_put(B_DX, mouse_(M_RATE));
        }
        if (al() == 7) mouse_put(M_HANDLER, noted(0x0800) << 16 | low(B_BX));
        return 1;
    }
    if (what == 0x90 || what == 0x91) { ah_put(0); went_wrong(0); return 1; }
    if (what != 0x4f) ah_put(0x86);                        // "I don't know that"
    went_wrong(1); return 1;
}
