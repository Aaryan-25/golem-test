// needle/menu/does.c: Needle's menu: what its rows do
// (It goes on in needle/menu/draw.c, needle/menu/place.c.)
//
// Needle's menu: DO, EXTENSIONS, KEYS, GUIDE. Ctrl+E opens it everywhere
//
// It has the same keys as SETTINGS in Lantern: q and e go to the next tab, Tab and page down to the next page, up and down
// choose, left and right change, Delete puts back how it came, and every other letter searches on all pages of the tab.
// Which rows there are: needle/menu/groups.c. How it looks: needle/menu/board.c.

// place_fresh: something was switched, made or deleted: read all heads again. If a text is open, its extensions have to come out
// first; the editor puts them in again.
void place_fresh() { if (live_on) { live_end(); place_restart = 1; } heads_read(); }

// ---- What the rows do
// ext_page: everything about one of them, on a page of its own: made out of its first lines.
void ext_page(u64 i)
{
    u8 *b = take(20000); if (!b) return;
    u8 t[400]; u8 w[60]; add(b, (u8 *)"\n  "); add(b, ext_called(i)); add(b, (u8 *)": "); ext_says(t, i); add(b, t);
    add(b, (u8 *)"\n\n"); if (ext_is_on[i]) add(b, (u8 *)"  It's on."); else add(b, (u8 *)"  It's off.");
    u8 *failed = read_file(failed_file()); u8 *f = value_of(failed, ext_called(i));
    if (f) { line_into(t, f, 380); add(b, (u8 *)"\n\n  What failed: "); add(b, t); }
    give(failed); add(b, (u8 *)"\n\n");
    for (u8 *p = field(ext_heads[i], (u8 *)"info"); p && length(b) < 15000; p = field(p, (u8 *)"info")) {
        line_into(t, p, 300); add(b, (u8 *)"  "); add(b, t); add(b, (u8 *)"\n");
    }
    for (u64 k = 1; k < 40; k++) {
        u64 its = key_of(i, k); if (!key_line_there) break; if (k == 1) add(b, (u8 *)"\n  Keys\n"); key_text(w, its);
        add(b, (u8 *)"    "); add(b, w); for (u64 n = length(w); n < 12; n++) add(b, (u8 *)" "); add(b, set_means);
        add(b, (u8 *)"\n");
    }
    u64 any = 0;
    for (u8 *p = field(ext_heads[i], (u8 *)"setting"); p && length(b) < 17000; p = field(p, (u8 *)"setting")) if (set_read(p)) {
        if (!any) add(b, (u8 *)"\n  Settings\n"); any = 1; set_now(w, i, 0); add(b, (u8 *)"    "); add(b, set_name);
        add(b, (u8 *)" = "); add(b, w); add(b, (u8 *)"   "); add(b, set_means); add(b, (u8 *)"\n");
    }
    u8 *p = field(ext_heads[i], (u8 *)"touches"); if (p) { line_into(t, p, 200); add(b, (u8 *)"\n  It touches: "); add(b, t); }
    p = field(ext_heads[i], (u8 *)"needs"); if (p) { line_into(t, p, 200); add(b, (u8 *)"\n  It needs: "); add(b, t); }
    if (i) { add(b, (u8 *)"\n  Its script: extensions\\"); add(b, ext_called(i)); add(b, (u8 *)".c"); }
    add(b, (u8 *)"\n\n"); text_read(ext_called(i), b); give(b);
}

// check_page: try all that are on: is each built and can it be opened, and does nothing clash?
void check_page()
{
    draw_bar(rows - 2, (u8 *)"looking at all of them ...", BRIGHT); read_begin(); u64 tried = 0; u64 works_ = 0; u64 bad = 0;
    u64 was_live = live_on; u8 *was_file = live_file;      // (an open text keeps its name)
    if (!live_on) { live_file = (u8 *)""; live_begin(); }
    for (u64 i = 1; i < ext_count; i++) {
        u64 on = exists(ext_path(ext_called(i), (u8 *)".efi")); if (!on) continue;
        tried++; u64 good = 1;
        if (stays(i)) good = live_go[i] != 0; else { u8 *f = ext_get(ext_called(i)); good = f != 0; give(f); }
        if (good) works_++;
        else { show((u8 *)"  "); show(ext_called(i)); bad++; show_line((u8 *)": DOESN'T WORK. Why, stands under: about it"); }
    }
    if (!was_live) { live_end(); heads_read(); live_file = was_file; }
    u8 *b = take(8000);
    if (b) {
        u64 n = clashes(b); show((u8 *)"\n  "); show_number(tried); show((u8 *)" are on, "); show_number(works_);
        show((u8 *)" work, "); show_number(bad); show((u8 *)" don't work, "); show_number(n); show_line((u8 *)" clashes.");
        show(b);
    }
    give(b); read_show((u8 *)"CHECK");
}

// run_on_text: run a command on the open text. What it changed in there is told to the others (undo wants to know), and counts as
// "not saved yet".
void run_on_text(u8 *name, u8 *words)
{
    u8 *was = take(text_length + 1); u64 was_size = text_length; if (was) copy(was, text, was_size);
    // (no memory to compare: better one question too many)
    ext_run(name, words); if (was) live_compare(0, was, was_size, 0); else live_changed = 1;
    give(was);
}

