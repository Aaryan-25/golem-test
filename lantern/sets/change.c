// lantern/sets/change.c: changing a setting; and the rows of the page WI-FI
// (It belongs to lantern/sets/file.c, which says what all of it is about.)

// ---- The settings that lie somewhere else
// room_of: the room that a row is about: its name, and the number of the right.
u8 room_name[60];
u64 room_of(u64 i) { u8 t[260]; set_piece(t, i, 6); copy(room_name, t + 2, 50); room_name[50] = 0; return t[0] - '0'; }
// set_look: how is this one now? For the kinds that lie in a file of their own, and for rooms. Asked when a page opens, and after
// each change there.
void set_look(u64 i)
{
    u8 t[260]; u64 k = set_kind(i); set_piece(t, i, 6);
    if (k == 'f') set_is[i] = exists(t);
    if (k == 'h') set_is[i] = !exists(t);
    if (k == 'n') {
        u8 *f = read_file(t); set_is[i] = set_came(i);
        if (f) { u64 v = set_read(i, f); if (v != SET_NOT) set_is[i] = v; }
        give(f);
    }
    if (k == 'r') {
        u64 r = room_of(i); if (!may_read(room_name)) return;
        if (r == RIGHT_SIZE) { u64 n = 0; for (u64 g = 2; g < next_is(MA_GB); g = g * 2) n++; set_is[i] = n; }
        else if (r != RIGHT_MEMORY) set_is[i] = right_is(r);
        else { u64 n = 0; for (u64 m = 64; m < right_memory(); m = m * 2) n++; set_is[i] = n; }
    }
}
// set_step: left, right, or back as it came (up 2): which value comes next? Words go round, numbers stop at their ends.
u64 set_step(u64 i, u64 up)
{
    if (up == 2) return set_came(i);
    u64 v = set_is[i]; if (set_numbers(i)) {
        if (up) { v = v / num_step * num_step + num_step; if (v > num_most) v = num_most; return v; }
        if (v < num_least + num_step) return num_least;
        return (v - 1) / num_step * num_step;
    }
    u8 t[260]; u8 a[24]; set_piece(t, i, 3); u64 many = 0; while (opt_word(a, t, many)) many++;
    if (!many) return 0;
    if (up) return (v + 1) % many;
    return (v + many - 1) % many;
}
// set_change: change row i. The answer: 0 = done, 1 = done, and the sand has to be made anew (another number of grains), 2 =
// Golem has to do it: its order is in set_order.
u8 set_order[260];
u64 set_change(u64 i, u64 up)
{
    u64 kind = set_kind(i); u64 v = set_step(i, up); if (v == set_is[i] || !set_wears(i)) return 0;
    u8 t[260]; u8 key_[260]; set_piece(key_, i, 1); set_piece(t, i, 6); set_piece(set_order, i, 7);
    if (kind == 'l' || kind == 'g') {
        u64 was = grains;
        // (your own picture is skipped as long as there is none)
        if (same(key_, (u8 *)"picture") && v == 2 && !exists((u8 *)"lantern\\picture.bmp")) { if (up) v = 3; else v = 1; }
        set_is[i] = v;
        if (kind == 'g') { golem_changed = 1; if (!set_order[0]) return 0; look_keep(); return 2; }
        look_changed = 1; look_use(); return grains != was;
    }
    // One of the menu's own orders (with a sign in front): Lantern does it.
    if (set_order[0] == '?' || set_order[0] == '@' || set_order[0] == '!') return 2;
    if (kind == 'f' || kind == 'h') {
        if (set_order[0]) { if (v) add(set_order, (u8 *)" on"); else add(set_order, (u8 *)" off"); return 2; }
        if (v == (kind == 'f')) write_file(t, (u8 *)"yes\n", 4); else delete(t);
    }
    if (kind == 'n') {
        // (the lamp: the first time Golem has to ask whether you can still see something)
        if (set_order[0] && !exists((u8 *)"golem\\light-works")) { copy(set_order, (u8 *)"?light ", 8); return 2; }
        if (set_order[0]) { add(set_order, (u8 *)" "); add_number(set_order, v, 0); return 2; }
        u8 n[24]; n[0] = 0; add_number(n, v, 0); write_file(t, n, length(n));
    }
    if (kind == 'r') {
        u64 r = room_of(i); u8 how[24]; how[0] = 0; u8 *what = (u8 *)"memory";
        if (r == RIGHT_MEMORY) add_number(how, 64 << v, 0);
        else if (r == RIGHT_SIZE) { what = right_name(r); add_number(how, 2 << v, 0); }
        else {
            what = right_name(r);
            if (v > 1) add(how, (u8 *)"full"); else if (v) add(how, (u8 *)"yes");
            else add(how, (u8 *)"no");
        }
        if (!may_set(room_name, what, how)) rooms_sorry((u8 *)"It couldn't be written: is the pendrive full, or was the file made by an odd editor?");
        rooms_menu();
    }
    set_look(i); return 0;
}

