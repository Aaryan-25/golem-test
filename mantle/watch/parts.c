// mantle/watch/parts.c: a whole disk: its partitions, and what lies outside of them
// (It belongs to mantle/watch/pieces.c, which says what all of it is about.)
//
// The first sector of a disk starts the PC, and says where up to four partitions lie. One of them can be a chain of more. New PCs
// have a longer list behind it (GPT). Between the first sector and the first partition lies room that no system shows: some
// viruses live there, because they come before everything else. So whatever is different outside of every partition gets a row.
enum { PARTS_MOST = 64, PART_LEAST = 64 };
u64 part_from[64]; u64 part_long[64]; u64 parts_many;
// trace_part: one more partition, in sectors.
void trace_part(u64 first, u64 n)
{
    u64 all = trace_size / SECTOR; if (!first || first >= all || !n || parts_many >= PARTS_MOST) { if (n) trace_odd(); return; }
    if (n > all - first) { trace_odd(); n = all - first; }
    for (u64 i = 0; i < parts_many; i++) if (part_from[i] == first * SECTOR) return;
    part_from[parts_many] = first * SECTOR; part_long[parts_many] = n * SECTOR; parts_many++;
}
// trace_gpt: the list of a new PC.
void trace_gpt()
{
    u8 h[512]; u8 e[128]; if (!trace_get(1, SECTOR, h, 512) || !same_bytes(h, (u8 *)"EFI PART", 8)) return;
    u64 at = get64((u64)h + 72); u64 many = get32((u64)h + 80); u64 one = get32((u64)h + 84);
    if (one < 128 || one > 4096 || many > 256 || at >= trace_size / SECTOR) { trace_odd(); return; }
    trace_owns(SECTOR, SECTOR, TS_START);
    for (u64 i = 0; i < many; i++) {
        if (!trace_get(1, at * SECTOR + i * one, e, 128)) return;
        u64 first = get64((u64)e + 32); u64 last = get64((u64)e + 40); if (!get64((u64)e) && !get64((u64)e + 8)) continue;
        if (last < first) { trace_odd(); continue; }
        trace_part(first, last - first + 1);
    }
}
// trace_parts: find all partitions, as they are now.
void trace_parts()
{
    u8 s[512]; parts_many = 0; if (!trace_get(1, 0, s, 512) || get16((u64)s + 510) != 0xaa55) return;
    u64 chain = 0;
    for (u64 i = 0; i < 4; i++) {
        u64 e = (u64)s + 446 + i * 16; u64 kind = get32(e + 4) & 255; u64 first = get32(e + 8); u64 n = get32(e + 12);
        if (kind == 0xee) { trace_gpt(); return; }
        if (kind == 5 || kind == 15) { if (!chain) chain = first; } else if (kind) trace_part(first, n);
    }
    // the chain: each link has a partition, and where the next link is
    u64 link = chain; for (u64 k = 0; link && k < PARTS_MOST; k++) {
        if (link >= trace_size / SECTOR || !trace_get(1, link * SECTOR, s, 512) || get16((u64)s + 510) != 0xaa55) {
            trace_odd();
            return;
        }
        u64 e = (u64)s + 446; if (get32(e + 4) & 255) trace_part(link + get32(e + 8), get32(e + 12));
        u64 next = 0; if (get32(e + 20) & 255) next = chain + get32(e + 24);
        if (next <= link) return;                          // (only forwards: so it can't go in circles)
        link = next;
    }
}
// trace_system: whatever file system lies at this place. Which one goes into the table.
void trace_system(u64 start, u64 size)
{
    u64 k = 4; if (size >= PART_LEAST * SECTOR) {
        if (nt_look(start, size)) k = 1; else if (!trace_bad && ft_look(start, size)) k = 2;
        else if (!trace_bad && ex_look(start, size)) k = 8;
    }
    if (k == 4 && !trace_differs(start, size)) k = 0;      // (unknown, but nothing was written there: not worth a word)
    put64(trace_at + W_KIND, get64(trace_at + W_KIND) | k);
}
// trace_outside: what is different outside of every partition.
void trace_outside()
{
    // (what nobody owns, and lies in no partition)
    u64 first = trace_size; u64 before_ = 0; u64 between = 0;
    for (u64 i = 0; i < parts_many; i++) if (part_from[i] < first) first = part_from[i];
    for (u64 k = 0; k < trace_many && trace_step(parts_many + 1); k++) {
        u64 page = get32((u64)trace_list + k * 4); u64 bits = trace_mask[k] & (trace_own[k] ^ 255); if (!bits) continue;
        for (u64 i = 0; i < parts_many; i++) bits = bits & (trace_bits(page, part_from[i], part_from[i] + part_long[i]) ^ 255);
        u64 early = trace_count(bits & trace_bits(page, 0, first)); before_ = before_ + early;
        between = between + trace_count(bits) - early;
        trace_own[k] = (u8)(trace_own[k] | bits);
    }
    u64 s = trace_at + W_SUMS + TS_START * 8; put64(s, get64(s) + before_ + between);
    trace_start_row((u8 *)"(between the start of the disk and the first partition)", before_);
    trace_start_row((u8 *)"(behind a partition, where no system looks)", between);
}
// trace_all: the whole disk. The pieces that are different are known (trace_open).
void trace_all()
{
    u8 t[16]; trace_parts(); trace_nr = 0; trace_part_[0] = 0;
    if (!parts_many) trace_system(0, trace_size);          // (no partitions: a floppy, or nothing at all)
    else trace_start_row((u8 *)"(the first sector of the disk: it starts the PC, and says where the partitions are)",
        trace_owns(0, SECTOR, TS_START));
    put64(trace_at + W_PARTS, parts_many);
    for (u64 i = 0; i < parts_many && !trace_bad; i++) {
        trace_nr = i; trace_part_[0] = 0; if (i) { t[0] = 0; add_number(t, i + 1, 0); add(t, (u8 *)":"); add(trace_part_, t); }
        trace_system(part_from[i], part_long[i]);
    }
    if (parts_many) trace_outside();
    // what is left belongs to no file: it was freed again, or it was written past the file system
    u64 left = 0; for (u64 k = 0; k < trace_many; k++) left = left + trace_count(trace_mask[k] & (trace_own[k] ^ 255));
    put64(trace_at + W_SUMS + TS_NONE * 8, left);
}
