// drivers/wifi/program.c: giving the chip its program
// (It belongs to drivers/wifi/chip.c, which says what all of it is about.)

// ---- Giving it its program

// wf_carry: a block of at most 128 KB, which lies at the beginning of our memory, to its place "to". The chip fetches it. 1 = it
// says it has it.
u64 wf_carry(u64 to, u64 n)
{
    u64 from = wf_block + WB_BLOCK; wf_put(WF_ROWS, 0xffffffff); wf_put(WF_NEWS, 0xffffffff);
    // hold on; to where; from where; how much
    wf_put(0x1e20, 0); wf_put(0x19c8, to); wf_put(0x1948, from); wf_put(0x194c, (from >> 32 & 15) << 28 | n);
    wf_put(0x1e28, 0x101003); wf_put(0x1e20, 0x80100000);  // one block, it's valid; go, and say when it's done
    for (u64 i = 0; i < 20000; i++) {
        u64 news = wf_get(WF_NEWS); if (chip_no || news == 0xffffffff) return 0;
        if (news & WF_BLOCK_IN || wf_get(WF_ROWS) & 3) { wf_put(WF_ROWS, 3); wf_put(WF_NEWS, WF_BLOCK_IN); return 1; }
        wf_rest(100);
    }
    return 0;
}
// wf_boxes_start: where our boxes are. The list has their addresses, without the last two hex digits (they're always 00). The
// chip may fill all but the last eight.
void wf_boxes_start()
{
    fill((u8 *)wf_block + WB_BOXES, 0, WB_BOXES_END - WB_BOXES); fill((u8 *)wf_block + WB_LAST, 0, 16);
    for (u64 i = 0; i < 256; i++) put32(wf_block + WB_LIST + i * 4, (wf_block + WB_BOXES + i * 4096) >> 8);
    wf_box = 0; wf_in = 0; wf_open = 0;
    wf_put(0x1c00, 0); wf_put(0x1c08, 0); wf_put(0x1c10, 0); wf_put(0x1bcc, 0); wf_put(0x1bc8, 0);
    wf_put(0x1bc4, (wf_block + WB_LIST) >> 8); wf_put(0x1bc0, (wf_block + WB_LAST) >> 4);
    wf_put(0x1c00, 0x80801114);                            // go: 256 boxes of 4 KB, and don't wait for a full one
    chip_put(wf_chip, 0, WF_GATHER, 1, 0x40); wf_put(0x1bc8, 248);
}
// wf_letters_start: where our letters will be. The chip has 31 rows for them; we use the first, all others are led to an empty
// one.
void wf_letters_start()
{
    fill((u8 *)wf_block + WB_LETTERS, 0, WB_TEXTS - WB_LETTERS); wf_letters = 0; wf_in_put(0xa02c10, 0);
    wf_put(0x197c, (wf_block + WB_WARM) >> 4);
    for (u64 i = 0; i < 31; i++) {
        u64 at = 0x19d0 + i * 4; if (i > 15) at = 0x1bf0 + (i - 16) * 4;
        if (i > 19) at = 0x1b20 + (i - 20) * 4;
        u64 row = WB_EMPTY; if (!i) row = WB_LETTERS;
        wf_put(at, (wf_block + row) >> 8);
    }
    wf_in_put(0xa02da8, wf_in_get(0xa02da8) | 0x40001);
}
// wf_load: wake it and give it one of its two programs. 1 = the program is in, and was told to run.
u64 wf_load(u64 kind)
{
    wf_diary = 0; if (!wf_owned()) { wf_why = (u8 *)"it doesn't answer"; return 0; }
    if (!wf_fresh()) return 0;
    if (!wf_wake()) return 0;
    wf_put(WF_CALLS, 0); wf_put(WF_NEWS, 0xffffffff); wf_put(WF_ROWS, 0xffffffff); wf_put(WF_SAY_CLEAR, 2);
    wf_put(WF_SAY_CLEAR, 4);
    wf_in_put(0x300c, wf_in_get(0x300c) & 0xfcffffff);     // power comes from the PC's main supply
    u64 p = wf_piece(WF_KIND_PARTS, 0); if (!p) { wf_why = (u8 *)"a piece is missing in its file"; return 0; }
    u64 radio = get32(p); u64 how = wf_get(WF_READY) & 0xffff00f0;       // tell it which radio is built in (the file knows)
    wf_put(WF_READY, how | (wf_get(WF_WHO) & 15) | (radio & 3) << 10 | (radio >> 4 & 3) << 12 | (radio >> 2 & 3) << 14 | 0x200);
    wf_in_put(0x300c, wf_in_get(0x300c) | 0x400000);
    wf_boxes_start(); wf_letters_start(); wf_on(WF_SHADOW, 0x800fffff);
    // (the chip only keeps news it may report. It can't disturb the processor: wf_begin took that wire away)
    wf_put(WF_CALLS, WF_BLOCK_IN);
    u64 many = 0;
    while (1) {
        p = wf_piece(kind, many); if (!p || get32(p) == 0xffffcccc) break;      // (this number is only a line between two parts)
        u64 to = get32(p); u64 n = wf_piece_size - 4; p = p + 4; many++;
        for (u64 done = 0; done < n; done = done + 0x20000) {
            u64 part_ = n - done; if (part_ > 0x20000) part_ = 0x20000;
            copy((u8 *)wf_block + WB_BLOCK, (u8 *)p + done, part_);
            // From 40000 to 57fff lies extra memory. The way there has to be opened, and closed again behind the block. (Without
            // it the chip says "I have it", and then its program never wakes up: 23 Dec 2026.)
            u64 extra = to + done >= 0x40000 && to + done < 0x58000; if (extra) wf_in_put(0xa01ff8, wf_in_get(0xa01ff8) | 1);
            u64 went = wf_carry(to + done, part_); if (extra) wf_in_put(0xa01ff8, wf_in_get(0xa01ff8) & 0xfffffffe);
            if (!went) { wf_why = (u8 *)"it didn't take its program"; return 0; }
        }
    }
    if (!many) { wf_why = (u8 *)"its program isn't in the file"; return 0; }
    wf_put(WF_NEWS, 0xffffffff); wf_put(WF_CALLS, 0xaa00008b); wf_put(WF_RESET, 0); return 1;      // and now it runs
}
