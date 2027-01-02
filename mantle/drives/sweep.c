// mantle/drives/sweep.c: big disks, in pieces: putting them away, and their saves
// (It belongs to mantle/drives/big.c, which says what all of it is about.)

u64 has_word(u8 *p, u64 n, u8 *w);                         // further down: mantle/making/lie.c
u64 big_waits;                                             // where the note of the waiting room is (mantle/start.c)
// back_left: is this file a leftover of a disk that stays (mantle/drives/back.c), without its list?
u64 back_left(u64 two, u8 *n)                              // is this one of back.c's, without a list?
{
    u64 l = length(n); u64 i = 0; if (l > 80) return 0; if (ends_with(n, (u8 *)".back.list.new")) return 1;
    while (i < l && !(starts(n + i, (u8 *)".back") && (!n[i + 5] || (n[i + 5] == '.' && is_number(n[i + 6]))))) i++;
    if (i >= l) return 0;
    u8 t[120]; u8 list[100]; copy(list, n, i); list[i] = 0; add(list, (u8 *)".back.list");
    return !exists(path_put(t, two, (u8 *)"saves", list));
}
// big_sweep: throw away files of changes that no room needs any more, for example after a power cut.
void big_sweep()
{
    u8 mine[60]; u8 other[60]; big_first_name(mine, room_note); big_first_name(other, big_waits);
    for (u64 k = 0; k < 160; k++) {
        u64 folder = folder_both(k / 80, (u8 *)"saves"); u8 one[100]; one[0] = 0; u8 path[130];
        if (!folder) {
            k = k / 80 * 80 + 79; continue;
        }
        while (!one[0] && next_in(folder)) if (length(found) < 90
            && ((starts(found, (u8 *)"now-") && has_word(found, length(found), (u8 *)".changes") && !starts(found, mine)
            && !starts(found, other)) || back_left(k < 80, found))) copy(one, found, length(found) + 1);
        close(folder); if (!one[0]) { k = k / 80 * 80 + 79; continue; }
        delete(path_put(path, k < 80, (u8 *)"saves", one));
    }
}

// big_mark: the fingerprint, as said above. 0 = it can't be read. "size": as the files have it, not made full.
u64 big_mark(u64 d, u64 size)
{
    u8 *p = take(BIG_CHUNK);
    if (!p) return 0;
    u8 s[8]; put64((u64)s, size); u64 h = marks_on(marks_first(), s, 8); u64 good_ = 1;
    u64 several = drive_(d, D_ONE) == big_one();
    for (u64 i = 0; good_ && i < BIG_FILES; i++) {
        if (several) { put64((u64)s, big_had(d, i)); h = marks_on(h, s, 8); }
        // (56: when it was written: the year, month, day, hour, minute, second)
        if (big_had(d, i)) { u64 f = big_file(d, i); good_ = f && get_info(f); h = marks_on(h, info + 56, 7); }
    }
    for (u64 i = 0; good_ && i < 16; i++) { good_ = big_reads(d, i * BIG_CHUNK, p, BIG_CHUNK); h = marks_on(h, p, BIG_CHUNK); }
    for (u64 i = 1; good_ && i <= 64; i++) {
        u64 at = (size - PAGE) / 64 * i; good_ = big_reads(d, at, p, PAGE);
        h = marks_on(h, p, PAGE);
    }
    if (good_) good_ = big_reads(d, size - PAGE, p, PAGE); h = marks_on(h, p, PAGE);
    give(p); if (!good_) return 0; if (!h) h = 1; return h;
}
// big_take: plug a big disk in (its name stands in the note already). If there isn't much memory, it gets fewer boxes. several:
// it lies in files of 2 GB. 0 = it can't be read, or it's too big, or there's no memory.
u64 big_take(u64 d, u8 *path, u64 size, u64 kind, u64 several)
{
    u64 one = SECTOR;
    if (kind == IS_CD) one = CD_SECTOR;
    if ((size < big_from && !several) || size > big_most() || (!several && size > 0xffffffff)) return 0;
    u64 raw = size; size = (size + one - 1) / one * one; u64 at = 0; u64 many = big_many;
    while (many >= BIG_LEAST && ask(boot, 40, 0, 2, big_pages(size, many), (u64)&at, 0, 0)) {
        at = 0; many = many / 2;
    }
    if (!at) return 0;
    fill((u8 *)at, 0, big_pages(size, many) * PAGE); u64 n = drive_note(d); u64 long_ = big_one();
    if (!several) long_ = 0x100000000;
    put64(n + D_AT, at); put64(n + D_SIZE, size); put64(n + D_FLOPPY, kind);
    put64(n + D_BOXES, many); put64(n + D_PLACES, 0); put64(n + D_ONE, long_);
    u64 files_ = 1; if (several) files_ = (size + long_ - 1) / long_;
    for (u64 i = 0; i < files_; i++) put64(big_files(d) + BIG_HAD + i * 8, big_size_at(big_disk_name(drive_name(d), i)));
    u64 mark = big_mark(d, raw); if (!mark) { drive_wipe(d); return 0; }
    put64(n + D_MARK, mark); ear_file((u8 *)"read", path, size); return at;
}

