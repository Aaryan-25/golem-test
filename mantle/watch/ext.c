// mantle/watch/ext.c: what is different in the file system of Linux (ext2, ext3, ext4): reading it
// (It belongs to mantle/watch/pieces.c. It goes on in mantle/watch/links.c, which compares.)
//
// Here a file and its name are two things. Each file is an "inode", a note of 128 bytes or more in a long table: what kind it is,
// how long, when, and where its pieces lie. A folder is a file with a list of names in it, each with the number of an inode. So
// one file can have several names. Both states are read the same way: first all inodes, and out of every folder its names.
// WHAT A RUNNING LINUX HASN'T FINISHED: it first writes changes of its lists into a journal, and only later to their place. If
// the journal is still open, the page says so.
enum { EN_UP = 0, EN_CHILD = 8, EN_NAME = 16, EN_TWIN = 24, EN_SIZE = 32, EX_MOST = 8000000, EX_INODE = 160, EX_ROOT = 2, EX_JOURNAL = 8,
    EX_ENTRIES = 4000000 };
//   one name: in which folder (its inode)   whose (its inode)   where its letters are in the big text   1 + the number of the same
//   name in the other state, or all bits: another name has taken it along
u64 ex_there[2]; u64 ex_block[2]; u64 ex_blocks[2]; u64 ex_inodes[2]; u64 ex_each[2];
u64 ex_long[2]; u64 ex_list[2]; u64 ex_desc[2]; u64 ex_first[2];
u64 ex_groups[2]; u64 ex_per[2]; u64 ex_sums[2];
u64 ex_start, ex_sum, ex_wrote, ex_dir;  // where it starts; while an inode is walked through: whose, how much, or which folder
u64 ex_was[4]; u64 ex_now[4]; u64 ex_many[2]; u64 ex_text[4]; u64 ex_letters;
// for each inode its first name, before and now; how much is different in it
u8 *ex_names[2]; u8 *ex_changed; u8 *ex_paper; u8 *ex_page;
// ex_names_: the list of names, before or now.   ex_at: number i in it.
u64 *ex_names_(u64 v) { if (v) return ex_now; return ex_was; }
// ex_at: where name number i is.
u64 ex_at(u64 v, u64 i) { u64 *l = ex_names_(v); return l[LIST_AT] + i * EN_SIZE; }
// ex_open: is there such a file system at this place? 1 = yes, and its numbers are known.
u64 ex_open(u64 v, u64 start, u64 size)
{
    u8 s[512]; ex_there[v] = 0; ex_many[v] = 0; ex_start = start;
    if (size < 4096 || !trace_get(v, start + 1024, s, 512) || get16((u64)s + 56) != 0xef53) return 0;
    u64 k = get32((u64)s + 24); u64 needs = get32((u64)s + 96); if (k > 2) { trace_odd(); return 0; }
    u64 b = (u64)1024 << k; u64 per = get32((u64)s + 32); u64 each = get32((u64)s + 40);
    u64 long_ = 128; u64 blocks = get32((u64)s + 4);
    if (get32((u64)s + 76)) long_ = get16((u64)s + 88);
    u64 desc = 32; if (needs & 0x80) { desc = get16((u64)s + 254); blocks = blocks | get32((u64)s + 336) << 32; }
    // (0x10: its lists of groups are spread out, a way that only the very biggest disks use)
    if (needs & 0x10 || long_ < 128 || long_ > b || (long_ & (long_ - 1)) || !per || per > b * 8 || !each || each > b * 8
        || desc < 32 || desc > 1024) {
        trace_odd();
        return 0;
    }
    if (!blocks || blocks > size / b || get32((u64)s) > EX_MOST || get32((u64)s + 20) >= blocks) { trace_odd(); return 0; }
    ex_block[v] = b; ex_blocks[v] = blocks; ex_inodes[v] = get32((u64)s); ex_each[v] = each;
    ex_long[v] = long_; ex_desc[v] = desc; ex_per[v] = per;
    ex_first[v] = get32((u64)s + 20); ex_groups[v] = (blocks - ex_first[v] + per - 1) / per;
    ex_list[v] = start + (ex_first[v] + 1) * b;
    ex_sums[v] = get32((u64)s + 100) & 0x410; if (v && needs & 4) put64(trace_at + W_KIND, get64(trace_at + W_KIND) | 16);
    ex_there[v] = 1; return 1;
}
// ex_group: one number out of the note about a group: at 0 and 4 its maps, at 8 its table of inodes. 0 = there's none.
u64 ex_group(u64 v, u64 g, u64 at)
{
    u8 d[64]; fill(d, 0, 64); u64 n = 32; if (ex_desc[v] >= 64) n = 64;
    if (g >= ex_groups[v] || !trace_get(v, ex_list[v] + g * ex_desc[v], d, n)) return 0;
    u64 b = get32((u64)d + at); if (n == 64) b = b | get32((u64)d + at + 32) << 32;
    if (b >= ex_blocks[v]) { trace_odd(); return 0; }
    return b;
}
// ex_unused: does this group say that nobody has made its inodes yet? Then old rubbish may lie there.
u64 ex_unused(u64 v, u64 g)
{
    u8 d[32];
    return ex_sums[v] && trace_get(v, ex_list[v] + g * ex_desc[v], d, 32) && get16((u64)d + 18) & 1;
}
// ex_load: inode number i, its first 160 bytes (or 128), to the paper. The answer: where that is. 0 = it isn't in use, or isn't
// there.
u64 ex_load(u64 v, u64 i)
{
    u8 *p = ex_paper + v * EX_INODE; fill(p, 0, EX_INODE); if (!ex_there[v] || !i || i > ex_inodes[v] || !trace_step(1)) return 0;
    u64 t = ex_group(v, (i - 1) / ex_each[v], 8); u64 n = ex_long[v]; if (n > EX_INODE) n = EX_INODE;
    if (!t || !trace_get(v, ex_start + t * ex_block[v] + (i - 1) % ex_each[v] * ex_long[v], p, n)) return 0;
    if (!get16((u64)p) || !get16((u64)p + 26)) return 0;      // (no kind, or no name any more: it's free)
    return (u64)p;
}
// ex_size: how long the file is.
u64 ex_size(u64 p) { u64 n = get32(p + 4); if (get16(p) >> 12 == 8) n = n | get32(p + 108) << 32; return n; }
// ex_folder: is this inode a folder?
u64 ex_folder(u64 p) { return p && get16(p) >> 12 == 4; }
// ex_name: one more name for the list.
u64 ex_name(u64 v, u64 up, u64 child, u8 *name, u64 n)
{
    u64 *l = ex_names_(v); if (ex_many[v] >= EX_ENTRIES) return trace_ends(WS_STRANGE);
    if (!list_fit(l, ex_many[v] + 1) || !list_fit(ex_text, ex_letters + n + 1)) return trace_ends(WS_NO_MEMORY);
    u64 x = ex_at(v, ex_many[v]); put64(x + EN_UP, up); put64(x + EN_CHILD, child);
    put64(x + EN_NAME, ex_letters); put64(x + EN_TWIN, 0);
    u8 *t = (u8 *)ex_text[LIST_AT] + ex_letters;
    for (u64 i = 0; i < n; i++) {
        t[i] = name[i];
        if (!t[i] || t[i] == '/') t[i] = '?';
    }
    t[n] = 0; ex_letters = ex_letters + n + 1; ex_many[v] = ex_many[v] + 1;
    if (!get32((u64)ex_names[v] + child * 4)) put32((u64)ex_names[v] + child * 4, ex_many[v]);
    return 1;
}
// ex_lines: the names in one block of a folder.
void ex_lines(u64 v, u64 block)
{
    u64 b = ex_block[v]; if (!trace_get(v, ex_start + block * b, ex_page, b)) return;
    u64 x = 0; while (x + 8 <= b && trace_step(1)) {
        u64 e = (u64)ex_page + x; u64 step = get16(e + 4); u64 n = ex_page[x + 6]; u64 child = get32(e);
        if (step < 8 || step % 4 || step > b - x || n + 8 > step) { trace_odd(); return; }
        u8 *name = ex_page + x + 8; u64 dots = (n == 1 && name[0] == '.') || (n == 2 && name[0] == '.' && name[1] == '.');
        if (child && n && !dots) { if (child > ex_inodes[v]) trace_odd(); else if (!ex_name(v, ex_dir, child, name, n)) return; }
        x = x + step;
    }
}
// ex_piece: these blocks belong to the inode that is walked through now. In a folder their names are read.
void ex_piece(u64 v, u64 block, u64 n)
{
    if (!block || block >= ex_blocks[v] || n > ex_blocks[v] - block) { trace_odd(); return; }
    if (v) ex_wrote = ex_wrote + trace_owns(ex_start + block * ex_block[v], n * ex_block[v], ex_sum);
    for (u64 i = 0; ex_dir && i < n && !trace_bad; i++) ex_lines(v, block + i);
}
// ex_tree: the newer way to say where a file lies: a little tree of "from here on, so many". "from": where its root or branch
// lies in memory, so many bytes; each branch below must be one step lower, so it ends.
void ex_tree(u64 v, u8 *from, u64 bytes, u64 deep)
{
    u64 p = (u64)from; u64 n = get16(p + 2);
    if (get16(p) != 0xf30a || get16(p + 6) != deep || n > (bytes - 12) / 12) {
        trace_odd();
        return;
    }
    for (u64 i = 0; i < n && !trace_bad; i++) {
        u64 e = p + 12 + i * 12; if (!trace_step(1)) return;
        if (!deep) {
            u64 many = get16(e + 4); if (many > 32768) many = many - 32768;
            if (many) ex_piece(v, get32(e + 8) | get16(e + 6) << 32, many);
            continue;
        }
        u64 b = get32(e + 4) | get16(e + 8) << 32; if (!b || b >= ex_blocks[v]) { trace_odd(); continue; }
        u8 *q = take(ex_block[v]); if (!q) { trace_ends(WS_NO_MEMORY); return; }
        if (v) trace_owns(ex_start + b * ex_block[v], ex_block[v], TS_OWN);
        if (trace_get(v, ex_start + b * ex_block[v], q, ex_block[v])) ex_tree(v, q, ex_block[v], deep - 1);
        give(q);
    }
}
// ex_rows: the older way: lists of blocks, and lists of lists. "deep": how many lists there still are above the file's own
// blocks.
void ex_rows(u64 v, u64 block, u64 deep)
{
    if (!block || trace_bad) return;
    if (!deep) { ex_piece(v, block, 1); return; }
    if (block >= ex_blocks[v]) { trace_odd(); return; }
    u8 *q = take(ex_block[v]); if (!q) { trace_ends(WS_NO_MEMORY); return; }
    if (v) trace_owns(ex_start + block * ex_block[v], ex_block[v], TS_OWN);
    if (trace_get(v, ex_start + block * ex_block[v], q, ex_block[v]))
        for (u64 i = 0; i < ex_block[v] / 4 && trace_step(1); i++) ex_rows(v, get32((u64)q + i * 4), deep - 1);
    give(q);
}
// ex_short: does all of this file lie in its inode? (A short link, a tiny file, or something that isn't a file at all.)
u64 ex_short(u64 p)
{
    u64 kind = get16(p) >> 12; if (get32(p + 32) & 0x10000000) return 1;
    if (kind == 10) return ex_size(p) < 60;
    return kind != 8 && kind != 4;
}
// ex_walk: go through everything that belongs to an inode.
void ex_walk(u64 v, u64 p)
{
    u64 acl = get32(p + 104); if (v && acl && acl < ex_blocks[v]) trace_owns(ex_start + acl * ex_block[v], ex_block[v], TS_OWN);
    if (ex_short(p)) return;
    u8 k[60]; copy(k, (u8 *)p + 40, 60); u64 flags = get32(p + 32);
    if (flags & 0x80000) { u64 deep = get16((u64)k + 6); if (deep > 5) trace_odd(); else ex_tree(v, k, 60, deep); return; }
    for (u64 i = 0; i < 12; i++) ex_rows(v, get32((u64)k + i * 4), 0);
    for (u64 i = 0; i < 3; i++) ex_rows(v, get32((u64)k + 48 + i * 4), i + 1);
}
// ex_read: every inode of one state: whose pieces are they, and the names out of every folder.
u64 ex_read(u64 v)
{
    for (u64 i = 1; i <= ex_inodes[v] && !trace_bad; i++) {
        if (i % 4096 == 1) { alarm_clock(60); if (key_now() == ESC) return trace_ends(WS_STOPPED); }
        if ((i - 1) % ex_each[v] == 0 && ex_unused(v, (i - 1) / ex_each[v])) { i = i + ex_each[v] - 1; continue; }
        u64 p = ex_load(v, i); if (!p) continue;
        // (those below 11 are its own: the journal and such. Only 2, the root, is a folder of people)
        ex_sum = TS_FILES; ex_dir = 0; ex_wrote = 0; if (ex_folder(p) || i < 11) ex_sum = TS_OWN;
        if (ex_folder(p) && (i >= 11 || i == EX_ROOT)) ex_dir = i;
        if (!v && !ex_dir) continue;
        ex_walk(v, p); if (v && !ex_dir) put32((u64)ex_changed + i * 4, ex_wrote);
    }
    return !trace_bad;
}
// ex_own: what the file system keeps for itself: the copies of its first page, its maps, its tables.
void ex_own()
{
    u64 b = ex_block[1]; trace_owns(ex_start + 1024, 1024, TS_OWN);
    for (u64 g = 0; g < ex_groups[1] && trace_step(1); g++) {
        u64 n = g; u64 copy_ = g < 2;
        for (u64 k = 3; k < 8; k = k + 2) {
            n = g;
            while (n && n % k == 0) n = n / k;
            if (n == 1) copy_ = 1;
        }
        // (the first page, and the list of groups behind it)
        if (copy_ || !ex_sums[1]) trace_owns(ex_start + (ex_first[1] + g * ex_per[1]) * b,
            b + (ex_groups[1] * ex_desc[1] + b - 1) / b * b, TS_OWN);
        for (u64 k = 0; k < 2; k++) { u64 m = ex_group(1, g, k * 4); if (m) trace_owns(ex_start + m * b, b, TS_OWN); }
        u64 t = ex_group(1, g, 8); if (t) trace_owns(ex_start + t * b, ex_each[1] * ex_long[1], TS_OWN);
    }
}
