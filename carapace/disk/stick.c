// carapace/disk/stick.c: install pendrive: Golem onto a pendrive of its own
// (It belongs to carapace/disk/inside.c, which says what all of it is about.)

// ---- A pendrive that has only Golem on it
//   install pendrive     shows the pendrives that are plugged in, and makes the one you choose. Only by hand, never from a task
//
// WHAT GOES ONTO IT: what Golem is made of, and nothing else: the programs, the scripts, the guides, your extensions. "route" in
// golem/files.c decides it, the same piece that later says which name belongs onto the pendrive: so the two can't differ. Your
// texts, settings, rooms and saves stay on the PC, and are found from there (golem/keeps/home.c).
// TWO SECRETS, only if you want them there: the token, locked with a password you choose now (golem/seal/password.c), and the
// Wi-Fi networks with their passwords, open. (They don't lie on the PC then, once Golem is taken off its disk: danger mode wants
// that.)
//
// THE ORDER, and what happens if it stops in the middle:
//   1. Every question comes first, and the last one is a whole sentence. Until then nothing is written.
//   2. An empty file system and a new list of parts, with the pieces that "install start" uses. From here on what was on it is gone.
//   3. All files. Each is read back and compared. Then golem\mainframe, the mark that it's such a pendrive.
//   4. The very last one is the file that the PC starts. So a pendrive that isn't finished doesn't start, instead of half working.
// Nothing at all is written on the PC, nor on the pendrive that Golem runs from now.

