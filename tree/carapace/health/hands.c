// carapace/health/hands.c: the screen and the keys, which only you can judge; the internet, and Golem itself
// (It belongs to carapace/health/found.c, which says what all of it is about.)

// ---- The screen and the keys: only your eyes and fingers can tell
//
// health_screen: the whole screen
// in one colour, then the next. A dot that never changes is broken.
void health_screen()
{
    if (record && !play) { show_line((u8 *)"health screen: that needs your eyes, not a task"); return; }
    if (page_text) page_drop();
    u64 p = 0;
    if (ask(boot, 320, (u64)name_picture, 0, (u64)&p, 0, 0, 0)) {
        show_line((u8 *)"health screen: this screen can't be painted"); return;
    }
    u64 about = get64(get64(p + 24) + 8); u8 dot[8]; put64((u64)dot, 0);
    firmware_function paint = (firmware_function)get64(p + 16);
    for (u64 i = 0; i < 6; i++) {
        u64 c = 0; if (i == 1) c = 0xffffff; if (i == 2) c = 0xff0000; if (i == 3) c = 0x00ff00; if (i == 4) c = 0x0000ff;
        if (i == 5) c = 0x808080;
        put32((u64)dot, c); paint(p, (u64)dot, 0, 0, 0, 0, 0, get32(about + 4), get32(about + 8), 0); if (key() == ESC) break;
    }
    clear();
    show_line((u8 *)"Black, white, red, green, blue, grey. Was there a dot or a line that never changed? Then the screen is broken there.");
}
// health_keys: press them one after the other, and see if each one arrives.
void health_keys()
{
    // Only by hand. The plain screen is needed, because every key has to arrive here.
    if (record && !play) { show_line((u8 *)"health keys: that needs your fingers, not a task"); return; }
    if (page_text) page_drop();
    show_line((u8 *)"Press every key once. What arrives is shown. Esc: enough. (Shift, Ctrl, Alt and Fn alone never arrive: the firmware keeps those to itself.)");
    u8 *had = take(512); u64 n = 0; if (!had) return;
    // Show the name of each key, and count how many different ones there were.
    while (1) {
        u64 k = key(); if (k == ESC) break;
        if (k < 512) { if (!had[k]) n++; had[k] = 1; }
        if (k > 32 && k < 127) { u8 c = (u8)k; show_n(&c, 1); }
        else if (k == 32) show((u8 *)"space");
        else if (k == 13) show((u8 *)"enter");
        else if (k == 8) show((u8 *)"backspace");
        else if (k == 9) show((u8 *)"tab");
        else if (k == UP) show((u8 *)"up");
        else if (k == DOWN) show((u8 *)"down");
        else if (k == LEFT) show((u8 *)"left");
        else if (k == RIGHT) show((u8 *)"right");
        else if (k == HOME) show((u8 *)"home");
        else if (k == END) show((u8 *)"end");
        else if (k == DELETE) show((u8 *)"delete");
        else if (k == PAGE_UP) show((u8 *)"page-up");
        else if (k == PAGE_DOWN) show((u8 *)"page-down");
        else if (k >= 267 && k <= 278) { show((u8 *)"F"); show_number(k - 266); }
        else { show((u8 *)"number-"); show_number(k); }
        show((u8 *)" ");
    }
    give(had); show((u8 *)"\n"); show_number(n);
    show_line((u8 *)" different keys arrived. If one is missing here, it's broken, or the firmware doesn't pass it on.");
}

// ---- The internet
// say_ms: how long it took, in brackets.
void say_ms(u64 s) { say_((u8 *)" ("); say_number(since(s)); say_((u8 *)" ms). "); }
// health_internet: try the way out: get online, ask GitHub something, and say how long that took. 1 = it worked.
u64 health_internet()
{
    u8 *part_ = (u8 *)"Internet"; usb_look(0);
    if (!control && !wifi_fits_kept()) {
        say_((u8 *)"No phone is plugged in, or its USB tethering is off, and no Wi-Fi is kept, so it couldn't be tried.");
        health_says((u8 *)"unknown", part_); return 0;
    }
    u64 s = ticks(); quiet = 1; quiet_note[0] = 0; quiet_at = 0; u64 went = go_online(0); quiet = 0;
    if (!went) {
        say_((u8 *)"The phone or the Wi-Fi gives no internet: "); say_(quiet_note); health_says((u8 *)"look", part_); return 0;
    }
    say_((u8 *)"The phone or the Wi-Fi gave an address"); say_ms(s); s = ticks();
    if (!find((u8 *)"api.github.com")) {
        say_((u8 *)"But names can't be looked up."); health_says((u8 *)"look", part_); return 0;
    }
    say_((u8 *)"A name was looked up"); say_ms(s); s = ticks();
    if (!tls_open((u8 *)"api.github.com")) {
        say_((u8 *)"But there's no sealed connection to GitHub: "); say_(trouble); health_says((u8 *)"look", part_); return 0;
    }
    say_((u8 *)"The sealed connection to GitHub works"); say_ms(s); tls_close(); health_says((u8 *)"fine", part_); return 1;
}

// ---- Golem itself
// health_golem: which Golem runs, whether all six programs open, and whether one is set aside.
void health_golem()
{
    u8 *verdict = (u8 *)"fine"; say_((u8 *)"This is Golem "); say_number(VERSION); say_((u8 *)", "); say_(who_started());
    say_((u8 *)". ");
    if (exists((u8 *)"golem\\failed")) {
        verdict = (u8 *)"look"; say_((u8 *)"The newest one didn't finish starting, so it's set aside until the next update. ");
    }
    for (u64 i = 1; i < PROGRAMS; i++) {
        if (!exists(in_folder(program(i), (u8 *)"newest.efi"))) {
            verdict = (u8 *)"look"; say_(program(i)); say_((u8 *)" isn't there. ");
        }
        else if (exists(in_folder(program(i), (u8 *)"failed"))) {
            verdict = (u8 *)"look"; say_((u8 *)"The newest "); say_(program(i));
            say_((u8 *)" didn't open, so the one before it is used. ");
        }
    }
    u8 *t = read_file((u8 *)"golem\\log.txt"); u64 starts_ = 0; u64 not_sent = 0;
    for (u8 *p = t; p && *p; p++) {
        if (starts(p, (u8 *)"started after the update")) starts_++; if (starts(p, (u8 *)"NOT sent")) not_sent++;
    }
    give(t);
    if (starts_) { say_((u8 *)"The log knows "); say_number(starts_); say_((u8 *)" starts after an update that went well. "); }
    if (not_sent) { say_number(not_sent); say_((u8 *)" reports couldn't be sent. "); }
    if (same(verdict, (u8 *)"fine")) say_((u8 *)"All its programs open.");
    health_says(verdict, (u8 *)"Golem itself");
}
