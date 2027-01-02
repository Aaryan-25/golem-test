// mantle/making/danger.c: the start of danger mode, and the line where you type
//
// The PC's firmware starts this program from its own pendrive, as it starts Golem from the other one. Before anything else it
// looks, and if one of these isn't right, no room starts:
//   1. Is the program itself as it was built? (Its fingerprint, at its end. That finds damage. A program that was changed on purpose could lie about it: so make the pendrive new now and then.)
//   2. Is there anything of yours on ANY disk that the firmware can read: your token, a Wi-Fi password, everyday Golem? Then that pendrive must come out first. It's looked at again before each room.
// Then all free memory is written over with zeros, because memory can keep things for a while: at the start, and before it
// switches off.
//
// WHAT IT CAN'T DO: take the disk inside the PC away. No room has a way to it. But if a program found a hole in the walls, the
// disk would be there. So it says so, each time.
// NO REAL VIRUS HERE EITHER, until the list is done and he says so (VIRUS_ROOM_OPEN in mantle/walls/may.c). Harmless rooms work.

// danger_names: files that may not be there. The last one is how everyday Golem's pendrive is recognised.
// danger_name: name i of files that may not be on a danger pendrive.
u8 *danger_name(u64 i)
{
    if (i == 0) return (u8 *)"token.txt";
    if (i == 1) return (u8 *)"golem\\token-wifi.txt";
    // (golem\wifi-last.txt isn't among them any more: there's no name and no password in it, and it lies on the PC's disk)
    if (i == 2) return (u8 *)"needle\\newest.efi";
    return 0;
}
u64 danger_disks;                                          // how many other disks (or parts of disks) the firmware can read
// danger_on: is one of those files on the disk whose top folder this is? open looks at "root", so for a moment that is this
// folder.
u8 *danger_on(u64 folder)
{
    u64 was = root; root = folder; u8 *bad_ = 0;
    for (u64 i = 0; danger_name(i) && !bad_; i++) if (exists(danger_name(i))) bad_ = danger_name(i);
    root = was; return bad_;
}
// danger_wake: the firmware only wakes the parts of the PC that it needs to start. So another pendrive can be plugged in, and its
// list of disks doesn't have it. (Found by test/danger.py.) So: wake everything.
void danger_wake()
{
    u64 count = 0; u64 all = 0; if (ask(boot, 312, 0, 0, 0, (u64)&count, (u64)&all, 0)) return;
    // (1 = and everything behind it)
    for (u64 i = 0; i < count; i++) { alarm_clock(120); ask(boot, 264, get64(all + i * 8), 0, 0, 1, 0, 0); }
    ask(boot, 72, all, 0, 0, 0, 0, 0); alarm_clock(0);
}
// danger_clean: look at every disk. 1 = nothing of yours is there. It only reads.
u64 danger_clean()
{
    u64 count = 0; u64 all = 0; danger_disks = 0; u64 fine = 1; danger_wake();
    if (ask(boot, 312, 2, (u64)name_file_system, 0, (u64)&count, (u64)&all, 0)) {
        show_line((u8 *)"The firmware doesn't say which disks there are. So nobody knows what's on them, and no room starts.");
        return 0;
    }
    for (u64 i = 0; i < count; i++) {
        u64 volume = 0; u64 folder = 0; u64 own = get64(all + i * 8) == get64(me + 24);
        if (!own) danger_disks++;
        if (ask(boot, 152, get64(all + i * 8), (u64)name_file_system, (u64)&volume, 0, 0, 0)
            || ask(volume, 8, volume, (u64)&folder, 0, 0, 0, 0)) continue;
        u8 *bad_ = danger_on(folder); ask(folder, 16, folder, 0, 0, 0, 0, 0); if (!bad_) continue;
        fine = 0; color(BRIGHT); show((u8 *)"NO ROOM STARTS: "); color(NORMAL); show(bad_);
        if (own) show_line((u8 *)" is on this pendrive. It may never have your token, a Wi-Fi password, or everyday Golem on it.");
        else show_line((u8 *)" is on another disk in this PC. Pull everyday Golem's pendrive out first.");
    }
    ask(boot, 72, all, 0, 0, 0, 0, 0); return fine;
}

// danger_whole: is this program as it was built? The last 32 bytes: GOLEMEND, two sizes, and the fingerprint of everything before
// it (golem/code/programs.c).
u64 danger_whole()
{
    u8 *p = read_file((u8 *)"EFI\\BOOT\\BOOTX64.EFI"); if (!p) return 0; u64 n = file_size; u64 fine = n > 32;
    if (fine) fine = same_bytes(p + n - 32, (u8 *)"GOLEMEND", 8) && all_marks(p, n - 8) == get64((u64)p + n - 8);
    give(p); return fine;
}

