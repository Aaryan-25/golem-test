// eye/known/heard.c: what was heard, and between whom
// It comes from two places: the file eye\record.txt (golem/keeps/diary.c), read once, and the ears themselves, for what isn't in the file yet.

// heard_at: entry number i of what was heard.
u64 heard_at(u64 i) { return (u64)heard + i * EAR_SIZE; }

// heard_fits: is there room for one more? What was heard has three lists: the entries, and for each one which two on the ring.
// (It can't grow for ever: the record files are kept small, golem/keeps/diary.c, and a restart begins anew.)
u64 heard_fits() { u64 n = heard_count + 1; return grow(IN_HEARD, n) && grow(IN_WHO, n) && grow(IN_WITH, n); }

// read_diary: the lines of a record file. A line that isn't whole (the pendrive was pulled out) is left out.
// number_at: the number at this place of a line, after spaces.
u64 number_at(u8 *t) { u64 n = 0; while (*t == ' ') t++; while (is_number(*t)) { n = n * 10 + *t - '0'; t++; } return n; }
// cut_text: copy a text without the spaces at its end.
void cut_text(u64 to, u8 *t, u64 n) { while (n > 0 && t[n - 1] == ' ') n--; copy((u8 *)to, t, n); }
// read_diary: read one of the diaries: who did what, and when. Lines that don't look right are left out.
void read_diary(u8 *name)
{
    u8 *t = read_file(name); if (!t) return;
    u64 p = 0; u64 n = file_size;
    while (p < n) {
        u64 e = p; while (e < n && t[e] != '\n') e++;
        u8 *l = t + p;
        if (e - p > 78 && e - p < 160 && l[20] == '|' && l[38] == '|' && l[56] == '|' && l[65] == '|' && l[78] == '|') {
            if (!heard_fits()) break;
            u64 h = heard_at(heard_count); fill((u8 *)h, 0, EAR_SIZE); heard_count++; u64 long_ = e - p - 80;
            if (long_ > 63) long_ = 63;
            put64(h + E_WHEN, ((((number_at(l) * 100 + number_at(l + 5)) * 100 + number_at(l + 8)) * 100 + number_at(l + 11)) * 100 + number_at(l + 14)) * 100 + number_at(l + 17));
            cut_text(h + E_WHO, l + 22, 15); cut_text(h + E_DID, l + 40, 15); put64(h + E_TIMES, number_at(l + 57));
            put64(h + E_SIZE, number_at(l + 66)); cut_text(h + E_WHAT, l + 80, long_);
        }
        p = e + 1;
    }
    give(t);
}
// read_diaries: all files of the record, the oldest first. With a time limit there can be many (golem/keeps/diary.c): then only
// the newest DIARIES of those with a date. The others are texts you can still open.
enum { DIARIES = 6 };
void read_diaries()
{
    u8 names[600]; u64 many = 0; u64 folder = open((u8 *)"eye", 1, 0, 0);
    while (folder && next_in(folder)) {
        if (!starts(found, (u8 *)"record-2") || length(found) > 50) continue;
        // Put it into its place in the row, the newest first (the names sort by their date). What is behind number 6 falls out.
        u64 at = 0; while (at < many) {
            u8 *b = names + at * 60; u64 i = 0; while (b[i] && found[i] == b[i]) i++; if (found[i] > b[i]) break;
            at++;
        }
        for (u64 k = DIARIES - 1; k > at; k--) copy(names + k * 60, names + (k - 1) * 60, 60);
        if (at < DIARIES) copy(names + at * 60, found, length(found) + 1);
        if (many < DIARIES) many++;
    }
    if (folder) close(folder);
    while (many) { many--; u8 t[80]; t[0] = 0; add(t, (u8 *)"eye\\"); add(t, names + many * 60); read_diary(t); }
    read_diary((u8 *)"eye\\record-before.txt"); read_diary((u8 *)"eye\\record.txt");
}
// heard_forget: what is older than the time limit goes from Eye's own list too. The oldest stand first.
void heard_forget()
{
    u64 now = second_of(ear_now()); u64 k = 0; if (!get64(ears + EAR_LIMIT)) return;
    while (k < heard_count && ear_old(get64(heard_at(k) + E_WHEN), now)) k++;
    if (!k) return;
    for (u64 i = k; i < heard_count; i++) copy((u8 *)heard_at(i - k), (u8 *)heard_at(i), EAR_SIZE);
    heard_count = heard_count - k; if (heard_sure > k) heard_sure = heard_sure - k; else heard_sure = 0;
}
// hear: bring the list up to date.
void hear()
{
    u64 all = get64(ears + EAR_COUNT); u64 saved = get64(ears + EAR_SAVED);
    if (!heard_read) {
        ear_hush++; read_diaries(); ear_hush--; heard_read = 1; heard_sure = heard_count; heard_from = saved;
    }
    heard_count = heard_sure; if (all > EAR_MOST && heard_from < all - EAR_MOST) heard_from = all - EAR_MOST;
    for (u64 i = heard_from; i < all; i++) {
        if (!heard_fits()) break;
        if (ear_take((u8 *)heard_at(heard_count), i)) heard_count++;      // (else it was wiped: too old)
        if (i < saved) { heard_sure = heard_count; heard_from = i + 1; }
    }
    heard_forget();
}

