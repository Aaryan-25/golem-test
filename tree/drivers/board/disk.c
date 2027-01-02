// drivers/board/disk.c: the disk inside the PC. Only looking
//
// Installing Golem comes last, and only when you say so. Before that we have to know what lies on the disk: which parts it has,
// what is in them, and where there is room. This script
// ONLY READS. There is no order for writing in it, on purpose.
//
// HOW A DISK IS DIVIDED: at its beginning lies a list of its parts (called GPT). Block 1 says where the list is and how many rows
// it has; every row has a long number for the kind of part, the first and the last block, and a name.

// the disk, its number, how big a block is, the last block; room for 128 KB
u64 d_disk, d_media, d_each, d_last; u8 *d_room;
// d_read: read so many blocks from this one on into the room for them. 1 = they came.
u64 d_read(u64 block, u64 bytes) { return ask(d_disk, 24, d_disk, d_media, block, bytes, (u64)d_room, 0) == 0; }

// part_kind: what the maker of the part says it is. Four bytes of the long number are enough to tell the usual ones apart.
u8 *part_kind(u64 k)
{
    if (k == 0xc12a7328) return (u8 *)"start-up";
    if (k == 0xe3c9e316) return (u8 *)"kept free by Windows";
    if (k == 0xebd0a0a2) return (u8 *)"data";
    if (k == 0xde94bba4) return (u8 *)"Windows' rescue";
    if (k == 0x0fc63daf) return (u8 *)"Linux";
    if (k == 0x0657fd6d) return (u8 *)"Linux' spare memory";
    return (u8 *)"another kind";
}
// part_inside: what is really in it? The file systems put their name near the beginning.
u8 *part_inside(u64 first)
{
    if (!d_read(first, 69632)) return (u8 *)"can't be read";
    u8 *b = d_room; if (same_bytes(b + 3, (u8 *)"NTFS", 4)) return (u8 *)"NTFS (Windows)";
    if (same_bytes(b + 3, (u8 *)"-FVE-FS-", 8)) return (u8 *)"locked by Windows (BitLocker)";
    if (same_bytes(b + 82, (u8 *)"FAT32", 5) || same_bytes(b + 54, (u8 *)"FAT", 3)) return (u8 *)"FAT";
    if (same_bytes(b, (u8 *)"LUKS", 4)) return (u8 *)"locked by Linux (LUKS)";
    if (get16((u64)b + 1080) == 0xef53) return (u8 *)"ext (Linux)";
    if (same_bytes(b + 65600, (u8 *)"_BHRfS_M", 8)) return (u8 *)"btrfs (Linux)";
    for (u64 i = 0; i < 65536; i++) if (b[i]) return (u8 *)"something Golem doesn't know";
    return (u8 *)"empty at the beginning";
}
// show_mb: so many blocks as MB or GB.
void show_mb(u64 blocks)
{
    u64 mb = blocks / 1024 * d_each / 1024;
    if (mb < 10240) { show_number(mb); show((u8 *)" MB"); } else { show_number(mb / 1024); show((u8 *)" GB"); }
}

