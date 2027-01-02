// mantle/watch/links.c: what is different in the file system of Linux: comparing, and the paths
// (It belongs to mantle/watch/ext.c, which says how Linux keeps its files.)
enum { EX_TAKEN = 0xffffffff };
// ex_path: the whole path of a name. Each folder's own name says in which one it is, up to the root.
void ex_path(u64 v, u64 i, u8 *to)
{
    u8 t[1200]; u64 at = 1199; t[at] = 0; u64 deep = 0;
    while (deep < 60) {
        u64 x = ex_at(v, i); u8 *name = (u8 *)ex_text[LIST_AT] + get64(x + EN_NAME);
        u64 n = length(name);
        if (at < n + 300) break;
        at = at - n; copy(t + at, name, n); at--; t[at] = '/'; u64 up = get64(x + EN_UP);
        if (up == EX_ROOT) {
            deep = 100; break;
        }
        i = get32((u64)ex_names[v] + up * 4); if (!i) break;
        i--; deep++;
    }
    if (deep != 100) { at = at - 2; t[at] = '/'; t[at + 1] = '?'; }
    to[0] = 0; add(to, trace_part_); add(to, t + at);
}
// ex_head: the first four bytes of a file.
void ex_head(u64 v, u64 p, u8 *to)
{
    fill(to, 0, 4); if (get16(p) >> 12 != 8 || ex_size(p) < 4) return;
    if (ex_short(p)) { copy(to, (u8 *)p + 40, 4); return; }
    u64 b = get32(p + 40); if (get32(p + 32) & 0x80000) {
        // (down the tree, always the first branch)
        u8 q[24]; copy(q, (u8 *)p + 40, 24); u64 deep = get16((u64)q + 6); b = 0;
        while (deep && deep < 6 && get16((u64)q) == 0xf30a) {
            u64 at = get32((u64)q + 16) | get16((u64)q + 20) << 32;
            if (at >= ex_blocks[v] || !trace_get(v, ex_start + at * ex_block[v], q, 24)) return;
            if (get16((u64)q + 6) != deep - 1) return;
            deep--;
        }
        if (!deep && get16((u64)q + 2)) b = get32((u64)q + 20) | get16((u64)q + 18) << 32;
    }
    if (b && b < ex_blocks[v]) trace_get(v, ex_start + b * ex_block[v], to, 4);
}
// ex_same: is this inode the same file as before? Each new one gets a number by chance, also if it takes the place of an old one.
u64 ex_same(u64 i)
{
    u64 a = ex_load(0, i); u64 b = ex_load(1, i);
    return a && b && get32(a + 100) == get32(b + 100) && get16(a) >> 12 == get16(b) >> 12;
}
// ex_says: a row for name i of one state. "old": the name it had before, plus 1, or 0.
void ex_says(u64 kind, u64 v, u64 i, u64 old)
{
    u8 path[1300]; u8 before_[1300]; u8 head[4]; before_[0] = 0; u64 c = get64(ex_at(v, i) + EN_CHILD); ex_path(v, i, path);
    if (old) ex_path(0, old - 1, before_);
    u64 flags = 0; u64 was = 0; u64 now = 0; u64 wrote = 0; fill(head, 0, 4); u64 p = ex_load(v, c);
    if (p) { ex_head(v, p, head); if (ex_folder(p)) flags = WF_FOLDER; }
    if (p && !v) was = ex_size(p);
    if (p && v) {
        now = ex_size(p); wrote = get32((u64)ex_changed + c * 4);
        if (kind != WK_NEW) {
            p = ex_load(0, c);
            if (p) was = ex_size(p);
        }
    }
    if (flags) { was = 0; now = 0; }
    trace_file_row(kind, flags, path, before_, was, now, wrote, c | trace_nr << 48, head);
}
// ex_differs: the same file under the same name: what is different? A WK_, or 0.
u64 ex_differs(u64 c)
{
    u64 a = ex_load(0, c); u64 b = ex_load(1, c); if (!a || !b) return 0;
    if (!ex_folder(b)) {
        if (get32((u64)ex_changed + c * 4) || ex_size(a) != ex_size(b)
            || !same_bytes((u8 *)a + 40, (u8 *)b + 40, 60)) return WK_CHANGED;
    }
    // (who may do what with it, and whose it is)
    if (get16(a) != get16(b) || get16(a + 2) != get16(b + 2) || get16(a + 24) != get16(b + 24)) return WK_RIGHTS;
    if (!ex_folder(b) && get32(a + 16) != get32(b + 16)) return WK_DATES;
    return 0;
}
// ex_compare: the names of now beside those of before.
void ex_compare()
{
    u64 room = 1024; while (room < ex_many[0] * 2) room = room * 2;
    u8 *table = take(room * 4); if (!table) { trace_ends(WS_NO_MEMORY); return; }
    u8 *text = (u8 *)ex_text[LIST_AT];
    for (u64 i = 0; i < ex_many[0]; i++) {
        u64 x = ex_at(0, i); u64 h = ft_mark(get64(x + EN_UP), text + get64(x + EN_NAME)) % room;
        while (get32((u64)table + h * 4) && trace_step(1)) h = (h + 1) % room;
        put32((u64)table + h * 4, i + 1);
    }
    // First: which names are there as before, and mean the same file?
    for (u64 i = 0; i < ex_many[1] && !trace_bad; i++) {
        u64 x = ex_at(1, i); u64 up = get64(x + EN_UP); u8 *name = text + get64(x + EN_NAME);
        u64 c = get64(x + EN_CHILD); u64 h = ft_mark(up, name) % room;
        while (get32((u64)table + h * 4) && trace_step(1)) {
            u64 k = get32((u64)table + h * 4); u64 y = ex_at(0, k - 1); h = (h + 1) % room;
            if (get64(y + EN_TWIN) || get64(y + EN_UP) != up || get64(y + EN_CHILD) != c
                || !same(name, text + get64(y + EN_NAME)) || !ex_same(c)) continue;
            put64(x + EN_TWIN, k); put64(y + EN_TWIN, i + 1); break;
        }
    }
    // Then what is different. A name that wasn't there, for a file that was: its old name is gone, or it has one more now.
    for (u64 i = 0; i < ex_many[1] && !trace_bad; i++) {
        u64 x = ex_at(1, i); u64 c = get64(x + EN_CHILD); if (i % 1024 == 0) alarm_clock(60);
        if (get64(x + EN_TWIN)) { u64 k = ex_differs(c); if (k) ex_says(k, 1, i, 0); continue; }
        u64 o = 0; if (c <= ex_inodes[0]) o = get32((u64)ex_names[0] + c * 4);
        if (!o || !ex_same(c) || get64(ex_at(0, o - 1) + EN_TWIN)) { ex_says(WK_NEW, 1, i, 0); continue; }
        put64(ex_at(0, o - 1) + EN_TWIN, EX_TAKEN); ex_says(WK_MOVED, 1, i, o);
    }
    for (u64 i = 0; i < ex_many[0] && !trace_bad; i++) if (!get64(ex_at(0, i) + EN_TWIN)) ex_says(WK_GONE, 0, i, 0);
    give(table);
}
// ex_look: a whole ext2, ext3 or ext4, from this place on, so many bytes long. 0 = there's none, now.
u64 ex_look(u64 start, u64 size)
{
    if (!ex_open(1, start, size)) return 0;
    ex_open(0, start, size); list_start(ex_was, EN_SIZE); list_start(ex_now, EN_SIZE); list_start(ex_text, 1); ex_letters = 0;
    u64 most = ex_inodes[1]; if (!ex_there[0]) ex_inodes[0] = 0;
    if (ex_inodes[0] > most) most = ex_inodes[0];
    ex_names[0] = take(most * 4 + 8); ex_names[1] = take(most * 4 + 8);
    ex_changed = take(most * 4 + 8); ex_paper = take(2 * EX_INODE); ex_page = take(PAGE);
    if (!ex_names[0] || !ex_names[1] || !ex_changed || !ex_paper || !ex_page) trace_ends(WS_NO_MEMORY);
    else {
        u8 t[60]; t[0] = 0; add(t, trace_part_); add(t, (u8 *)"(the start of this partition)");
        trace_start_row(t, trace_owns(start, 1024, TS_START));
        if (ex_read(1) && (!ex_there[0] || ex_read(0))) { ex_own(); ex_compare(); }
    }
    give(ex_names[0]); give(ex_names[1]); give(ex_changed); give(ex_paper); give(ex_page);
    list_end(ex_was); list_end(ex_now); list_end(ex_text);
    return 1;
}
