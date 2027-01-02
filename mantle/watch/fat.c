// mantle/watch/fat.c: what is different in the older file system (FAT): pendrives, old Windows, ReactOS, the part that starts a new PC
// (It belongs to mantle/watch/pieces.c, which says what all of it is about.)
//
// FAT has no list of all files. Each folder is a list of its own, 32 bytes for each file: its short name, where its first cluster
// is, how long it is. Which cluster comes next stands in one table at the beginning, the FAT itself. So both states are walked
// through, folder by folder, into a list each; then the two lists are compared by their names.
enum { FE_UP = 0, FE_NAME = 8, FE_FIRST = 16, FE_LONG = 24, FE_DATE = 32, FE_FOLDER = 40, FE_TWIN = 48, FE_DEEP = 56,
    FE_SIZE = 64 };
//   the folder it's in (its number in the list)   where its name is in the big text   its first cluster   how long   its dates   1 = a
//   folder   its number in the other list, plus 1   how deep it lies
enum { FAT_MOST = 300000, FAT_DEEP = 60, FAT_NAME = 262 };
u64 ft_there[2]; u64 ft_bits[2]; u64 ft_table[2]; u64 ft_root[2]; u64 ft_root_many[2];
u64 ft_data[2]; u64 ft_one[2]; u64 ft_many[2];
u64 ft_list_was[4]; u64 ft_list_now[4]; u64 ft_count[2]; u64 ft_text[4]; u64 ft_letters;
u64 ft_start, ft_size;
// ft_list: the list of files, before or now.   ft_at: number i in it.
u64 *ft_list(u64 v) { if (v) return ft_list_now; return ft_list_was; }
// ft_at: where file number i is in that list.
u64 ft_at(u64 v, u64 i) { u64 *l = ft_list(v); return l[LIST_AT] + i * FE_SIZE; }
// ft_open: is there a FAT at this place? 1 = yes, and its numbers are known.
u64 ft_open(u64 v, u64 start, u64 size)
{
    u8 s[512]; ft_there[v] = 0; ft_count[v] = 0; ft_start = start; ft_size = size; if (!trace_get(v, start, s, 512)) return 0;
    u64 one = get16((u64)s + 11); u64 per = s[13]; u64 kept_ = get16((u64)s + 14); u64 fats = s[16];
    u64 roots = get16((u64)s + 17);
    if (get16((u64)s + 510) != 0xaa55 || (s[0] != 0xeb && s[0] != 0xe9)
        || (one != 512 && one != 1024 && one != 2048 && one != 4096)) return 0;
    if (!per || (per & (per - 1)) || per > 128 || !kept_ || !fats || fats > 2 || same_bytes(s + 3, (u8 *)"NTFS", 4)) return 0;
    u64 all = get16((u64)s + 19); if (!all) all = get32((u64)s + 32);
    u64 long_ = get16((u64)s + 22); if (!long_) long_ = get32((u64)s + 36);
    u64 root_ = (kept_ + fats * long_) * one; u64 data = root_ + (roots * 32 + one - 1) / one * one;
    if (!all || !long_ || all * one > size || data >= all * one) return 0;
    u64 many = (all * one - data) / (one * per); ft_bits[v] = 32; if (many < 65525) ft_bits[v] = 16;
    if (many < 4085) ft_bits[v] = 12;
    if (!many || many * ft_bits[v] / 8 > long_ * one + 8 || (ft_bits[v] == 32) != !roots) return 0;
    ft_table[v] = start + kept_ * one; ft_data[v] = start + data; ft_one[v] = one * per; ft_many[v] = many + 2;
    ft_root[v] = start + root_; ft_root_many[v] = roots; if (!roots) ft_root[v] = get32((u64)s + 44);
    ft_there[v] = 1; return 1;
}
// ft_next: which cluster comes behind this one? 0 = none: that was the last, or nonsense.
u64 ft_next(u64 v, u64 c)
{
    u8 t[4]; if (c < 2 || c >= ft_many[v] || !trace_step(1)) return 0;
    fill(t, 0, 4); u64 n = 0; if (!trace_get(v, ft_table[v] + c * ft_bits[v] / 8, t, 2 + (ft_bits[v] / 32) * 2)) return 0;
    n = get32((u64)t); if (ft_bits[v] == 12) n = (n >> (c & 1) * 4) & 0xfff;
    if (ft_bits[v] == 32) n = n & 0xfffffff;
    if (n < 2 || n >= ft_many[v]) return 0;
    return n;
}
// ft_place: where a cluster lies on the disk.
u64 ft_place(u64 v, u64 c) { return ft_data[v] + (c - 2) * ft_one[v]; }
// ft_row: one line of a folder becomes a file in the list. "name": its long name, or nothing. 0 = no memory, or too many.
u64 ft_row(u64 v, u64 up, u64 deep, u8 *e, u8 *name)
{
    u8 t[16]; u64 k = 0; u64 *l = ft_list(v);
    if (!name[0]) {
        // (always big letters, and two bits in byte 12 say that the name, or its ending, is meant small)
        for (u64 i = 0; i < 8; i++) if (e[i] != ' ') { t[k] = e[i]; if (e[12] & 8) t[k] = lower(e[i]); k++; }
        if (e[8] != ' ') {
            t[k] = '.'; k++;
            for (u64 i = 8; i < 11; i++) if (e[i] != ' ') {
                t[k] = e[i];
                if (e[12] & 16) t[k] = lower(e[i]);
                k++;
            }
        }
        t[k] = 0; name = t;
    }
    u64 n = length(name) + 1; if (ft_count[v] >= FAT_MOST) return trace_ends(WS_STRANGE);
    if (!list_fit(l, ft_count[v] + 1) || !list_fit(ft_text, ft_letters + n)) return trace_ends(WS_NO_MEMORY);
    u64 x = ft_at(v, ft_count[v]); copy((u8 *)ft_text[LIST_AT] + ft_letters, name, n);
    put64(x + FE_UP, up); put64(x + FE_NAME, ft_letters); put64(x + FE_FIRST, get16((u64)e + 26)); ft_letters = ft_letters + n;
    if (ft_bits[v] == 32) put64(x + FE_FIRST, get16((u64)e + 26) | (get16((u64)e + 20) & 0xfff) << 16);
    put64(x + FE_LONG, get32((u64)e + 28)); put64(x + FE_DATE, get32((u64)e + 22) | (get32((u64)e + 14) << 32));
    put64(x + FE_FOLDER, e[11] >> 4 & 1); put64(x + FE_TWIN, 0); put64(x + FE_DEEP, deep);
    ft_count[v] = ft_count[v] + 1;
    return 1;
}
u8 ft_long[272]; u64 ft_long_sum;  // a long name, as it's put together, and which short name it belongs to
u8 ft_order[13] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
// ft_line: one line of a folder: a file, a piece of a long name, or nothing. 0 = the folder ends here.
u64 ft_line(u64 v, u64 up, u64 deep, u8 *e)
{
    if (!e[0]) return 0;
    if (e[0] == 0xe5) { ft_long[0] = 0; return 1; }
    if ((e[11] & 63) == 15) {
        // (the last piece comes first, and has a 64 in its number)
        u64 i = (e[0] & 31) - 1; if (!(e[0] & 31) || i > 19) { ft_long[0] = 0; return 1; }
        if (e[0] & 64) { fill(ft_long, 0, 272); ft_long_sum = e[13]; }
        if (ft_long_sum != e[13]) { fill(ft_long, 0, 272); return 1; }
        for (u64 k = 0; k < 13; k++) {
            u64 c = get16((u64)e + ft_order[k]); if (c == 0xffff) c = 0;
            if (c && (c < ' ' || c > 126 || c == '/' || c == '\\')) c = '?';
            ft_long[i * 13 + k] = (u8)c;
        }
        return 1;
    }
    if (e[11] & 8 || e[0] == '.') { ft_long[0] = 0; return 1; }      // (the disk's name; the folder itself; the one above)
    u64 sum = 0; for (u64 i = 0; i < 11; i++) sum = ((sum & 1) << 7 | sum >> 1) + e[i] & 255;
    if (sum != ft_long_sum) ft_long[0] = 0;
    u64 is = ft_row(v, up, deep, e, ft_long); ft_long[0] = 0; return is;
}
// ft_folder: all lines of one folder. "first": its first cluster (0 = the root of the smaller kinds, which lies at a place of its
// own).
void ft_folder(u64 v, u64 up, u64 deep, u64 first)
{
    u8 e[32]; ft_long[0] = 0;
    if (!first) {
        for (u64 i = 0; i < ft_root_many[v]; i++) if (!trace_get(v, ft_root[v] + i * 32, e, 32)
            || !ft_line(v, up, deep, e)) return;
        return;
    }
    // (a folder has at most 65536 lines)
    u64 lines = 0; u64 c = first; while (c >= 2 && c < ft_many[v] && lines < 65536) {
        for (u64 i = 0; i < ft_one[v] / 32; i++) if (!trace_get(v, ft_place(v, c) + i * 32, e, 32)
            || !ft_line(v, up, deep, e)) return;
        lines = lines + ft_one[v] / 32; c = ft_next(v, c);
    }
}
// ft_walk: every file and folder, into the list. Number 0 is the root. A folder is opened when its turn comes, so nothing goes in
// circles for ever: the list is full before.
u64 ft_walk(u64 v)
{
    u8 e[32]; fill(e, 0, 32); u64 first = 0; if (ft_bits[v] == 32) first = ft_root[v];
    if (!ft_row(v, 0, 0, e, (u8 *)"?")) return 0;
    put64(ft_at(v, 0) + FE_FOLDER, 1); put64(ft_at(v, 0) + FE_FIRST, first);
    for (u64 i = 0; i < ft_count[v]; i++) {
        u64 x = ft_at(v, i); if (i % 1024 == 0) { alarm_clock(60); if (key_now() == ESC) return trace_ends(WS_STOPPED); }
        u64 deep = get64(x + FE_DEEP); u64 c = get64(x + FE_FIRST); if (!get64(x + FE_FOLDER) || (i && c < 2)) continue;
        if (deep >= FAT_DEEP) { trace_odd(); continue; }
        ft_folder(v, i, deep + 1, c); if (trace_bad) return 0;
    }
    return 1;
}
// ft_path: the whole path of a file in the list.
void ft_path(u64 v, u64 i, u8 *to)
{
    u8 t[1200]; u64 at = 1199; t[at] = 0;
    while (i) {
        u64 x = ft_at(v, i); u8 *name = (u8 *)ft_text[LIST_AT] + get64(x + FE_NAME); u64 n = length(name); if (at < n + 2) break;
        at = at - n; copy(t + at, name, n); at--; t[at] = '\\'; i = get64(x + FE_UP);
    }
    to[0] = 0; add(to, trace_part_); add(to, t + at);
}
// ft_mark: a number for a name in a folder, to find it quickly. Big and small letters are the same.
u64 ft_mark(u64 up, u8 *name)
{
    u64 h = up * 0x9e3779b97f4a7c15 + 7;
    for (u64 i = 0; name[i]; i++) h = (h ^ lower(name[i])) * 0x100000001b3;
    return h ^ h >> 29;
}
// ft_alike: the same name, big or small?
u64 ft_alike(u8 *a, u8 *b) { u64 i = 0; while (a[i] && lower(a[i]) == lower(b[i])) i++; return lower(a[i]) == lower(b[i]); }
// ft_twins: find for each file of now the one of before: the same name in the same folder. If there's none, one that is gone from
// its place but has the same first cluster, length and dates: that's the same file under another name, or in another folder.
// Folders stand in the list before what is in them, so the twin of a folder is always known already.
// Two tables for finding quickly: by folder and name, and by the first cluster.
u64 ft_twins()
{
    u64 room = 1024; while (room < ft_count[0] * 2) room = room * 2;
    u8 *names = take(room * 4); u8 *firsts = take(room * 4);
    if (!names || !firsts) {
        give(names); give(firsts);
        return trace_ends(WS_NO_MEMORY);
    }
    u8 *text = (u8 *)ft_text[LIST_AT];
    for (u64 i = 1; i < ft_count[0]; i++) {
        u64 x = ft_at(0, i); u64 h = ft_mark(get64(x + FE_UP), text + get64(x + FE_NAME)) % room;
        while (get32((u64)names + h * 4) && trace_step(1)) h = (h + 1) % room;
        put32((u64)names + h * 4, i); if (get64(x + FE_FIRST) < 2) continue;
        h = ft_mark(get64(x + FE_FIRST), (u8 *)"") % room; while (get32((u64)firsts + h * 4) && trace_step(1)) h = (h + 1) % room;
        put32((u64)firsts + h * 4, i);
    }
    put64(ft_at(0, 0) + FE_TWIN, 1); put64(ft_at(1, 0) + FE_TWIN, 1);
    for (u64 i = 1; i < ft_count[1] && !trace_bad; i++) {
        u64 x = ft_at(1, i); u64 up = get64(ft_at(1, get64(x + FE_UP)) + FE_TWIN);
        u8 *name = text + get64(x + FE_NAME); u64 found_ = 0; u64 h = 0;
        if (up) h = ft_mark(up - 1, name) % room;
        while (up && !found_ && get32((u64)names + h * 4) && trace_step(1)) {
            u64 k = get32((u64)names + h * 4); u64 y = ft_at(0, k); h = (h + 1) % room;
            if (!get64(y + FE_TWIN) && get64(y + FE_UP) == up - 1 && get64(y + FE_FOLDER) == get64(x + FE_FOLDER)
                && ft_alike(name, text + get64(y + FE_NAME))) found_ = k;
        }
        u64 first = get64(x + FE_FIRST); h = ft_mark(first, (u8 *)"") % room;
        while (first > 1 && !found_ && get32((u64)firsts + h * 4) && trace_step(1)) {
            u64 k = get32((u64)firsts + h * 4); u64 y = ft_at(0, k); h = (h + 1) % room;
            if (!get64(y + FE_TWIN) && get64(y + FE_FIRST) == first && get64(y + FE_LONG) == get64(x + FE_LONG)
                && get64(y + FE_DATE) == get64(x + FE_DATE) && get64(y + FE_FOLDER) == get64(x + FE_FOLDER)) found_ = k;
        }
        if (found_) { put64(x + FE_TWIN, found_ + 1); put64(ft_at(0, found_) + FE_TWIN, i + 1); }
    }
    give(names); give(firsts); return !trace_bad;
}
// ft_same_name: does a file of now have the same name in the same folder as its twin had?
u64 ft_same_name(u64 i, u64 k)
{
    u64 x = ft_at(1, i); u64 y = ft_at(0, k); u8 *text = (u8 *)ft_text[LIST_AT];
    return get64(ft_at(1, get64(x + FE_UP)) + FE_TWIN) == get64(y + FE_UP) + 1
        && ft_alike(text + get64(x + FE_NAME), text + get64(y + FE_NAME));
}
// ft_owns: the clusters of a file of now belong to it. How many pieces are different there.
u64 ft_owns(u64 i, u64 sum)
{
    u64 x = ft_at(1, i); u64 c = get64(x + FE_FIRST); u64 left = ft_many[1]; u64 many = 0;
    if (!get64(x + FE_FOLDER)) left = (get64(x + FE_LONG) + ft_one[1] - 1) / ft_one[1];
    while (left && c >= 2 && c < ft_many[1]) {
        // (clusters that lie side by side go together)
        u64 from = c; u64 n = 0; while (left && c == from + n) { n++; left--; c = ft_next(1, c); }
        many = many + trace_owns(ft_place(1, from), n * ft_one[1], sum); if (trace_bad) return many;
    }
    return many;
}
// ft_says: a row for file i of one list.
void ft_says(u64 kind, u64 v, u64 i, u64 other, u64 wrote)
{
    u8 path[1300]; u8 old[1300]; u8 head[4]; u64 x = ft_at(v, i); old[0] = 0; ft_path(v, i, path); fill(head, 0, 4);
    u64 was = 0; u64 now = get64(x + FE_LONG); if (kind == WK_GONE) { was = now; now = 0; }
    else if (kind != WK_NEW) was = get64(ft_at(0, other) + FE_LONG);
    if (kind == WK_MOVED) ft_path(0, other, old);
    u64 flags = 0; if (get64(x + FE_FOLDER)) { flags = WF_FOLDER; was = 0; now = 0; } else {
        u64 c = get64(x + FE_FIRST);
        if (c >= 2 && c < ft_many[v] && get64(x + FE_LONG) >= 4) trace_get(v, ft_place(v, c), head, 4);
    }
    trace_file_row(kind, flags, path, old, was, now, wrote, i | trace_nr << 48, head);
}
// ft_compare: both lists are there, and the twins are known: who is new, gone, changed?
void ft_compare()
{
    for (u64 i = 1; i < ft_count[1] && !trace_bad; i++) {
        u64 x = ft_at(1, i); u64 twin = get64(x + FE_TWIN); if (i % 1024 == 0) alarm_clock(60);
        if (get64(x + FE_FOLDER)) ft_owns(i, TS_OWN);
        u64 wrote = 0; if (!get64(x + FE_FOLDER)) wrote = ft_owns(i, TS_FILES);
        if (!twin) { ft_says(WK_NEW, 1, i, 0, wrote); continue; }
        if (!ft_same_name(i, twin - 1)) { ft_says(WK_MOVED, 1, i, twin - 1, wrote); continue; }
        if (get64(x + FE_FOLDER)) continue;
        u64 y = ft_at(0, twin - 1);
        if (wrote || get64(x + FE_LONG) != get64(y + FE_LONG) || get64(x + FE_FIRST) != get64(y + FE_FIRST)) ft_says(WK_CHANGED,
            1, i, twin - 1, wrote);
        else if (get64(x + FE_DATE) != get64(y + FE_DATE)) ft_says(WK_DATES, 1, i, twin - 1, 0);
    }
    for (u64 i = 1; i < ft_count[0] && !trace_bad; i++) if (!get64(ft_at(0, i) + FE_TWIN)) ft_says(WK_GONE, 0, i, 0, 0);
}
// ft_look: a whole FAT, from this place on, so many bytes long. 0 = there's none, now.
u64 ft_look(u64 start, u64 size)
{
    if (!ft_open(1, start, size)) return 0;
    list_start(ft_list_was, FE_SIZE); list_start(ft_list_now, FE_SIZE); list_start(ft_text, 1);
    ft_letters = 0; ft_open(0, start, size);
    // what stands before the tables starts it. (Sector 1 of the biggest kind only counts free clusters)
    if (ft_bits[1] == 32) { trace_owns(start + SECTOR, SECTOR, TS_OWN); trace_owns(start + 7 * SECTOR, SECTOR, TS_OWN); }
    u64 w = trace_rest(start, ft_table[1] - start, TS_START); u8 t[60]; t[0] = 0; add(t, trace_part_);
    add(t, (u8 *)"(the start of this partition)"); trace_start_row(t, w);
    trace_owns(ft_table[1], ft_data[1] - ft_table[1], TS_OWN);
    if (ft_walk(1) && (!ft_there[0] || ft_walk(0))) {
        ft_owns(0, TS_OWN); if (!ft_there[0]) ft_row(0, 0, 0, (u8 *)"                                ", (u8 *)"?");
        if (ft_twins()) ft_compare();
    }
    list_end(ft_list_was); list_end(ft_list_now); list_end(ft_text); return 1;
}
