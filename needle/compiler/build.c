// needle/compiler/build.c: the command build
// (It belongs to needle/compiler/words.c, which says what all of it is about.)

// ---- build
// make_program: packed scripts in, one file with everything in it out, like the ones from GitHub: the program, its scripts, and
// the fingerprint. Its size is in made_size. 0 = there's a mistake, and it was shown.
u64 made_size;
u64 mistake_row;                                           // the line in that script (its name is in script_name)
u8 *make_program(u8 *t, u64 n)
{
    u8 *p = compile(t, n);
    if (!p) {                                              // the compiler counts lines in the packed text: which script is that?
        u64 line = find_line(t, n, mistake_line); mistake_row = line;
        show((u8 *)"\n"); show(script_name); show((u8 *)", line "); show_number(line); show((u8 *)", at \""); show(mistake_word);
        show((u8 *)"\": "); show_line(mistake);
        show((u8 *)"Nothing changed. To go there: edit "); show(script_name); show((u8 *)" "); show_number(line);
        show((u8 *)"\n"); return 0;
    }
    u64 all = program_size + n + 32; u8 *f = take(all); made_size = all; if (!f) show_line((u8 *)"build: not enough memory");
    else {
        copy(f, p, program_size); copy(f + program_size, t, n); u8 *e = f + all - 32; copy(e, (u8 *)"GOLEMEND", 8);
        put64((u64)e + 8, program_size); put64((u64)e + 16, n); put64((u64)e + 24, fingerprint(f, all - 8));
        show_number(program_size); show_line((u8 *)" bytes.");
    }
    give(p); return f;
}

// must_say: tell what's missing, and how to write it.
void must_say(u8 *name)
{
    show((u8 *)"build: "); show(name);
    show_line((u8 *)" doesn't say what it's for. Write it into its first line, and the guide will show it:");
    show((u8 *)"  // "); show(name); show_line((u8 *)": what it does");
}
// all_say: does each of these packed scripts say in its first line what it's for? The guide shows that line, so nothing runs here
// that nobody can look up (his words, 25 Dec 2026). If one doesn't, its name is shown.
u64 all_say(u8 *t, u64 n)
{
    u8 *p = t; u8 *end = t + n; while (p && p < end) {
        p = next_script(p, end); if (!p) return 1;         // (a name that isn't one of ours: the compiler will say it)
        u64 good = says_its_job(script_text, script_name); give(script_text);
        if (!good) { must_say(script_name); return 0; }
    }
    return 1;
}
// build_one: the scripts of this program on the pendrive become the newest one. The one you have stays, as the one before.
u64 build_one(u8 *who)
{
    u8 *t = pack_scripts(list_of(who)); u64 n = packed_size;
    if (!t) { show((u8 *)"build: this script can't be read: "); show_line(script_missing); return 0; }
    if (!all_say(t, n)) { give(t); return 0; }
    show((u8 *)"Building "); show(who); show((u8 *)" from its scripts ... ");
    u8 *f = make_program(t, n); u64 in = 0;
    if (f) { in = put_in(who, f, made_size); if (in) write_file(in_folder(who, (u8 *)"built"), (u8 *)"built here\n", 11); }
    give(f); give(t); return in;
}

// build: what you type. Alone, it builds what you changed; "build needle" (or golem, or lantern) builds that one in any case.
// A script that several use (golem/screen.c) counts for all of them. 1 = there's a new Needle or Lantern.
u64 build(u8 *what)
{
    u64 some = 0; u64 opened = 0; u64 known = 0;
    for (u64 i = 0; i < PROGRAMS; i++) {
        u8 *who = program(i); if (*what && !same(what, who)) continue;
        known = 1; if (!*what && !changed(who, 1)) continue;
        some = 1; if (!build_one(who)) return opened;      // a mistake: stop here, it was shown
        if (i == GOLEM) show_line((u8 *)"build: done. Type restart to use the new Golem. If it doesn't start, the one you have now comes back by itself.");
        else {
            opened = 1; show((u8 *)"build: done. This is the new "); show(who);
            show_line((u8 *)". If it doesn't open, the one before comes back by itself.");
        }
    }
    if (!known) show_line((u8 *)"build   or   build golem   or   build needle   or   build lantern   or   build eye   or   build spider   or   build mantle");
    else if (!some) show_line((u8 *)"build: you changed nothing. To build one anyway: build golem, build needle, build lantern, build eye, build spider, or build mantle");
    return opened;
}
