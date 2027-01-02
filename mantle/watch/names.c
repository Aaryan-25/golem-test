// mantle/watch/names.c: what is different in a file system of Windows (NTFS): comparing, and the paths
// (It belongs to mantle/watch/ntfs.c, which says how NTFS keeps its files.)
enum { NT_DEEP = 60, NT_PATH = 1200, NT_LATER = 24 };
u8 *nt_folders; u64 nt_folder_is[2];  // the path of the last folder asked for, before and now, and its number
u64 nt_late[4]; u64 nt_late_many;  // records that only continue another one: whose, how many pieces are different, its size
// nt_front: put this record's name (from place "in" on) in front of what stands at to + at. Where it begins now. 0 = too long.
u64 nt_front(u8 *to, u64 at, u8 *b, u64 in)
{
    u64 n = b[in + 64]; if (at < n + 2) return 0;
    at = at - n; for (u64 i = 0; i < n; i++) {
        u64 c = get16((u64)b + in + 66 + i * 2); if (c < ' ' || c > 126 || c == '\\' || c == '/') c = '?';
        to[at + i] = (u8)c;
    }
    at--; to[at] = '\\'; return at;
}
// nt_folder: the path of the folder with this number (and how often its record was used anew, in the top 16 bits), before or
// now. Each folder names the one it's in, up to the root. A lie in between becomes a ?.
u8 *nt_folder(u64 v, u64 ref)
{
    u8 *keep = nt_folders + v * NT_PATH; if (nt_folder_is[v] == ref + 1) return keep;
    u8 t[1200]; u64 at = NT_PATH - 1; t[at] = 0; u8 *b = nt_paper + 2 * NT_MOST; u64 deep = 0; u64 go = ref;
    while ((go & 0xffffffffffff) != NT_ROOT) {
        u64 i = go & 0xffffffffffff; u64 in = 0; deep++;
        if (deep <= NT_DEEP && nt_load(v, i, b) && get16((u64)b + 22) & 1 && get16((u64)b + 16) == go >> 48) in = nt_name(v, i,
            b);
        u64 next = 0; if (in) next = nt_front(t, at, b, in);
        if (!next || next < 300) { if (at > 2) { at = at - 2; t[at] = '\\'; t[at + 1] = '?'; } break; }
        at = next; go = get64((u64)b + in);
    }
    copy(keep, t + at, NT_PATH - at); if (!trace_bad) nt_folder_is[v] = ref + 1;
    return keep;
}
// nt_path: the whole path of the record whose facts were just read.
void nt_path(u64 v, u8 *to)
{
    u8 name[262]; u64 in = nt_fact(v, NF_NAME); to[0] = 0; add(to, trace_part_); add(to, nt_folder(v, nt_fact(v, NF_PARENT)));
    name[261] = 0; u64 at = 0; if (in) at = nt_front(name, 261, nt_paper + v * NT_MOST, in);
    if (at) add(to, name + at); else add(to, (u8 *)"\\?");
}
// nt_head: the first four bytes of the file.
void nt_head(u64 v, u8 *to)
{
    fill(to, 0, 4); u64 in = nt_fact(v, NF_HEAD_IN); if (in) { copy(to, nt_paper + v * NT_MOST + in, 4); return; }
    if (nt_fact(v, NF_HEAD) && nt_fact(v, NF_SIZE) >= 4) trace_get(v, nt_fact(v, NF_HEAD), to, 4);
}
// nt_says: a row for the record whose facts were just read.
void nt_says(u64 kind, u64 i)
{
    u8 path[1600]; u8 old[1600]; u8 head[4]; old[0] = 0; u64 v = kind != WK_GONE; nt_path(v, path);
    if (kind == WK_MOVED) nt_path(0, old);
    nt_head(v, head); u64 flags = 0; if (nt_fact(v, NF_FOLDER)) flags = WF_FOLDER;
    if (nt_fact(1, NF_STREAMS) && (kind == WK_NEW
        || (kind != WK_GONE && nt_fact(1, NF_STREAMS) != nt_fact(0, NF_STREAMS)))) flags = flags | WF_HIDDEN;
    u64 was = 0; u64 now = 0; if (kind != WK_NEW) was = nt_fact(0, NF_SIZE); if (kind != WK_GONE) now = nt_fact(1, NF_SIZE);
    u64 wrote = 0; if (kind != WK_GONE) wrote = nt_fact(1, NF_WROTE);
    trace_file_row(kind, flags, path, old, was, now, wrote, i | trace_nr << 48, head);
}
// nt_name_same: has the record the same name, in the same folder, as before?
u64 nt_name_same()
{
    u8 *a = nt_paper; u8 *b = nt_paper + NT_MOST; u64 x = nt_fact(0, NF_NAME);
    u64 y = nt_fact(1, NF_NAME);
    if (!x || !y) return x == y;
    if (nt_fact(0, NF_PARENT) != nt_fact(1, NF_PARENT) || a[x + 64] != b[y + 64]) return 0;
    return same_bytes(a + x + 66, b + y + 66, a[x + 64] * 2);
}
// nt_one: compare record number i, before and now.
void nt_one(u64 i)
{
    u8 *a = nt_paper; u8 *b = nt_paper + NT_MOST; u64 was = nt_load(0, i, a); u64 now = nt_load(1, i, b);
    if (now) nt_known(1, b, i, 1); else for (u64 k = 0; k < NF_MANY; k++) nt_fact_put(1, k, 0);
    if (was) nt_known(0, a, i, 0); else for (u64 k = 0; k < NF_MANY; k++) nt_fact_put(0, k, 0);
    if (i < NT_OWN || trace_bad) return;
    was = nt_fact(0, NF_USED) && !nt_fact(0, NF_BASE); now = nt_fact(1, NF_USED) && !nt_fact(1, NF_BASE);
    // (this one only continues another: remember it for later)
    if (nt_fact(1, NF_BASE) && nt_fact(1, NF_WROTE)) {
        if (!list_fit(nt_late, nt_late_many + 1)) { trace_ends(WS_NO_MEMORY); return; }
        u64 *q = (u64 *)(nt_late[LIST_AT] + nt_late_many * NT_LATER); q[0] = nt_fact(1, NF_BASE);
        q[1] = nt_fact(1, NF_WROTE); q[2] = nt_fact(1, NF_SIZE);
        nt_late_many++;
    }
    // (NTFS's own folder $Extend)
    if (now && (nt_fact(1, NF_PARENT) & 0xffffffffffff) == NT_EXTEND) return;
    if (was && now && nt_fact(0, NF_TURN) != nt_fact(1, NF_TURN)) { nt_says(WK_GONE, i); nt_says(WK_NEW, i); return; }
    if (was && !now) { nt_says(WK_GONE, i); return; }
    if (!now) return;
    if (!was) { nt_says(WK_NEW, i); return; }
    if (!nt_name_same()) { nt_says(WK_MOVED, i); return; }
    // (a folder changes with each file in it)
    if (nt_fact(1, NF_FOLDER) && nt_fact(1, NF_STREAMS) == nt_fact(0, NF_STREAMS)) return;
    u64 k = 0; if (nt_fact(1, NF_WROTE) || nt_fact(0, NF_SIZE) != nt_fact(1, NF_SIZE) || nt_fact(0, NF_INSIDE) != nt_fact(1, NF_INSIDE)
        || nt_fact(0, NF_STREAMS) != nt_fact(1, NF_STREAMS)) k = WK_CHANGED;
    else if (nt_fact(0, NF_MADE) != nt_fact(1, NF_MADE) || nt_fact(0, NF_DATE) != nt_fact(1, NF_DATE)) k = WK_DATES;
    if (k) nt_says(k, i);
}
// nt_afterwards: the records that only continue another one: what was written there goes into the row of the file they belong to.
void nt_afterwards()
{
    for (u64 k = 0; k < nt_late_many && !trace_bad; k++) {
        u64 *q = (u64 *)(nt_late[LIST_AT] + k * NT_LATER); u64 i = q[0]; u64 r = 0; if (i < NT_OWN) continue;
        for (u64 s = 0; s < W_SHELVES && !r; s++) {
            u64 n = watch_many(trace_at, s); if (!trace_step(n)) return;
            for (u64 j = 0; j < n && !r; j++) {
                u64 x = watch_row(trace_at, s, j); u64 kind = get64(x + WR_KIND);
                if (get64(x + WR_ID) == (i | trace_nr << 48) && kind != WK_GONE && kind != WK_RAN && kind != WK_START) r = x;
            }
        }
        if (!r && nt_load(1, i, nt_paper + NT_MOST)) {
            nt_known(1, nt_paper + NT_MOST, i, 1); for (u64 j = 0; j < NF_MANY; j++) nt_fact_put(0, j, nt_fact(1, j));
            if (nt_fact(1, NF_USED)) { nt_says(WK_CHANGED, i); r = trace_row_; }
        }
        if (r) {
            put64(r + WR_WROTE, get64(r + WR_WROTE) + q[1]); if (q[2] && !get64(r + WR_NOW)) put64(r + WR_NOW, q[2]);
            if (get64(r + WR_KIND) == WK_DATES) put64(r + WR_KIND, WK_CHANGED);
        }
    }
}
// nt_look: a whole NTFS, from this place on, so many bytes long. 0 = there's none, now.
u64 nt_look(u64 start, u64 size)
{
    nt_paper = take(4 * NT_MOST); nt_folders = take(2 * NT_PATH); nt_folder_is[0] = 0; nt_folder_is[1] = 0; nt_late_many = 0;
    list_start(nt_list_was, NT_RUN); list_start(nt_list_now, NT_RUN); list_start(nt_late, NT_LATER); u64 is = 0;
    if (!nt_paper || !nt_folders) trace_ends(WS_NO_MEMORY);
    else if (nt_open(1, start, size)) {
        is = 1; nt_open(0, start, size); u64 most = nt_many[1]; if (nt_there[0] && nt_many[0] > most) most = nt_many[0];
        // its first 16 sectors start it, and the last one is a copy of the first
        u64 w = trace_owns(start, 16 * SECTOR, TS_START) + trace_owns(start + size - SECTOR, SECTOR, TS_START);
        u8 t[60]; t[0] = 0; add(t, trace_part_); add(t, (u8 *)"(the start of this partition)"); trace_start_row(t, w);
        for (u64 i = 0; i < most && !trace_bad; i++) {
            if (i % 4096 == 0) { alarm_clock(60); if (key_now() == ESC) trace_ends(WS_STOPPED); }
            nt_one(i);
        }
        nt_afterwards();
    }
    give(nt_paper); give(nt_folders); list_end(nt_list_was); list_end(nt_list_now); list_end(nt_late); return is;
}