// danger_wipe: zeros over all memory that nobody uses. Big pieces first, then smaller ones; each one is kept until the end, so
// the next is another. The answer: how many MB.
u64 danger_wipe()
{
    u8 *last = 0; u64 size = 268435456; u64 many = 0;
    while (size >= 65536) {
        alarm_clock(120); u8 *p = take(size); if (!p) { size = size / 2; continue; }
        fill(p, 0, size); put64((u64)p, (u64)last); last = p; many = many + size;
    }
    while (last) { u8 *p = last; last = (u8 *)get64((u64)p); put64((u64)p, 0); give(p); }
    return many / 1048576;
}

// danger_help: the words of danger mode.
void danger_help()
{
    show_line((u8 *)"  rooms              which rooms are there         1, 2, 3 ...        start that one, or go on in it");
    show_line((u8 *)"  new NAME DISK      a new room from this disk     disks              which disks are there");
    show_line((u8 *)"  go                 on in the room you were in    throw              throw the waiting room away, and wipe it");
    show_line((u8 *)"  go save NAME       another room waits: save it, and go into this one (go throw NAME: throw it away)");
    show_line((u8 *)"  save               save the waiting room         saves              the saves");
    show_line((u8 *)"  load NAME          go back to a save             save throw NAME    delete a save");
    show_line((u8 *)"  disk new NAME 20   an empty disk of 20 GB        may NAME           what this room may do");
    show_line((u8 *)"  walls              try the walls (a minute)      off                wipe the memory, and switch off");
    show_line((u8 *)"  In a room: Esc held or F12 = back here, F5 = save, F9 = back to the save, F10 = throw away.");
}
// danger_rooms: which rooms are there.
void danger_rooms()
{
    u64 n = may_list();
    if (!n) {
        show_line((u8 *)"No rooms yet. new NAME DISK makes one: new test linux. (Disks are files in mantle\\disks on this pendrive.)");
        return;
    }
    for (u64 i = 0; i < n; i++) { show((u8 *)"  "); show_number(i + 1); show((u8 *)"  "); show_line(may_row(i)); }
}
// danger_room: into a room. "waits" is the note of the one that waits (0 = none). The answer is the new one.
u64 danger_room(u64 waits, u8 *words, u64 kind)
{
    if (!same(words, (u8 *)"throw") && !danger_clean()) return waits;      // (throwing away always works: nothing runs then)
    note_trying(); said = (u8 *)pages_for(SAID_ROOM + 8); big_waits = waits; page_begin(); u64 now = waits;
    // (kind 9: words about rooms by their names: mantle/making/go.c)
    if (said && orders_start() && quiet_look()) {
        if (kind == 9) go_words(waits, words, &now); else now = room_session(waits, words, kind);
    }
    delete((u8 *)"mantle\\trying"); if (room_note) drives_rest(); all_back(); alarm_clock(0);
    u8 *t = page_text; page_text = 0; page_on = 0; if (t) { show(t); give(t); } return now;
}
// danger_start: into the room with this name: where it was, or from its disk.
u64 danger_start(u64 waits, u8 *name)
{
    u8 l[70]; if (length(name) > 60) return waits;
    if (!may_read(name)) {
        show_line((u8 *)"There's no such room, or its settings can't be read. (rooms: which ones are there?)");
        return waits;
    }
    if (may_virus() && !VIRUS_ROOM_OPEN) {
        show_line((u8 *)"This room is locked, here too: its settings say \"virus room yes\", and no real virus runs until you say so. Other rooms work.");
        return waits;
    }
    if (!*may_disk()) {
        show_line((u8 *)"Its settings don't say from which disk it starts (a line like: disk linux).");
        return waits;
    }
    l[0] = 0; add(l, (u8 *)"go "); add(l, name); return danger_room(waits, l, 9);
}
// danger_walls: so many rooms with nasty random programs (200 if you say no number), and a quarter as many damaged saves: do the
// walls hold on this PC?
void danger_walls(u64 waits, u64 many)
{
    if (waits) { show_line((u8 *)"A room waits. First: throw."); return; }
    trying_what[0] = 0; add(trying_what, (u8 *)"walls"); note_trying(); said = (u8 *)pages_for(SAID_ROOM + 8);
    if (said && orders_start() && quiet_look()) {
        u64 seed = 1 + ticks() % 1000000; attack(seed, many, 0); attack(seed, many / 4 + 1, 2);
    }
    delete((u8 *)"mantle\\trying"); all_back(); alarm_clock(0);
}
// danger_off: wipe all memory, and switch off. Between Golem and danger mode nothing should be left in it.
void danger_off(u64 waits)
{
    if (waits) waits = danger_room(waits, (u8 *)"throw", 0);
    show((u8 *)"Wiping the memory ... "); show_number(danger_wipe());
    show_line((u8 *)" MB. Switching off. Then change the pendrives, and switch on again.");
    pause(1500); ask(runtime, 104, 2, 0, 0, 0, 0, 0);      // (2 = off)
    show_line((u8 *)"The firmware didn't switch off. Hold the power button for ten seconds.");
}