// so many at most; the smallest (512 MB in blocks: below that this kind of file system isn't allowed); how long a name may be
enum { STICKS = 8, STICK_LEAST = 1048576, STICK_NAME = 80 };
u64 stick_at[8]; u64 sticks;                          // the firmware's names for the pendrives that are there
// stick_word: one of the words that a device has about itself (its maker, its name), number "which", behind "to".
void stick_word(u64 face, u64 which, u8 *to)
{
    u64 w = 0; if (!which || ask(face, 80, face, 0x409, which, (u64)&w, 0, 0) || !w) return;
    u64 n = length(to); if (n) { to[n] = ' '; n++; }
    for (u64 i = 0; get16(w + i * 2) && n < STICK_NAME - 1; i++) {
        u64 c = get16(w + i * 2);
        if (c < 32 || c > 126) c = '?';
        to[n] = (u8)c; n++;
    }
    while (n && to[n - 1] == ' ') n--;
    to[n] = 0; give((u8 *)w);
}
// stick_name: what a pendrive calls itself: the device at whose socket this disk hangs is asked.
void stick_name(u64 handle, u8 *to)
{
    to[0] = 0; u64 w = way_of(handle); u64 count = 0; u64 all = 0; u64 best = 0; u64 long_ = 0;
    if (ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) return;
    for (u64 i = 0; i < count; i++) {
        u64 x = way_of(get64(all + i * 8)); if (!x) continue;
        u64 n = 0; while (n < 1000 && !way_ends(x + n) && get16(x + n + 2) >= 4) n = n + get16(x + n + 2);
        if (n > long_ && same_bytes((u8 *)w, (u8 *)x, n)) { long_ = n; best = get64(all + i * 8); }
    }
    give((u8 *)all); u64 face = 0; u8 d[24];
    if (!best || ask(boot, 152, best, (u64)name_usb, (u64)&face, 0, 0, 0) || ask(face, 48, face, (u64)d, 0, 0, 0, 0)) return;
    stick_word(face, d[14], to); stick_word(face, d[15], to);
}
// stick_look: which pendrives are there? Only whole ones at a USB socket, with something in them, and never the one that Golem
// runs from or that your files are on.
void stick_look()
{
    usb_look(0); sticks = 0; u64 count = 0; u64 all = 0;
    if (ask(boot, 312, 2, (u64)name_disk, 0, (u64)&count, (u64)&all, 0)) return;
    u64 mine = way_of(get64(me + 24)); u64 mine_long = way_last(mine);
    for (u64 i = 0; i < count && sticks < STICKS; i++) {
        u64 h = get64(all + i * 8); u64 d = 0; if (ask(boot, 152, h, (u64)name_disk, (u64)&d, 0, 0, 0)) continue;
        u8 *m = (u8 *)get64(d + 8); u64 w = way_of(h); if (!w || !m[5] || m[6]) continue;      // (6: it's only a part)
        u64 n = 0; u64 usb_ = 0;
        while (n < 1000 && !way_ends(w + n) && get16(w + n + 2) >= 4) {
            if (get16(w + n) == 0x503) usb_ = 1;
            n = n + get16(w + n + 2);
        }
        if (!usb_ || (n <= mine_long && same_bytes((u8 *)w, (u8 *)mine, n))) continue;
        stick_at[sticks] = h; sticks++;
    }
    give((u8 *)all);
}
// stick_holds: show the first names that lie on it, so you can see whether it's the right one.
void stick_holds(u64 handle)
{
    u64 w = way_of(handle); u64 n = 0; while (!way_ends(w + n)) n = n + get16(w + n + 2);
    u64 count = 0; u64 all = 0; u64 seen = 0; show((u8 *)"       on it: ");
    if (!ask(boot, 312, 2, (u64)name_file_system, 0, (u64)&count, (u64)&all, 0)) {
        for (u64 i = 0; i < count && seen < 6; i++) {
            u64 h = get64(all + i * 8); u64 x = way_of(h); if (!x || !same_bytes((u8 *)x, (u8 *)w, n)) continue;
            u64 top = part_top(h); if (!top) continue;
            while (seen < 6 && next_in(top)) { if (seen) show((u8 *)", "); show(found); seen++; }
            close(top);
        }
        give((u8 *)all);
    }
    if (seen == 6) show_line((u8 *)" ...");
    else if (seen) show_line((u8 *)"");
    else show_line((u8 *)"nothing that Golem can read. (There may be something all the same: photos of a camera, files of a Mac or of Linux)");
}
// stick_take: this pendrive is the one: put it where the pieces of the install look for their disk (carapace/disk/inside.c). 0 =
// fine, or else what isn't.
u8 *stick_take(u64 handle)
{
    in_disk = 0; in_armed = 0; if (!in_places()) return (u8 *)"there isn't enough memory";
    u64 d = 0; if (ask(boot, 152, handle, (u64)name_disk, (u64)&d, 0, 0, 0)) return (u8 *)"it isn't there any more";
    u8 *m = (u8 *)get64(d + 8); if (!m[5]) return (u8 *)"it isn't there any more";
    if (m[7]) return (u8 *)"it's LOCKED: move the switch on it, put it in again, and type install pendrive once more";
    if (get32((u64)m + 12) != 512) return (u8 *)"its blocks don't have 512 bytes, and Golem can't use that";
    if (get64((u64)m + 24) + 1 < STICK_LEAST) return (u8 *)"it's too small (512 MB at least)";
    in_handle = handle; in_media = get32((u64)m); in_last = get64((u64)m + 24); in_disk = d;
    // one part, over all of it (at most 2 TB: this kind of file system can't count further)
    in_two = 0; in_two_end = (in_last - 33) / 2048 * 2048 - 1;
    if (in_two_end - IN_FIRST > 0xf0000000) in_two_end = IN_FIRST + 0xf0000000 - 1;
    return 0;
}
// stick_goes: does this file or folder belong onto such a pendrive? ("in_stick" makes in_skip ask it, carapace/disk/files.c.)
// The programs before these ones stay behind: they may be so old that they know nothing of two places, and would write on the
// pendrive.
// If the newest Golem doesn't start there, the first one goes on by itself.
u64 stick_goes(u8 *p, u64 folder)
{
    u64 r = route(p); if (starts(route_plain, (u8 *)"update\\") || same(route_plain, (u8 *)"efi\\boot\\bootx64.efi")) return 0;
    if (starts(last_part(route_plain), (u8 *)"token") || same(route_plain, (u8 *)"golem\\mainframe")) return 0;
    if (route_ends(route_plain, (u8 *)"\\before.efi")) return 0;
    return r == ON_STICK || (folder && (r == IN_BOTH || r == IF_THERE));
}
// stick_put: write a small file there, and compare it. 1 = it's there.
u64 stick_put(u64 top, u8 *name, u8 *t, u64 n)
{
    u64 f = open_in(top, name, 3, 1, 0); if (!f) return 0;
    u8 s[8]; put64((u64)s, n); u64 good = !ask(f, 40, f, (u64)s, (u64)t, 0, 0, 0) && get64((u64)s) == n;
    if (ask(f, 80, f, 0, 0, 0, 0, 0)) good = 0;
    close(f); u8 *b = take(n + 1); f = open_in(top, name, 1, 0, 0); put64((u64)s, n + 1);
    if (!f || !b || ask(f, 32, f, (u64)s, (u64)b, 0, 0, 0) || get64((u64)s) != n || !same_bytes(b, t, n)) good = 0;
    if (f) close(f);
    if (b) fill(b, 0, n);
    give(b); return good;
}
// stick_fill: steps 3 and 4. "key_": the locked token, key_long bytes (0 = none). "air_": the Wi-Fi networks too? "ear_": the
// headphones' keys?
void stick_fill(u8 *key_, u64 key_long, u64 air_, u64 ear_)
{
    u64 step = 0; u64 h = in_part(1, &step); u64 to = 0; if (h) to = part_top(h);
    if (!to || !in_memory()) {
        show_line((u8 *)"install: the firmware doesn't show the new part. Pull that pendrive out, put it in again, and type install pendrive once more.");
        return;
    }
    in_files = 0; in_bytes = 0; in_bad = 0; in_only_yours = 0; in_secrets = 0; show((u8 *)"Copying, and comparing each file ");
    alarm_clock(300); in_stick = 1; in_all(root, to, (u8 *)"", (u8 *)"", 0); in_stick = 0;
    u64 f = open_in(to, (u8 *)"update", 3, 1, 1); if (f) close(f);
    f = open_in(to, (u8 *)"EFI", 3, 1, 1); if (f) close(f);
    f = open_in(to, (u8 *)"EFI\\BOOT", 3, 1, 1); if (f) close(f);
    if (key_long && !stick_put(to, token_file(), key_, key_long)) { in_bad++; show_line((u8 *)"  NOT copied: the token"); }
    if (air_ && !in_file(root, to, kept_file(), kept_file())) { in_bad++; show_line((u8 *)"  NOT copied: the Wi-Fi networks"); }
    if (ear_ && !in_file(root, to, hd_file(), hd_file())) { in_bad++; show_line((u8 *)"  NOT copied: the headphones"); }
    u64 good = !in_bad && stick_put(to, home_mark(), (u8 *)"Only Golem lives on this pendrive. Your files are on the PC.\n", 61);
    if (good) good = in_file(root, to, in_golem(), (u8 *)"EFI\\BOOT\\BOOTX64.EFI");
    ask(to, 16, to, 0, 0, 0, 0, 0); if (!in_settled()) good = 0;
    alarm_clock(0); show((u8 *)"\n  "); show_number(in_files); show((u8 *)" files, "); show_number(in_bytes / 1048576);
    show_line((u8 *)" MB, all compared.");
    if (!good) {
        show_line((u8 *)"install: SOMETHING IS MISSING, so this pendrive doesn't start. Type install pendrive once more, or take another pendrive.");
        return;
    }
    show_line((u8 *)"\nGOLEM IS ON THE PENDRIVE. If it has a switch against writing, you can lock it now.");
    show_line((u8 *)"To start from it: off, leave it in, switch the PC on, press F12, and choose the pendrive.");
    show_line((u8 *)"Pull it out while Golem runs from it, and the PC switches off.");
}
u64 desk_waits();                                          // further down: golem/open/program.c
// stick_start: the command: choose, ask, erase, fill.
void stick_start()
{
    if (record || play || quiet) { show_line((u8 *)"install pendrive: only you, at the keys. Never from a task."); return; }
    if (page_text) page_drop();
    if (desk_waits()) { show_line((u8 *)"install pendrive: a room waits. First save it, or throw it away."); return; }
    stick_look(); if (!sticks) {
        show_line((u8 *)"install pendrive: put a second pendrive in (512 MB at least). EVERYTHING ON IT WILL GO."); return;
    }
    // 1. Which one?
    show_line((u8 *)"GOLEM ONTO A PENDRIVE OF ITS OWN. Everything that is on that pendrive now goes. These are plugged in:");
    for (u64 i = 0; i < sticks; i++) {
        u64 d = 0; ask(boot, 152, stick_at[i], (u64)name_disk, (u64)&d, 0, 0, 0); u8 *m = (u8 *)get64(d + 8); u8 t[80];
        stick_name(stick_at[i], t); if (!t[0]) add(t, (u8 *)"(it doesn't say its name)");
        show((u8 *)"  "); show_number(i + 1); show((u8 *)"    "); show(t); show((u8 *)", ");
        show_number((get64((u64)m + 24) + 1) * get32((u64)m + 12) / 1000000000); show((u8 *)" GB");
        if (m[7]) show((u8 *)", LOCKED");
        show((u8 *)"\n"); stick_holds(stick_at[i]);
    }
    show((u8 *)"Which one? Its number, or any other key to stop: "); u64 k = key(); show((u8 *)"\n");
    if (k < '1' || k >= '1' + sticks) { show_line((u8 *)"Nothing was written."); return; }
    u64 handle = stick_at[k - '1']; u8 *no = stick_take(handle);
    if (no) { show((u8 *)"install pendrive: "); show_line(no); return; }
    u8 name[80]; stick_name(handle, name); u64 last = in_last;
    // The secrets.
    u8 key_[1064]; u64 key_long = 0; u8 *t = read_file(token_file());
    if (t && file_size <= LOCK_TEXT + LOCK_MOST) {         // (it's locked already: the same password opens it there)
        if (in_yes((u8 *)"Your GitHub token too? (It's locked, and stays locked with the same password)")) {
            key_long = file_size; copy(key_, t, key_long);
        }
    }
    give(t);
    if (!key_long && !root_pc && exists((u8 *)"token.txt")
        && in_yes((u8 *)"Your GitHub token too? (It goes there locked, with a password that you choose now)") && need_token()) {
        key_long = token_locked(key_, token); token_forget();
        if (!key_long) show_line((u8 *)"Then without the token. You can type it in later: token new");
    }
    u64 air_ = exists(kept_file()) && in_yes((u8 *)"The Wi-Fi networks and their passwords too? (Not locked: whoever has the pendrive can read them)");
    u64 ear_ = exists(hd_file()) && in_yes((u8 *)"The headphones you paired too? Then you needn't pair them again there");
    // 2. The sentence, and a last look: is it still the same one?
    show((u8 *)"\nEVERYTHING ON THIS PENDRIVE GOES, and that can't be undone:  "); show(name);
    show((u8 *)", "); part_size(last + 1);
    show_line((u8 *)"\nType exactly this, or anything else to stop:   erase the whole pendrive");
    u8 line[256]; line[0] = 0; u8 *h = history; history = 0; u64 went = read_line(line, 256, 600000); history = h;
    if (went != 1 || !same(line, (u8 *)"erase the whole pendrive")) { show_line((u8 *)"Nothing was written."); return; }
    no = stick_take(handle);
    if (no || in_last != last) {
        show_line((u8 *)"The pendrive isn't the same as a moment ago. Nothing was written.");
        return;
    }
    // The firmware lets go of what was on it, and then the new part is made.
    alarm_clock(900); u64 was = in_disk; ask(boot, 272, in_handle, 0, 0, 0, 0, 0); no = stick_take(handle);
    if (no || in_disk != was) { ask(boot, 264, in_handle, 0, 0, 1, 0, 0); no = stick_take(handle); }
    if (no || in_last != last) {
        alarm_clock(0); show_line((u8 *)"install: the pendrive went away. Nothing was written.");
        return;
    }
    show((u8 *)"Making it new ... "); in_armed = 1;
    u64 good = in_read(0, in_room, 1) && in_fat(IN_FIRST, in_two_end, (u8 *)"GOLEM6     ", 0, ticks() & 0xffffffff) && in_lists();
    in_armed = 0; alarm_clock(0);
    if (!good) {
        show_line((u8 *)"\ninstall: a piece of the pendrive wasn't as it should be after writing. It may be broken: take another one.");
        return;
    }
    show_line((u8 *)"done.");
    ask(boot, 272, in_handle, 0, 0, 0, 0, 0); ask(boot, 264, in_handle, 0, 0, 1, 0, 0); stick_fill(key_, key_long, air_, ear_);
    fill(key_, 0, key_long);
}