// disk_home: does Golem run from the part that begins at this block of this disk? (A name alone says nothing: the pendrive you
// installed from is called GOLEM6 too.)
u64 disk_handle;
u64 disk_home(u64 first)
{
    u64 mine = way_of(get64(me + 24)); u64 n = way_last(mine); u64 w = way_of(disk_handle);
    return w && n && same_bytes((u8 *)w, (u8 *)mine, n) && way_ends(w + n) && way_is_part(mine + n)
        && get64(mine + n + 8) == first;
}
// disk_one: show one disk: its size, its parts, and the free places between them. It only reads.
void disk_one(u64 media)
{
    d_media = get32(media); d_each = get32(media + 12); d_last = get64(media + 24); show((u8 *)"Disk inside the PC: ");
    show_mb(d_last + 1); show((u8 *)", blocks of "); show_number(d_each); show((u8 *)" bytes\n");
    if (d_each < 512 || d_each > 4096 || !d_read(1, 4096) || !same_bytes(d_room, (u8 *)"EFI PART", 8)) {
        show_line((u8 *)"  it has no list of parts of the new kind (GPT)"); return;
    }
    u64 list_ = get64((u64)d_room + 72); u64 many = get32((u64)d_room + 80); u64 size = get32((u64)d_room + 84);
    u64 from = get64((u64)d_room + 40); u64 to = get64((u64)d_room + 48);
    if (size < 128 || size > 512 || many > 128) { show_line((u8 *)"  its list of parts looks odd, so it isn't read"); return; }
    u64 bytes = (many * size + 4095) / 4096 * 4096; u64 first[128]; u64 last_[128]; u64 kind[128]; u8 *names = take(128 * 40);
    u64 n = 0; if (!names || !d_read(list_, bytes)) { give(names); show_line((u8 *)"  its list of parts can't be read"); return; }
    for (u64 i = 0; i < many; i++) {
        u64 r = (u64)d_room + i * size; if (!get64(r) && !get64(r + 8)) continue;
        if (get64(r + 40) < get64(r + 32) || get64(r + 40) > d_last) {
            show_line((u8 *)"  a part in its list looks odd, so the free room can't be told"); return;
        }
        kind[n] = get32(r); first[n] = get64(r + 32); last_[n] = get64(r + 40);
        for (u64 k = 0; k < 36; k++) { u64 c = get16(r + 56 + k * 2); if (c > 126) c = '?'; names[n * 40 + k] = (u8)c; } n++;
    }
    // In the order in which they lie on the disk, with the gaps between them.
    u64 at = from; u64 gap = 0; u64 gap_at = 0; u64 windows = 0; u64 home = 0;
    while (1) {
        u64 next = n; for (u64 i = 0; i < n; i++) if (first[i] >= at && (next == n || first[i] < first[next])) next = i;
        u64 end = to + 1; if (next < n) end = first[next];
        if (end > at + 2048) {
            show((u8 *)"  free: "); show_mb(end - at); show((u8 *)"\n"); if (end - at > gap) { gap = end - at; gap_at = at; }
        }
        if (next == n) break;
        u8 *in_ = part_inside(first[next]); if (starts(in_, (u8 *)"NTFS")) windows = 1;
        show((u8 *)"  part "); show_number(next + 1); show((u8 *)": "); show_mb(last_[next] + 1 - first[next]); show((u8 *)", ");
        show(part_kind(kind[next])); show((u8 *)", inside: "); show(in_);
        if (names[next * 40]) { show((u8 *)"   ("); show(names + next * 40); show((u8 *)")"); }
        if (disk_home(first[next])) { home = 1; show((u8 *)"   this is where Golem runs from"); }
        show((u8 *)"\n"); at = last_[next] + 1;
    }
    give(names); show((u8 *)"  The biggest free place: "); show_mb(gap);
    if (gap) { show((u8 *)", from block "); show_number(gap_at); } show((u8 *)"\n");
    if (home) return;                                      // (it's there already)
    if (gap / 1024 * d_each / 1024 >= 1024) show_line((u8 *)"  Golem would fit there, and nothing else would have to go.");
    else if (windows) show_line((u8 *)"  There's no room beside Windows yet: Windows itself would have to make its part smaller first.");
    else show_line((u8 *)"  There's no room for Golem beside what is there.");
}
// disk: what happens when you type it.
void disk()
{
    // (usb_look also wakes the parts the firmware hasn't looked at yet)
    u64 count = 0; u64 all = 0; u64 seen = 0; usb_look(0);
    if (ask(boot, 312, 2, (u64)name_disk, 0, (u64)&count, (u64)&all, 0)) { show_line((u8 *)"disk: there is none"); return; }
    u64 pages = 0;
    if (ask(boot, 40, 0, 4, 32, (u64)&pages, 0, 0)) { give((u8 *)all); show_line((u8 *)"disk: not enough memory"); return; }
    d_room = (u8 *)pages; for (u64 i = 0; i < count; i++) {
        d_disk = 0; disk_handle = get64(all + i * 8);
        if (ask(boot, 152, get64(all + i * 8), (u64)name_disk, (u64)&d_disk, 0, 0, 0)) continue;
        // a part of a disk, nothing in it, or one you can pull out
        u8 *m = (u8 *)get64(d_disk + 8); if (m[6] || !m[5] || m[4]) continue;
        seen++; disk_one((u64)m);
    }
    ask(boot, 48, pages, 32, 0, 0, 0, 0); give((u8 *)all);
    if (!seen) show_line((u8 *)"disk: the firmware shows no disk inside this PC");
    else show_line((u8 *)"(Only looked at. Nothing on it was touched.)");
}