// ---- The page WI-FI (lantern/pages/air.c), and what is only to read
// set_row gets line i of page p: its name, its value, what it's for, and what Enter does. Only the pages WI-FI (p = 3),
// BLUETOOTH (4) and the one with the saves (5) are made this way, because its lines come and go.
u8 set_name[100]; u8 set_value[200]; u8 *set_says; u8 *set_does;
// row_put: fill in the line that is asked for: name, value, explanation, and what Enter does.
void row_put(u8 *name, u8 *value, u8 *says, u8 *does)
{
    put_text(set_name, name, 90); put_text(set_value, value, 190); set_says = says; set_does = does;
}
// the version of each program, 24 letters for each: read once, because reading six whole programs takes a while
u8 versions[160]; u64 versions_read;
// version_row: the version of program i.
void version_row(u64 i)
{
    if (!versions_read) {
        versions_read = 1;
        for (u64 k = 0; k < PROGRAMS; k++) {
            u8 *q = installed(program(k)); version_of(versions + k * 24, q, file_size); give(q);
        }
    }
    add(set_value, (u8 *)"version "); add(set_value, versions + i * 24);
}
// set_about: what stands in a row that is only to read. "i": which one (the piece WHERE in the list).
void set_about(u64 i)
{
    u8 *t = set_value; t[0] = 0; if (i < PROGRAMS) version_row(i);
    if (i == 6) {
        u64 maker = get64(system_table + 24); u64 n = 0;
        while (n < 40 && get16(maker + n * 2)) {
            t[n] = (u8)get16(maker + n * 2); n++;
        }
        t[n] = 0;
    }
    if (i == 7) {
        add_number(t, screen_wide, 0); add(t, (u8 *)" by "); add_number(t, screen_high, 0); add(t, (u8 *)" pixels");
    }
    if (i == 8) {
        u8 *s = read_file((u8 *)"lantern\\speed.txt"); if (s && length(s) > 14) put_text(t, s + 14, 60);
        for (u64 k = 0; t[k]; k++) if (t[k] == '\n' || t[k] == '(') t[k] = 0;
        give(s);
    }
    if (i == 9) add_date(t);
    if (i == 20) add(t, (u8 *)"off, and locked");
}
u64 air_row(u64 i); u64 blue_row(u64 i); u64 saves_row(u64 i);      // further down: lantern/pages/air.c, blue.c and saves.c
// set_row: row i of a page that has its rows from somewhere else: the pages WI-FI (3), BLUETOOTH (4) and SAVED WITH F5 (5).
u64 set_row(u64 p, u64 i)
{
    if (p == 3) return air_row(i);
    if (p == 4) return blue_row(i);
    if (p == 5) return saves_row(i);
    return 0;
}
// set_count: how many lines that page has.
u64 set_count(u64 p) { u64 n = 0; while (set_row(p, n)) n++; return n; }
