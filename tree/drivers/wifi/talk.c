// drivers/wifi/talk.c: talking to the chip's program
// (It belongs to drivers/wifi/chip.c, which says what all of it is about.)

// ---- Talking to its program

// wf_message: the next message from the chip. It waits at most so many thousandths of a second; 0 = nothing came. A message is:
// its length (4 bytes), its kind (1), its group (1), a number (2), and then the content, wf_size bytes of it. Several can be in
// one box. It stays readable until the next wf_message.
u64 wf_message(u64 most)
{
    u64 waited = 0;
    while (1) {
        if (wf_open) {
            u64 p = wf_block + WB_BOXES + wf_box * 4096 + wf_in; u64 n = 0;
            if (wf_in + 8 <= 4096 && get32(p) != 0x55550000) n = (get32(p) & 0x3fff) + 4;
            if (n >= 8 && wf_in + n <= 4096) { wf_in = wf_in + (n + 63) / 64 * 64; wf_size = n - 8; return p; }
            // this box is read: it may be filled again
            wf_open = 0; wf_box = (wf_box + 1) & 255; wf_put(0x1bc8, (wf_box + 248) & 248);
        }
        if ((get16(wf_block + WB_LAST) & 255) != wf_box) { wf_open = 1; wf_in = 0; continue; }
        u64 news = wf_get(WF_NEWS); if (chip_no || news == 0xffffffff) { wf_why = (u8 *)"it's gone"; return 0; }
        if (news & WF_BROKE) { wf_why = (u8 *)"its program stopped with an error"; return 0; }
        if (news) { wf_put(WF_ROWS, wf_get(WF_ROWS)); wf_put(WF_NEWS, news); }
        if (most > 1 && waited % 10 == 9 && way_out()) { wf_why = (u8 *)"a key was pressed"; return 0; }
        if (waited >= most * 10) { wf_why = (u8 *)"no answer came"; return 0; }
        wf_rest(100); waited++;
    }
}
// wf_kind: what kind of message this is.
u64 wf_kind(u64 p) { u8 *b = (u8 *)p; return b[4] | (u64)b[5] << 8; }
// wf_keep: what it measures about its radio comes in pieces, by itself. The first program finds it out, the second wants it back:
// kept in a row, each with its size in front.
void wf_keep(u64 p)
{
    u64 n = get16(p + 10);
    if (wf_kind(p) != 0x6b || !wf_calib || n + 4 > wf_size || wf_calib_size + n + 8 > WF_CALIB_ROOM) return;
    put32((u64)wf_calib + wf_calib_size, n + 4); copy(wf_calib + wf_calib_size + 4, (u8 *)p + 8, n + 4);
    wf_calib_size = wf_calib_size + 8 + n;
}
void wf_other(u64 p);  // further down: drivers/wifi/air.c: everything it says without being asked
// wf_send: a letter, and wait for its answer. "kind": the lower two hex digits are the letter, the upper two its group (0 = the
// old, short envelope). The answer is a message like above, or 0.
u64 wf_send(u64 kind, u8 *what, u64 n)
{
    u64 slot = wf_letters & 255; u64 t = wf_block + WB_TEXTS + (slot & 31) * 4096; u8 *b = (u8 *)t; u64 top = 4;
    if (kind >> 8) top = 8;
    if (n + top > 4000) { wf_why = (u8 *)"this letter is too long"; return 0; }
    fill(b, 0, 64); b[0] = (u8)kind; b[1] = (u8)(kind >> 8); put16(t + 2, slot); if (top == 8) put16(t + 4, n);
    copy(b + top, what, n); n = n + top;
    // Where it lies: a card with one or two places. The first may only be 20 bytes long, that's how the chip wants it.
    u64 card = wf_block + WB_LETTERS + slot * 128; fill((u8 *)card, 0, 128); u8 *c = (u8 *)card; u64 first = n;
    if (first > 20) first = 20;
    c[3] = 1; put32(card + 4, t); put16(card + 8, first << 4 | (t >> 32 & 15));
    if (n > first) { c[3] = 2; put32(card + 10, t + first); put16(card + 14, (n - first) << 4 | (t >> 32 & 15)); }
    wf_letters++; wf_put(WF_LETTERS, wf_letters & 255);
    for (u64 i = 0; i < 500; i++) {
        u64 p = wf_message(2000); if (!p) return 0;
        // (the number says which letter this answers; the top bit means "nobody asked")
        if (!(get16(p + 6) & 0x8000) && (get16(p + 6) & 0x1fff) == slot) {
            if (wf_kind(p) == 2) { wf_why = (u8 *)"it doesn't like a letter of ours"; return 0; }
            return p;
        }
        wf_other(p);
    }
    wf_why = (u8 *)"no answer came"; return 0;
}
// wf_send_numbers: the same, for letters that are only two or three numbers.
u64 wf_send_numbers(u64 kind, u64 many, u64 a, u64 b, u64 c)
{
    u8 t[16]; put32((u64)t, a); put32((u64)t + 4, b); put32((u64)t + 8, c); return wf_send(kind, t, many * 4);
}

