// carapace/disk/install.c: install: Golem onto the disk inside
// (It belongs to carapace/disk/inside.c, which says what all of it is about.)

// ---- BY A TASK, ONCE
// His words, 24 Dec 2026: "U do this trhough task.erase the whole disk" (18:15) and "U have my yes here go ahead" (18:16). So a
// task may do it, but this key only fits once:
//   - only on the 24th and 25th of December 2026
//   - only if the disk is divided as the Dell's was that day: 119 GB, six parts, the first one of 500 MB for starting, the third and the fifth with Windows' file system. After the install it has two parts, so the key never fits again
//   - only with the whole sentence in the task, and with the charger in
// Everywhere else, and on any other day, only your own hand can install.
u64 in_task;  // 1 = a task does it: the questions are answered with yes, as he was told
// in_today: is it still the day for which he allowed a task to install?
u64 in_today()
{
    u8 t[16];
    if (ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0)) return 0;
    return get16((u64)t) == 2026 && t[2] == 12 && (t[3] == 24 || t[3] == 25);
}
// in_is_that_disk: is this really the disk of his Dell, with the six Windows parts that he saw and agreed to erase? Only then
// could a task have started the install. (It has been done since 24 Dec 2026.)
u64 in_is_that_disk()
{
    if (in_last + 1 < 249000000 || in_last + 1 > 251000000) return 0;
    u8 *l = take(4096);
    if (!l) return 0;
    u64 good_ = in_read(1, l, 1) && same_bytes(l, (u8 *)"EFI PART", 8) && get64((u64)l + 72) == 2 && get32((u64)l + 84) == 128
        && in_read(2, l, 8);
    u64 many = 0;
    for (u64 i = 0; i < 32; i++) if (get64((u64)l + i * 128) || get64((u64)l + i * 128 + 8)) many++;
    if (many != 6) good_ = 0;
    // (500 MB)
    u64 one = get64((u64)l + 40) + 1 - get64((u64)l + 32);
    if (good_ && (!same_bytes(l, kind_start, 16) || one < 1020000 || one > 1028000)) good_ = 0;
    u64 a = get64((u64)l + 2 * 128 + 32); u64 b = get64((u64)l + 4 * 128 + 32);
    if (good_) good_ = in_read(a, l, 1) && same_bytes(l + 3, (u8 *)"NTFS    ", 8) && in_read(b, l, 1)
        && same_bytes(l + 3, (u8 *)"NTFS    ", 8);
    give(l); return good_;
}
// in_power: the charger. This battery is worn out, so without the charger the PC may go off in the middle. 1 = it's in, or
// there's no way to know.
u64 in_power() { if (!exists(battery_seen()) || !battery_look()) return 1; return charger_in != 0; }

// ---- install
// in_yes: ask a question with y or n. In a task nobody can answer, so there it counts as asked and answered already.
u64 in_yes(u8 *question)
{
    show(question); show((u8 *)"  y or n: ");
    if (in_task) {
        show_line((u8 *)"y (he said so)");
        return 1;
    }
    while (1) {
        u64 k = key();
        if (k == 'y' || k == 'Y') {
            show_line((u8 *)"y");
            return 1;
        }
        if (k == 'n' || k == 'N' || k == ESC) {
            show_line((u8 *)"n");
            return 0;
        }
    }
}
u64 in_two_root;                                           // the pendrive's second part, if there is one
// in_programs: can the Golem that runs now be put there? The newest one if it is whole, or else the one that was started.
// in_golem: can the Golem that runs now be put there? The newest one if it's whole, or else the one that was started.
u8 *in_golem()
{
    u8 *n = (u8 *)"golem\\newest.efi"; u8 *t = read_file(n); u64 good_ = whole(t, file_size);
    give(t);
    if (good_ && started_as == 1) return n;
    return running_file();
}

