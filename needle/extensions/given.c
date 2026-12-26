// needle/extensions/given.c: the extensions that Needle brings along, and making a new one
// (It belongs to needle/extensions/build.c, which says what all of it is about.)

// ---- The ones Needle brings along
// They come with Needle, in needle\own\. A copy of each as it came is kept in extensions\given\, to see whether you changed
// yours.
u8 two_paths[1200]; u64 two_turn;
// path3: a name out of three pieces.
u8 *path3(u8 *a, u8 *name)
{
    two_turn = (two_turn + 1) % 4; u8 *t = two_paths + two_turn * 300; t[0] = 0; add(t, a); add(t, name); add(t, (u8 *)".c");
    return t;
}
// own_path: where the scripts of the extensions lie that came with Needle.
u8 *own_path(u8 *name) { return path3((u8 *)"needle\\own\\", name); }
// given_path: where the script lies as it was given to you, so that a change of yours can be noticed.
u8 *given_path(u8 *name) { return path3((u8 *)"extensions\\given\\", name); }
// copy_file: copy a file. 1 = done.
u64 copy_file(u8 *from, u8 *to)
{
    u8 *t = read_file(from); u64 went = 0; if (t) went = write_file(to, t, file_size); give(t); return went;
}
// same_file: are two files the same, letter for letter?
u64 same_file(u8 *a, u8 *b)
{
    u8 *x = read_file(a); u64 n = file_size; u8 *y = read_file(b); u64 is = x && y && n == file_size && same_bytes(x, y, n);
    give(x); give(y); return is;
}

// needs_met: is everything it needs on?
u64 needs_met(u64 i)
{
    u8 w[40];
    for (u8 *p = next_word(field(ext_heads[i], (u8 *)"needs"), w); p; p = next_word(p, w)) {
        u64 o = ext_find(w); if (!o || !ext_is_on[o]) return 0;
    }
    return 1;
}

// own_look: once after each update: a new one is put in and switched on; a changed one replaces yours if you left it as it was.
void own_look()
{
    u8 now[24]; now[0] = 0; add_number(now, VERSION, 0); u8 *had = read_file((u8 *)"extensions\\given\\version");
    u64 done = had && same(had, now); give(had); if (done) return;
    u64 folder = open((u8 *)"needle\\own", 1, 0, 0); if (!folder) return;
    make_folder((u8 *)"extensions"); make_folder((u8 *)"extensions\\given"); u8 names_[2400]; u64 count = 0; u64 fresh = 0;
    while (next_in(folder) && count < 60) {
        u64 n = length(found);
        if (n > 2 && n < 34 && ends(found, (u8 *)".c")) {
            found[n - 2] = 0; if (ext_name(found)) { copy(names_ + count * 40, found, n - 1); count++; }
        }
    }
    close(folder);
    for (u64 i = 0; i < count; i++) {
        u8 *name = names_ + i * 40; u64 yours = exists(ext_path(name, (u8 *)".c")); u64 had_it = exists(given_path(name));
        if (had_it && same_file(own_path(name), given_path(name))) continue;
        if (!had_it && !yours) { if (copy_file(own_path(name), ext_path(name, (u8 *)".c"))) fresh = fresh | (u64)1 << i; }
        else if (yours && had_it && same_file(ext_path(name, (u8 *)".c"), given_path(name))) copy_file(own_path(name),
            ext_path(name, (u8 *)".c"));
        else if (yours) {
            show((u8 *)"A newer "); show(name); show_line((u8 *)" came along, but you changed yours, so yours stays.");
        }
        copy_file(own_path(name), given_path(name));
    }
    heads_read();
    // One may need another that is new too, so go through them a few times.
    for (u64 round = 0; round < 3; round++) for (u64 i = 0; i < count; i++) if (fresh >> i & 1) {
        u64 k = ext_find(names_ + i * 40);
        if (k && !ext_is_on[k] && (round == 2 || needs_met(k))) {
            show((u8 *)"New extension "); show(ext_called(k)); show((u8 *)": ");
            if (!ext_switch_on(k, 0, 0)) show_line((u8 *)"it stays off for now");
        }
    }
    pick_note[0] = 0; write_file((u8 *)"extensions\\given\\version", now, length(now));
}

