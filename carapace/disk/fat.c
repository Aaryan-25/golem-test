// carapace/disk/fat.c: an empty FAT32, the way files are kept
// (It belongs to carapace/disk/sectors.c, which says what all of it is about.)

// ---- An empty FAT32
// How FAT32 works: the part is cut into pieces ("clusters"). A long list, the FAT, has a row of 4 bytes for each: which piece
// comes next in the same file, 0 = free, 0fffffff = the last one.
// It's there twice. A folder is a file with rows of 32 bytes: the name (8 letters and 3), what it is, the first piece, the size.
// The first block says how everything is laid out.
// blocks in a piece; blocks in one FAT; where the pieces begin (counted from the start of the part); how many there are
u64 fat_each, fat_long, fat_data, fat_pieces;
// fat_plan: how a part of this many blocks is divided: how big the pieces are, how long the FAT, and where the files begin.
void fat_plan(u64 all)
{
    // a bigger pendrive gets bigger pieces, or the FAT would get too long: 32 KB each, up to 32 GB 16, up to 16 GB 8, up to 8 GB
    // 4
    fat_each = 64; if (all <= 67108864) fat_each = 32;
    if (all <= 33554432) fat_each = 16;
    if (all <= 16777216) fat_each = 8;
    fat_long = (all / fat_each + 2 + 127) / 128;
    fat_data = (32 + 2 * fat_long + PART_MB - 1) / PART_MB * PART_MB;
    fat_pieces = (all - fat_data) / fat_each;
}
// fat_row: a row of a folder.
void fat_row(u8 *r, u8 *name, u64 kind, u64 piece, u64 day, u64 time_)
{
    // (8: "written in small letters")
    u64 p = (u64)r; copy(r, name, 11); r[11] = (u8)kind; if (kind == 16 && name[0] != '.') r[12] = 8;
    put16(p + 14, time_); put16(p + 16, day); put16(p + 18, day); put16(p + 20, piece >> 16);
    put16(p + 22, time_); put16(p + 24, day); put16(p + 26, piece);
}
// fat_make: write one into the new part. It has the folders mantle\disks and mantle\saves from the beginning. The first block
// comes last: without it, it's no file system at all.
u64 fat_make(u64 number)
{
    u64 all = pt_new_end + 1 - pt_new; fat_plan(all); u8 *b = take(65536); if (!b) return 0;
    // (whatever was here before: now it's surely no file system any more)
    u64 reserved = fat_data - 2 * fat_long; u64 good_ = part_write(pt_new, b, PART_PIECE);
    for (u64 at = 0; good_ && at < fat_data + 4 * fat_each; at = at + PART_PIECE) {
        u64 n = fat_data + 4 * fat_each - at;
        if (n > PART_PIECE) n = PART_PIECE;
        good_ = part_write(pt_new + at, b, n);
    }
    u8 t[16]; u64 day = 0x5d98; u64 time_ = 0;
    if (!ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0) && get16((u64)t) >= 1980 && get16((u64)t) < 2100) {
        day = (get16((u64)t) - 1980) << 9 | (u64)t[2] << 5 | t[3];
        time_ = (u64)t[4] << 11 | (u64)t[5] << 5 | t[6] / 2;
    }
    // Both FATs: pieces 2 to 5 are the four folders, one piece each.
    u64 p = (u64)b; put32(p, 0x0ffffff8); for (u64 i = 1; i < 6; i++) put32(p + i * 4, 0x0fffffff);
    if (good_) good_ = part_write(pt_new + reserved, b, 1) && part_write(pt_new + reserved + fat_long, b, 1);
    // The folders. ("." is the folder itself, ".." the one above it; the top one counts as 0 there.)
    fill(b, 0, 512); fat_row(b, (u8 *)"GOLEM ROOMS", 8, 0, day, time_);
    fat_row(b + 32, (u8 *)"MANTLE     ", 16, 3, day, time_);
    if (good_) good_ = part_write(pt_new + fat_data, b, 1);
    fill(b, 0, 512); fat_row(b, (u8 *)".          ", 16, 3, day, time_);
    fat_row(b + 32, (u8 *)"..         ", 16, 0, day, time_);
    fat_row(b + 64, (u8 *)"DISKS      ", 16, 4, day, time_);
    fat_row(b + 96, (u8 *)"SAVES      ", 16, 5, day, time_);
    if (good_) good_ = part_write(pt_new + fat_data + fat_each, b, 1);
    for (u64 i = 2; i < 4; i++) {
        fill(b, 0, 512); fat_row(b, (u8 *)".          ", 16, i + 2, day, time_);
        fat_row(b + 32, (u8 *)"..         ", 16, 3, day, time_);
        if (good_) good_ = part_write(pt_new + fat_data + i * fat_each, b, 1);
    }
    // The second block: how many pieces are free, and where to look for one. And the first block: how it all is laid out. Both
    // have a spare one, 6 blocks further.
    fill(b, 0, 512); put32(p, 0x41615252); put32(p + 484, 0x61417272);
    put32(p + 488, fat_pieces - 4); put32(p + 492, 6); put32(p + 508, 0xaa550000);
    if (good_) good_ = part_write(pt_new + 7, b, 1) && part_write(pt_new + 1, b, 1);
    fill(b, 0, 512); b[0] = 0xeb; b[1] = 0x58; b[2] = 0x90; copy(b + 3, (u8 *)"MSDOS5.0", 8);
    put16(p + 11, PART_BLOCK); b[13] = (u8)fat_each; put16(p + 14, reserved); b[16] = 2;
    b[21] = 0xf8; put16(p + 24, 63); put16(p + 26, 255); put32(p + 28, pt_new); put32(p + 32, all);
    put32(p + 36, fat_long); put32(p + 44, 2); put16(p + 48, 1); put16(p + 50, 6); b[64] = 0x80;
    b[66] = 0x29; put32(p + 67, number); copy(b + 71, (u8 *)"GOLEM ROOMS", 11);
    copy(b + 82, (u8 *)"FAT32   ", 8); b[90] = 0xf4; b[91] = 0xeb; b[92] = 0xfd;
    put16(p + 510, 0xaa55);
    if (good_) good_ = part_write(pt_new + 6, b, 1) && part_settled() && part_write(pt_new, b, 1) && part_settled();
    give(b); return good_;
}
