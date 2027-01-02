// mantle/watch/ntfs.c: what is different in a file system of Windows (NTFS): reading its records
// (It belongs to mantle/watch/pieces.c. It goes on in mantle/watch/names.c, which compares them.)
//
// NTFS keeps a big list, the MFT: one record of 1 KB (or 4) for each file and each folder. In the record stand pieces called
// attributes: 10 dates, 20 "more of me is in other records", 30 its name and in which folder, 80 what is in it, A0 a folder's
// list. (These numbers are hex.) A small file lies in the record itself; of a bigger one only "runs" stand there: so many
// clusters from this place on. The MFT is such a file too: record 0 tells where it lies. Records 0 to 23 are NTFS's own.
// So each record is read twice, as it was and as it is, and the two are compared. That finds a file also if its folder's list
// was spoiled to hide it: nobody asks the folders.
enum { NT_RUN = 24, NT_MOST = 5120, NT_SPARE = 4096, NT_ROOT = 5, NT_BOOT_ = 7, NT_OWN = 24, NT_EXTEND = 11 };
enum { NF_USED = 0, NF_FOLDER = 1, NF_TURN = 2, NF_PARENT = 3, NF_SIZE = 4, NF_WROTE = 5, NF_INSIDE = 6, NF_STREAMS = 7, NF_MADE = 8,
    NF_DATE = 9, NF_NAME = 10, NF_BASE = 11, NF_HEAD = 12, NF_HEAD_IN = 13, NF_MANY = 16 };
//   the facts of one record:   is it in use   a folder   how often the record was used anew   its folder   how long the file is   how
//   many pieces are different in it   fingerprint of what lies in the record itself   and of its other streams   two dates   where in
//   the record its name stands   the record that this one only continues   where its first bytes are: on the disk, or in the record
u64 nt_there[2]; u64 nt_cluster[2]; u64 nt_clusters[2]; u64 nt_long[2]; u64 nt_many[2]; u64 nt_runs[2]; u64 nt_hint[2];
u64 nt_list_was[4]; u64 nt_list_now[4];  // the runs of the MFT, before and now: cluster in it, on the disk, how many
u64 nt_start, nt_size;                                     // where the partition lies, in bytes
u64 nt_facts_[32];                                         // the facts of the record before (0 to 15) and now (16 to 31)
u8 *nt_paper;                                              // room for four records: before, now, one of a folder, and one
                                                           // that only continues another. Behind each is room for a name
