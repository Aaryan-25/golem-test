// golem/keeps/diary.c: the ears, kept on the pendrive
// What was heard is written behind eye\record.txt, one line each, so you can read it like any text. When that file has grown to half a
// megabyte (a setting) it becomes record-before.txt, and the one that had that name goes. So it never takes more than one
// megabyte.
//
// WITH A TIME LIMIT (SETTINGS, UPDATES, RECORD: "Keep it for") the time decides, not the size. A full file then becomes
// record-DATE.txt, and none is thrown away before everything in it is too old (diary_forget). "Forever" is the same without an
// end. If the limit is ten minutes or less, nothing is written to the pendrive at all: it would be too old before it's there.
//   2026-12-23 16:55:04 | needle          | read            |      3 |       1204 | lantern\lantern.txt
// (when, who, did what, how many times, how many bytes, with what)

enum { DIARY_LINE = 160, DIARY_SHORT = 600 };
// diary_now: the file that grows.
u8 *diary_now() { return (u8 *)"eye\\record.txt"; }
// diary_before: the one before it.
u8 *diary_before() { return (u8 *)"eye\\record-before.txt"; }

// diary_cut: take the lines that are too old out of this file. If all of them are, the file goes. 1 = it went.
u64 diary_cut(u8 *name, u64 now)
{
    u8 *t = read_file(name); u64 n = file_size; if (!t) return !exists(name);
    u64 i = 0; while (i < n && (!line_when(t + i, n - i) || ear_old(line_when(t + i, n - i), now))) {
        while (i < n && t[i] != '\n') i++;
        if (i < n) i++;
    }
    if (i >= n) delete(name); else if (i) write_file(name, t + i, n - i);
    give(t); return i >= n;
}
// diary_oldest: the oldest file with a date in its name. 0 = there's none. (The names sort by their date.)
u64 diary_oldest(u8 *to)
{
    u8 b[60]; b[0] = 0; u64 folder = open((u8 *)"eye", 1, 0, 0); if (!folder) return 0;
    while (next_in(folder)) {
        if (!starts(found, (u8 *)"record-2") || length(found) > 50) continue;
        u64 i = 0; while (b[i] && found[i] == b[i]) i++;
        if (!b[0] || found[i] < b[i]) copy(b, found, length(found) + 1);
    }
    close(folder); if (!b[0]) return 0;
    to[0] = 0; add(to, (u8 *)"eye\\"); add(to, b); return 1;
}
// diary_forget: what is too old goes from the pendrive too. It begins with the oldest file, and stops at the first one that has
// something to keep: all others are newer.
void diary_forget()
{
    u64 now = second_of(ear_now()); u8 name[80]; if (!get64(ears + EAR_LIMIT) || !now) return;
    ear_hush++; for (u64 i = 0; i < 100 && diary_oldest(name); i++) if (!diary_cut(name, now)) { ear_hush--; return; }
    if (diary_cut(diary_before(), now)) diary_cut(diary_now(), now);
    ear_hush--;
}
// diary_none: a very short limit: no record on the pendrive at all.
void diary_none()
{
    u8 name[80]; ear_hush++; for (u64 i = 0; i < 100 && diary_oldest(name); i++) if (!delete(name)) i = 100;
    if (exists(diary_before())) delete(diary_before());
    if (exists(diary_now())) delete(diary_now());
    ear_hush--;
}
// diary_full: the file is big enough: it becomes the one before, and a new one begins. With a time limit (or "forever") the one
// before gets its date as its name, and stays.
void diary_full()
{
    if (diary_time && exists(diary_before())) {
        u8 t[60]; t[0] = 0; add(t, (u8 *)"record-"); add_date(t); add(t, (u8 *)".txt"); rename(diary_before(), t);
    } else {
        // Only the size counts: then the files with a date go too, if there are some from the time when it was otherwise.
        u8 name[80]; for (u64 i = 0; i < 100 && diary_oldest(name); i++) if (!delete(name)) i = 100;
        delete(diary_before());
    }
    rename(diary_now(), (u8 *)"record-before.txt");
}

