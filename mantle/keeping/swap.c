// mantle/keeping/swap.c: the last moment of a room: its files, and exchanging the old one for the new one
// (It belongs to mantle/keeping/last.c, which says what all of it is about.)

// THE LIST, its first page: 0 "GOLEMLAST-1"   16 how many slots   24 which file has the pages, 1 or 2   32 how long the writing
// took, in thousandths of a second   40 how much was written   48 how many pages in all   64 the date, in words
enum { L_SLOTS = 16, L_FILE = 24, L_TOOK = 32, L_WROTE = 40, L_ALL = 48, L_DATE = 64 };
u8 last_name_[140];
// last_file: the path of one of the files of this room: which: 0 = the list, 1 or 2 = the pages.
u8 *last_file(u8 *name, u64 which)
{
    u8 n[70]; n[0] = 0; if (length(name) > MA_LONGEST) return (u8 *)"-";
    add(n, name); if (!which) add(n, (u8 *)".last"); else { add(n, (u8 *)".pages"); add_number(n, which, 0); }
    return path_put(last_name_, two_find() != 0, (u8 *)"saves", n);
}
// last_mend: the power went exactly between "the old list goes" and "the new one gets its name": then only NAME.last.new is
// there, and it's whole. Give it its name.
void last_mend(u8 *name)
{
    u8 new_[150]; new_[0] = 0; add(new_, last_file(name, 0)); add(new_, (u8 *)".new");
    if (exists(last_file(name, 0)) || !exists(new_)) return;
    if (pipe_whole(new_)) rename(new_, last_file(name, 0)); else delete(new_);
}
// last_there: has this room a last moment on the pendrive?
u64 last_there(u8 *name) { if (!*name || !may_good_name(name)) return 0; last_mend(name); return exists(last_file(name, 0)); }
// last_delete: take the last moment of this room away. First the list: without it the pages mean nothing.
void last_delete(u8 *name)
{
    if (!*name || !may_good_name(name)) return;
    u8 new_[150]; new_[0] = 0; add(new_, last_file(name, 0)); add(new_, (u8 *)".new"); delete(new_);
    delete(last_file(name, 0)); delete(last_file(name, 1)); delete(last_file(name, 2));
}
// last_head: read the first page of the list (and behind it the room's note, if there's room for two pages). 0 = there's no such
// list.
u64 last_head(u8 *name, u8 *to, u64 n)
{
    u64 f = open(last_file(name, 0), 1, 0, 0); if (!f) return 0;
    u64 fine = big_moves(f, 0, to, n, 0) == n && same_bytes(to, (u8 *)"GOLEMLAST-1", 12); close(f); return fine;
}
// note_clean: a copy of the room's note for the pendrive: where things were in memory doesn't belong there.
void note_clean(u8 *n)
{
    copy(n, (u8 *)room_note, PAGE); fill(n + NOTE_DATE, 0, 24); add_date(n + NOTE_DATE);
    put64((u64)n + NOTE_MEMORY, 0); put64((u64)n + NOTE_EXTRA, 0); put64((u64)n + NOTE_MORE, 0); fill(n + NOTE_RAM, 0, 16);
    fill(n + NOTE_PIECES, 0, (PIECES - 1) * 16); fill(n + NOTE_KEEP, 0, 16);
    for (u64 d = 0; d < NO_DRIVE; d++) {
        put64((u64)n + NOTE_DISK + d * D_STEP + D_AT, 0);
        fill(n + NOTE_DISK + d * D_STEP + D_BOXES, 0, D_OWN_END - D_BOXES);
    }
}

