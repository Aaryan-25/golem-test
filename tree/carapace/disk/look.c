// carapace/disk/look.c: what part look says
// (It belongs to carapace/disk/sectors.c, which says what all of it is about.)

// ---- What part look says
// part_show: how big the pendrive is, which parts it has, and how much is free behind them.
void part_show()
{
    show((u8 *)"The pendrive Golem was started from: "); part_size(pt_last + 1); show((u8 *)", ");
    show_number(pt_last + 1);
    show_line((u8 *)" blocks of 512 bytes. It hangs at USB, and can be pulled out.");
    for (u64 i = 0; i < 128; i++) {
        u64 r = (u64)pt_front + 2 * PART_BLOCK + i * PART_ROW; if (!get64(r) && !get64(r + 8)) continue;
        show((u8 *)"  part "); show_number(i + 1); show((u8 *)": blocks ");
        show_number(get64(r + 32)); show((u8 *)" to "); show_number(get64(r + 40));
        show((u8 *)", "); part_size(get64(r + 40) + 1 - get64(r + 32)); show((u8 *)"   ");
        for (u64 k = 0; k < 36; k++) {
            u64 c = get16(r + 56 + k * 2);
            if (!c) break;
            if (c > 126 || c < 32) c = '?';
            u8 l = (u8)c; show_n(&l, 1);
        }
        if (i == pt_row) show((u8 *)"   (Golem's own)");
        show((u8 *)"\n");
    }
    if (pt_list != 2) {
        show((u8 *)"  the first list begins at block ");
        show_number(get64((u64)pt_front + PART_BLOCK + 72)); show((u8 *)"\n");
    }
    show((u8 *)"  the spare list ends at block "); show_number(pt_old);
    if (pt_old == pt_last) show_line((u8 *)", the end of the pendrive");
    else show_line((u8 *)", not at the end of the pendrive");
    if (pt_state == PART_CAN) {
        show((u8 *)"  free: "); part_size(pt_new_end + 1 - pt_new); show((u8 *)", blocks ");
        show_number(pt_new); show((u8 *)" to "); show_number(pt_new_end); show((u8 *)"\n");
    }
}
// part_facts: it said no: then the plain numbers, so somebody can see why. (Only places and yes or no; no serial number, no
// name.)
// part_fact: one such number, with its name in front.
void part_fact(u8 *t, u64 n) { show((u8 *)"  "); show(t); show((u8 *)" "); show_number(n); show((u8 *)"\n"); }
// part_fact_head: the numbers of one head of the list: is it there, where does it point, and could its list be read?
void part_fact_head(u8 *head_, u8 *list_, u64 there)       // (there: could its list be read?)
{
    u64 h = (u64)head_; u8 t[92]; copy(t, head_, 92); put32((u64)t + 16, 0);
    part_fact((u8 *)"it's a head", same_bytes(head_, (u8 *)"EFI PART", 8));
    part_fact((u8 *)"its length", get32(h + 12)); part_fact((u8 *)"it says it's at", get64(h + 24));
    part_fact((u8 *)"the other head at", get64(h + 32));
    part_fact((u8 *)"room from", get64(h + 40)); part_fact((u8 *)"room to", get64(h + 48));
    part_fact((u8 *)"its list at", get64(h + 72)); part_fact((u8 *)"rows", get32(h + 80));
    part_fact((u8 *)"bytes in a row", get32(h + 84));
    part_fact((u8 *)"the head's sum is right", check32(t, 92) == get32(h + 16));
    if (there) part_fact((u8 *)"the list's sum is right", check32(list_, PART_LIST * PART_BLOCK) == get32(h + 88));
    else show_line((u8 *)"  its list isn't at a place where one may be");
}
// part_facts: when it can't be done: every number that was found, so that Claude can see from a report why not.
void part_facts()
{
    if (!pt_disk || !pt_box || !part_read_front()) return;
    u64 f = (u64)pt_front; u64 h = f + PART_BLOCK;
    part_fact((u8 *)"Golem's part begins at block", pt_first);
    part_fact((u8 *)"and ends at", pt_end); part_fact((u8 *)"last block of the pendrive", pt_last);
    part_fact((u8 *)"which row, as the firmware counts", get32(pt_step + 4));
    part_fact((u8 *)"block 0: its mark is right", get16(f + 510) == 0xaa55);
    for (u64 i = 0; i < 4; i++) {
        u64 r = 446 + i * 16; if (!pt_front[r + 4]) continue;
        show((u8 *)"  block 0, row "); show_number(i + 1); show((u8 *)": kind ");
        show_hex(pt_front[r + 4], 2); show((u8 *)", from "); show_number(get32(f + r + 8));
        show((u8 *)", blocks "); show_number(get32(f + r + 12)); show((u8 *)"\n");
    }
    show_line((u8 *)"  the first head, block 1:"); part_fact_head((u8 *)h, pt_front + 2 * PART_BLOCK, part_place(get64(h + 72)));
    // The other one, wherever the first one says it is, or else in the last block.
    u8 *second = take(33 * PART_BLOCK); if (!second) return;
    u64 at = get64(h + 32); if (at <= pt_end || at > pt_last) at = pt_last;
    u8 *head_ = second + PART_LIST * PART_BLOCK; show((u8 *)"  the spare head, block "); show_number(at);
    if (!part_read(at, head_, 1)) show_line((u8 *)": can't be read");
    else {
        show_line((u8 *)":"); u64 list_at = get64((u64)head_ + 72);
        u64 there = list_at >= 2 && list_at <= pt_last - PART_LIST && part_read(list_at, second, PART_LIST);
        part_fact_head(head_, second, there);
        if (there) part_fact((u8 *)"both lists say the same",
            same_bytes(second, pt_front + 2 * PART_BLOCK, PART_LIST * PART_BLOCK));
        part_fact((u8 *)"both heads name the same room", same_bytes(head_ + 40, (u8 *)h + 40, 16));
        part_fact((u8 *)"and the same pendrive", same_bytes(head_ + 56, (u8 *)h + 56, 16));
    }
    give(second);
}
// part_look: look at the pendrive and say whether a second part could be made. Nothing is written.
void part_look()
{
    u8 *no = part_ready(); if (pt_disk && pt_state) part_show();
    if (no) { show_line(no); part_facts(); show_line((u8 *)"So a second part can't be made here. Nothing was written."); return; }
    if (pt_state == PART_CAN) show_line((u8 *)"A second part can be made here: part make. (Only looked at. Nothing was written.)");
    if (pt_state == PART_HALF) show_line((u8 *)"The second part is there, but the last step is missing: the power went, perhaps. part make does it. Everything works without it, too.");
    if (pt_state == PART_THERE) {
        if (two_find()) show_line((u8 *)"The second part is there, and open: list 2:\\");
        else show_line((u8 *)"The second part is there. It can be used after a restart.");
    }
}
