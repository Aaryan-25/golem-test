// mantle/keeping/last.c: the last moment of a room: written by itself whenever Lantern comes over it
// (It goes on in mantle/keeping/swap.c and mantle/keeping/source.c.)
//
// A room is a save: its disk, what it may do, and its last moment belong together. When Lantern comes over a room, the room
// stands still, and its last moment is written down. Later, also after the PC was switched off, GO ON brings it back exactly
// there.
//
// WHY NOT AS F5 DOES IT (mantle/keeping/saves.c)? That writes all of the room each time, and Windows XP has hundreds of MB: far
// too slow for every look at Lantern. So here only those pages are written that are different from the last time. How is that
// known? For each page that is on the pendrive, there's a fingerprint in memory (8 bytes). Looking through 512 MB for changes
// that way takes less than a second.
//
// THE FILES, both in mantle\saves:
//   NAME.pages1 or NAME.pages2   the pages, one after the other, 4096 bytes each. A place in it is called a slot
//   NAME.last                    the list: a page about it, the room's note (mantle/keeping/note.c), and 16 bytes for each slot: which page lies there (its number + 1, 0 = nobody), and its fingerprint. Then a fingerprint of the whole list
//
// THE OLD MOMENT ONLY GOES WHEN THE NEW ONE IS WHOLE. A page that changed never goes over its old slot, but into another one. The
// list on the pendrive still speaks of the old slots, so until the new list is there, the old moment is whole. The steps:
//   1. the changed pages go into free slots, and are read back     2. the new list is written beside the old one, and read back
//   3. the old list goes, and the new one gets its name            4. now the old slots are free
// Wherever the power goes, one of the two is whole (between the two halves of step 3 it's NAME.last.new: last_mend).
// A key stops it: then Lantern comes at once. What was written already isn't lost: the next time it goes on from there.
//
// IN MEMORY, for the room that is there ("the table"; where it is stands in the room's note at NOTE_KEEP):
//   a page of numbers (the enum below)  |  one bit for each page of its disk: written since the last moment?  |  16 bytes for each slot: its page's number, with two signs, and the fingerprint  |  a list to find a page's slot quickly
// The two signs: SLOT_NOW = this is how the page is now; SLOT_LISTED = the list on the pendrive speaks of this slot, so nobody
// may write there.
// Finding: the page's number, stirred, says where in the last list its slot stands; is somebody else there, it stands a place
// further on.

enum { K_PAGES = 0, K_USED = 8, K_MOST = 16, K_FIND = 24, K_FILE = 32, K_DISK = 40, K_FREE = 48, K_GO_ON = 56, K_SLOT = 16,
    SLOT_BEST = 1048000 };                                 // (more slots than that: the file would be over 4 GB)
// slot_now: the sign "this is how it is now".   slot_listed: the sign "the list on the pendrive needs it".   slot_number: only
// the number, without signs.
u64 slot_now() { return (u64)1 << 62; }
u64 slot_listed() { return (u64)1 << 61; }
u64 slot_number(u64 q) { return q & 0xffffffffffffff; }
// keep_at: where the table is. 0 = there's none: this room has no last moment yet, or nobody knows what it's like.
u64 keep_at() { if (!room_note) return 0; return get64(room_note + NOTE_KEEP); }
// keep_: one of its numbers.   keep_put: write one.
u64 keep_(u64 at) { return get64(keep_at() + at); }
void keep_put(u64 at, u64 v) { put64(keep_at() + at, v); }
// keep_bits: how many pages the bits for the disk take.
u64 keep_bits(u64 pages) { return pages / 8 / PAGE + 1; }
// keep_slot: where slot number i stands in the table.   keep_row: where place i of the list for finding is.
u64 keep_slot(u64 i) { return keep_at() + (1 + keep_bits(keep_(K_DISK))) * PAGE + i * K_SLOT; }
u64 keep_row(u64 i) { return keep_slot(keep_(K_MOST)) + i * 4; }
// keep_end: give the table back. (It says something about the room, so it's wiped.)
void keep_end()
{
    u64 at = keep_at(); if (!at) return;
    u64 n = keep_(K_PAGES); fill((u8 *)at, 0, n * PAGE); ask(boot, 48, at, n, 0, 0, 0, 0); put64(room_note + NOTE_KEEP, 0);
}
// keep_first: where the search for this page begins.
u64 keep_first(u64 number) { return (number / PAGE * 0x9e3779b97f4a7c15 >> 32) & (keep_(K_FIND) - 1); }
// keep_find: which slot belongs to this page? The answer is the slot + 1; 0 = none.
u64 keep_find(u64 number)
{
    u64 many = keep_(K_FIND); u64 i = keep_first(number);
    for (u64 k = 0; k < many; k++) {
        u64 s = get32(keep_row(i)); if (!s) return 0;
        u64 q = get64(keep_slot(s - 1)); if (q && slot_number(q) == number) return s;
        i = (i + 1) & (many - 1);
    }
    return 0;
}
// keep_hang: from now on this page is found in slot s.
void keep_hang(u64 number, u64 s)
{
    u64 many = keep_(K_FIND); u64 i = keep_first(number);
    for (u64 k = 0; k < many; k++) {
        u64 was = get32(keep_row(i));
        if (!was || slot_number(get64(keep_slot(was - 1))) == number) { put32(keep_row(i), s + 1); return; }
        i = (i + 1) & (many - 1);
    }
}
// keep_order: make the list for finding anew, and count the free slots.
void keep_order()
{
    fill((u8 *)keep_row(0), 0, keep_(K_FIND) * 4); u64 free = 0;
    for (u64 i = 0; i < keep_(K_USED); i++) {
        u64 q = get64(keep_slot(i)); if (!q) free++; else if (q & slot_now()) keep_hang(slot_number(q), i);
    }
    keep_put(K_FREE, free); keep_put(K_GO_ON, 0);
}
// keep_make: a table with room for so many slots. If there's a smaller one already, all of it moves over. 0 = no memory.
u64 keep_make(u64 most)
{
    u64 old = keep_at(); u64 disk = disk_pages(disk_(D_SIZE)); u64 find_ = 4096; while (find_ < most * 2) find_ = find_ * 2;
    u64 pages_ = 1 + keep_bits(disk) + disk_pages(most * K_SLOT + find_ * 4); u64 at = 0;
    if (ask(boot, 40, 0, 2, pages_, (u64)&at, 0, 0)) return 0;
    fill((u8 *)at, 0, pages_ * PAGE);
    if (old) {
        u64 n = (1 + keep_bits(disk)) * PAGE + keep_(K_USED) * K_SLOT; copy((u8 *)at, (u8 *)old, n); keep_end();
    }
    put64(room_note + NOTE_KEEP, at);
    keep_put(K_PAGES, pages_); keep_put(K_MOST, most); keep_put(K_FIND, find_); keep_put(K_DISK, disk); keep_order(); return 1;
}
// keep_touch: the room wrote on these pages of its disk: they must be looked at next time.   keep_touched: was this page written
// since the last moment? (Without a table: yes, all.)
void keep_touch(u64 page, u64 n)
{
    if (!keep_at()) return;
    for (u64 i = page; i < page + n && i < keep_(K_DISK); i++) {
        u8 *b = (u8 *)keep_at() + PAGE + i / 8; b[0] = (u8)(b[0] | 1 << i % 8);
    }
}
u64 keep_touched(u64 page) { if (!keep_at()) return 1; u8 *b = (u8 *)keep_at() + PAGE + page / 8; return b[0] >> page % 8 & 1; }