u64 ticks(); u64 esc_ms(u64 from);                         // further down: mantle/chips/chips.c and mantle/view/screen.c
u64 drive_piece(u64 d, u64 i);                             // further down: mantle/keeping/saves.c
// THE LINE at the bottom of the room's picture, while it's saved.   keep_says: write it, at most four times a second.
u64 keep_said;
void keep_says(u64 done, u64 all)
{
    if (page_text || (keep_said && esc_ms(keep_said) < 250)) return;
    keep_said = ticks(); u8 t[90]; t[0] = 0; add(t, (u8 *)" saving "); add_number(t, done * 100 / (all + 1), 0);
    add(t, (u8 *)" %, "); add_number(t, keep_wrote / 1048576, 0); add(t, (u8 *)" MB      a key: Lantern now   ");
    cursor(0, rows - 1); color(NORMAL); show_n(t, length(t));
}
// keep_stops: did you press a key? Then saving waits for the next time. (The keys of a task don't count.)
// (Pulled out while it's being written: it goes on to the end, and no key stops it any more.)
u64 hurry_heard(); u64 hurry_on();                         // further down: mantle/view/screen.c
u64 keep_stops(u64 may_stop)
{
    alarm_clock(60); hurry_heard(); if (hurry_on()) return 0;
    return may_stop && !play && key_now() != 0;
}

