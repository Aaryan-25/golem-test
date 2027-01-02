// carapace/disk/part.c: part make: a second part on the pendrive
// (It belongs to carapace/disk/sectors.c, which says what all of it is about.)

// ---- part make
// part_keep: some blocks into a file on Golem's part, and compare the file with them.
u64 part_keep(u8 *date, u8 *what, u64 block, u64 n)
{
    u8 name[100]; name[0] = 0; add(name, (u8 *)"golem\\parts-"); add(name, date); add(name, what);
    u8 *b = take(n * PART_BLOCK);
    u64 good_ = b && part_read(block, b, n) && write_file(name, b, n * PART_BLOCK);
    u8 *back = 0;
    if (good_) {
        back = read_file(name);
        good_ = back && file_size == n * PART_BLOCK && same_bytes(back, b, n * PART_BLOCK);
    }
    give(back); give(b); if (good_) { show((u8 *)"  kept: "); show_line(name); }
    return good_;
}
// part_mark: a checksum of all of Golem's part, to prove at the end that nothing in it changed.
u64 part_mark(u64 *mark)
{
    u64 c = 0xffffffff;
    for (u64 at = pt_first; at <= pt_end; at = at + PART_PIECE) {
        u64 n = pt_end + 1 - at;
        if (n > PART_PIECE) n = PART_PIECE;
        if (!part_read(at, part_back, n)) return 0;
        c = check32_on(c, part_back, n * PART_BLOCK);
    }
    *mark = c;
    return 1;
}
// part_head_make: a head for this place.
void part_head_make(u8 *h, u64 at, u64 other, u64 list_at, u8 *list_)
{
    u64 p = (u64)h; fill(h, 0, PART_BLOCK); copy(h, pt_kept + PART_BLOCK, 92); put64(p + 24, at);
    put64(p + 32, other); put64(p + 48, pt_last - 33); put64(p + 72, list_at);
    put32(p + 88, check32(list_, PART_LIST * PART_BLOCK)); put32(p + 16, 0); put32(p + 16, check32(h, 92));
}
// part_random: 16 bytes that nobody else has, for the new part's long number. The firmware's dice if it has some, or else the
// clock, the ticks and the pendrive's own number, stirred.
void part_random(u8 *to)
{
    u64 dice_ = 0; if (ask(boot, 320, (u64)name_random, 0, (u64)&dice_, 0, 0, 0) || ask(dice_, 8, dice_, 0, 16, (u64)to, 0, 0)) {
        u8 t[48]; fill(t, 0, 48); ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0);
        put64((u64)t + 16, ticks()); copy(t + 24, pt_kept + PART_BLOCK + 56, 16);
        for (u64 i = 0; i < 4; i++) {
            t[40] = (u8)i; put32((u64)to + i * 4, check32(t, 48));
        }
    }
    to[7] = (u8)((to[7] & 15) | 64); to[8] = (u8)((to[8] & 63) | 128);      // (these bits say: "made with dice")
}
// part_stopped: say why it stopped. It always answers 0, so a check can end with it in one line.
u64 part_stopped(u8 *t) { show((u8 *)"It stopped: "); show_line(t); return 0; }
// part_same: are Golem's part and the front still as they should be? (A bad pendrive that has less room than it says would have
// written the new part over its own beginning. So look before the front is touched.)
u64 part_sum;
u64 part_same()
{
    u64 now = 0;
    if (part_mark(&now) && now == part_sum && part_read_front()
        && same_bytes(pt_front, pt_kept, PART_FRONT * PART_BLOCK)) return 1;
    return part_stopped((u8 *)"Golem's part or the front changed, and that should never happen. The list at the front wasn't touched after that.");
}
// part_front: steps 4 and 5, with the list that's in "list_".
u64 part_front(u8 *list_)
{
    u8 *b = take(PART_BLOCK); if (!b) return part_stopped((u8 *)"not enough memory."); u64 good_ = 1;
    // (After step 2b the list is behind Golem's part already, and counts. Then it isn't written again, only the head.)
    if (get64((u64)pt_kept + PART_BLOCK + 72) != pt_end + 1) good_ = part_write_each(pt_end + 1, list_, PART_LIST)
        && part_settled();
    if (good_ && (get64((u64)pt_kept + PART_BLOCK + 72) != pt_end + 1 || get64((u64)pt_kept + PART_BLOCK + 32) != pt_last)) {
        part_head_make(b, 1, pt_last, pt_end + 1, list_);
        good_ = part_write(1, b, 1) && part_settled();
    }
    if (good_) {
        part_head_make(b, 1, pt_last, pt_list, list_);
        good_ = part_write_each(pt_list, list_, PART_LIST) && part_settled() && part_write(1, b, 1) && part_settled();
    }
    give(b);
    if (!good_) return part_stopped((u8 *)"a block of the list at the front didn't come back as it was written. part look says how it stands.");
    return 1;
}
// part_aside: step 2b: the list and a second head behind Golem's part, and block 1 leads to both. Then the end is free to be
// written.
u64 part_aside(u8 *list_)
{
    u8 *b = take(PART_BLOCK);
    if (!b) return part_stopped((u8 *)"not enough memory.");
    u64 at = pt_end + 1; u64 head_at = at + PART_LIST;
    part_head_make(b, head_at, 1, at, list_);
    u64 good_ = part_write_each(at, list_, PART_LIST) && part_write(head_at, b, 1) && part_settled();
    if (!good_) {
        give(b);
        return part_stopped((u8 *)"the list behind Golem's part didn't come back as it was written. The lists that count weren't touched.");
    }
    if (!part_same()) { give(b); return 0; }
    part_head_make(b, 1, head_at, at, list_); good_ = part_write(1, b, 1) && part_settled();
    if (good_) {
        copy(pt_kept + PART_BLOCK, b, PART_BLOCK);
        copy(pt_kept + 2 * PART_BLOCK, list_, PART_LIST * PART_BLOCK);
    } else part_stopped((u8 *)"block 1 didn't come back as it was written. part look says how it stands.");
    give(b); return good_;
}
// part_do: make the second part, step by step. Copies of the old lists come first, the new part is filled before any list names
// it, and Golem's own part is compared after every step that writes.
u64 part_do(u64 half)
{
    // 1. Keep what is there now.
    u8 date[40]; date[0] = 0; add_date(date);
    if (!part_keep(date, (u8 *)"-front.bin", 0, PART_FRONT) || !part_keep(date, (u8 *)"-end.bin", pt_last - 33, PART_FRONT)
        || !part_keep(date, (u8 *)"-spare.bin", pt_spare, 33)
        || (pt_list != 2 && !part_keep(date, (u8 *)"-list.bin", pt_list,
        PART_LIST))) return part_stopped((u8 *)"the lists couldn't be kept as files. Nothing else was written.");
    u64 now = 0; if (!part_mark(&part_sum)) return part_stopped((u8 *)"Golem's part can't be read. Nothing else was written.");
    u8 *list_ = take(PART_LIST * PART_BLOCK); u8 *b = take(PART_BLOCK);
    if (!list_ || !b) {
        give(list_); give(b);
        return part_stopped((u8 *)"not enough memory.");
    }
    copy(list_, pt_kept + 2 * PART_BLOCK, PART_LIST * PART_BLOCK); u64 good_ = 1;
    if (!half) {
        // 2. The empty file system.
        u8 number[16]; part_random(number); show((u8 *)"  an empty FAT32 of ");
        part_size(pt_new_end + 1 - pt_new); show_line((u8 *)" ...");
        if (!fat_make(get32((u64)number))) {
            give(list_); give(b);
            return part_stopped((u8 *)"the new part couldn't be written, or didn't come back the same. The list of parts wasn't changed.");
        }
        // The new list, with one more row.
        u64 row = 0;
        for (u64 i = 128; i > 0; i--) {
            u8 *r = list_ + (i - 1) * PART_ROW; u64 used = 0;
            for (u64 k = 0; k < 16; k++) if (r[k]) used = 1;
            if (!used) row = (u64)r;
        }
        fill((u8 *)row, 0, PART_ROW); copy((u8 *)row, kind_data, 16); part_random((u8 *)row + 16);
        put64(row + 32, pt_new); put64(row + 40, pt_new_end); u8 *t = part_name();
        for (u64 i = 0; t[i]; i++) put16(row + 56 + i * 2, t[i]);
        // 2b. The second head is at the end already? Then first a second pair behind Golem's part.
        if (pt_old == pt_last) good_ = part_aside(list_);
    }
    // 3. The new list at the end. (Also when it stopped after 2b the last time.)
    if (good_ && (!half || pt_old != pt_last)) {
        part_head_make(b, pt_last, 1, pt_last - PART_LIST, list_);
        good_ = part_write_each(pt_last - PART_LIST, list_, PART_LIST) && part_write(pt_last, b, 1) && part_settled();
        if (good_) show_line((u8 *)"  the spare list, at the end of the pendrive: written and read back");
        else part_stopped((u8 *)"the list at the end didn't come back as it was written. The list at the front is good, and Golem starts. part look says how it stands.");
        if (good_) good_ = part_same();
    }
    if (good_) good_ = part_front(list_);
    give(list_); give(b); if (!good_) return 0;
    show_line((u8 *)"  the list at the front: written and read back");
    if (!part_mark(&now) || now != part_sum) return part_stopped((u8 *)"Golem's part isn't the same as before!");
    u8 *no = part_ready();
    if (no || pt_state != PART_THERE) return part_stopped((u8 *)"at the end the lists aren't as expected.");
    show_line((u8 *)"  Golem's part is the same as before, every byte"); return 1;
}
// part_make: the command: check, explain, ask, and then do it. Never from inside a task.
void part_make()
{
    if (record || play) { show_line((u8 *)"part make: not from inside a task. Only you can do that, at the keys."); return; }
    if (root_pc) {
        show_line((u8 *)"part make: not on a pendrive of Golem's own. Disks and saves of the rooms lie on the PC. Nothing was written.");
        return;
    }
    u8 *no = part_ready(); if (pt_disk && pt_state) part_show();
    if (no) { show_line(no); show_line((u8 *)"Nothing was written."); return; }
    if (pt_state == PART_THERE) { show_line((u8 *)"The second part is there already. Nothing was written."); return; }
    u8 *m = (u8 *)get64(pt_disk + 8);
    if (m[7]) {
        show_line((u8 *)"This pendrive can't be written to (is it locked?). Nothing was written.");
        return;
    }
    if (page_text) page_drop();                            // the question needs the whole word yes, typed at the keys
    if (pt_state == PART_CAN) {
        show((u8 *)"\nA second part of "); part_size(pt_new_end + 1 - pt_new);
        show_line((u8 *)" for Mantle's big disks and saves. Golem's own part stays as it is. Whatever an older use of this");
        show_line((u8 *)"pendrive left in the free blocks is lost. Don't pull it out meanwhile. (If the power goes, Golem still starts.)");
    }
    else show_line((u8 *)"\nThe second part is there. Only the last step for the list of parts is done now.");
    copy(pt_kept, pt_front, PART_FRONT * PART_BLOCK); u64 state = pt_state; u64 last = pt_last; u64 from = pt_new;
    if (!yes()) { show_line((u8 *)"part: nothing was written"); return; }
    // Look again: while it waited for you, somebody could have pulled the pendrive out and put another one in.
    no = part_ready();
    if (no || pt_state != state || pt_last != last || pt_new != from || !same_bytes(pt_kept, pt_front, PART_FRONT * PART_BLOCK)) {
        show_line((u8 *)"The pendrive isn't the same as a moment ago. Nothing was written.");
        return;
    }
    if (part_do(state == PART_HALF)) show_line((u8 *)"Done. After a restart the second part is there: list 2:\\mantle");
}
// part_command: part look, part make, or how to write it.
void part_command(u8 *words)
{
    if (same(words, (u8 *)"make")) part_make();
    else if (!words[0] || same(words, (u8 *)"look")) part_look();
    else show_line((u8 *)"part look: what is on the pendrive    part make: a second part, for big disks and saves");
}
