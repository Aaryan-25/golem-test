// mantle/start.c: the start of Mantle
//
// Golem opens Mantle with a line on the desk: the words you typed behind "mantle". What Mantle has to say, it writes on a page
// (golem/screen.c), and leaves that on the desk when it closes. Golem shows it where it belongs: on the screen, on Lantern's
// page, or in a task's report. Only a room draws on the screen itself.
//   mantle              the tests: can this PC make rooms, and do the walls hold?      mantle check   only look
//   mantle room         the room that waits, or a new one      mantle room new, load (the newest save), throw
//   mantle room test    makes one, types in it, saves, goes back to the save, and throws it away; no keys needed. (It isn't shown.)
//   mantle linux        the same with a small Linux in it                              mantle linux test  the same test, with Linux
//   mantle disk         which disks are there?      mantle disk NAME   a room that starts from this disk, with Golem as its BIOS ("linux": Mantle makes that one)
//   mantle disk new NAME 20      an empty disk of 20 GB (1 to 64)      mantle room forget   like throw, but a disk that stays doesn't get what the room wrote either
//   mantle disk test NAME 20     the same without a screen: 20 seconds, then what stands on its screen
//   mantle saves        the saves: name, date, size, and what ran in each      mantle save load NAME, copy NAME NEW, rename NAME NEW, throw NAME
//   mantle shared       the shared folders      mantle shared new NAME 16   an empty one of 16 MB
//   mantle disk NAME memory 256     the same with 256 MB of memory for the room (16 to 2048; otherwise 64). Bigger systems need that
//   mantle golem        a room with Golem itself in it, started by a UEFI (mantle/making/uefi.c)      mantle golem test 60   the same without a screen
//   mantle uefi NAME    like disk NAME, but with a UEFI instead of a BIOS: for new Windows and new Linux
//   mantle net NAME     like disk NAME, but this room may go to the internet, through the door that writes down everything (mantle/web/log.c)
//   mantle net show     what went through it      mantle net try NAME   fetch a page through it, without a room      mantle net attack   nasty packets: does the door hold?
//   mantle net test     one room goes to the internet, another one can't      mantle shared test   a file goes from one room to another, and only through a shared folder (mantle/trials/link.c)
//   mantle sound test   a room plays three notes on its sound card, and what comes out is compared (mantle/trials/sound.c)
//   mantle room go NAME a room with settings of its own (mantle\rooms\NAME.txt says what it may do): go on where it was, or start it. The other words: mantle/making/go.c. mantle start NAME: the same      mantle may   which are there; mantle may NAME; mantle may new NAME DISK
//   mantle lie          would a program notice that it's in a pretend PC?
//                       (its lines: disk, memory, internet, shared, sound, real sound, disk read only, disk stays, letters only, hide the date, minutes, throw away afterwards, virus room: mantle/walls/may.c)
//   mantle watch        what did the room that waits change on its disk? (mantle/watch/pieces.c)      mantle watch sums   only how much
//   mantle virus        why the virus room is still locked
//   mantle keys         what this PC tells about Esc, short and held; no room needed      mantle keys again   after a freeze in it
//   mantle attack       200 rooms with nasty random programs: do the walls hold?        mantle attack 5 1000    1000 others, from the number 5 on
//   mantle attack tries          harmless programs that try, one by one, what a virus would try
//   mantle attack bios 5 100     the same with strange calls to the BIOS        mantle attack saves 5 100     the same with damaged saves
//   mantle attack all            everything on the list "Before the first virus" (mantle/walls/broken.c), about four minutes; at the end OK or NO for each line
//   mantle attack settings 5 300, attack big 5 400, attack wipe     single parts of it: settings with rubbish, a big disk piece by piece, throwing away
//   mantle attack token          is your GitHub token still somewhere in the memory? Shows only numbers (mantle/trials/seek.c)
//   mantle measure      how much slower is a room than the PC itself?       mantle measure NAME 60   how well does the processor rest while this disk waits for a key? (up to 60 seconds to start)
//
// If something goes really wrong here, the whole PC stands still, and no program can notice that. So before the tests, and before
// you go into a room, there's a note on the pendrive (mantle\trying), and the PC's alarm clock is set to a minute. If Mantle
// never gets to the end, the clock restarts the PC, Golem finds the note, and doesn't open this Mantle again until update brings
// another. While a room waits, the note is gone: a room that stands still can't hang. (Switching the laptop off inside a room
// looks the same as a hang from here. So press F12 or hold Esc first.)

