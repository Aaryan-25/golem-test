// carapace/disk/parts.c: the list of parts on the pendrive
// (It belongs to carapace/disk/sectors.c, which says what all of it is about.)

// part_find: find the pendrive. The answer is 0 when all is well, or else what isn't.
u8 *part_find()
{
    pt_disk = 0; pt_step = 0; u64 mine = get64(me + 24); u64 way = way_of(mine);
    u64 n = way_last(way);
    if (!n || !way_is_part(way + n)) return (u8 *)"Golem wasn't started from a part of a pendrive.";
    pt_step = way + n; u8 *step = (u8 *)pt_step;
    if (step[40] != 2 || step[41] != 2) return (u8 *)"This pendrive has a list of the old kind, not GPT.";
    // (kind 3, 5: a USB socket)
    u64 usb_ = 0; for (u64 at = way; at < pt_step; at = at + get16(at + 2)) if (get16(at) == 0x503) usb_ = 1;
    if (!usb_) return (u8 *)"Golem wasn't started from something at a USB socket.";
    u64 part_ = 0;
    if (ask(boot, 152, mine, (u64)name_disk, (u64)&part_, 0, 0,
        0)) return (u8 *)"The firmware doesn't let us read Golem's part block by block.";
    // Go through all disks. Only one whose way is the same up to the last step, and then ends, is the pendrive as a whole.
    u64 count = 0; u64 all = 0; u64 many = 0;
    if (ask(boot, 312, 2, (u64)name_disk, 0, (u64)&count, (u64)&all, 0)) return (u8 *)"The firmware shows no disks.";
    for (u64 i = 0; i < count; i++) {
        u64 other = way_of(get64(all + i * 8)); if (!other) continue;
        u64 at = 0;
        while (at < n && get16(other + at) == get16(way + at)
            && get16(other + at + 2) == get16(way + at + 2)) at = at + get16(way + at + 2);
        if (at != n || !same_bytes((u8 *)other, (u8 *)way, n) || !way_ends(other + n)) continue;
        if (!ask(boot, 152, get64(all + i * 8), (u64)name_disk, (u64)&pt_disk, 0, 0, 0)) many++;
    }
    give((u8 *)all); if (many != 1) { pt_disk = 0; return (u8 *)"The pendrive as a whole can't be found for sure."; }
    u8 *m = (u8 *)get64(pt_disk + 8); u8 *p = (u8 *)get64(part_ + 8); pt_media = get32((u64)m); pt_last = get64((u64)m + 24);
    if (!m[4] || !p[4]) return (u8 *)"The firmware says that this disk can't be pulled out. Then it isn't touched.";
    if (!m[5] || m[6] || !p[6]) return (u8 *)"The firmware's note about the pendrive looks odd.";
    if (get32((u64)m + 12) != PART_BLOCK || get32((u64)p + 12) != PART_BLOCK) return (u8 *)"Its blocks don't have 512 bytes.";
    pt_first = get64(pt_step + 8); pt_end = pt_first + get64(pt_step + 16) - 1;
    if (pt_first < PART_FRONT || pt_end < pt_first || pt_end >= pt_last
        || get64((u64)p + 24) != pt_end - pt_first) return (u8 *)"Golem's part isn't where it should be.";
    // And the proof: Golem's part, read through its own door and through the pendrive's, is the same.
    if (!part_read(pt_first, pt_front, 1) || ask(part_, 24, part_, get32((u64)p), 0, PART_BLOCK, (u64)pt_box, 0)
        || !same_bytes(pt_front, pt_box, PART_BLOCK)) return (u8 *)"Golem's part can't be read, or it's another one.";
    return 0;
}

