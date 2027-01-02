// golem/commands/run.c: one line that you typed: which command is it?
// (It belongs to golem/commands/help.c, which says what all of it is about.)

void play_task(u8 *script);  // further down: golem/open/round.c
void mantle_open(u8 *words); // the same
// run: the first word is the command, the rest is what it works on.
void run(u8 *line)
{
    while (*line == ' ') line++;
    u8 word[256]; u64 n = 0;
    while (line[n] && line[n] != ' ' && n < 255) { word[n] = lower(line[n]); n++; }      // (LIST and List are list)
    word[n] = 0; u8 *rest = line + n; while (*rest == ' ') rest++;
    if (!word[0]) return;
    if (same(word, (u8 *)"list") || same(word, (u8 *)"show") || same(word, (u8 *)"delete") || same(word, (u8 *)"folder")
        || same(word, (u8 *)"pdf")) bare_name(rest);
    // For the ears: who asked for this, and from now on it's this command that does things, not Golem as a whole.
    u8 was[16]; copy(was, ear_who, 16); if (record) ear_as((u8 *)"a task"); else ear_as((u8 *)"you");
    ear((u8 *)"asked for", word, 0); ear_as(word);
    if (same(word, (u8 *)"help")) help();
    else if (same(word, (u8 *)"list")) list(rest);
    else if (same(word, (u8 *)"show")) {
        // (no photo of that goes anywhere)
        u8 *t = read_file(rest); if (t && !record && (is_token(rest) || own_text(rest))) token_shown = 1;
        if (t) show_pages(t, file_size); else show_line((u8 *)"show: no such file");
        give(t);
    }
    else if (same(word, (u8 *)"lantern")) {
        if (record && !play) show_line((u8 *)"lantern: not from inside a task"); else { open_lantern = 1; clear(); }
    }
    // settings: Lantern opens with them. (Typed in Lantern itself it never comes here: that word stands in its menu.)
    else if (same(word, (u8 *)"settings")) {
        if (record && !play) show_line((u8 *)"settings: not from inside a task");
        else { open_settings = 1; open_lantern = 1; clear(); }
    }
    else if (same(word, (u8 *)"eye")) {
        if (record && !play) show_line((u8 *)"eye: not from inside a task");
        else { if (ears) put64(ears + EAR_PAGE, 1); open_eye = 1; clear(); }
    }
    else if (same(word, (u8 *)"health") && same(rest, (u8 *)"screen")) health_screen();
    else if (same(word, (u8 *)"health") && same(rest, (u8 *)"keys")) health_keys();
    // test again, or show what was found last time. In a task: test, and the words go into the report
    else if (same(word, (u8 *)"health") && same(rest, (u8 *)"history")) health_history();
    // health: the test runs the first time, or if you ask for it. After that Eye shows what it found.
    else if (same(word, (u8 *)"health")) {
        u64 there = exists(health_file());
        if (!there || (record && !play) || same(rest, (u8 *)"test")) { clear(); there = health_test(); }
        if (there && ears && (!record || play)) { put64(ears + EAR_PAGE, 3); open_eye = 1; clear(); }
    }
    else if (same(word, (u8 *)"spider")) {
        if (record && !play) show_line((u8 *)"spider: not from inside a task"); else { open_spider = 1; clear(); }
    }
    // copy, move, delete, folder, bin, where and date are in golem/filing/. It answers 1 if the word was one of its own.
    else if (filing(word, rest)) { }
    else if (same(word, (u8 *)"pdf")) pdf(rest);
    else if (same(word, (u8 *)"install")) install(rest);
    else if (same(word, (u8 *)"backup")) backup(rest);
    // from here on: our own drivers, each in its own script in drivers/.
    else if (same(word, (u8 *)"chip")) chips(rest);
    else if (same(word, (u8 *)"tables")) tables(rest);
    else if (same(word, (u8 *)"wifi")) wifi(rest);
    else if (same(word, (u8 *)"speed")) speed(rest);
    else if (same(word, (u8 *)"picture")) picture(rest);
    else if (same(word, (u8 *)"measure")) measure();
    else if (same(word, (u8 *)"crt")) glass_command(rest);
    else if (same(word, (u8 *)"blue")) blue(rest);
    else if (same(word, (u8 *)"disk")) disk();
    else if (same(word, (u8 *)"part")) part_command(rest);
    else if (same(word, (u8 *)"usb")) usb(rest);
    else if (same(word, (u8 *)"cam")) cam_command(rest);
    else if (same(word, (u8 *)"clock")) clock_command(rest);
    else if (same(word, (u8 *)"touch")) touch(rest);
    else if (same(word, (u8 *)"battery")) battery(rest);
    else if (same(word, (u8 *)"sound")) sound(rest);
    else if (same(word, (u8 *)"keys")) keys_command(rest);
    else if (same(word, (u8 *)"light")) light(rest);
    else if (same(word, (u8 *)"sleep")) sleep(rest);
    else if (same(word, (u8 *)"mantle")) mantle_open(rest);
    else if (same(word, (u8 *)"play")) play_task(rest);
    // and what goes out to GitHub: carapace/.
    else if (same(word, (u8 *)"info")) info_pc();
    else if (same(word, (u8 *)"report")) report(rest);
    else if (same(word, (u8 *)"token")) token_command(rest);
    else if (same(word, (u8 *)"task")) task();
    else if (same(word, (u8 *)"update")) update();
    else if (same(word, (u8 *)"net")) net(rest);
    else if (same(word, (u8 *)"traffic")) traffic();
    else if (same(word, (u8 *)"check")) check();
    else if (same(word, (u8 *)"photo")) report((u8 *)"");
    else if (same(word, (u8 *)"log")) show_log(1000);
    else if (same(word, (u8 *)"auto")) { if (record) show_line((u8 *)"auto: not from inside a task"); else auto_(rest); }
    else if (same(word, (u8 *)"clear")) { clear(); if (!page_text) token_shown = 0; }
    else if (same(word, (u8 *)"restart")) stop(0);
    else if (same(word, (u8 *)"off")) stop(2);
    // these two only exist while Needle is open. You only get here from Golem's own small command line.
    else if (same(word, (u8 *)"edit") || same(word, (u8 *)"build")) {
        show(word); show_line((u8 *)": that is a part of Needle, and Needle isn't open now");
    }
    else { show(word); show_line((u8 *)"? Type help."); }
    ear_as(was);
}