// mantle_work: look, and try the first rooms. "check" only looks.
u64 mantle_work(u8 *words)
{
    said = (u8 *)pages_for(SAID_ROOM + 8);
    if (!said || !orders_start()) {
        show_line((u8 *)"mantle: not enough memory");
        return 0;
    }
    show_line((u8 *)"Mantle of Lies, step 1: the engine and the walls");
    if (same(words, (u8 *)"check")) {
        memory_look(); memory_sizes();
    }
    u64 went = look();
    if (went && !same(words, (u8 *)"check")) {
        watch_start(); went = first_room(); if (went) went = second_room();
        if (went) show_line((u8 *)"The walls hold. (Not yet for a real virus: notes/MANTLE.md says what is missing.)");
        else show_line((u8 *)"Something isn't right yet.");
    }
    if (went && same(words, (u8 *)"check")) show_line((u8 *)"This PC can make rooms.");
    all_back(); return went;
}

// room_test: everything the room with a screen can do, without anybody pressing keys. The save it makes is taken away again.
u64 room_test()
{
    // The first room of all: letters, keys and a clock.
    show_line((u8 *)"Mantle of Lies, step 2: a room with a screen, keys and a clock"); watch_start(); u64 went = 0;
    if (!typing_start()) { bad((u8 *)"the room couldn't be made"); room_end(); return 0; }
    room_run(300);
    if (on_screen((u8 *)"Golem is its BIOS")) good((u8 *)"the room writes on its own screen");
    else {
        bad((u8 *)"nothing on the room's screen"); how_it_ended(); room_end();
        return 0;
    }
    u8 *s = (u8 *)room_at + 0xb8000;
    if (s[148] == ':' && s[154] == ':') {
        show((u8 *)"  ok    its clock says ");
        for (u64 i = 144; i < 160; i = i + 2) show_n(s + i, 1);
        show((u8 *)"\n");
    } else bad((u8 *)"no clock at the top right");
    // Type something, and see whether it arrives.
    type_in((u8 *)"Hello, Golem! (1+2)");
    if (on_screen((u8 *)"Hello, Golem! (1+2)")) good((u8 *)"keys arrive, with and without Shift");
    else bad((u8 *)"the keys didn't arrive as they should");
    // Save it, change something, load it: the change must be gone.
    room_pause(); u64 t = ticks();
    if (save_room()) {
        show((u8 *)"  ok    saved in "); show_number((ticks() - t) / ticks_ms);
        show_line((u8 *)" thousandths of a second");
    } else bad((u8 *)"the save couldn't be written");
    if (!room_wake()) { bad((u8 *)"it couldn't go on after the save"); room_end(); return 0; }
    type_in((u8 *)" AFTER"); u64 later = on_screen((u8 *)"(1+2) AFTER");
    if (later) good((u8 *)"after the save it went on where it was");
    else bad((u8 *)"after the save it didn't go on");
    room_pause(); if (load_room() && room_wake()) {
        room_run(100); u64 back = on_screen((u8 *)"(1+2)") && !on_screen((u8 *)"AFTER");
        type_in((u8 *)" again"); went = later && back && on_screen((u8 *)"(1+2) again");
        if (went) good((u8 *)"the save was loaded: what was typed after it is gone, and the room goes on from there");
        else bad((u8 *)"the room isn't as it was when it was saved");
    } else bad((u8 *)"the save couldn't be loaded");
    if (save_name[0]) delete(save_path(save_name));
    room_end(); good((u8 *)"the room was thrown away, and its memory wiped");
    // How long does it take to put the safety note away and back? That happens at every step between rooms.
    t = ticks(); delete((u8 *)"mantle\\trying"); note_trying();
    show((u8 *)"        (the safety note, away and back: "); show_number((ticks() - t) / ticks_ms);
    show_line((u8 *)" thousandths of a second)");
    return went;
}