// ---- The ring: everyone who talks, and everything they talk to
// Three kinds, in this order around the ring: 0 programs and commands, 1 folders of the pendrive, 2 outside, on the internet.
enum { RING_MOST = 44, RING_NAME = 24 };
u8 ring_names[1056]; u64 ring_kind[44]; u64 ring_times[44]; u64 ring_count; u64 ring_angle[45]; u64 ring_old[44];
// ring_name: the name of number i on the ring.
u8 *ring_name(u64 i) { return ring_names + i * RING_NAME; }
// ring_find: the place of this one in the ring. A new one gets a new place, as long as there is room. The ring is a picture, and
// more than 44 names can't be read on it. So each kind has one place called "others", for all who come when it's full: nobody is
// counted as somebody else. (The kinds come one after the other, so the places for the later ones have to stay free.)
u8 ring_full[4] = { 30, 41, 43, 43 };                      // from how many on this kind's new ones are "others"
u64 ring_find(u8 *name, u64 kind)
{
    for (u64 i = 0; i < ring_count; i++) if (ring_kind[i] == kind && same(ring_name(i), name)) return i;
    if (ring_count >= ring_full[kind] && !same(name, (u8 *)"others")) return ring_find((u8 *)"others", kind);
    ear_text(ring_name(ring_count), name, 23); ring_kind[ring_count] = kind; ring_times[ring_count] = 0; ring_count++;
    return ring_count - 1;
}
// is_outside: did this go out to the internet?
u64 is_outside(u64 h) { return ear_outside((u8 *)(h + E_DID)); }
// is_calling: did one of our programs call another one?
u64 is_calling(u64 h) { u8 *d = (u8 *)(h + E_DID); return same(d, (u8 *)"asked for") || same(d, (u8 *)"opened"); }
// with_whom: what stands at the other end: a program, the folder a file is in, or a place on the internet.
u64 with_whom(u64 h)
{
    u8 *t = (u8 *)(h + E_WHAT); u8 b[24]; u64 n = 0; if (is_calling(h)) { ear_text(b, t, 15); return ring_find(b, 0); }
    if (is_outside(h)) { while (t[n] && t[n] != '/' && n < 23) { b[n] = t[n]; n++; } b[n] = 0; return ring_find(b, 2); }
    if (same((u8 *)(h + E_DID), (u8 *)"read all of")) return ring_find((u8 *)"all the code", 1);
    while (t[n] && t[n] != '\\' && t[n] != ' ' && n < 22) { b[n] = t[n]; n++; }
    if (t[n] != '\\') return ring_find((u8 *)"the files", 1);
    b[n] = '\\'; b[n + 1] = 0; return ring_find(b, 1);
}
// ring_start: go through everything that was heard, and give each one its place on the ring. The three kinds are kept together,
// with a little room between them; who talks more gets a bigger piece.
// root_of: the root of a number, without what's behind the point.
u64 root_of(u64 n) { u64 r = 0; while ((r + 1) * (r + 1) <= n) r++; return r; }
// ring_start: who stands in the ring: the callers first, then those who are called, then the outside, so that lines cross less.
void ring_start()
{
    ring_count = 0; fill(ring_names, 0, 1056); for (u64 kind = 0; kind < 3; kind++) for (u64 i = 0; i < heard_count; i++) {
        u64 h = heard_at(i); u64 outside = is_outside(h); u64 calls = is_calling(h);
        if (kind == 0) heard_who[i] = (u8)ring_find((u8 *)(h + E_WHO), 0);
        if ((kind == 0 && calls) || (kind == 2 && outside) || (kind == 1 && !calls && !outside)) heard_with[i] = (u8)with_whom(h);
    }
    for (u64 i = 0; i < heard_count; i++) {
        u64 n = get64(heard_at(i) + E_TIMES); ring_times[heard_who[i]] = ring_times[heard_who[i]] + n;
        ring_times[heard_with[i]] = ring_times[heard_with[i]] + n;
    }
    u64 all = 0;
    for (u64 i = 0; i < ring_count; i++) { u64 r = root_of(root_of(ring_times[i])) + 3; ring_old[i] = r; all = all + r; }
    u64 a = 1100; u64 room_ = 4096 - 3 * 50;
    for (u64 i = 0; i < ring_count; i++) {
        if (i > 0 && ring_kind[i] != ring_kind[i - 1]) a = a + 50; ring_angle[i] = a; a = a + room_ * ring_old[i] / all;
        ring_old[i] = a;
    }
}
// ring_mid: the middle of its piece. (ring_angle is where the piece starts. ring_old is used again here: where it ends.)
u64 ring_mid(u64 i) { return (ring_angle[i] + ring_old[i]) / 2; }