// add_wide: a text or a number, filled up with spaces to this width, and a line behind it.
void add_wide(u8 *to, u8 *t, u64 wide_, u64 right)
{
    u64 n = length(t); if (right) while (n < wide_) { add(to, (u8 *)" "); n++; } add(to, t);
    while (n < wide_) { add(to, (u8 *)" "); n++; } add(to, (u8 *)" | ");
}
// add_when: 20261223165504 as 2026-12-23 16:55:04.
void add_when(u8 *to, u64 w)
{
    add_number(to, w / 10000000000, 4); add(to, (u8 *)"-"); add_number(to, w / 100000000 % 100, 2); add(to, (u8 *)"-");
    add_number(to, w / 1000000 % 100, 2); add(to, (u8 *)" ");
    add_number(to, w / 10000 % 100, 2); add(to, (u8 *)":"); add_number(to, w / 100 % 100, 2); add(to, (u8 *)":");
    add_number(to, w % 100, 2);
}

// diary_save: write down what isn't there yet. It is put behind the file, so the rest of it isn't touched.
void diary_save()
{
    if (!ears || !root) return;
    u64 all = get64(ears + EAR_COUNT); u64 from = get64(ears + EAR_SAVED); if (from == all) return;
    if (all - from > EAR_MOST) from = all - EAR_MOST;      // the ears only remember the last ones; older ones are gone
    u8 *t = take((all - from) * DIARY_LINE + 8); if (!t) return;
    u64 n = 0; ear_hush++;
    // First make all lines in memory (t), one behind the other, and then write them at once.
    for (u64 i = from; i < all; i++) {
        u8 *l = t + n; u8 one[128]; u64 e = (u64)one; u8 b[24]; if (!ear_take(one, i)) continue;
        add_when(l, get64(e + E_WHEN)); add(l, (u8 *)" | ");
        add_wide(l, (u8 *)(e + E_WHO), 15, 0); add_wide(l, (u8 *)(e + E_DID), 15, 0);
        b[0] = 0; add_number(b, get64(e + E_TIMES), 0); add_wide(l, b, 6, 1); b[0] = 0; add_number(b, get64(e + E_SIZE), 0);
        add_wide(l, b, 10, 1); add(l, (u8 *)(e + E_WHAT)); add(l, (u8 *)"\n"); n = n + length(l);
    }
    if (!n) { put64(ears + EAR_SAVED, all); ear_hush--; give(t); return; }
    make_folder((u8 *)"eye"); u64 f = open(diary_now(), 3, 1, 0); u64 went = 0;
    if (f && get_info(f) && get64((u64)info + 8) > diary_most) {
        close(f); diary_full(); f = open(diary_now(), 3, 1, 0);          // too big: a new one begins
    }
    if (f) {
        u8 size[8]; put64((u64)size, n); ask(f, 56, f, 0xffffffffffffffff, 0, 0, 0, 0);        // go to its end
        went = ask(f, 40, f, (u64)size, (u64)t, 0, 0, 0) == 0 && get64((u64)size) == n; ask(f, 80, f, 0, 0, 0, 0, 0); close(f);
    }
    if (went) put64(ears + EAR_SAVED, all);
    ear_hush--; give(t);
}
// diary_sometimes: Golem calls this every time a program closes. It writes when there is a lot, or about every ten minutes: a
// pendrive doesn't like being written to all the time.
void diary_sometimes()
{
    if (!ears) return;
    ears_tidy(); u64 most = get64(ears + EAR_LIMIT); if (most && most <= DIARY_SHORT) { diary_none(); return; }
    u64 more = get64(ears + EAR_COUNT) - get64(ears + EAR_SAVED); u64 tenth = ear_now() / 1000;
    // (with a limit also when nothing new is there: the old has to go)
    if (more > 300 || ((more || most) && tenth != get64(ears + EAR_TENTH))) {
        put64(ears + EAR_TENTH, tenth); diary_forget(); diary_save();
    }
}
