// golem/start.c: start-up, and the fallback
//
// The PC always starts EFI\BOOT\BOOTX64.EFI: the first Golem, which update never touches. Then:
//   1. If there's a golem\newest.efi, it writes a note, golem\trying, and hands over to it.
//   2. The newest one takes the note away as soon as its screen works and its raw code is in order.
//   3. So if the note is still there at the next start, the newest one never got that far. The note is then renamed
//      golem\failed, and as long as that is there the one before it is started instead (the next update takes it away).
//      If there is none before it, the first Golem goes on by itself.
// If a new one freezes, the PC's own alarm clock restarts it after a minute, so you needn't even switch it off.
// You can also choose yourself: press any key in the first second. Nothing is written about that, and no cursor blinks: between
// the PC's own picture and Lantern the screen is only black (his words, 27 Dec 2026: "No terminal at the start").

// hand_over: start another Golem from its file. It only comes back if that one couldn't start.
void hand_over(u8 *name, u8 *message)
{
    u8 *p = read_file(name);
    if (!whole(p, file_size)) { show(name); show_line((u8 *)" is damaged"); }
    else if (!start_program(p, code_at, message, 8)) { show(name); show_line((u8 *)": the PC refused it"); }
    give(p);
}

// choose: you pressed a key at the start, so ask which Golem.
u64 choose()                                               // 1 newest, 2 before, 3 first
{
    alarm_clock(0); ask(screen, 64, screen, 1, 0, 0, 0, 0);
    show((u8 *)"\nWhich Golem?   1 the newest   2 the one before   3 the first one, which never changes  ");
    while (1) { u64 k = key(); if (k >= '1' && k <= '3') { show((u8 *)"\n"); return k - '0'; } }
}

// mend_files: was the power cut in the middle of saving? Then a file NAME.was was left behind (see write_safe in golem/files.c).
// If NAME is gone, bring it back: the new text if it's there (it was checked before the old one moved), or else the old one. If
// NAME is there, only the leftover goes.
// After each one the folder is opened again, because its list has changed. (At most 50, so it always ends.) Your own folders:
// mend_own in golem/files.c.
void mend_files(u8 *folder)
{
    for (u64 i = 0; i < 50; i++) {
        u64 f = open(folder, 1, 0, 0); if (!f) return;
        u64 n = 0; u64 left = 0;
        while (!left && next_in(f)) {
            n = length(found); left = n > 4 && same(found + n - 4, (u8 *)".was") && !(get64((u64)info + 72) & 16);
        }
        close(f); if (!left) return;
        u8 was[600]; was[0] = 0; if (folder[0] != '\\') { add(was, folder); add(was, (u8 *)"\\"); } add(was, found);
        u8 name[600]; copy(name, was, length(was) + 1); name[length(name) - 4] = 0; u8 fresh[600]; fresh[0] = 0; add(fresh, name);
        add(fresh, (u8 *)".new");
        if (!exists(name) && !rename(fresh, name) && !rename(was, name)) return;
        delete(was);
    }
}

// mend_scripts: the same for a folder with scripts, and for the folders in it.
void mend_scripts(u8 *folder)
{
    mend_files(folder); u8 *names = take(8000); u64 f = open(folder, 1, 0, 0); if (!names || !f) { give(names); return; }
    u64 n = 0; while (next_in(f)) {                        // (first only the names: opening one changes "found")
        if (!(get64((u64)info + 72) & 16) || data_folder(found) || n + length(found) + 2 > 8000) continue;
        copy(names + n, found, length(found) + 1); n = n + length(found) + 1;
    }
    close(f); for (u64 i = 0; i < n; i = i + length(names + i) + 1) {
        u8 in[600]; in[0] = 0; add(in, folder); add(in, (u8 *)"\\"); add(in, names + i); mend_files(in);
    }
    give(names);
}