// wf_alive: wait until its program says "I'm alive", then open the row for our letters.
u64 wf_alive()
{
    u64 p = 0; for (u64 i = 0; i < 50; i++) { p = wf_message(1000); if (!p || wf_kind(p) == 1) break; }
    if (!p) return 0;
    if (wf_size < 12 || get16(p + 8) != 0xcafe) {
        wf_why = (u8 *)"its program woke up, but says that something is wrong"; return 0;
    }
    wf_new = get32(p + 12) << 32 | get32(p + 16); wf_diary = get32(p + 28);
    // its table of rows, emptied
    u64 table_ = wf_in_get(0xa02c00); wf_put(WF_MEMORY_AT, table_ + 0x600); for (u64 i = 0; i < 135; i++) wf_put(WF_MEMORY, 0);
    wf_in_put(0xa02c08, (wf_block + WB_COUNTS) >> 10);
    // row 0: closed, and set back to the beginning
    wf_in_put(0xa02e54, 0); wf_in_put(0xa02d0c, 0x80000); wf_in_put(0xa02e48, wf_in_get(0xa02e48) & 0xfffffffe);
    wf_put(WF_LETTERS, 0); wf_in_put(0xa02c68, 0);
    // and open, for letters to the program itself
    wf_put(WF_MEMORY_AT, table_ + 0x600); wf_put(WF_MEMORY, 0); wf_put(WF_MEMORY, 0x400040); wf_in_put(0xa02d0c, 0x17f001f);
    wf_in_put(0xa02e54, 1);
    wf_in_put(0xa02c10, 255); for (u64 i = 0; i < 8; i++) wf_put(0x1d00 + i * 32, 0x80000008);
    wf_on(0x1e98, 2); wf_in_put(0x3010, wf_in_get(0x3010) & 0xfffff7ff); return 1;
}
// wf_read_address: the chip's own address is in its small permanent memory, two bytes at a time, each pair turned round.
u64 wf_read_address()
{
    // read; part 0; from the beginning; 2048 bytes. (Asking only for the six bytes at 42 stops its program: 23 Dec 2026)
    u8 q[8]; fill(q, 0, 8); put16((u64)q + 6, 2048);
    u64 p = wf_send(0x88, q, 8); if (!p) return 0;
    if (wf_size < 56 || get16(p + 14) || get16(p + 10) < 48) { wf_why = (u8 *)"its address can't be read"; return 0; }
    u8 *b = (u8 *)p + 16 + 42; for (u64 i = 0; i < 6; i++) wf_address[i] = b[i ^ 1];
    return 1;
}
// wf_radio_letters: the letters both programs want before they use the radio: which aerials there are (3 = both), and which
// measurements to make. "which" = 0 the program that works, 1 the one that measures.
u64 wf_radio_letters(u64 which)
{
    if (!wf_send_numbers(0x98, 1, 3, 0, 0)) return 0;
    for (u64 k = 0; which == 0 && k < wf_calib_size; ) {   // the one that works gets back what the other found out
        u64 n = get32((u64)wf_calib + k); if (!wf_send(0x6c, wf_calib + k + 4, n)) return 0;
        k = k + n + 4;
    }
    u64 p = wf_piece(WF_KIND_PARTS, 0); u64 radio = get32(p); u64 i = 0;
    while (1) {
        p = wf_piece(WF_KIND_ASKS, i); if (!p) { wf_why = (u8 *)"a piece is missing in its file"; return 0; }
        if (get32(p) == which) break; i++;
    }
    return wf_send_numbers(0x6a, 3, radio, get32(p + 4), get32(p + 8));
}
// wf_measure: the first program: is it alive, what's the address, and (if "radio") let it measure.
u64 wf_measure(u64 radio)
{
    if (!wf_load(WF_KIND_MEASURES) || !wf_alive() || !wf_send_numbers(0x9b, 2, 1, 16, 0) || !wf_read_address()) return 0;
    if (!radio) return 1;
    if (!(wf_get(WF_POWER) & WF_ALLOWED)) {
        wf_why = (u8 *)"its radio is switched off by the PC (a key, or the firmware's settings)"; return 0;
    }
    if (!wf_calib) wf_calib = take(WF_CALIB_ROOM);
    wf_calib_size = 0; if (!wf_calib) { wf_why = (u8 *)"there isn't enough memory"; return 0; }
    if (!wf_radio_letters(1)) return 0;
    // (4 = "I'm done")
    for (u64 i = 0; i < 500; i++) { u64 p = wf_message(2000); if (!p) return 0; if (wf_kind(p) == 4) return 1; wf_keep(p); }
    wf_why = (u8 *)"it doesn't stop measuring"; return 0;
}