// efi_main: danger mode begins here. It starts from a pendrive of its own, without Golem: only rooms, no internet, and nothing of
// yours.
u64 efi_main(u64 handle, u64 table)
{
    if (small_side) small_begins();                        // (this is the small room of the second wall: it never comes back from there)
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88);
    alarm_clock(0); screen_start();
    if (!files_start()) {
        show_line((u8 *)"The pendrive can't be read."); key();
        return 1;
    }
    // (the desk is where Mantle leaves things for Golem. Here it's only ours)
    // First of all: wipe the memory, so that nothing of what ran before is left in it.
    desk = take(8192); if (!desk) return 1; fill(desk, 0, 8192);
    color(BRIGHT);
    show_line((u8 *)"DANGER MODE. Only rooms live here: no internet, no Wi-Fi, no token, no Golem.");
    color(NORMAL);
    show((u8 *)"Wiping the memory ... "); show_number(danger_wipe()); alarm_clock(0); show_line((u8 *)" MB.");
    // Is this program as it was built? If not, no room starts.
    u64 whole = danger_whole();
    if (!whole) show_line((u8 *)"THIS PROGRAM ISN'T AS IT WAS BUILT, or can't be read. Put it on the pendrive again. Until then no room starts.");
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\disks"); make_folder((u8 *)"mantle\\rooms");
    // A note from last time: the PC stopped in the middle of something.
    if (exists((u8 *)"mantle\\trying")) {
        u8 *t = read_file((u8 *)"mantle\\trying");
        show((u8 *)"The last time the PC stopped in the middle of: ");
        if (t) show(t);
        give(t); delete((u8 *)"mantle\\trying");
    }
    // Is anything of yours within reach?
    if (danger_clean()) show_line((u8 *)"Nothing of yours is on any disk here.");
    if (danger_disks) {
        show((u8 *)"Other disks in this PC: "); show_number(danger_disks);
        show_line((u8 *)". No room has a way to them. But nobody can promise that these walls have no hole.");
    }
    show_line((u8 *)"Don't put a real virus into any room yet: the list before the first one isn't done.\n");
    danger_rooms(); show_line((u8 *)"help: all the words.");
    // From here on: a line, and what it asks for.
    u8 line[256]; u64 waits = 0;
    while (1) {
        color(BRIGHT);
        if (waits) show((u8 *)"danger (a room waits)> "); else show((u8 *)"danger> ");
        color(NORMAL); line[0] = 0; read_line(line, 256, 0); u8 *w = line;
        while (*w == ' ') w++;
        if (starts(w, (u8 *)"mantle ")) w = w + 7;
        if (starts(w, (u8 *)"room ")) w = w + 5;
        trying_what[0] = 0; for (u64 i = 0; i < 70 && w[i]; i++) { trying_what[i] = w[i]; trying_what[i + 1] = 0; }
        if (!*w) continue;
        if (same(w, (u8 *)"off")) { danger_off(waits); waits = 0; continue; }
        if (same(w, (u8 *)"help")) { danger_help(); continue; }
        if (same(w, (u8 *)"rooms")) { danger_rooms(); continue; }
        if (same(w, (u8 *)"disks")) { disks_show(); continue; }
        if (same(w, (u8 *)"saves")) { saves_show(); all_back(); continue; }
        if (starts(w, (u8 *)"disk new ")) { disk_new(w + 9); continue; }
        if (starts(w, (u8 *)"new ")) { may_command(w); continue; }
        if (starts(w, (u8 *)"may ")) { may_command(w + 3); continue; }
        if (starts(w, (u8 *)"save ")) { save_words(w + 5); all_back(); continue; }
        if (!whole) { show_line((u8 *)"This program is damaged: no room starts."); continue; }
        // walls: attack them.
        if (starts(w, (u8 *)"walls")) {
            u64 at = 0; u64 many = number_in(w, &at);
            if (!many) many = 200;
            danger_walls(waits, many); continue;
        }
        if (starts(w, (u8 *)"load ")) { u8 l[100]; l[0] = 0; ear_text(l, w, 90); waits = danger_room(waits, l, 0); continue; }
        if (same(w, (u8 *)"go") || starts(w, (u8 *)"go ") || starts(w, (u8 *)"throw ") || same(w, (u8 *)"keep")) {
            waits = danger_room(waits, w, 9); continue;
        }
        if (same(w, (u8 *)"throw") || same(w, (u8 *)"save")) {
            if (!waits) show_line((u8 *)"No room waits.");
            else waits = danger_room(waits, w, 0);
            continue;
        }
        if (starts(w, (u8 *)"start ")) { waits = danger_start(waits, w + 6); continue; }
        // A number is the room with that number.
        if (is_number(*w)) {
            u64 at = 0; u64 k = number_in(w, &at);
            if (!k || k > may_list()) show_line((u8 *)"There's no room with that number.");
            else waits = danger_start(waits, may_row(k - 1));
            continue;
        }
        show((u8 *)"What's that? help: all the words.\n");
    }
}