// trace_odd: something here makes no sense: count it.
void trace_odd() { put64(trace_at + W_ODD, get64(trace_at + W_ODD) + 1); }
// nt_list: the runs of the MFT.
u64 *nt_list(u64 v) { if (v) return nt_list_now; return nt_list_was; }
// nt_fact: one fact about the record, before (v = 0) or now.
u64 nt_fact(u64 v, u64 i) { return nt_facts_[v * NF_MANY + i]; }
// nt_fact_put: write one.
void nt_fact_put(u64 v, u64 i, u64 n) { nt_facts_[v * NF_MANY + i] = n; }
// nt_piece: is there an attribute at this place of the record, whole, with its head? Its length. 0 = no: here the record ends.
u64 nt_piece(u8 *b, u64 rec, u64 o)
{
    if (o < 42 || o % 8 || o + 24 > rec) return 0;
    u64 p = (u64)b + o; u64 n = get32(p + 4); if (get32(p) == 0xffffffff || n < 24 || n % 8 || n > rec - o) return 0;
    if (b[o + 8] && n < 64) return 0;
    if (!b[o + 8] && (get16(p + 20) > n || get32(p + 16) > n - get16(p + 20))) return 0;      // (what's in it must lie in it)
    if (get16(p + 10) + b[o + 9] * 2 > n) return 0;                                            // (its name too)
    return n;
}
// nt_run: one step through the runs of an attribute: "at" is where we are in the record, "end" where it ends. Into r: 0 how many
// clusters, 1 the first one on the disk, 2 1 = they're zeros and lie nowhere. 1 = there was one; 0 = that's all, or nonsense.
u64 nt_run(u8 *b, u64 *at, u64 end, u64 *r, u64 clusters)
{
    u64 i = *at; if (i >= end || !b[i]) return 0;
    u64 l = b[i] & 15; u64 o = b[i] >> 4; if (!l || l > 8 || o > 8 || i + 1 + l + o > end) { trace_odd(); return 0; }
    u64 n = 0; for (u64 k = 0; k < l; k++) n = n | (u64)b[i + 1 + k] << k * 8;
    u64 by = 0; for (u64 k = 0; k < o; k++) by = by | (u64)b[i + 1 + l + k] << k * 8;
    if (o && o < 8 && b[i + l + o] >> 7) by = by | 0xffffffffffffffff << o * 8;                  // (a way back is below zero)
    *at = i + 1 + l + o; r[0] = n; r[2] = !o; if (o) r[1] = r[1] + by;
    if (!n || (o && (r[1] >= clusters || n > clusters - r[1]))) { trace_odd(); return 0; }
    return trace_step(1);
}
// nt_owns: all runs of this attribute belong to somebody (TS_...). How many pieces are different there. "first": where its
// first cluster lies on the disk (0 = nowhere).
u64 nt_owns(u64 v, u8 *b, u64 o, u64 n, u64 sum, u64 *first)
{
    u64 r[3]; r[1] = 0; u64 at = o + get16((u64)b + o + 32); u64 many = 0; if (!v) return 0;
    while (nt_run(b, &at, o + n, r, nt_clusters[v])) {
        if (r[2]) continue;
        u64 is = nt_start + r[1] * nt_cluster[v]; if (!*first) *first = is;
        many = many + trace_owns(is, r[0] * nt_cluster[v], sum);
    }
    return many;
}
// nt_first: where the first cluster of an attribute lies. 0 = nowhere.
u64 nt_first(u64 v, u8 *b, u64 o, u64 n)
{
    u64 r[3]; r[1] = 0; u64 at = o + get16((u64)b + o + 32);
    while (nt_run(b, &at, o + n, r, nt_clusters[v])) if (!r[2]) return nt_start + r[1] * nt_cluster[v];
    return 0;
}
// nt_place: where this byte of the MFT lies on the disk, and into "more" how many bytes follow there. 0 = nowhere.
u64 nt_place(u64 v, u64 at, u64 *more)
{
    u64 c = nt_cluster[v]; u64 want = at / c; u64 *l = nt_list(v); u64 i = nt_hint[v];
    for (u64 k = 0; k < 2; k++) {
        while (i < nt_runs[v]) {
            u64 *r = (u64 *)(l[LIST_AT] + i * NT_RUN); if (want < r[0]) break;
            if (want < r[0] + r[2]) {
                nt_hint[v] = i; *more = (r[0] + r[2]) * c - at;
                return nt_start + (r[1] + want - r[0]) * c + at % c;
            }
            i++; if (!trace_step(1)) return 0;
        }
        i = 0;
    }
    return 0;
}
// nt_load: record number i, into b. NTFS writes a number at the end of each 512 bytes, so that it sees if a record was only half
// written; what stood there before is kept in the head, and is put back here. 1 = it's a whole record.
u64 nt_load(u64 v, u64 i, u8 *b)
{
    u64 rec = nt_long[v]; u64 at = i * rec; u64 have = 0; if (!nt_there[v] || i >= nt_many[v] || !trace_step(1)) return 0;
    while (have < rec) {
        u64 more = 0; u64 p = nt_place(v, at + have, &more); if (!p) return 0;
        if (more > rec - have) more = rec - have;
        if (!trace_get(v, p, b + have, more)) return 0;
        have = have + more;
    }
    if (!same_bytes(b, (u8 *)"FILE", 4)) { if (get32((u64)b)) trace_odd(); return 0; }
    u64 o = get16((u64)b + 4); u64 n = get16((u64)b + 6);
    if (n != rec / 512 + 1 || o < 40 || o + n * 2 > 510) {
        trace_odd();
        return 0;
    }
    for (u64 k = 1; k < n; k++) {
        u64 end = (u64)b + k * 512 - 2; if (get16(end) != get16((u64)b + o)) { trace_odd(); return 0; }
        put16(end, get16((u64)b + o + k * 2));
    }
    return 1;
}
// nt_name_in: where in this record its name stands. A file can have two, one of them in the short way of DOS (kind 2): then the
// other one. 0 = there's none in this record.
u64 nt_name_in(u8 *b, u64 rec)
{
    u64 best = 0; u64 o = get16((u64)b + 20); u64 n = nt_piece(b, rec, o);
    while (n) {
        u64 long_ = get32((u64)b + o + 16); u64 in = o + get16((u64)b + o + 20);
        if (get32((u64)b + o) == 0x30 && !b[o + 8] && long_ >= 68 && 66 + b[in + 64] * 2 <= long_
            && (!best || b[best + 65] == 2)) best = in;
        o = o + n; n = nt_piece(b, rec, o);
    }
    return best;
}
// nt_name: the same. If a record got too full, its name may have moved into one that continues it: then it's copied from there
// into the room behind this record.
u64 nt_name(u64 v, u64 i, u8 *b)
{
    u64 rec = nt_long[v]; u64 is = nt_name_in(b, rec); if (is) return is;
    u8 list[4096]; u64 have = 0; u64 o = get16((u64)b + 20); u64 n = nt_piece(b, rec, o);
    while (n && !have) {
        u64 p = (u64)b + o; if (get32(p) == 0x20) {
            if (!b[o + 8]) { have = get32(p + 16); copy(list, b + o + get16(p + 20), have); }
            else {
                u64 from = nt_first(v, b, o, n); have = get64(p + 48); if (have > nt_cluster[v]) have = nt_cluster[v];
                if (have > 4096) have = 4096;
                if (!from || !trace_get(v, from, list, have)) have = 0;
            }
        }
        o = o + n; n = nt_piece(b, rec, o);
    }
    // (each line: 0 the kind   4 how long the line is   16 in which record it is)
    u8 *other = nt_paper + 3 * NT_MOST; u64 x = 0;
    while (x + 26 <= have) {
        u64 e = (u64)list + x; u64 step = get16(e + 4); if (step < 26 || step % 8 || step > have - x) return 0;
        u64 where_ = get64(e + 16) & 0xffffffffffff;
        if (get32(e) == 0x30 && where_ != i && nt_load(v, where_, other) && (get64((u64)other + 32) & 0xffffffffffff) == i) {
            u64 in = nt_name_in(other, rec); if (in) { copy(b + NT_SPARE, other + in, 66 + other[in + 64] * 2); return NT_SPARE; }
        }
        x = x + step;
    }
    return 0;
}
// nt_known: read the facts out of a record. "owns": this is the record as it is now, so its clusters get their owner.
void nt_known(u64 v, u8 *b, u64 i, u64 owns)
{
    u64 rec = nt_long[v]; for (u64 k = 0; k < NF_MANY; k++) nt_fact_put(v, k, 0);
    u64 flags = get16((u64)b + 22); if (!(flags & 1)) return;
    nt_fact_put(v, NF_USED, 1); nt_fact_put(v, NF_FOLDER, flags >> 1 & 1); nt_fact_put(v, NF_TURN, get16((u64)b + 16));
    nt_fact_put(v, NF_BASE, get64((u64)b + 32) & 0xffffffffffff); u64 wrote = 0; u64 streams = 0;
    u64 o = get16((u64)b + 20); u64 n = nt_piece(b, rec, o);
    while (n) {
        u64 p = (u64)b + o; u64 kind = get32(p); u64 far = b[o + 8]; u64 in = o + get16(p + 20); u64 long_ = get32(p + 16);
        if (kind == 0x10 && !far && long_ >= 16) {
            nt_fact_put(v, NF_MADE, get64((u64)b + in));
            nt_fact_put(v, NF_DATE, get64((u64)b + in + 8));
        }
        u64 sum = TS_OWN; u64 first = 0; if (i >= NT_OWN && kind == 0x80) sum = TS_FILES; if (i == NT_BOOT_) sum = TS_START;
        u64 w = 0; if (far && owns) w = nt_owns(v, b, o, n, sum, &first);
        if (kind == 0x80) {
            wrote = wrote + w;
            if (b[o + 9]) {                                // (another stream: its name, its size, and what's in it)
                streams = streams * 31 + disk_marks(b + o + get16(p + 10), b[o + 9] * 2) + w + 1;
                if (far) streams = streams + get64(p + 48); else streams = streams + disk_marks(b + in, long_);
            } else if (!far) {
                nt_fact_put(v, NF_SIZE, long_);
                nt_fact_put(v, NF_INSIDE, disk_marks(b + in, long_) + 1);
                if (long_ >= 4) nt_fact_put(v, NF_HEAD_IN, in);
            } else if (!get64(p + 16)) {
                nt_fact_put(v, NF_SIZE, get64(p + 48));
                if (!owns) first = nt_first(v, b, o, n);
                nt_fact_put(v, NF_HEAD, first);
            }
        }
        o = o + n; n = nt_piece(b, rec, o);
    }
    nt_fact_put(v, NF_WROTE, wrote); nt_fact_put(v, NF_STREAMS, streams); if (i < NT_OWN || nt_fact(v, NF_BASE)) return;
    u64 in = nt_name(v, i, b); nt_fact_put(v, NF_NAME, in); if (in) nt_fact_put(v, NF_PARENT, get64((u64)b + in));
}
// nt_more: the runs of this attribute go behind the MFT's runs. 0 = there's no memory.
u64 nt_more(u64 v, u8 *b, u64 o, u64 n)
{
    u64 r[3]; r[1] = 0; u64 at = o + get16((u64)b + o + 32); u64 *l = nt_list(v); u64 next = 0;
    if (nt_runs[v]) { u64 *q = (u64 *)(l[LIST_AT] + (nt_runs[v] - 1) * NT_RUN); next = q[0] + q[2]; }
    if (get64((u64)b + o + 16) != next) return 1;          // (it isn't the piece that comes next)
    while (nt_run(b, &at, o + n, r, nt_clusters[v])) {
        if (r[2]) { trace_odd(); return 1; }
        if (!list_fit(l, nt_runs[v] + 1)) return trace_ends(WS_NO_MEMORY);
        u64 *q = (u64 *)(l[LIST_AT] + nt_runs[v] * NT_RUN); q[0] = next; q[1] = r[1]; q[2] = r[0]; next = next + r[0];
        nt_runs[v] = nt_runs[v] + 1;
    }
    return 1;
}
// nt_reach: how many records the runs have that we know up to now.
u64 nt_reach(u64 v)
{
    u64 *l = nt_list(v); if (!nt_runs[v]) return 0;
    u64 *q = (u64 *)(l[LIST_AT] + (nt_runs[v] - 1) * NT_RUN); return (q[0] + q[2]) * nt_cluster[v] / nt_long[v];
}
// nt_open: is there an NTFS at this place? Its numbers, and where its MFT lies. 1 = yes.
u64 nt_open(u64 v, u64 start, u64 size)
{
    u8 s[512]; nt_there[v] = 0; nt_runs[v] = 0; nt_hint[v] = 0; nt_start = start; nt_size = size;
    if (!trace_get(v, start, s, 512) || !same_bytes(s + 3, (u8 *)"NTFS    ", 8)) return 0;
    u64 one = get16((u64)s + 11); u64 per = s[13];
    if (one != 512 && one != 1024 && one != 2048 && one != 4096) {
        trace_odd();
        return 0;
    }
    if (!per || (per & (per - 1)) || per > 128) { trace_odd(); return 0; }
    nt_cluster[v] = one * per; nt_clusters[v] = size / nt_cluster[v]; u64 rec = s[64];
    if (rec < 128) rec = rec * nt_cluster[v]; else {
        rec = 256 - rec;
        if (rec > 12) {
            trace_odd();
            return 0;
        }
        rec = (u64)1 << rec;
    }
    u64 first = get64((u64)s + 48);
    if ((rec != 1024 && rec != 2048 && rec != 4096) || first >= nt_clusters[v]) {
        trace_odd();
        return 0;
    }
    // record 0 lies at a place that the first sector names; then it tells of the rest
    nt_long[v] = rec; nt_many[v] = 1; u64 *l = nt_list(v); if (!list_fit(l, 4)) return trace_ends(WS_NO_MEMORY);
    u64 *q = (u64 *)l[LIST_AT]; q[0] = 0; q[1] = first; q[2] = rec / nt_cluster[v] + 1; nt_runs[v] = 1; nt_there[v] = 1;
    u8 *b = nt_paper + v * NT_MOST; if (!nt_load(v, 0, b)) { nt_there[v] = 0; return 0; }
    nt_runs[v] = 0; u64 all = 0; u64 pieces_ = 0; u64 o = get16((u64)b + 20); u64 n = nt_piece(b, rec, o);
    while (n) {
        if (get32((u64)b + o) == 0x20) pieces_ = 1;
        if (get32((u64)b + o) == 0x80 && b[o + 8] && !b[o + 9]) {
            if (!get64((u64)b + o + 16)) all = get64((u64)b + o + 48);
            if (!nt_more(v, b, o, n)) return 0;
        }
        o = o + n; n = nt_piece(b, rec, o);
    }
    nt_many[v] = nt_reach(v); if (!nt_many[v]) { trace_odd(); nt_there[v] = 0; return 0; }
    // the MFT itself is in many pieces, and other records have the rest of them: look for those
    u64 found_ = pieces_; while (found_ && nt_many[v] < all / rec) {
        found_ = 0; u64 had = nt_many[v];
        for (u64 i = 1; i < had && !trace_bad; i++) {
            if (!nt_load(v, i, b) || (get64((u64)b + 32) & 0xffffffffffff) || get16((u64)b + 32 + 6) != 1
                || !(get16((u64)b + 22) & 1)) continue;
            o = get16((u64)b + 20); n = nt_piece(b, rec, o);
            while (n) {
                u64 was = nt_runs[v]; if (get32((u64)b + o) == 0x80 && b[o + 8] && !b[o + 9] && !nt_more(v, b, o, n)) return 0;
                if (nt_runs[v] > was) found_ = 1;
                o = o + n; n = nt_piece(b, rec, o);
            }
        }
        nt_many[v] = nt_reach(v);
    }
    if (nt_many[v] > all / rec) nt_many[v] = all / rec; else if (nt_many[v] < all / rec) trace_odd();
    return 1;
}
