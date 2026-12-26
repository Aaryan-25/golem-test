// needle/extensions/switch.c: switching extensions on and off
// (It belongs to needle/extensions/build.c, which says what all of it is about.)

// ---- Switching on and off
// choose_key: ask for a key for this key line of extension i, until it's one that nobody has. 1 = it's settled.
u64 choose_key(u64 i, u64 which)
{
    u8 b[500]; u8 w[40]; u8 why[200]; why[0] = 0;
    while (1) {
        key_of(i, which); if (!key_line_there) return 1;
        b[0] = 0; add(b, why); add(b, (u8 *)"Press the key for "); add(b, ext_called(i)); add(b, (u8 *)": "); add(b, set_means);
        add(b, (u8 *)"   (Ctrl and a letter, or F1 to F12. Delete: no key. Esc: stop)"); draw_bar(rows - 2, b, TURNED);
        u64 k = key(); if (k == ESC) return 0;
        if (k == DELETE || k == 8) k = 0; else if (!key_free(k)) { copy(why, (u8 *)"That one can't be used. ", 25); continue; }
        u64 o = key_owner(k, i, which); key_text(w, k);
        if (o != 999) {
            why[0] = 0; add(why, w); add(why, (u8 *)" belongs to "); add(why, ext_called(o)); add(why, (u8 *)". "); continue;
        }
        key_of(i, which); set_put(i, w); return 1;
    }
}

// ext_off: switch it off. If others need it, ask first.
u64 ext_off(u64 i)
{
    u8 w[40]; u8 b[300]; b[0] = 0;
    for (u64 o = 1; o < ext_count; o++) if (o != i
        && ext_is_on[o]) for (u8 *p = next_word(field(ext_heads[o], (u8 *)"needs"), w); p; p = next_word(p, w)) if (same(w,
        ext_called(i)) && length(b) < 200) {
        add(b, ext_called(o)); add(b, (u8 *)" ");
    }
    if (b[0]) {
        u8 q[400]; q[0] = 0; add(q, (u8 *)"This one is needed by: "); add(q, b); add(q, (u8 *)" Switch it off anyway")  ;
        if (!ask_yes(q, (u8 *)"")) return 0;
    }
    delete(ext_path(ext_called(i), (u8 *)".efi")); ext_is_on[i] = 0; return 1;
}

// ext_switch_on: switch it on, but first make sure that it clashes with nothing:
//   1. does it need others? Offer to switch those on too
//   2. does it want to do something instead of Needle that another one does already? Then you choose
//   3. does somebody else have its key? Then you choose another one
//   4. build it
// ask_first 0 = don't ask (Needle does it by itself): if something is in the way, it stays off.
u64 ext_switch_on(u64 i, u64 ask_first, u64 deep)
{
    u8 name[40]; u8 w[40]; copy(name, ext_called(i), NAME_WIDE);
    if (deep > 8) { say_note(name, (u8 *)" stays off: its needs go round in a circle"); return 0; }
    for (u8 *p = next_word(field(ext_heads[i], (u8 *)"needs"), w); p; p = next_word(p, w)) {
        u64 o = ext_find(w); if (o && ext_is_on[o]) continue;
        u8 q[200]; q[0] = 0; add(q, name); add(q, (u8 *)" needs "); add(q, w);
        if (!o) { add(q, (u8 *)", and that isn't there"); say_note(q, (u8 *)""); return 0; }
        add(q, (u8 *)". Switch that on too");
        if (!ask_first || !ask_yes(q, (u8 *)"") || !ext_switch_on(o, ask_first, deep + 1)) {
            say_note(name, (u8 *)" stays off"); return 0;
        }
    }
    for (u64 m = 1; m < 18; m++) if (ext_instead[i] >> m & 1) {
        u64 o = instead_owner(m, i); if (!o) continue;
        u8 q[300]; q[0] = 0; add(q, ext_called(o)); add(q, (u8 *)" already does this instead of Needle: ");
        add(q, moment_name(m)); add(q, (u8 *)". Only one can. Switch that one off, and use "); add(q, name);
        if (!ask_first || !ask_yes(q, (u8 *)"") || !ext_off(o)) { say_note(name, (u8 *)" stays off"); return 0; }
    }
    for (u64 k = 1; k < 40; k++) {
        u64 its = key_of(i, k); if (!key_line_there) break;
        if (key_owner(its, i, k) == 999) continue;
        if (!ask_first) { set_put(i, (u8 *)"none"); continue; }      // no key for now: you can give it one in Settings
        if (!choose_key(i, k)) { say_note(name, (u8 *)" stays off"); return 0; }
    }
    // The guide shows what each one is for, so its first line has to say it.
    u8 *t = ext_heads[i]; if (i && t && !says_its_job(t, name)) {
        say_note(name, (u8 *)" stays off: its first line has to say what it's for:  // name: what it does"); return 0;
    }
    // (what the compiler says goes onto a page that nobody shows: if it went wrong, "about it" says why)
    u64 hide = ask_first && !page_text; if (hide) {
        u8 b[100]; b[0] = 0; add(b, (u8 *)"building "); add(b, name); add(b, (u8 *)" ...");
        draw_bar(rows - 2, b, BRIGHT); page_begin();
    }
    u64 built = ext_build(name); if (hide) page_end();
    if (!built) { say_note(name, (u8 *)" stays off: there's a mistake in it. What, stands under: about it"); return 0; }
    ext_is_on[i] = 1; return 1;
}