// efi_main: Mantle begins here. Golem opens it with a line on the desk; it does that one thing, and leaves its answer there.
u64 efi_main(u64 handle, u64 table)
{
    if (small_side) small_begins();  // (this is the small room of the second wall: it never comes back from there)
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88); screen_join();
    if (!files_start()) return 1;
    desk = (u8 *)get64(me + 56); if (get32(me + 48) < 8192 || !desk || !same_bytes(desk, (u8 *)"NEEDLE-1", 8)) return 1;
    big_waits = get64((u64)desk + DESK_WAITING); alarm_clock(60); page_begin(); if (!page_text) return 1;
    u8 *words = desk + DESK_LINE; for (u64 i = 0; i < 70 && words[i]; i++) trying_what[i] = words[i]; note_trying();
    u64 wants = 2; u64 plays = 0; if (get64((u64)desk + DESK_PLAY)) plays = (u64)desk + DESK_PLAY;
    u64 linux_ = starts(words, (u8 *)"linux");
    door_golem = get64((u64)desk + DESK_CARRY); u64 net_ = starts(words, (u8 *)"net ") && words[4];
    u64 net_other = net_ && (same(words, (u8 *)"net show") || same(words, (u8 *)"net test") || starts(words, (u8 *)"net try")
        || starts(words, (u8 *)"net attack")); u64 net_wish = net_ && !net_other;
    if (net_wish) put64((u64)may_next + MA_INTERNET, 1);
    u64 disk = (same_bytes(words, (u8 *)"disk", 4) && (!words[4] || words[4] == ' ')) || net_wish;
    u8 *name = words + 4;
    if (disk) {
        while (*name == ' ') name++;
        memory_words(name);
    }
    u64 dtest = disk && starts(name, (u8 *)"test ");
    u64 golem_ = same(words, (u8 *)"golem") || starts(words, (u8 *)"golem ");
    u64 uefi_ = starts(words, (u8 *)"uefi ") && words[5];
    if (uefi_) memory_words(words + 5);
    if (golem_) memory_words(words + 5);
    // (Golem fetches the Linux or the UEFI for rooms if the first word asks for it: so "linux go NAME" and "golem go NAME" are
    // "room go NAME")
    if (starts(words, (u8 *)"linux go ") || starts(words, (u8 *)"golem go ")) {
        copy(words, (u8 *)"room ", 5); u8 *q = words + 6; copy(words + 5, q, length(q) + 1);
        linux_ = 0; golem_ = 0;
    }
    // A room by its name: "start NAME" is the same as "room go NAME".
    u8 *room_words = 0;
    if (starts(words, (u8 *)"start ")) room_words = words;
    if (starts(words, (u8 *)"room ")) room_words = words + 5;
    // (Golem says "pulled" when the pendrive is out and a room waits: save it, show nothing, and close)
    if (same(words, (u8 *)"pulled")) room_words = (u8 *)"keep";
    u64 by_name = room_words && (room_words == words || same(room_words, (u8 *)"go") || starts(room_words, (u8 *)"go ")
        || starts(room_words, (u8 *)"throw ") || starts(room_words, (u8 *)"name ") || same(room_words, (u8 *)"keep")
        || starts(room_words, (u8 *)"give "));
    if (by_name) {
        said = (u8 *)pages_for(SAID_ROOM + 8);
        // (another name for a room only touches files: that needs no Intel)
        if (said && orders_start() && (starts(room_words, (u8 *)"name ") || quiet_look())) {
            play = plays; u64 w = get64((u64)desk + DESK_WAITING);
            if (room_words == words) w = go_room(w, words + 6); else go_words(w, room_words, &w);
            play = 0; put64((u64)desk + DESK_WAITING, w);
            // (it waits: Lantern comes over its picture. The words that only answer something stay where they were typed)
            if (w && room_words[0] != 'k' && room_words[0] != 'g' && room_words[0] != 'n') wants = 4;
            if (w && starts(room_words, (u8 *)"go")) wants = 4;
        }
    }
    if (by_name) { }
    else if (same(words, (u8 *)"lie")) {
        said = (u8 *)pages_for(SAID_ROOM + 8);
        if (said && orders_start() && quiet_look()) lie_test();
    }
    else if (same(words, (u8 *)"watch") || same(words, (u8 *)"watch sums")) watch_command(get64((u64)desk + DESK_WAITING),
        words[5] == 0);
    else if (same(words, (u8 *)"virus")) virus_points();
    else if (starts(words, (u8 *)"may")) may_command(words + 3);
    else if (starts(words, (u8 *)"keys")) {
        // (Mantle itself has opened, so its own note may go: only "keys" is on trial now.)
        if (same(words, (u8 *)"keys again")) delete(keys_test_note());
        if (exists(keys_test_note())) show_line((u8 *)"mantle keys: the PC stopped in the middle of it last time, so it isn't tried again. The rest of Mantle works. To try anyway: mantle keys again");
        else if (!write_file(keys_test_note(), (u8 *)"trying mantle keys\n",
            19)) show_line((u8 *)"mantle keys: the pendrive can't be written to, so it isn't tried");
        else { delete((u8 *)"mantle\\trying"); if (orders_start()) { watch_start(); keys_test(); } delete(keys_test_note()); }
    }
    else if (same(words, (u8 *)"net test") || same(words, (u8 *)"shared test")) {
        said = (u8 *)pages_for(SAID_ROOM + 8);
        if (said && orders_start() && quiet_look()) {
            if (net_other) net_test(); else shared_test();
        }
    }
    else if (same(words, (u8 *)"sound test")) {
        said = (u8 *)pages_for(SAID_ROOM + 8); if (said && orders_start() && quiet_look()) sound_test();
    }
    // Words that only show or change something, without starting a room.
    else if (net_other) net_command(words + 4);
    else if (disk && !*name) disks_show();
    else if (disk && !net_wish && starts(name, (u8 *)"new ")) disk_new(name + 4);
    else if (same(words, (u8 *)"saves")) saves_show();
    else if (starts(words, (u8 *)"save") && !starts(words, (u8 *)"save load ")) {
        u8 *w = words + 4;
        if (*w == ' ') w++;
        save_words(w);
    }
    else if (starts(words, (u8 *)"shared")) { u8 *w = words + 6; if (*w == ' ') w++; shared_words(w); }
    // disk test NAME SECONDS: start from this disk, and wait for Linux.
    else if (dtest) {
        name = name + 5;
        while (*name == ' ') name++;
        u64 i = 0;
        while (name[i] && name[i] != ' ') i++;
        u64 k = i; u64 seconds = number_in(name, &k); name[i] = 0;
        if (!seconds) seconds = 60;
        said = (u8 *)pages_for(SAID_ROOM + 8); if (said && orders_start() && quiet_look()) disk_test(name, seconds);
    }
    // golem test, uefi test: the same for rooms with UEFI.
    else if (starts(words, (u8 *)"golem test") || starts(words, (u8 *)"uefi test ")) {
        u8 *w = words + 10;
        while (*w == ' ') w++;
        u64 i = 0;
        if (uefi_) {
            while (w[i] && w[i] != ' ') i++;
        }
        u64 k = i; u64 seconds = number_in(w, &k);
        if (!seconds) seconds = 60;
        if (uefi_) w[i] = 0; else w = (u8 *)"golem";
        said = (u8 *)pages_for(SAID_ROOM + 8);
        if (said && orders_start() && quiet_look()) uefi_test(w, seconds);
    }
    // From here on real rooms start, that you see and type into.
    else if ((disk || linux_ || golem_ || uefi_ || starts(words, (u8 *)"room") || starts(words, (u8 *)"save load "))
        && !same(words, (u8 *)"room test") && !same(words, (u8 *)"linux test")) {
        // A room for you.
        said = (u8 *)pages_for(SAID_ROOM + 8);
        words = words + 4 + (linux_ || golem_);
        while (*words == ' ') words++;
        u64 kind = linux_;
        if (disk) kind = 2;
        if (golem_ || uefi_) kind = 3;
        if (golem_) words = (u8 *)"golem";
        if (said && orders_start() && quiet_look()) {
            play = plays; u64 w = room_session(get64((u64)desk + DESK_WAITING), words, kind);
            play = 0; put64((u64)desk + DESK_WAITING, w);
            if (w) wants = 4;
        }
    }
    // The tests that need only one line each.
    else if (same(words, (u8 *)"room test")) {
        said = (u8 *)pages_for(SAID_ROOM + 8);
        if (said && orders_start() && quiet_look()) room_test();
    }
    else if (linux_) { said = (u8 *)pages_for(SAID_ROOM + 8); if (said && orders_start() && quiet_look()) linux_test(); }
    else if (starts(words, (u8 *)"measure")) {
        said = (u8 *)pages_for(SAID_ROOM + 8);
        if (said && orders_start() && quiet_look()) measure_command(words + 7);
    }
    else if (same(words, (u8 *)"attack token")) {
        said = (u8 *)pages_for(SAID_ROOM + 8);
        if (said && orders_start()) seek_test(get64((u64)desk + DESK_PRINTS), 1);
    }
    // attack: which one, with what beginning number, and how many times. The same number always does the same.
    else if (starts(words, (u8 *)"attack")) {
        said = (u8 *)pages_for(SAID_ROOM + 8); u64 i = 6; u64 how = 0;
        if (starts(words, (u8 *)"attack bios")) how = 1;
        if (starts(words, (u8 *)"attack saves")) how = 2;
        if (starts(words, (u8 *)"attack tries")) how = 3;
        u64 seed = number_in(words, &i); u64 many = number_in(words, &i);
        if (!seed) seed = 1;
        if (!many) many = 200;
        if (said && orders_start() && quiet_look()) {
            if (starts(words, (u8 *)"attack all")) proof_all(get64((u64)desk + DESK_PRINTS));
            else if (starts(words, (u8 *)"attack settings")) attack_settings(seed, many);
            else if (starts(words, (u8 *)"attack big")) attack_big(seed, many);
            else if (starts(words, (u8 *)"attack wipe")) attack_wipe();
            else if (how == 3) tries_test(); else attack(seed, many, how);
        }
    }
    else if (words[0] && !same(words, (u8 *)"check")) {
        show((u8 *)"mantle: \""); show(words);
        show_line((u8 *)"\" isn't known. There are: check, room, disk, may, start NAME, saves, save, shared, sound test, net, watch, get, golem, uefi, linux, browser, measure, lie, attack, virus, keys");
    }
    else mantle_work(words);
    if (shared_trouble) show_line((u8 *)"What the room wrote into its shared folder couldn't be kept: is the pendrive full?");
    delete((u8 *)"mantle\\trying"); play = plays; alarm_clock(0);      // (the alarm clock: as Golem had it)
    if (get64((u64)desk + DESK_SAID) == SAY_HERE) put64((u64)desk + DESK_SAID, (u64)page_text);
    // (an older Golem: on the screen, and in the file)
    else { u8 *t = page_text; page_text = 0; write_file((u8 *)"mantle\\found.txt", t, page_length); show(t); give(t); }
    page_text = 0;
    put64((u64)desk + DESK_WANTS, wants); if (room_note) drives_rest(); all_back(); files_end();
    return 0;
}