// big_lies: where in the file of changes this page lies, counted from 1. 0 = nowhere. (The list may come from the small room of
// the second wall. A place behind the end of that file isn't one.)
u64 big_lies(u64 d, u64 page) { u64 p = get32(big_piece(d, page)); if (p > drive_(d, D_PLACES)) return 0; return p; }
// big_put_away: the changed pieces of this box go into the file of changes. Pieces that lie side by side there go together,
// that's quicker. 0 = it didn't work; then they stay in the box.
u64 big_put_away(u64 d, u64 b)
{
    u64 note = big_note(d, b); u64 bits = get64(note + 8); if (!bits) return 1;
    u64 first = (get64(note) - 1) * (BIG_CHUNK / PAGE); u64 i = 0;
    // (the note isn't right: nobody knows where this belongs)
    if (first >= disk_pages(drive_(d, D_SIZE)) || bits >> 16) return 0;
    while (i < 16) {
        if (!(bits >> i & 1)) { i++; continue; }
        u64 from = i; u64 place_ = big_lies(d, first + i); u64 new_ = !place_;
        if (new_) place_ = drive_(d, D_PLACES) + 1;
        i++;
        while (i < 16 && bits >> i & 1 && ((new_ && !get32(big_piece(d, first + i)))
            || (!new_ && get32(big_piece(d, first + i)) == place_ + i - from))) i++;
        // (each page of the disk has one place in that file at most. More is a list that somebody spoiled)
        u64 n = i - from; if (new_ && place_ - 1 + n > disk_pages(drive_(d, D_SIZE))) return 0;
        if (!big_changed(d, (place_ - 1) * PAGE, (u8 *)big_box_at(d, b) + from * PAGE, n * PAGE, 1)) return 0;
        for (u64 k = 0; k < n; k++) {
            put32(big_piece(d, first + from + k), place_ + k);
            bits = bits & (0xffff ^ (u64)1 << (from + k));
        }
        put64(note + 8, bits); if (new_) put64(drive_note(d) + D_PLACES, place_ - 1 + n);
    }
    return 1;
}
// big_box: the place in memory of this chunk; it's fetched if it isn't there. 0 = it can't be read, or the pendrive is full and
// no box can be emptied.
// big_free: which box can be emptied? "clean": only one without changes
u64 big_free(u64 d)
{
    u64 many = drive_(d, D_BOXES);
    for (u64 clean = 0; clean < 2; clean++) {
        u64 best = many;
        for (u64 b = 0; b < many; b++) {
            u64 n = big_note(d, b);
            if (clean && get64(n + 8)) continue;
            if (best == many || get64(n + 16) < get64(big_note(d, best) + 16)) best = b;
        }
        if (best < many && big_put_away(d, best)) return best;
    }
    return many;
}
// big_box: bring a piece of the disk into a box. If all are full, the one that wasn't used for longest makes room, and is written
// away first if it was changed.
u64 big_box(u64 d, u64 chunk)
{
    big_turn++; u64 is = get32(big_where(d, chunk)); if (is > drive_(d, D_BOXES)) is = 0;
    if (is) {
        put64(big_note(d, is - 1) + 16, big_turn);
        return big_box_at(d, is - 1);
    }
    // (the files are on the big side of the second wall. It puts the piece into a box, and then it's in the list)
    if (small_side) {
        if (!hatch(ASK_CHUNK, d, chunk, big_turn)) return 0;
        is = get32(big_where(d, chunk)); if (!is || is > drive_(d, D_BOXES)) return 0;
        return big_box_at(d, is - 1);
    }
    u64 b = big_free(d); if (b >= drive_(d, D_BOXES)) return 0;
    u64 note = big_note(d, b); u64 was = get64(note);
    if (was && was <= big_chunks(drive_(d, D_SIZE))) put32(big_where(d, was - 1), 0);
    put64(note, 0); put64(note + 8, 0); put64(note + 16, 0); u8 *p = (u8 *)big_box_at(d, b);
    // First from the disk's file (unless all of it was changed), then the changed pieces over it.
    u64 first = chunk * (BIG_CHUNK / PAGE); u64 at = chunk * BIG_CHUNK;
    u64 n = drive_(d, D_SIZE) - at;
    if (n > BIG_CHUNK) n = BIG_CHUNK;
    u64 pieces = disk_pages(n); u64 other = 0; for (u64 i = 0; i < pieces; i++) if (!get32(big_piece(d, first + i))) other = 1;
    if (n < BIG_CHUNK) fill(p, 0, BIG_CHUNK);
    if (other && !big_reads(d, at, p, n)) return 0;
    u64 i = 0; while (i < pieces) {
        u64 place_ = big_lies(d, first + i); u64 from = i; i++; if (!place_) continue;
        while (i < pieces && get32(big_piece(d, first + i)) == place_ + i - from) i++;
        if (!big_changed(d, (place_ - 1) * PAGE, p + from * PAGE, (i - from) * PAGE, 0)) return 0;
    }
    put64(note, chunk + 1); put64(note + 16, big_turn); put32(big_where(d, chunk), b + 1); return (u64)p;
}
// The two ways through, for mantle/drives/disk.c. (It has looked already whether those bytes are on the disk.)
// big_out: read n bytes of a big disk.   big_in: write them.
u64 big_out(u64 d, u64 from, u8 *to, u64 n)
{
    while (n) {
        u64 x = from % BIG_CHUNK; u64 k = BIG_CHUNK - x;
        if (k > n) k = n;
        u64 p = big_box(d, from / BIG_CHUNK);
        if (!p) return 0;
        copy(to, (u8 *)p + x, k); to = to + k; from = from + k; n = n - k;
    }
    return 1;
}
// big_room: box b is going to be changed. At least a quarter of the boxes always stays without changes, or a room on a full
// pendrive couldn't even read any more. 0 = the pendrive is full.
u64 big_room(u64 d, u64 b)
{
    // (it has changes already: then it's one of the others)
    u64 many = drive_(d, D_BOXES); if (b >= many) return 0;
    if (get64(big_note(d, b) + 8)) return 1;
    u64 with = 0; u64 old = many;
    for (u64 i = 0; i < many; i++) if (get64(big_note(d, i) + 8)) {
        with++;
        if (old == many || get64(big_note(d, i) + 16) < get64(big_note(d, old) + 16)) old = i;
    }
    if (with < many - many / 4) return 1;
    if (small_side) return hatch(ASK_AWAY, d, old, 0);
    return big_put_away(d, old);
}
// big_in: write onto the disk: into a box, and mark what was changed.
u64 big_in(u64 d, u64 at, u8 *from, u64 n)
{
    while (n) {
        u64 x = at % BIG_CHUNK; u64 k = BIG_CHUNK - x;
        if (k > n) k = n;
        u64 p = big_box(d, at / BIG_CHUNK);
        if (!p) return 0;
        u64 b = get32(big_where(d, at / BIG_CHUNK)) - 1;
        if (!big_room(d, b)) return 0;
        copy((u8 *)p + x, from, k);
        u64 note = big_note(d, b); u64 bits = get64(note + 8);
        for (u64 i = x / PAGE; i <= (x + k - 1) / PAGE; i++) bits = bits | (u64)1 << i;
        put64(note + 8, bits); from = from + k; at = at + k; n = n - k;
    }
    return 1;
}
// big_is_changed: was this page changed since the room began?
u64 big_is_changed(u64 d, u64 page)
{
    if (get32(big_piece(d, page))) return 1;
    u64 b = get32(big_where(d, page / 16)); if (b > drive_(d, D_BOXES)) return 1;
    return b && get64(big_note(d, b - 1) + 8) >> page % 16 & 1;
}