// efi_main: here everything begins. The firmware calls it with two things: its name for us, and its list of everything it can do.
// The steps: alarm clock on, screen, pendrive. Then: are we the first Golem? Then decide which one to start, and hand over. If
// not: put the scripts in order, take the note away, and open the command screen.
u64 efi_main(u64 handle, u64 table)
{
    // Mantle is open, and a room of it that may go to the internet has a packet (golem/open/program.c)
    if (handle == CARRY) return carry_packets(table);
    // somebody draws, and the CRT lies over the screen (drivers/screen/glass.c); or its timer rang
    if (handle == GLASS) return glass_order(table);
    if (g_timer && handle == g_timer) { glass_tick(); return 0; }
    // the timer that keeps us joined to the Wi-Fi rang (drivers/wifi/stay.c)
    if (stay_timer && handle == stay_timer) { stay_tick(); return 0; }
    // a second is over (golem/keeps/beat.c)
    if (beat_timer && handle == beat_timer) { beat(); return 0; }
    // not a start at all: Lantern or Eye is open, and wants something done (golem/open/program.c)
    if (handle == CALLED && table == ASKS_EYE) return eye_asks();
    if (handle == CALLED) return lantern_asks(table);
    // somebody asks for the next key, and our own driver has the keyboard (drivers/keys/keys.c)
    if (keys_ours && handle == keys_list) return keys_stroke(table);
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88);
    // the PC's alarm clock: if we hang while starting, it restarts in a minute
    ask(boot, 256, 60, 0x10000, 0, 0, 0, 0);
    screen_start(); ask(screen, 64, screen, 0, 0, 0, 0, 0); ears_start();
    u64 files = files_start();
    if (files) { home_begin(); lines_empty(); }            // (a pendrive of Golem's own: where are your things?)
    if (files) {
        // Were we started by the first Golem? Then it left a message: "GOLEM-1" or "GOLEM-2".
        u8 *message = (u8 *)get64(me + 56);
        if (get32(me + 48) == 8 && message && same_bytes(message, (u8 *)"GOLEM-", 6)) started_as = message[6] - '0';
        if (!started_as) {
            mend_files((u8 *)"golem"); u64 newest = exists((u8 *)"golem\\newest.efi"); u64 which = 3; if (newest) which = 1;
            if (exists((u8 *)"golem\\trying")) { delete((u8 *)"golem\\failed"); rename((u8 *)"golem\\trying", (u8 *)"failed"); }
            if (newest && exists((u8 *)"golem\\failed")) {
                show_line((u8 *)"The newest Golem didn't finish starting, so it's set aside until the next update.");
                which = 2;
            }
            if (newest) {
                for (u64 i = 0; i < 20; i++) { if (key_now()) { which = choose(); break; } pause(50); }
            }
            if (which == 1) {
                write_file((u8 *)"golem\\trying", (u8 *)"trying\n", 7); hand_over((u8 *)"golem\\newest.efi", (u8 *)"GOLEM-1");
                // (it didn't start: take the one before)
                delete((u8 *)"golem\\failed"); rename((u8 *)"golem\\trying", (u8 *)"failed"); which = 2;
            }
            if (which == 2) hand_over((u8 *)"golem\\before.efi", (u8 *)"GOLEM-2");
        }
        // Put the raw code in order first, and only then say "I'm fine": if that goes wrong, the one before comes back.
        mend_files((u8 *)"\\"); mend_scripts((u8 *)"carapace"); mend_scripts((u8 *)"drivers"); mend_scripts((u8 *)"extensions");
        mend_files((u8 *)"mine");
        for (u64 i = 0; i < PROGRAMS; i++) mend_scripts(program(i));
        make_folder((u8 *)"golem"); make_folder((u8 *)"tasks"); make_folder((u8 *)"reports"); make_folder((u8 *)"update");
        settle_code(); finish_updates();                   // (was the last update cut off between a program and its scripts?)
        if (started_as == 1) { delete((u8 *)"golem\\trying"); delete((u8 *)"golem\\failed"); }
    }
    if (files) wishes_read();                              // the numbers you changed in SETTINGS
    beat_begin();                                          // what Eye remembers gets no older than you want
    if (files) { speed_begin(); picture_begin(); }         // (the PC's alarm clock is still on)
    if (files) kept_read();                                // the Wi-Fi network you joined, if there is one
    if (files) hd_home();                                  // the headphones you paired, on a pendrive that has none yet
    if (files) stay_begin();                               // ... and staying in it, while other programs are open
    if (files) auto_begin();                               // auto is on at every start, and joins that network by itself
    if (files) clock_start();                              // the finer clock, if you once typed: clock on
    if (files) { glass_may = 1; glass_wish(); }            // the CRT, if you want it
    if (files) light_begin();                              // the brightness you kept
    if (files) touch_begin();                              // (it is on by itself; "touch off" keeps it off)
    if (files) keys_start();                               // our own keyboard driver, if you once typed: keys keep
    command_screen(files);
    return 0;
}