// WRITING. Pages for slots side by side are collected, and go to the pendrive 1 MB at a time.
u64 slots_file, slots_first, slots_many; u8 *slots_box; u64 keep_wrote;      // (keep_wrote: so many bytes this time)
enum { SLOTS_ONCE = 256 };
// slots_go: write what was collected. 0 = the pendrive didn't take it.
u64 slots_go()
{
    u64 n = slots_many * PAGE; slots_many = 0; if (!n) return 1;
    return big_moves(slots_file, slots_first * PAGE, slots_box, n, 1) == n;
}
// slot_free: a slot for a page. Mostly a new one at the end, because writing in one piece is quicker. Only when a third of the
// file is free places, those are used again. 0 = there's none; else the slot + 1.
u64 slot_free()
{
    u64 used_ = keep_(K_USED);
    if (keep_(K_FREE) > used_ / 3) {
        for (u64 i = keep_(K_GO_ON); i < used_; i++) if (!get64(keep_slot(i))) {
            keep_put(K_GO_ON, i + 1); keep_put(K_FREE, keep_(K_FREE) - 1); return i + 1;
        }
    }
    if (used_ >= SLOT_BEST) return 0;
    if (used_ >= keep_(K_MOST) && !keep_make(used_ + used_ / 2 + 1024)) return 0;
    keep_put(K_USED, used_ + 1); return used_ + 1;
}
// keep_page: this page of the room looks like this now. Is it on the pendrive already? If not, it gets a slot, and is written.
// zeros:
// 1 = also a page of zeros counts (on the disk it can mean "this was wiped"). 0 = it didn't work.
u64 keep_page(u64 number, u8 *from, u64 zeros)
{
    u64 s = keep_find(number); u64 q = 0; if (s) q = get64(keep_slot(s - 1));
    u64 is = (q & slot_now()) != 0;
    if (!zeros && empty_page_((u64)from)) {
        if (is) { if (q & slot_listed()) put64(keep_slot(s - 1), q ^ slot_now()); else put64(keep_slot(s - 1), 0); }
        return 1;
    }
    u64 mark = disk_marks(from, PAGE); if (is && get64(keep_slot(s - 1) + 8) == mark) return 1;
    // (the list on the pendrive needs that slot: leave it, and take another)
    if (is && q & slot_listed()) { put64(keep_slot(s - 1), q ^ slot_now()); is = 0; }
    if (!is) {
        s = slot_free(); if (!s) return 0;
        put64(keep_slot(s - 1), 0); keep_hang(number, s - 1); put64(keep_slot(s - 1), number | slot_now());
    }
    put64(keep_slot(s - 1) + 8, mark);
    if (slots_many && (slots_many == SLOTS_ONCE || slots_first + slots_many != s - 1) && !slots_go()) return 0;
    if (!slots_many) slots_first = s - 1;
    copy(slots_box + slots_many * PAGE, from, PAGE); slots_many++; keep_wrote = keep_wrote + PAGE; return 1;
}
