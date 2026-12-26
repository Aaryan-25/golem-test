// eye/rename/guides.c: another name for something: the guides change along, and GitHub is told
// (It belongs to eye/rename/find.c, which says what all of it is about.)
//
// The guides lie on the pendrive as one text (golem/code/guides.c). A piece of code stands in them between two ` and in links:
//   [`run`](code:golem/commands/run.c#run)
// A script stands there with its whole name. Both change along with the code, or the links would lead nowhere. The last line
// holds the fingerprint of all the text, so that is made anew.
// An update compares this fingerprint with the one on GitHub. After a new name it's another one, and the old guides would come
// again at the next look. So the file guides\\from remembers which ones they were made from (carapace/updates/guides.c).

u64 guides_were_size;                                      // how long guides_were is: the text before the change
u8 told_file[60];                                          // the report about it (it waits in golem\unsent.txt)

// link_script: a link "S#..." begins at t: does one of the pieces that got the new name stand in script S?
u64 link_script(u8 *t)
{
    for (u64 i = 0; i < def_count; i++) if (hunt_set[i]) {
        u64 *d = def_at(i); u8 *s = (u8 *)script_at(d[D_SCRIPT]); if (starts(t, s) && t[length(s)] == '#') return 1;
    }
    return 0;
}
// link_before: p is behind the # of a link: where does the name of its script begin? 0 = it's no link.
u8 *link_before(u8 *first, u8 *p)
{
    u64 n = 0; while (p > first && n < 110 && *p != '(' && *p != '\n') { p--; n++; }
    if (starts(p, (u8 *)"(code:")) return p + 6;
    return 0;
}
// guide_means: at p in the guides stands the old name, n letters long. Does it mean the thing that has the new name now? alone:
// nothing else in the code has this name.
u64 guide_means(u8 *first, u8 *p, u64 n, u64 alone)
{
    if (p == first || name_letter(p[-1]) || name_letter(p[n])) return 0;
    if (rename_moved) return p[-1] != '/' && p[-1] != '.' && p[-1] != '\\' && !(p[n] == '.' && name_letter(p[n + 1]));
    if (p[-1] == '#' && p[n] == ')') { u8 *s = link_before(first, p - 1); return s && link_script(s); }
    if (p[-1] != '`') return 0;
    u8 *e = p + n; if (e[0] == '(' && e[1] == ')') e = e + 2;
    if (*e != '`') return 0;
    if (starts(e + 1, (u8 *)"](code:")) return link_script(e + 8);
    return alone;
}
// guides_rename: put the new name into the guides. 1 = done, or there are no whole guides that could be changed.
u64 guides_rename(u8 *old)
{
    ear_hush++; u8 *t = read_file(guides_file()); u64 size = file_size; ear_hush--;
    if (!guides_whole(t, size)) { give(t); return 1; }
    u64 n = length(old); u64 m = length(new_name_); u64 alone = 1; u64 many = 0; u64 body = size - GUIDES_TAIL;
    for (u64 i = 0; i < def_count && !rename_moved; i++) {
        u64 *d = def_at(i);
        if (!hunt_set[i] && !is_copy_(i) && d[D_KIND] != K_FILE && d[D_KIND] != K_SCRIPT && d[D_LONG] == n
            && same_bytes(code + d[D_NAME], old, n)) alone = 0;
    }
    for (u64 i = 0; i < body; i++) if (t[i] == old[0] && starts(t + i, old) && guide_means(t, t + i, n, alone)) many++;
    if (!many) { give(t); return 1; }
    u8 *f = take(size + many * m + 8); if (!f) { give(t); return 0; }
    u64 k = 0; for (u64 i = 0; i < body;) {
        if (t[i] == old[0] && starts(t + i, old) && guide_means(t, t + i, n, alone)) {
            copy(f + k, new_name_, m); k = k + m; i = i + n;
        }
        else { f[k] = t[i]; k++; i++; }
    }
    // the last line, with a fingerprint of its own
    u64 h = fingerprint(f, k); copy(f + k, (u8 *)"//#end ", 7); k = k + 7;
    for (u64 i = 0; i < 16; i++) {
        u64 c = h >> (60 - i * 4) & 15; f[k] = (u8)('0' + c);
        if (c > 9) f[k] = (u8)('a' + c - 10);
        k++;
    }
    f[k] = '\n'; k++;
    // (the first change since they came: remember what they were)
    u8 *from = (u8 *)"guides\\from"; if (!exists(from)) write_file(from, t + body + 7, 16);
    u64 went = write_file(guides_file(), f, k); give(f);
    if (went) { give(guides_were); guides_were = t; guides_were_size = size; } else give(t);
    return went;
}
// guides_back: the guides as they were before it. (The file "from" may stay: it still says what they were made from.)
u64 guides_back() { return !guides_were || write_file(guides_file(), guides_were, guides_were_size); }

// rename_tell: a report about the new name, for GitHub. An update would bring the old name back; so whoever makes the updates
// (KEEPER) reads this, and takes the new one over. Eye has no internet: the report waits, and Golem sends it at its next look, as
// any report that couldn't go out (carapace/github/report.c).
void rename_tell(u8 *old)
{
    u8 *t = take(1200); if (!t) return;
    u64 *d = def_at(chosen); u8 day[40]; day[0] = 0; add_date(day);
    add(t, (u8 *)"Golem 6 report, another name\ndate: "); add(t, day); add(t, (u8 *)"\nabout: a new name, given in Eye\n\nold: ");
    add(t, old); add(t, (u8 *)"\nnew: "); add(t, new_name_); add(t, (u8 *)"\nkind: "); add(t, kind_name(d[D_KIND]));
    add(t, (u8 *)"\nin: "); add(t, (u8 *)script_at(d[D_SCRIPT])); add(t, (u8 *)"\nplaces: ");
    add_number(t, rename_places + rename_notes, 0); add(t, (u8 *)"\n");
    told_file[0] = 0; add(told_file, (u8 *)"reports\\"); add(told_file, day); add(told_file, (u8 *)"_name.txt");
    make_folder((u8 *)"reports"); u64 went = write_file(told_file, t, length(t)); give(t); if (!went) return;
    u8 *list_ = (u8 *)"golem\\unsent.txt"; u8 *was = read_file(list_); u64 n = 0; if (was) n = file_size;
    u8 *l = take(n + 100); if (l) { copy(l, was, n); add(l, told_file); add(l, (u8 *)"\n"); write_file(list_, l, length(l)); }
    give(l); give(was);
}