// part_head: is this block a good head, for this place, with this list?
u64 part_head(u8 *h, u64 at, u8 *list_)
{
    u64 p = (u64)h;
    if (!same_bytes(h, (u8 *)"EFI PART", 8) || get32(p + 8) != 0x10000 || get32(p + 12) != 92 || get64(p + 24) != at
        || get32(p + 80) != 128 || get32(p + 84) != PART_ROW) return 0;
    u8 t[92]; copy(t, h, 92); put32((u64)t + 16, 0);
    return check32(t, 92) == get32(p + 16) && check32(list_, PART_LIST * PART_BLOCK) == get32(p + 88);
}
// part_name: what the second part is called. The big disks and saves of the rooms live there.
u8 *part_name() { return (u8 *)"GOLEM ROOMS"; }
// part_called: does this row of the list carry that name? (The names there have two bytes for each letter.)
u64 part_called(u64 row, u8 *t)
{
    u64 n = length(t);
    for (u64 i = 0; i <= n; i++) if (get16(row + 56 + i * 2) != t[i]) return 0;
    return 1;
}
// "ordinary data": the kind that Windows shows
u8 kind_data[16] = { 0xa2, 0xa0, 0xd0, 0xeb, 0xe5, 0xb9, 0x33, 0x44, 0x87, 0xc0, 0x68, 0xb6, 0xb7, 0x26, 0x99, 0xc7 };

// part_read_front: blocks 0 to 33 into pt_front, and there, instead of blocks 2 to 33, the list from wherever the head says it
// is: before Golem's part, or right behind it (step 4, and then it stopped).
// part_place: may the list of parts begin at this block? Only before Golem's part, or right behind it. (Not known where Golem's
// part is, or no room before it: then nowhere there. pt_first - PART_LIST would be a huge number, and every place would seem
// right.)
u64 part_place(u64 at)
{
    return (pt_first >= PART_LIST && at >= 2 && at <= pt_first - PART_LIST) || (pt_end && at == pt_end + 1);
}
// part_read_front: read the front of the pendrive: the first blocks, and the list of parts, wherever the head says that it lies.
u64 part_read_front()
{
    if (!part_read(0, pt_front, PART_FRONT)) return 0;
    u64 at = get64((u64)pt_front + PART_BLOCK + 72); if (at == 2 || !part_place(at)) return 1;
    return part_read(at, pt_front + 2 * PART_BLOCK, PART_LIST);
}
// part_usual: the first list is behind Golem's part at the moment. Where does it belong? Where Golem's row still stands, in the
// old list or in the half new one (that row is the same in both). 0 = nowhere.
// If there are more such places, the last one: each of them is before the first block that a part may use, so none can hurt.
u64 part_usual(u64 room, u8 *row)
{
    u64 in = pt_row / 4; u64 at = room - PART_LIST + 1;
    while (at > 2) {
        at--;
        if (!part_read(at + in, part_back, 1)) return 0;
        if (same_bytes(part_back + pt_row % 4 * PART_ROW, row, PART_ROW)) return at;
    }
    return 0;
}

