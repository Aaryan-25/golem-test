// needle/files/hangs.c: what hangs on this file? Asked before it is deleted, moved or gets another name
// It uses Eye's map of the code (eye/code/words.c). That lies in memory that stays, so it's only read anew when a script has changed.

// map_ready: is the map there, and is it up to date? 0 = there isn't enough memory for it.
u64 map_ready()
{
    if (!room_start()) return 0;
    if (!script_count || ears_changed(code_number, 1)) {
        draw_bar(rows - 2, (u8 *)"looking what hangs on it ...", BRIGHT); read_code(); code_number = get64(ears + EAR_HEARD);
        if (get64(ears + EAR_STATE)) put64(ears + EAR_STATE + 32, NONE); room_keep();
    }
    return 1;
}
// is_it: is this name the file, or something in the folder? Big and small letters, and / and \, are the same.
u64 is_it(u8 *t, u8 *path)
{
    while (*path && (lower(*t) == lower(*path) || (*t == '/' && *path == '\\'))) { t++; path++; }
    return !*path && (!*t || *t == '/' || *t == '\\');
}

u64 hang_count;
u8 *hang_to; enum { HANG_ROOM = 4000 };  // if this isn't 0, the rows go here, one on each line (needle/files/panes.c)
// hang_row: one row of the list "what hangs on this file".
void hang_row(u8 *what, u8 *it, u8 *how)
{
    u8 t[400]; t[0] = 0; add(t, what); add(t, it); add(t, how); hang_count++;
    if (!hang_to) { pick_add(t, (u8 *)""); return; }
    if (length(hang_to) + length(t) + 2 < HANG_ROOM) { add(hang_to, t); add(hang_to, (u8 *)"\n"); }
}
// hangs: fill the list on the screen with everything that hangs on it.
void hangs(u8 *path)
{
    hang_count = 0; if (!hang_to) pick_begin(); u64 *who = (u64 *)take(8000); if (!who) return;
    for (u64 s = 0; s < script_count; s++) {
        u8 *name = (u8 *)script_at(s); if (!is_it(name, path) || get64(script_at(s) + S_COPY)) continue;
        for (u64 i = 0; i < LISTS; i++) if (get64(script_at(s) + S_IN) >> i & 1) {
            u8 b[60]; b[0] = 0; add(b, list_of(list_name(i)));
            if (same(b, name)) hang_row(name, (u8 *)"",
                (u8 *)" is the list of a program's scripts: without it, it can't be built");
            else hang_row(list_name(i), (u8 *)" can't be built without it: it's in the list ", b);
        }
        u64 n = strings_of(get64(script_at(s) + S_DEF), 0, who, 1000);
        for (u64 i = 0; i < n; i++) {
            u64 *d = def_at(who[i]); u8 *other = (u8 *)script_at(d[D_SCRIPT]);
            if (is_it(other, path) || is_list(d[D_SCRIPT])) continue; hang_row(other, (u8 *)" uses ", name);
        }
    }
    for (u64 i = 0; i < def_count; i++) {                  // files that the code names, like golem\log.txt
        u64 *d = def_at(i); if (d[D_KIND] != K_FILE) continue; u8 b[100]; def_name(b, i); if (!is_it(b, path)) continue;
        for (u64 k = 0; k < tie_count; k++) if (ties[k * 3 + 1] == i) {
            u64 *u = def_at(ties[k * 3]); u8 f[200]; f[0] = 0; def_name(f, ties[k * 3]); add(f, (u8 *)"() in ");
            add(f, (u8 *)script_at(u[D_SCRIPT])); hang_row(f, (u8 *)" reads or writes ", b);
        }
    }
    give((u8 *)who);
}
// may_go: show what hangs on it, and ask. "what" is what you want to do. 1 = go on.   Nothing hangs on it: then "quick" says if
// it is asked at all.
u64 may_go(u8 *what, u8 *path, u64 quick)
{
    u8 b[700]; if (!map_ready()) return ask_yes(what, path);
    // (if the map isn't whole, never say that nothing hangs on it, and always ask)
    hangs(path); b[0] = 0; add(b, what); add(b, path);
    if (!hang_count && code_missing) return ask_yes(b, (u8 *)"  (I couldn't read everything, so I don't know what hangs on it)");
    if (!hang_count) { if (quick) return 1; add(b, (u8 *)"  (nothing in the code hangs on it)"); return ask_yes(b, (u8 *)""); }
    u8 t[800]; t[0] = 0; add(t, (u8 *)" "); add(t, b); add(t, (u8 *)"?   "); add_number(t, hang_count, 0);
    if (hang_count == 1) add(t, (u8 *)" thing hangs on it:"); else add(t, (u8 *)" things hang on it:");
    if (code_missing) add(t, (u8 *)" (maybe more: I couldn't read everything)");
    pick_at = 0; pick_top = 0; pick_drawn = 0;
    u64 k = pick(t, (u8 *)" y: do it anyway   up, down: look at them   any other key: no");
    pick_drawn = 0; return lower(k) == 'y';                // (whoever asked draws its own page anew)
}
