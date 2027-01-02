// drivers/usb/pipe.c: a pipe for pictures and sound, beside the firmware's driver
// (It belongs to drivers/usb/beside.c, which says what all of it is about.)

// ---- The pipe
// be_kept_pipe: what the controller keeps about our pipe.
u64 be_kept_pipe() { return be_kept + be_where * xh_note_size; }
// be_piece: where in our memory piece number i lies.
u64 be_piece(u64 i) { return bm + BM_PIECES + i * 4096; }
// be_free: the second place for answers off. Not if the controller may still write there.
void be_free(u64 sure)
{
    give(be_before); be_before = 0; if (sure) xh_put(be_clock + 8, 0); else be_stuck = 1; be_on = 0;
}
// be_begin: one more pipe for the device. "pipe" as the device says it; "size": how big a parcel, "times" how many of them at a
// tick (1 to 3); "pace": one tick every 2^pace eighths of a thousandth of a second. 1 = it's open.
u64 be_begin(u64 pipe, u64 size, u64 times, u64 pace)
{
    be_where = (pipe & 15) * 2 + (pipe >> 7);
    xh_why = (u8 *)"the last pipe didn't close well: restart the PC first";
    if (be_stuck || be_broken) return 0;
    xh_why = (u8 *)"the firmware has that pipe open already"; if (get32(be_kept_pipe()) & 7) return 0;
    u64 n = 0; xh_why = (u8 *)"there isn't enough memory";
    if (!bm) {
        u64 got = 0xffffffff; if (ask(boot, 40, 1, 4, BM_ALL / 4096 + 16, (u64)&got, 0, 0)) return 0;
        bm = (got + 65535) / 65536 * 65536; fill((u8 *)bm, 0, BM_ALL);
    }
    fill((u8 *)bm + BM_ROW, 0, BM_ALL - BM_ROW);
    for (u64 i = 0; i < be_tables; i++) n = n + (get32(be_table + i * 16 + 8) & 0xffff) * 16;
    be_before = take(n); if (!be_before) return 0;
    // the second place for answers
    be_seen = 0; be_seen_turn = 1; put64(bm + BM_NOTE, bm + BM_ANSWERS); put32(bm + BM_NOTE + 8, BE_ANSWERS); xh_put(be_clock, 0);
    xh_put(be_clock + 8, 1); xh_put_long(be_clock + 24, bm + BM_ANSWERS); xh_put_long(be_clock + 16, bm + BM_NOTE);
    // What we hand over: the part about the device as it is, only "how many pipes" may grow; and the part about our pipe. (1 = a
    // stream out, 5 = a stream in)
    u64 h = bm + BM_HAND; put32(h + 4, 1 | (u64)1 << be_where);
    copy((u8 *)h + xh_note_size, (u8 *)be_kept, 16); u64 first = get32(be_kept);
    if (first >> 27 < be_where) first = (first & 0x7ffffff) | be_where << 27;
    put32(h + xh_note_size, first); put32(h + xh_note_size + 12, 0);
    u64 p = h + (be_where + 1) * xh_note_size; u64 kind = 1;
    if (pipe >> 7) kind = 5;
    put32(p, pace << 16); put32(p + 4, kind << 3 | (times - 1) << 8 | size << 16);
    put64(p + 8, (bm + BM_ROW) | 1); put32(p + 16, size * times | (size * times) << 16); be_at = 0; be_turn = 1;
    u8 o[16]; put64((u64)o, h); put64((u64)o + 8, ((u64)XN_PIPES << 10 | be_slot << 24) << 32);
    if (be_orders((u64)o, 1) && (get32(be_kept_pipe()) & 7) == BE_RUNS) { be_on = 1; return 1; }
    be_free(!be_broken); return 0;
}
// be_add: piece number be_at of the stream goes on its way: "size" bytes at be_piece(be_at), in parcels of "each". (Bit 31: as
// soon as you can. 32: tell us when it's done. 1 << 22: at the second place.)
void be_add(u64 size, u64 each)
{
    u64 p = bm + BM_ROW + be_at * 16; u64 last_ = 0; if (size) last_ = (size - 1) / each;
    put64(p, be_piece(be_at)); put32(p + 8, size | 1 << 22);
    put32(p + 12, (u64)1 << 31 | last_ << 16 | (u64)XN_STREAM << 10 | 32 | be_turn); be_at++;
    if (be_at == BE_MANY) {
        p = p + 16; put64(p, bm + BM_ROW); put32(p + 8, 0);
        put32(p + 12, (u64)XN_BACK << 10 | 2 | be_turn); be_at = 0; be_turn = !be_turn;
    }
}
// be_ring: tell the chip that there's something new in the list.
void be_ring() { xh_get(xh_base + XH_STATE); xh_put(xh_bells + be_slot * 4, be_where); }
// be_done: the next piece that is finished: its number + 1, 0 = none yet. xh_code says how it went, and xa_state (its lowest 24
// bits) how many bytes were missing.
u64 be_done()
{
    for (u64 i = 0; i < 16; i++) {
        u64 p = bm + BM_ANSWERS + be_seen * 16; if ((get32(p + 12) & 1) != be_seen_turn) return 0;
        xa_state = get32(p + 8); xa_control = get32(p + 12); u64 which = get64(p); be_seen++;
        if (be_seen == BE_ANSWERS) {
            be_seen = 0; be_seen_turn = !be_seen_turn;
        }
        if (!(be_seen & 63)) xh_put_long(be_clock + 24, (bm + BM_ANSWERS + be_seen * 16) | 8);
        xh_code = xa_state >> 24; u64 n = (which - bm - BM_ROW) / 16;
        // (14, 15 = the row ran empty: that answer is about no piece)
        if ((xa_control >> 10 & 63) == XN_CARRIED && xh_code != 14 && xh_code != 15 && n < BE_MANY) return n + 1;
    }
    return 0;
}
// be_end: stop the pipe, and take it away again. Only then our memory goes back.
u64 be_end()
{
    if (!be_on) return 1;
    u8 o[32]; put64((u64)o, 0);
    put64((u64)o + 8, ((u64)XN_STOP_PIPE << 10 | be_where << 16 | be_slot << 24) << 32);
    be_orders((u64)o, 1);
    // (which = take away; the device's own part again as it is, with as many pipes as the ones that are left)
    u64 h = bm + BM_HAND; fill((u8 *)h, 0, 4096); put32(h, (u64)1 << be_where); put32(h + 4, 1);
    copy((u8 *)h + xh_note_size, (u8 *)be_kept, 16); u64 most = 1;
    for (u64 i = 1; i < 32; i++) if (i != be_where && get32(be_kept + i * xh_note_size) & 7) most = i;
    put32(h + xh_note_size, (get32(be_kept) & 0x7ffffff) | most << 27); put32(h + xh_note_size + 12, 0);
    put64((u64)o, h); put64((u64)o + 8, ((u64)XN_PIPES << 10 | be_slot << 24) << 32);
    u64 good = be_orders((u64)o, 1); be_free(good);
    return good;
}
