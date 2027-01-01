// carapace/disk/files.c: files, from one top folder to another
// (It belongs to carapace/disk/inside.c, which says what all of it is about.)

// ---- Files, from one top folder to another
u64 in_files, in_bytes, in_bad;                            // so many went over; so many didn't
u8 *in_a, *in_b;
// in_file: one file, piece by piece, however big. Then both are read once more and compared. 1 = it's the same.
u64 in_file(u64 from, u64 to, u8 *name, u8 *new_)
{
    u64 a = open_in(from, name, 1, 0, 0);
    if (!a) return 0;
    if (!get_info(a)) {
        close(a);
        return 0;
    }
    u64 all = get64((u64)info + 8);
    u64 old = open_in(to, new_, 3, 0, 0); if (old) ask(old, 24, old, 0, 0, 0, 0, 0);
    u64 b = open_in(to, new_, 3, 1, 0); if (!b) { close(a); return 0; } u64 good_ = 1; u64 at = 0; u8 n[8];
    while (good_ && at < all) {
        put64((u64)n, IN_COPY);
        if (ask(a, 32, a, (u64)n, (u64)in_a, 0, 0, 0) || !get64((u64)n)) {
            good_ = 0; break;
        }
        u64 got = get64((u64)n);
        if (ask(b, 40, b, (u64)n, (u64)in_a, 0, 0, 0) || get64((u64)n) != got) good_ = 0; at = at + got; alarm_clock(300);
    }
    if (ask(b, 80, b, 0, 0, 0, 0, 0)) good_ = 0;           // (80: "is it really written?")
    close(b); b = 0; if (good_) b = open_in(to, new_, 1, 0, 0); if (!b || !get_info(b) || get64((u64)info + 8) != all) good_ = 0;
    if (good_ && ask(a, 56, a, 0, 0, 0, 0, 0)) good_ = 0;  // (56: back to the beginning)
    at = 0;
    while (good_ && at < all) {
        u8 m[8]; put64((u64)n, IN_COPY); put64((u64)m, IN_COPY);
        if (ask(a, 32, a, (u64)n, (u64)in_a, 0, 0, 0) || ask(b, 32, b, (u64)m, (u64)in_b, 0, 0, 0) || !get64((u64)n)
            || get64((u64)n) != get64((u64)m) || !same_bytes(in_a, in_b, get64((u64)n))) good_ = 0;
        at = at + get64((u64)n); alarm_clock(300);
    }
    if (b) close(b); close(a); if (good_) { in_files++; in_bytes = in_bytes + all; } return good_;
}
// in_skip: what doesn't come along. "secrets": your token and the kept keys. Notes about something that was being tried belong to
// this moment, not to a fresh start.
u64 in_secrets, in_only_yours;
u64 in_stick;                                              // 1 = it's a pendrive of Golem's own that is being filled
u64 stick_goes(u8 *p, u64 folder);                         // further down: carapace/disk/stick.c
u64 in_skip(u8 *p, u64 folder)
{
    if (in_stick) return !stick_goes(p, folder);
    u8 l[410]; u64 i = 0; while (p[i] && i < 400) { l[i] = lower(p[i]); i++; } l[i] = 0; u8 *n = last_part(l); u64 k = length(l);
    if (starts(l, (u8 *)"system volume information") || starts(l, (u8 *)"golem\\old-disk") || starts(l, (u8 *)"golem\\parts-")
        || starts(l, (u8 *)"golem-backup")) return 1;
    if (k > 7 && same(l + k - 7, (u8 *)"-trying") && !folder) return 1;
    if (same(l, (u8 *)"golem\\trying") || same(l, (u8 *)"golem\\failed")) return 1;
    if (!in_secrets && starts(n, (u8 *)"token")) return 1;
    if (in_only_yours && !filing_yours(p) && !starts(l, (u8 *)"bin") && !starts(n, (u8 *)"token") && !same(l, (u8 *)"golem")
        && !same(l, (u8 *)"mine") && !starts(l, (u8 *)"mine\\") && !starts(l, (u8 *)"extensions") && !same(l, (u8 *)"lantern")
        && !same(l, (u8 *)"lantern\\lantern.txt")) return 1;
    return 0;
}
// in_all: a folder and everything below it. "under": where it goes (empty = the same place).
void in_all(u64 from, u64 to, u8 *folder, u8 *under, u64 deep)
{
    u8 *start_ = folder;
    if (!*start_) start_ = (u8 *)"\\";
    // Collect the names of this folder first, each with a mark in front: folder or file.
    u64 f = open_in(from, start_, 1, 0, 0); u8 *names_ = take(262144);
    if (!f || !names_) {
        in_bad++;
        if (f) close(f);
        give(names_);
        return;
    }
    u64 at = 0;
    while (next_in(f)) {
        u64 n = length(found);
        if (same(found, (u8 *)".") || same(found, (u8 *)"..")) continue;
        if (at + n + 3 > 262000) {
            in_bad++; break;
        }
        names_[at] = (u8)(1 + (get64((u64)info + 72) >> 4 & 1)); copy(names_ + at + 1, found, n + 1); at = at + n + 2;
    }
    close(f); u64 i = 0;
    // Then one after the other. What shouldn't come along is left out (in_skip).
    while (i < at) {
        u64 is = names_[i] == 2; u8 *n = names_ + i + 1; i = i + length(n) + 2;
        if (length(folder) + length(n) > 380 || length(under) + length(folder) + length(n) > 390) {
            in_bad++; continue;
        }
        u8 a[400]; u8 b[400]; path_join(a, folder, n); if (in_skip(a, is)) continue; path_join(b, under, a);
        // A folder: make it, and go into it.
        if (is) {
            if (deep > FILING_DEEP) {
                in_bad++; continue;
            }
            u64 g = open_in(to, b, 3, 1, 1);
            if (!g) {
                in_bad++; continue;
            }
            close(g); in_all(from, to, a, under, deep + 1); continue;
        }
        // A file: in_file copies it, and compares.
        if (!in_file(from, to, a, b)) { in_bad++; show((u8 *)"  NOT copied: "); show_line(a); }
        else if (in_files % 50 == 0) show((u8 *)".");
    }
    give(names_);
}
// in_memory: take the two big places through which files are copied and compared, once.
u64 in_memory() { if (!in_a) { in_a = take(IN_COPY); in_b = take(IN_COPY); } return in_a && in_b; }

// in_part: the firmware's name for part "which" (1 or 2) of the disk, now that it's divided. "at" gets the place of the step that
// says which part.
u64 in_part(u64 which, u64 *at)
{
    u64 count = 0; u64 all = 0; u64 it = 0; u64 w = way_of(in_handle); u64 n = 0;
    if (!w) return 0;
    while (!way_ends(w + n)) n = n + get16(w + n + 2);
    if (ask(boot, 312, 2, (u64)name_file_system, 0, (u64)&count, (u64)&all, 0)) return 0;
    u64 first = IN_FIRST;
    if (which == 2) first = in_two;
    for (u64 i = 0; i < count && !it; i++) {
        u64 h = get64(all + i * 8); u64 x = way_of(h);
        if (!x || way_last(x) != n || !same_bytes((u8 *)x, (u8 *)w, n) || !way_is_part(x + n) || get32(x + n + 4) != which
            || get64(x + n + 8) != first) continue;
        it = h; *at = x + n;
    }
    give((u8 *)all); return it;
}