// keep_all: all pages of the room, one after the other: its memory, its pretend parts, its disk. 1 = done, 2 = a key stopped it,
// 0 = it didn't work.
u64 keep_all(u64 may_stop)
{
    u8 *p = take(PAGE); if (!p) return 0;
    u64 disk = 0; if (disk_(D_AT)) disk = disk_pages(disk_(D_SIZE)); u64 mem = room_size / PAGE; u64 parts_ = extra_all() / PAGE;
    u64 all = mem + parts_; u64 n = 0; u64 r = 1;
    for (u64 i = 0; r == 1 && i < all; i++) {
        if (i < mem) { if (!keep_page(i * PAGE, (u8 *)ram(i * PAGE), 0)) r = 0; }
        else if (!keep_page(of_extra() + (i - mem) * PAGE, (u8 *)extra_piece((i - mem) * PAGE), 0)) r = 0;
        n++; if (n % 1024 == 0) { keep_says(i, all); if (r && keep_stops(may_stop)) r = 2; }
    }
    // (its disk: only what it wrote since the last time. Those pieces may lie in the file of changes, so looking at all of them
    // each time would be slow)
    u64 some = 0;
    for (u64 i = 0; r == 1 && i < disk; i++) if (keep_touched(i) && drive_is_changed(DRIVE_DISK, i)) {
        fill(p, 0, PAGE);
        if (!drive_out(DRIVE_DISK, i * PAGE, p, drive_piece(DRIVE_DISK, i)) || !keep_page(of_disk() + i * PAGE, p, 1)) r = 0;
        some++; if (some % 256 == 0) { keep_says(all, all); if (r && keep_stops(may_stop)) r = 2; }
    }
    give(p); if (!slots_go()) r = 0; return r;
}
// keep_right: read back every page that the new list needs, and that nobody has read back yet: is it right?
// (With a big room that's some GB, and takes longer than the 5 seconds that Golem waits for an answer when the pendrive is pulled
// out. So it listens meanwhile, and says "I heard it": K4, 1 January 2027.)
u64 keep_right()
{
    if (ask(slots_file, 80, slots_file, 0, 0, 0, 0, 0)) return 0;
    u64 used_ = keep_(K_USED); u64 i = 0;
    while (i < used_) {
        u64 n = 0; hurry_heard();
        while (i + n < used_ && n < SLOTS_ONCE && (get64(keep_slot(i + n)) & (slot_now() | slot_listed())) == slot_now()) n++;
        if (!n) { i++; continue; }
        if (big_moves(slots_file, i * PAGE, slots_box, n * PAGE, 0) != n * PAGE) return 0;
        for (u64 k = 0; k < n; k++) if (disk_marks(slots_box + k * PAGE, PAGE) != get64(keep_slot(i + k) + 8)) return 0;
        i = i + n;
    }
    return 1;
}
// keep_list: write the new list, and let it take the place of the old one.
u64 keep_list(u8 *name, u64 from)
{
    u8 path[140]; path[0] = 0; add(path, last_file(name, 0)); u8 *h = take(2 * PAGE); if (!h) return 0;
    fill(h, 0, PAGE); copy(h, (u8 *)"GOLEMLAST-1", 12); u64 used_ = keep_(K_USED); u64 all = 0;
    for (u64 i = 0; i < used_; i++) if (get64(keep_slot(i)) & slot_now()) all++;
    put64((u64)h + L_SLOTS, used_); put64((u64)h + L_FILE, keep_(K_FILE)); put64((u64)h + L_WROTE, keep_wrote);
    put64((u64)h + L_ALL, all); put64((u64)h + L_TOOK, esc_ms(from)); add_date(h + L_DATE); note_clean(h + PAGE);
    u64 went = pipe_write(path); if (went) pipe_put(h, 2 * PAGE); give(h); if (!went) return 0;
    for (u64 i = 0; i < used_ && !pipe_bad; i++) {
        if (!(i & 4095)) hurry_heard();
        u8 l[16]; u64 q = get64(keep_slot(i)); fill(l, 0, 16);
        if (q & slot_now()) { put64((u64)l, slot_number(q) + 1); put64((u64)l + 8, get64(keep_slot(i) + 8)); }
        pipe_put(l, 16);
    }
    pipe_over = 1; went = pipe_done(path); pipe_over = 0; return went;
}
// keep_room: write down the last moment of the room, which stands still. 1 = it's whole on the pendrive, 2 = a key stopped it, 0
// = it didn't work, and the moment before is still there.
u64 keep_room(u64 may_stop)
{
    u8 name[60]; copy(name, may_name(), 48); if (!name[0] || may_throw() || spoiled || !may_good_name(name)) return 0;
    u64 from = ticks(); keep_wrote = 0; keep_said = 0; keep_says(0, 1);
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\saves"); last_mend(name); shared_back();
    // No table: then nobody knows what lies in the files there are. All of it goes into the other one, and the old stays whole
    // meanwhile.
    if (!keep_at()) {
        if (!keep_make(room_size / PAGE + extra_all() / PAGE + 4096)) return 0;
        u8 *h = take(PAGE); u64 other = 1; if (h && last_head(name, h, PAGE) && get64((u64)h + L_FILE) == 1) other = 2;
        give(h); keep_put(K_FILE, other); delete(last_file(name, other));
        fill((u8 *)keep_at() + PAGE, 255, keep_bits(keep_(K_DISK)) * PAGE);
    }
    slots_box = take(SLOTS_ONCE * PAGE); slots_many = 0; slots_file = 0;
    if (slots_box) slots_file = open(last_file(name, keep_(K_FILE)), 3, 1, 0);
    u64 r = slots_file != 0; if (r) r = keep_all(may_stop);
    if (r == 1 && !(keep_right() && keep_list(name, from))) r = 0;
    if (r == 2) ask(slots_file, 80, slots_file, 0, 0, 0, 0, 0);
    if (slots_file) close(slots_file);
    give(slots_box); slots_box = 0; slots_file = 0; if (r == 2) return 2;
    // (it didn't work: what the table says isn't sure any more. Next time from the beginning)
    if (!r) { keep_end(); return 0; }
    for (u64 i = 0; i < keep_(K_USED); i++) {
        u64 q = get64(keep_slot(i)); if (q & slot_now()) put64(keep_slot(i), q | slot_listed()); else put64(keep_slot(i), 0);
    }
    keep_order(); fill((u8 *)keep_at() + PAGE, 0, keep_bits(keep_(K_DISK)) * PAGE);
    delete(last_file(name, 3 - keep_(K_FILE))); put64(room_note + NOTE_KEPT, 1); heard_room((u8 *)"saved"); return 1;
}