// ext_do: an order about an extension: k says which one (the letters were once keys), h is E and its name.
void ext_do(u64 k, u8 *h)
{
    // Which extension is meant, and where its script lies.
    u8 name[60]; u8 path[300]; u8 words[200]; words[0] = 0; put_short(name, h + 1, 40); path[0] = 0;
    add(path, ext_path(name, (u8 *)".c")); u64 i = ext_find(name);
    // a: look at all of them, whether they can be built and don't get in each other's way.
    if (k == 'a') { check_page(); return; }
    // n: a new one.
    if (k == 'n') {
        if (ext_new(name)) {
            path[0] = 0; add(path, ext_path(name, (u8 *)".c")); pick_drawn = 0; edit(path, 0);
            say_note(name, (u8 *)" is there. Enter switches it on"); place_fresh();
        }
        return;
    }
    // Back to how it came with Needle.
    if (h[0] == 'G' && k == 13) {
        copy_file(given_path(name), path); place_fresh(); i = ext_find(name);
        if (i && ext_switch_on(i, 1, 0)) say_note(name, (u8 *)" is back"); place_fresh(); return;
    }
    if (h[0] != 'E' || !i) return;
    // Enter: on or off. Switching on means building it.
    if (k == 13) {
        if (ext_is_on[i]) { if (ext_off(i)) say_note(name, (u8 *)" is off"); }
        else if (ext_switch_on(i, 1, 0)) {
            if (stays(i)) say_note(name, (u8 *)" is on");
            else say_note(name, (u8 *)" is on. Type its name to use it, or choose it under DO");
        }
        place_fresh();
    }
    // i: about it, e: change its script, + and -: earlier or later than others, r: run it.
    if (k == 'i') ext_page(i);
    if ((k == 'e' || k == 'o') && open_already(path)) {
        say_note((u8 *)"that is the text you have open already: ", path);
        return;
    }
    if (k == 'e') { pick_drawn = 0; edit(path, 0); place_fresh(); }
    if (k == '+' || k == '-') { ext_order(i, k == '-'); place_fresh(); }
    if (k == 'r') {
        if (!ext_is_on[i]) { say_note((u8 *)"first switch it on, with Enter: ", name); return; }
        if (!ext_command[i] || place_text) {
            say_note(name, (u8 *)": it's under DO, while a text is open"); if (!place_text) return;
            if (!ext_command[i]) return;
        }
        ask_text((u8 *)"Words behind its name (or just Enter): ", words, 200);
        if (asked_esc) return;
        pick_drawn = 0; clear(); cursor_shown(1);
        if (place_text) run_on_text(name, words); else ext_run(name, words);
        if (go_name[0]) { u8 to[210]; put_short(to, go_name, 200); edit(to, go_line); } else wait_key();
    }
    if (k == 'o') {                                        // back to how it came with Needle. Yours goes into the folder mine
        if (!exists(given_path(name))) { say_note(name, (u8 *)" is yours: there is no other one"); return; }
        if (same_file(path, given_path(name))) { say_note(name, (u8 *)" is still as it came"); return; }
        if (!ask_yes((u8 *)"Put it back to how it came? Yours is kept in the folder mine", (u8 *)"")) return;
        u8 *t = read_file(path); pick_drawn = 0; clear();
        if (t && keep_yours(path, t, file_size)) copy_file(given_path(name), path);
        give(t); say_note(name, (u8 *)" is as it came again"); place_fresh();
    }
    if (k == 'd' || k == DELETE) {
        if (!ask_yes((u8 *)"Switch it off, and put its script into the bin: ", path)) return;
        if (ext_is_on[i] && !ext_off(i)) return;
        if (into_bin(path)) fail_put(name, 0, 0);
        place_fresh();
    }
}

// set_step: the next choice (or the one before) of the setting that was just read.
void set_step(u8 *now, u64 back)
{
    if (set_range()) {
        u64 n = number_in(now); if (back) { if (n > range_from) n--; } else { n++; if (n > range_to) n = range_from; } now[0] = 0;
        add_number(now, n, 0); return;
    }
    u8 *p = set_choices; u8 *last = set_choices; u8 *before = 0; u8 *after = 0; u64 n = length(now); u64 seen = 0;
    while (*p) {
        if (seen && !after) after = p; if (starts(p, now) && (p[n] == '|' || !p[n])) seen = 1; else if (!seen) before = p;
        last = p; while (*p && *p != '|') p++; if (*p) p++;
    }
    if (back) { p = before; if (!p) p = last; } else { p = after; if (!p) p = set_choices; }
    n = 0; while (p[n] && p[n] != '|') { now[n] = p[n]; n++; }
    now[n] = 0;
}
// set_do: a key on a row of SETTINGS: change that key or setting, or put it back as it came.
void set_do(u64 k, u8 *h)
{
    u64 i = (u64)h[1] - '0'; u64 which = (u64)h[2] - '0'; u8 now[60]; if (h[0] != 'K' && h[0] != 'S') return;
    if (h[0] == 'K') {
        key_of(i, which);
        if (k == DELETE) {                                 // back to its own key, unless another one has that by now
            u64 first = key_number(set_first); u64 o = key_owner(first, i, which); key_of(i, which);
            if (o != 999) { say_note((u8 *)"its first key belongs now to ", ext_called(o)); return; }
            set_put(i, 0);
        } else if (k == 13) choose_key(i, which); else return;
    } else {
        u8 *p = field(ext_heads[i], (u8 *)"setting"); while (p && which > 1) { p = field(p, (u8 *)"setting"); which--; }
        if (!p || !set_read(p)) return;
        set_now(now, i, 0);
        if (k == DELETE) set_put(i, 0);
        else if (k == 13 && set_range()) {
            u8 q[200]; q[0] = 0; add(q, set_name); add(q, (u8 *)", from "); add_number(q, range_from, 0); add(q, (u8 *)" to ");
            add_number(q, range_to, 0); add(q, (u8 *)": "); now[0] = 0;
            if (!ask_text(q, now, 10)) return;
            if (!set_good(now, 0)) { say_note((u8 *)"it can't be ", now); return; }
            set_put(i, now);
        } else { set_step(now, k == '-'); set_put(i, now); }
    }
    live_set(i);
}
