// mantle/watch/pieces.c: what is different on a room's disk, piece by piece
// (It goes on in mantle/watch/rows.c, parts.c, fat.c, ntfs.c and tell.c. What is kept of it: mantle/watch/table.c.)
//
// WATCH: what did a program do in the room? Nothing inside is asked. Golem has the disk as its files have it: that is BEFORE.
// What the room wrote lies beside that (mantle/drives/disk.c, big.c): both together are NOW. Here is the list of all pieces of
// 512 bytes that are different between the two, and the two ways to read.
//
// ONLY READING: nothing here writes on a disk, and the room that waits doesn't notice. (Of a big disk a few boxes are exchanged
// for others, as when the room reads.)
//
// EVERYTHING ON THE DISK IS A STRANGER'S WORD, and it was written to be believed: lists that go round in circles, files as long
// as the sea, places far behind the end. So nothing is read past trace_get, which asks for the edges each time, and whatever
// goes through a list counts its steps in trace_work. Is that used up, the look ends with "strange".
enum { TRACE_CHUNK = 65536, TRACE_BOXES = 8, TRACE_BOOT = 512, TS_FILES = 0, TS_OWN = 1, TS_START = 2, TS_NONE = 3 };
u64 trace_at;                                              // the table (mantle/watch/table.c)
u64 trace_d, trace_size, trace_file;                       // the drive, how big it is, and the file of a small one
// the pieces of 4096 bytes that are different: their numbers, which
u64 trace_many; u8 *trace_list; u8 *trace_mask; u8 *trace_own;
                                                           // of their eight parts are, and which of those somebody owns