// ---- Making one
// ext_new: a new script. It starts as a small one that works, with notes on what you can use, for you to change.
u64 ext_new(u8 *name)
{
    name[0] = 0; if (!ask_text((u8 *)"Name of the new extension: ", name, 30)) return 0;
    if (!ext_name(name)) {
        say_note((u8 *)"only letters, digits and _ , and not a command that is there already: ", name); return 0;
    }
    if (exists(ext_path(name, (u8 *)".c"))) { say_note((u8 *)"there is one already: ", name); return 0; }
    // What to start with: one of two small ones, or a copy of one that is there.
    u8 *rows_ = take(16000); if (!rows_) return 0;
    add(rows_, (u8 *)"a command: runs when you ask for it\none that is there all the time while a text is open\n");
    for (u64 i = 1; i < ext_count; i++) {
        u8 says[200]; ext_says(says, i); add(rows_, (u8 *)"a copy of "); add(rows_, ext_called(i)); add(rows_, (u8 *)": ");
        add(rows_, says); add(rows_, (u8 *)"\n");
    }
    u64 kind = list_ask((u8 *)" What should it start as?", rows_); give(rows_); if (!kind) return 0;
    if (kind > 2) {                                        // a copy: only its name on the first line is another one
        u8 *from = read_file(ext_path(ext_called(kind - 2), (u8 *)".c")); u64 m = file_size; u8 *c = take(m + 300);
        if (!from || !c) { give(from); give(c); return 0; }
        u8 says[200]; ext_says(says, kind - 2); add(c, (u8 *)"// "); add(c, name); add(c, (u8 *)": "); add(c, says); u64 k = 0;
        while (from[k] && from[k] != '\n') k++;
        add(c, from + k); u64 good = write_file(ext_path(name, (u8 *)".c"), c, length(c)); give(from); give(c); return good;
    }
    kind = kind == 2;
    u8 *t = take(8000); if (!t) return 0;
    add(t, (u8 *)"// "); add(t, name); add(t, (u8 *)": ");
    if (kind) add(t, (u8 *)"shows how many letters the text has\n// touches: bar\n// key: shout = none  Put a line of stars into the text\n// setting: word = letters [letters|signs]  Which word stands behind the number\n// info: This is yours to change. These first lines are what the menu, Settings and Info show.\n//\n// Needle calls \"touch\" at every moment that \"touches\" names: open key line bar save leave change tick. \"text\" there means: it may change\n// the text. Behind a moment can stand before, after or instead. All moments, and all you can use: needle/extend.c\n\nvoid touch(u64 when, u64 what)\n{\n    if (when == WHEN_BAR) {\n        u8 t[80]; t[0] = 0; add_number(t, text_length, 0); add(t, (u8 *)\" \"); add(t, setting((u8 *)\"word\")); bar(t);\n    }\n    if (when == WHEN_ACTION && what == 1) put_in_text((u8 *)\"****\\n\");      // its first key. It needs \"text\" behind touches: add it\n}\n");
    else {
        add(t, (u8 *)"counts lines, words and letters\n// info: In the editor it counts the open text. Otherwise a file, like: ");
        add(t, name);
        add(t, (u8 *)" golem.c\n//\n// This is an extension, and it's yours to change. The first line above is what the menu shows. Needle runs the function\n// \"extension\", and \"words\" is what you typed behind its name. After you change it, just run it: it's built again by itself.\n//\n// WHAT YOU CAN USE (more in golem/tools.c, golem/screen.c, golem/files.c and needle/extend.c):\n//   show(\"...\")  show_line(\"...\")  show_number(n)      write on the screen       key()                 wait for a key\n//   read_file(name), its size is in file_size          write_file(name, t, n)    give(t)               hand memory back\n//   editing: is a text open in the editor?             text, text_length, at     the open text, how long, and the cursor\n//   put_in_text(\"...\")                                 type something into the open text\n// A text between quotes needs (u8 *) in front.\n\nvoid extension(u8 *words)\n{\n    u8 *t = text; u64 n = text_length;                     // the open text, if there is one\n    if (!editing) {\n        t = read_file(words); n = file_size;\n        if (!t) { show_line((u8 *)\"Which file? Type its name behind mine.\"); return; }\n    }\n    u64 lines = 0; u64 count = 0; u64 inside = 0;          // inside: are we in the middle of a word?\n    for (u64 i = 0; i < n; i++) {\n        if (t[i] == '\\n') lines++;\n        if (t[i] <= ' ') inside = 0; else { if (!inside) count++; inside = 1; }\n    }\n    show_number(lines); show((u8 *)\" lines, \"); show_number(count); show((u8 *)\" words, \"); show_number(n); show_line((u8 *)\" letters\");\n    if (!editing) give(t);\n}\n");
    }
    make_folder((u8 *)"extensions"); u64 went = write_file(ext_path(name, (u8 *)".c"), t, length(t)); give(t);
    if (!went) say_note((u8 *)"COULDN'T write to the pendrive", (u8 *)""); return went;
}

// ext_order: give this one its turn earlier (up) or later, and keep the order in settings.txt.
void ext_order(u64 i, u64 up)
{
    u64 o = i + 1; if (up) o = i - 1;
    if (o < 1 || o >= ext_count) return;
    u8 *t = take(4000); if (!t) return;
    for (u64 k = 1; k < ext_count; k++) {
        u64 it = k; if (k == i) it = o; if (k == o) it = i; add(t, ext_called(it)); add(t, (u8 *)" ");
    }
    copy(set_name, (u8 *)"order", 6);
    if (length(t) < 499) set_put(0, t); else say_note((u8 *)"too many extensions to keep an order", (u8 *)"");
    give(t);
}