// part_lists: read both lists, and compare them with what they should be. 0 = all is well. pt_state says what can be done.
u8 *part_lists()
{
    pt_state = PART_NONE; u8 *list_ = pt_front + 2 * PART_BLOCK;
    u8 *odd = (u8 *)"Its list of parts is damaged, or of a kind this doesn't know.";
    pt_list = 0; if (!part_read_front()) return (u8 *)"The front of the pendrive can't be read.";
    u64 f = (u64)pt_front; if (get16(f + 510) != 0xaa55 || pt_front[450] != 0xee || get32(f + 454) != 1) return odd;
    for (u64 i = 462; i < 510; i++) if (pt_front[i]) return (u8 *)"The note for old PCs (block 0) names more parts. That isn't Golem's image.";
    // (aside: the list behind Golem's part: step 2b or 4, and then it stopped)
    u64 h = f + PART_BLOCK; u64 at = get64(h + 72); u64 aside = at == pt_end + 1; if (!part_place(at)) return odd;
    if (!part_head((u8 *)h, 1, list_)) return odd;
    u64 room = get64(h + 40); if (room < PART_FRONT || room > pt_first || (!aside && at + PART_LIST > room)) return odd;
    // The second head and its list, wherever the first one says they are: they must say the same.
    pt_old = get64(h + 32); if (pt_old <= pt_end + PART_LIST || pt_old > pt_last) return odd;
    u8 *second = take(33 * PART_BLOCK); if (!second) return (u8 *)"Not enough memory.";
    u8 *head_ = second + PART_LIST * PART_BLOCK; u64 s = (u64)head_;
    // (Its list lies right before it, or, when a tool like gdisk has moved it to the end already, a little further in front.)
    u64 good_ = part_read(pt_old, head_, 1); pt_spare = get64(s + 72);
    if (pt_spare != pt_old - PART_LIST && (pt_old != pt_last || pt_spare <= pt_end || pt_spare > pt_old - PART_LIST)) good_ = 0;
    good_ = good_ && part_read(pt_spare, second, PART_LIST) && part_head(head_, pt_old, second) && get64(s + 32) == 1
        && same_bytes(second, list_, PART_LIST * PART_BLOCK) && same_bytes(head_ + 40, (u8 *)h + 40, 32);
    give(second); if (!good_) return (u8 *)"The second list of parts, the spare one, is damaged or different.";
    // Golem's row, with the numbers the firmware told us. And who else is there?
    pt_row = get32(pt_step + 4) - 1; if (pt_row > 127) return odd;
    // (Its own number, its place and, above, its content prove that it's Golem's part. Its name and kind don't: the program that
    // wrote the pendrive may have given it others.)
    u64 r = (u64)list_ + pt_row * PART_ROW;
    if (!same_bytes((u8 *)r + 16, (u8 *)pt_step + 24, 16) || get64(r + 32) != pt_first
        || get64(r + 40) != pt_end) return (u8 *)"Golem's own row in the list isn't as expected.";
    u64 others = 0; u64 two = 0;
    for (u64 i = 0; i < 128; i++) {
        u64 o = (u64)list_ + i * PART_ROW; u64 used = 0;
        for (u64 k = 0; k < 16; k++) if (list_[i * PART_ROW + k]) used = 1;
        if (used && i != pt_row) {
            others++; two = o;
        }
    }
    if (others) {
        if (others > 1 || !part_called(two,
            part_name())) return (u8 *)"There's another part on it already, and it isn't from here.";
        pt_new = get64(two + 32); pt_new_end = get64(two + 40);
        if (pt_new <= pt_end + PART_LIST || pt_new_end < pt_new || pt_new_end > pt_last - 33) return odd;
        // (the second head behind Golem's part, too: it stopped after step 2b)
        if (pt_old != pt_last && (!aside || pt_old != pt_end + 1 + PART_LIST || pt_new <= pt_old)) return odd;
        if (aside) at = part_usual(room, (u8 *)r);
        if (!at) return odd;
        pt_list = at; pt_state = PART_THERE; if (aside) pt_state = PART_HALF;
        return 0;
    }
    if (aside) return odd;
    pt_list = at;
    // The free place: behind Golem's part, a little room for the list and the head of steps 2b and 4, and behind the old second
    // head; from a whole MB to a whole MB, because pendrives work in big pieces inside.
    u64 from = pt_end + 2 + PART_LIST; if (pt_old < pt_last && from <= pt_old) from = pt_old + 1;
    pt_new = (from + PART_MB - 1) / PART_MB * PART_MB; pt_new_end = pt_last - 32;
    if (pt_old == pt_last) pt_new_end = pt_spare;
    pt_new_end = pt_new_end / PART_MB * PART_MB;
    if (pt_new_end < pt_new + PART_LEAST) return (u8 *)"There's no room for a second part: it needs 512 MB.";
    if (pt_new_end - pt_new > 0xf0000000) pt_new_end = pt_new + 0xf0000000;      // (FAT32 can't count further: 2 TB)
    pt_new_end = pt_new_end - 1; pt_state = PART_CAN; return 0;
}
// part_ready: both. It takes the memory for them first.
u8 *part_ready()
{
    pt_state = PART_NONE; pt_disk = 0;
    if (!pt_box) {
        u64 p = 0;
        if (ask(boot, 40, 0, 4, 64, (u64)&p, 0, 0)) return (u8 *)"Not enough memory.";
        pt_box = (u8 *)p; pt_front = pt_box + 65536; pt_kept = pt_front + 32768;
        part_back = pt_box + 131072;
    }
    u8 *no = part_find(); if (no) return no;
    return part_lists();
}