u8 *trace_boxes; u64 trace_tag[16]; u64 trace_used[16]; u64 trace_turn;       // what was read last: 8 boxes before, 8 now
u64 trace_work, trace_bad;                                 // how much work is left; how the look has to end (WS_..., 0 = go on)
// trace_ends: the look can't go on, for this reason. The first one counts. Always 0.
u64 trace_ends(u64 why) { if (!trace_bad) trace_bad = why; return 0; }
// trace_step: n steps of work. 0 = it's enough: whatever goes on so long goes round in circles.
u64 trace_step(u64 n)
{
    if (trace_bad) return 0;
    if (n >= trace_work) return trace_ends(WS_STRANGE);
    trace_work = trace_work - n; return 1;
}
// trace_before: n bytes of the disk as its own files have them. What no file has is zeros.
u64 trace_before(u64 at, u8 *to, u64 n)
{
    if (drive_big(trace_d)) return big_reads(trace_d, at, to, n);
    fill(to, 0, n); u64 is = big_size_of(trace_file); u64 there = 0; if (at < is) there = is - at;
    if (there > n) there = n;
    return !there || big_moves(trace_file, at, to, there, 0) == there;
}
// trace_box: the box with this chunk of 64 KB in it, as it was before (now = 0) or as it is now. 0 = it can't be read.
u8 *trace_box(u64 now, u64 chunk)
{
    u64 first = chunk * (TRACE_CHUNK / PAGE); u64 all = disk_pages(trace_size); u64 other = 0;
    for (u64 i = 0; now && i < TRACE_CHUNK / PAGE; i++) if (first + i < all && drive_is_changed(trace_d, first + i)) other = 1;
    u64 from = 0; if (other) from = TRACE_BOXES;           // (nobody wrote in it: now is as before)
    u64 best = from; trace_turn++;
    for (u64 i = from; i < from + TRACE_BOXES; i++) {
        if (trace_tag[i] == chunk + 1) { trace_used[i] = trace_turn; return trace_boxes + i * TRACE_CHUNK; }
        if (trace_used[i] < trace_used[best]) best = i;
    }
    u8 *p = trace_boxes + best * TRACE_CHUNK; u64 at = chunk * TRACE_CHUNK; u64 n = trace_size - at; trace_tag[best] = 0;
    if (n > TRACE_CHUNK) n = TRACE_CHUNK;
    if (!trace_before(at, p, n)) { trace_ends(WS_UNREADABLE); return 0; }
    for (u64 i = 0; other && i * PAGE < n; i++) if (drive_is_changed(trace_d, first + i)) {
        u64 k = n - i * PAGE; if (k > PAGE) k = PAGE;
        if (!drive_out(trace_d, at + i * PAGE, p + i * PAGE, k)) { trace_ends(WS_UNREADABLE); return 0; }
    }
    trace_tag[best] = chunk + 1; trace_used[best] = trace_turn; return p;
}
// trace_get: n bytes of the disk from this place on, before or now. 0 = they aren't all on it, or can't be read. Every number
// that says where comes from the disk itself, so here it's measured.
u64 trace_get(u64 now, u64 at, u8 *to, u64 n)
{
    if (trace_bad || at > trace_size || n > trace_size - at) return 0;
    while (n) {
        u64 x = at % TRACE_CHUNK; u64 k = TRACE_CHUNK - x; if (k > n) k = n;
        u8 *p = trace_box(now, at / TRACE_CHUNK); if (!p) return 0;
        copy(to, p + x, k); at = at + k; to = to + k; n = n - k;
    }
    return 1;
}
// trace_find: the first piece in the list that isn't before this page.
u64 trace_find(u64 page)
{
    u64 low = 0; u64 high_ = trace_many;
    while (low < high_) {
        u64 mid = (low + high_) / 2;
        if (get32((u64)trace_list + mid * 4) < page) low = mid + 1; else high_ = mid;
    }
    return low;
}
// trace_bits: which of the eight parts of this page lie between these two places?
u64 trace_bits(u64 page, u64 from, u64 to)
{
    u64 bits = 0; for (u64 i = 0; i < 8; i++) {
        u64 a = page * PAGE + i * 512; if (a + 512 > from && a < to) bits = bits | (u64)1 << i;
    }
    return bits;
}
// trace_count: how many bits are on in a byte.
u64 trace_count(u64 bits) { u64 n = 0; while (bits) { n = n + (bits & 1); bits = bits >> 1; } return n; }
// trace_owns: these n bytes belong to somebody (TS_...). The answer: how many pieces of 512 bytes are different in them. Each
// goes into a sum only once, for the first who says it's his: two files that both claim a place make no more of it.
u64 trace_owns(u64 at, u64 n, u64 sum)
{
    if (!n || at >= trace_size) return 0;
    if (n > trace_size - at) n = trace_size - at;
    u64 many = 0;
    for (u64 k = trace_find(at / PAGE); k < trace_many; k++) {
        u64 page = get32((u64)trace_list + k * 4); if (page > (at + n - 1) / PAGE || !trace_step(1)) break;
        u64 bits = trace_bits(page, at, at + n) & trace_mask[k]; many = many + trace_count(bits);
        u64 fresh = bits & (trace_own[k] ^ 255); trace_own[k] = (u8)(trace_own[k] | bits);
        u64 s = trace_at + W_SUMS + sum * 8; put64(s, get64(s) + trace_count(fresh));
    }
    return many;
}
// trace_differs: is anything different in these n bytes? (Nobody owns them because of that.)
u64 trace_differs(u64 at, u64 n)
{
    if (!n || at >= trace_size) return 0;
    if (n > trace_size - at) n = trace_size - at;
    for (u64 k = trace_find(at / PAGE); k < trace_many; k++) {
        u64 page = get32((u64)trace_list + k * 4); if (page > (at + n - 1) / PAGE || !trace_step(1)) break;
        if (trace_bits(page, at, at + n) & trace_mask[k]) return 1;
    }
    return 0;
}
// trace_rest: what nobody said is his, in these n bytes: who gets it now. The answer: how many pieces.
u64 trace_rest(u64 at, u64 n, u64 sum)
{
    u64 s = trace_at + W_SUMS + sum * 8; u64 was = get64(s); trace_owns(at, n, sum); return get64(s) - was;
}
// trace_lists: find every piece that is different. The room may have written the same as before: that's nothing new.
u64 trace_lists()
{
    u64 all = disk_pages(trace_size); u64 most = 0; u8 a[4096]; u8 b[4096];
    for (u64 i = 0; i < all; i++) {
        if (i % 0x100000 == 0) alarm_clock(60);
        if (drive_is_changed(trace_d, i)) most++;
    }
    trace_many = 0; trace_list = take(most * 4 + 8); trace_mask = take(most + 8); trace_own = take(most + 8);
    if (!trace_list || !trace_mask || !trace_own) return trace_ends(WS_NO_MEMORY);
    for (u64 i = 0; i < all && trace_many < most; i++) if (drive_is_changed(trace_d, i)) {
        u64 n = trace_size - i * PAGE; if (n > PAGE) n = PAGE;
        if (trace_many % 1024 == 0) { alarm_clock(60); if (key_now() == ESC) return trace_ends(WS_STOPPED); }
        fill(a, 0, PAGE); fill(b, 0, PAGE); if (!trace_get(0, i * PAGE, a, n) || !trace_get(1, i * PAGE, b, n)) return 0;
        u64 bits = 0; for (u64 k = 0; k < 8; k++) if (!same_bytes(a + k * 512, b + k * 512, 512)) bits = bits | (u64)1 << k;
        if (!bits) continue;
        put32((u64)trace_list + trace_many * 4, i); trace_mask[trace_many] = (u8)bits; trace_many++;
        put64(trace_at + W_ALL_, get64(trace_at + W_ALL_) + trace_count(bits));
    }
    // (an honest disk names each place once or twice. A hundred times as much is enough for the strangest honest one)
    trace_work = trace_many * 100 + all * 4 + 20000000; return 1;
}
// trace_open: everything that a look needs. 0 = it can't be.
u64 trace_open(u64 d)
{
    trace_d = d; trace_size = drive_(d, D_SIZE); trace_file = 0; trace_many = 0; trace_list = 0; trace_mask = 0; trace_own = 0;
    trace_turn = 0; trace_work = 0; trace_bad = 0;
    for (u64 i = 0; i < 2 * TRACE_BOXES; i++) {
        trace_tag[i] = 0; trace_used[i] = 0;
    }
    if (!drive_(d, D_AT)) return trace_ends(WS_NO_DISK);
    u8 *n = drive_name(d); if (same(n, (u8 *)"linux") || same(n, (u8 *)"golem")) return trace_ends(WS_NO_BEFORE);
    trace_boxes = take(2 * TRACE_BOXES * TRACE_CHUNK); if (!trace_boxes) return trace_ends(WS_NO_MEMORY);
    if (!drive_big(d)) { trace_file = open(big_disk_name(n, 0), 1, 0, 0); if (!trace_file) return trace_ends(WS_UNREADABLE); }
    return trace_lists();
}
// trace_close: give all of it back.
void trace_close()
{
    if (trace_file) close(trace_file);
    give(trace_list); give(trace_mask); give(trace_own); give(trace_boxes);
    trace_file = 0; trace_list = 0; trace_mask = 0; trace_own = 0; trace_boxes = 0; trace_many = 0;
}