// in_look: look at the disk and say what the install would do to it. Nothing is written.
void in_look()
{
    // (Golem lives in this PC already: then whoever types this most likely wants a pendrive)
    if (on_disk()) {
        show_line((u8 *)"install: Golem lives on this PC's disk already. For a pendrive of Golem's own, type: install pendrive");
        return;
    }
    if (!in_find()) { show((u8 *)"install: "); show_line(in_why); return; }
    disk();
    show_line((u8 *)"\nWHAT \"install start\" WOULD DO WITH THIS DISK: EVERYTHING ON IT GOES, Windows and all files. Golem gets all of it:");
    show((u8 *)"  1  GOLEM6       "); part_size(IN_ONE);
    show((u8 *)"   Golem, and your texts\n  2  GOLEM ROOMS  "); part_size(in_two_end + 1 - in_two);
    show_line((u8 *)"   disks and saves of the rooms");
    show_line((u8 *)"Then all that is on this pendrive is copied there, and compared. The pendrive stays as it is, and goes on starting.");
    show_line((u8 *)"Golem can't read Windows' files. What you want to keep from it has to be copied away IN WINDOWS first.");
    show_line((u8 *)"(Only looked at. Nothing was written.)");
}
// in_fill: steps 3 and 4: the files, and the line in the firmware's list.
void in_fill()
{
    u64 step = 0; u64 h = in_part(1, &step); u64 to = 0;
    if (h) to = part_top(h);
    if (!to || !in_memory()) {
        show_line((u8 *)"install: the firmware doesn't show the new part yet. Restart, start from the PENDRIVE again, and type: install copy");
        return;
    }
    in_secrets = in_yes((u8 *)"Your GitHub token and the kept Wi-Fi keys too? (Without them: no updates until you type them in again)");
    in_two_root = two_find(); u64 rooms = 0;
    if (in_two_root) rooms = in_yes((u8 *)"The rooms' disks and saves too? (They can be big: some minutes for each GB)");
    in_files = 0; in_bytes = 0; in_bad = 0; in_only_yours = 0; show((u8 *)"Copying, and comparing each file "); alarm_clock(300);
    in_all(root, to, (u8 *)"", (u8 *)"", 0);
    if (rooms) {
        u64 s2 = 0; u64 h2 = in_part(2, &s2); u64 to2 = 0;
        if (h2) to2 = part_top(h2);
        if (to2) {
            in_all(in_two_root, to2, (u8 *)"", (u8 *)"", 0); ask(to2, 16, to2, 0, 0, 0, 0, 0);
        } else in_bad++;
    }
    // the first file that is started: the Golem that runs now
    u8 *g = in_golem(); u64 f = open_in(to, (u8 *)"EFI", 3, 1, 1);
    if (f) close(f);
    f = open_in(to, (u8 *)"EFI\\BOOT", 3, 1, 1);
    if (f) close(f);
    u64 starts_ = in_file(root, to, g, (u8 *)"EFI\\BOOT\\BOOTX64.EFI");
    ask(to, 16, to, 0, 0, 0, 0, 0); in_settled(); alarm_clock(0); show((u8 *)"\n  ");
    show_number(in_files); show((u8 *)" files, "); show_number(in_bytes / 1048576);
    show_line((u8 *)" MB, all compared with the pendrive.");
    if (in_bad) { show_number(in_bad); show_line((u8 *)" files are NOT there. To try them again: install copy"); }
    if (!starts_) {
        show_line((u8 *)"install: the file that starts Golem couldn't be written. The disk won't start. Try: install copy");
        return;
    }
    if (in_yes((u8 *)"Shall Golem on the disk stand first in the PC's own list of what it starts? (This writes one line into the firmware's settings)")) {
        if (in_entry(step)) show_line((u8 *)"  It stands there, first.");
        else show_line((u8 *)"  The firmware didn't take it. Most PCs find Golem on the disk anyway; else choose the disk with F12 at the start.");
    }
    if (!in_bad) show_line((u8 *)"\nGOLEM IS ON THE DISK. Now: off, pull out the pendrive, and switch the PC on. KEEP THE PENDRIVE: it's the way back.");
}
// in_start: the install itself. First every reason to refuse (a task, no power, the wrong disk), then the question, then: lists,
// the empty part, all files, each one compared, and only then it's called good.
void in_start()
{
    if (!in_task && (record || play || quiet)) { show_line((u8 *)"install: only you, at the keys. Never from a task."); return; }
    if (!in_task && page_text) page_drop();
    if (root_pc && !home_in_memory()) {
        show_line((u8 *)"install: your files are on the disk of this PC, and it would erase them. Nothing was written."); return;
    }
    if (!in_find()) { show((u8 *)"install: "); show_line(in_why); return; }
    in_look(); if (!in_disk || !orders_start()) return;
    if (!in_power()) {
        show_line((u8 *)"install: PUT THE CHARGER IN FIRST. This battery is worn out, and the PC could go off in the middle. Nothing was written.");
        return;
    }
    if (in_task && (!in_today() || !in_is_that_disk())) {
        show_line((u8 *)"install: this isn't the disk or the day that a task may do it. Nothing was written.");
        return;
    }
    if (!in_task) {
    show_line((u8 *)"\nTHIS CAN'T BE UNDONE. Type exactly this, or anything else to stop:   erase the whole disk");
    u8 t[256]; t[0] = 0; u8 *h = history; history = 0; u64 went = read_line(t, 256, 600000);
    history = h;
    if (went != 1 || !same(t, (u8 *)"erase the whole disk")) { show_line((u8 *)"Nothing was written."); return; }
    }
    // 1. The old list, kept.
    u8 *keep_ = take(1048576); u64 good_ = keep_ != 0;
    for (u64 i = 0; good_ && i < 2048; i = i + IN_PIECE) good_ = in_read(i, keep_ + i * 512, IN_PIECE);
    make_folder((u8 *)"golem");
    if (good_) good_ = write_file((u8 *)"golem\\old-disk-front.bin", keep_, 1048576);
    if (good_) good_ = in_read(in_last - 32, keep_, 33) && write_file((u8 *)"golem\\old-disk-end.bin", keep_, 33 * 512);
    give(keep_);
    if (!good_) {
        show_line((u8 *)"install: the disk's old list couldn't be kept on the pendrive (is it full?). Nothing was written on the disk.");
        return;
    }
    // 2. The firmware lets go of the parts that are there, and the new ones are made.
    alarm_clock(900); ask(boot, 272, in_handle, 0, 0, 0, 0, 0); u64 same_ = 0;
    ask(boot, 152, in_handle, (u64)name_disk, (u64)&same_, 0, 0, 0);
    if (same_ != in_disk) {
        ask(boot, 264, in_handle, 0, 0, 1, 0, 0); u64 was = in_last;
        if (!in_find() || in_last != was) {
            alarm_clock(0);
            show_line((u8 *)"install: the disk went away. Nothing was written on it.");
            return;
        }
    }
    in_armed = 1; u64 n = ticks() & 0xffffffff; show((u8 *)"Making the two parts ");
    good_ = in_fat(in_two, in_two_end, part_name(), 1, n)
        && in_fat(IN_FIRST, IN_FIRST + IN_ONE - 1, (u8 *)"GOLEM6     ", 0, n ^ 0x5a5a5a5a) && in_lists();
    in_armed = 0; alarm_clock(0);
    if (!good_) {
        show_line((u8 *)"\ninstall: a piece of the disk wasn't as it should be after writing. The disk may be broken. Golem goes on from the pendrive as before; to try again: install start");
        return;
    }
    show_line((u8 *)"done.");
    // The firmware looks at the disk anew.
    ask(boot, 272, in_handle, 0, 0, 0, 0, 0); ask(boot, 264, in_handle, 0, 0, 1, 0, 0); in_fill();
}
void stick_start();                                        // further down: carapace/disk/stick.c
// install: the command: look (also with no word), start, pendrive, and copy, which brings only the files again.
void install(u8 *w)
{
    if (!*w || same(w, (u8 *)"look")) in_look();
    else if (same(w, (u8 *)"start")) in_start();
    else if (same(w, (u8 *)"pendrive")) stick_start();
    else if (same(w, (u8 *)"by task: erase the whole disk")) {
        if (record && !play) {
            in_task = 1; in_start(); in_task = 0;
        } else show_line((u8 *)"install: by hand it's: install start");
    }
    else if (same(w, (u8 *)"copy by task") && record && !play && in_today()) {
        u64 s = 0; in_task = 1;
        if (!in_find()) {
            show((u8 *)"install: "); show_line(in_why);
        } else if (in_part(1, &s)) in_fill();
        else show_line((u8 *)"install: the disk isn't divided for Golem yet");
        in_task = 0;
    }
    else if (same(w, (u8 *)"copy")) {
        if (record || play || quiet) {
            show_line((u8 *)"install: only you, at the keys. Never from a task.");
            return;
        }
        if (page_text) page_drop();
        u64 s = 0;
        if (root_pc) show_line((u8 *)"install copy: not from a pendrive of Golem's own. Your files are on the PC already.");
        else if (!in_find()) {
            show((u8 *)"install: "); show_line(in_why);
        } else if (!in_part(1, &s)) show_line((u8 *)"install: the disk isn't divided for Golem yet. First: install start");
        else in_fill();
    }
    else show_line((u8 *)"install: alone (only looks), install pendrive, install start, install copy");
}
