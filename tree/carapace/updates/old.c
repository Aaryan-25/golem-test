// carapace/updates/old.c: scripts of an older Golem that the newest one doesn't have any more: away with them
//
// An update puts every new script there, but it never takes one away. When scripts get other names (as on 25 Dec 2026, when they
// were sorted into subfolders), the old ones would lie beside the new ones for ever. So the newest Golem looks once, at its first
// start:
//   - which scripts did the programs before these ones have (before.efi knows), that no program has now?
//   - one that lies there exactly as it came goes into the bin, into the folder old-scripts
//   - one that YOU changed goes into the folder mine, and you're told
// A script that never came with Golem isn't on any of these lists, so it's never touched.

// old_names: all scripts the six programs have now, one on each line, with a line end before the first. 0 = one of them can't be
// read. (Then nothing may be done: it would look as if its scripts were old.)
u8 *old_names()
{
    u8 *all = take(100000); if (!all) return 0;
    u64 n = 1; all[0] = '\n';
    for (u64 i = 0; i < PROGRAMS; i++) {
        u8 *now = installed(program(i)); u64 good = whole(now, file_size); u8 *p = now + code_at; u8 *end = p + code_size;
        while (good && p < end) {                          // (a mark always stands at the beginning of a line)
            if (starts(p, script_mark())) {
                p = p + 10;
                while (*p != '\n' && n < 99990) {
                    all[n] = *p; n++; p++;
                }
                all[n] = '\n'; n++;
            }
            while (p < end && *p != '\n') p++;
            p++;
        }
        give(now); if (!good || n >= 99900) { give(all); return 0; }
    }
    all[n] = 0; return all;
}
// old_has: does this name stand on that list?
u64 old_has(u8 *all, u8 *name)
{
    u64 n = length(name);
    for (u64 i = 0; all[i]; i++) if (all[i] == '\n' && starts(all + i + 1, name) && all[i + 1 + n] == '\n') return 1;
    return 0;
}
u8 *old_file[6]; u64 old_at[6]; u64 old_long[6];           // the programs before these ones, and where their scripts are
// old_came: did this script come exactly like this with one of the programs before?
u64 old_came(u8 *name, u8 *t, u64 n)
{
    for (u64 i = 0; i < PROGRAMS; i++) if (old_file[i]) {
        u8 *p = old_file[i] + old_at[i]; u8 *end = p + old_long[i];
        while (p && p < end) {
            p = next_script(p, end); u64 it = p && same(script_name, name) && script_size == n && same_bytes(script_text, t, n);
            give(script_text); if (it) return 1;
        }
    }
    return 0;
}
// old_into_bin: this script into bin\old-scripts, with its folder. It's only taken away when the copy is there.
u64 old_into_bin(u8 *name, u8 *t, u64 n)
{
    u8 to[300]; to[0] = 0; make_folder((u8 *)"bin"); make_folder((u8 *)"bin\\old-scripts"); add(to, (u8 *)"bin\\old-scripts\\");
    u64 k = length(to); add(to, name);
    while (to[k]) { if (to[k] == '/') { to[k] = 0; make_folder(to); to[k] = '\\'; } k++; }
    return write_file(to, t, n) && delete(name);
}
u64 old_kept;                                              // how many of them had changes of yours
// old_away: all of it, once for each new Golem. The note golem\tidied says for which one it was done.
void old_away()
{
    u8 v[24]; v[0] = 0; add_number(v, VERSION, 0); u8 *note = read_file((u8 *)"golem\\tidied");
    u64 done = note && same(note, v); give(note);
    if (done || started_as != 1) return;                   // (the one before, or the first one, leaves everything as it is)
    for (u64 i = 0; i < PROGRAMS; i++) if (exists(in_folder(program(i), (u8 *)"halfway"))) return;
    u8 *all = old_names(); if (!all) return;
    // read the programs before these ones
    for (u64 i = 0; i < PROGRAMS; i++) {
        old_file[i] = read_file(in_folder(program(i), (u8 *)"before.efi"));
        // (after the very first update there's none yet: then the one before is the first Golem)
        if (!old_file[i] && i == GOLEM) old_file[i] = read_file((u8 *)"EFI\\BOOT\\BOOTX64.EFI");
        if (whole(old_file[i], file_size)) {
            old_at[i] = code_at; old_long[i] = code_size;
        } else { give(old_file[i]); old_file[i] = 0; }
    }
    u64 gone = 0; u64 kept = 0; u64 good = 1; u8 name[200]; ear_hush++;
    for (u64 i = 0; i < PROGRAMS; i++) if (old_file[i]) {
        u8 *p = old_file[i] + old_at[i]; u8 *end = p + old_long[i];
        while (p && p < end) {
            p = next_script(p, end); give(script_text); if (!p) break;
            copy(name, script_name, 200); if (old_has(all, name)) continue;
            u8 *t = read_file(name); u64 n = file_size; if (!t) continue;
            if (!gone && !kept) show_line((u8 *)"Golem's scripts lie in other folders now. Putting the old ones into the bin, once ...");
            if (old_came(name, t, n)) { if (old_into_bin(name, t, n)) gone++; else good = 0; }
            else if (keep_yours(name, t, n) && delete(name)) kept++;
            else good = 0;
            give(t);
        }
    }
    ear_hush--; for (u64 i = 0; i < PROGRAMS; i++) { give(old_file[i]); old_file[i] = 0; }
    give(all); if (good) write_file((u8 *)"golem\\tidied", v, length(v));
    if (!gone && !kept) return;
    u8 w[100]; w[0] = 0; add_number(w, gone, 0); add(w, (u8 *)" into bin\\old-scripts, "); add_number(w, kept, 0);
    add(w, (u8 *)" of yours into mine"); write_log((u8 *)"old scripts: ", w);
    if (kept) old_kept = kept;
}
// old_tell: some of the old scripts had changes of yours: say it on the first page of Lantern.
void old_tell()
{
    if (!old_kept) return;
    show((u8 *)"Golem's scripts have other names now. You had changed "); show_number(old_kept);
    show_line((u8 *)" of the old ones: they're in the folder mine, nothing of them is lost. To have your changes again, write them into the new scripts.");
    old_kept = 0;
}
