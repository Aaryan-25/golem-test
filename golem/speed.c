// golem/speed.c: the processor's faster mode
//
// The Dell's processor usually works at 1100 MHz, and can go up to 2400 for as long as it stays cool. The firmware leaves that
// off; a system like Windows switches it on. Here Golem does it, at every start: it asks the processor how fast it can go, and
// tells it to go there.
//
// THE HEAT: every two seconds a tiny program (o_watch below) looks how hot the processor is, whatever is running. Above 85 C (a
// setting) it goes back to the usual speed, and below 70 C it's fast again. (By itself the processor would only slow down at 105
// C.)
//
// THE NET: the settings lie inside the processor. If it doesn't know a setting, or doesn't want the number, it doesn't say no: it
// stops what is running and calls the firmware's "something went wrong" program, and that is the end of everything until you hold
// the power button. So for the moment of the order we put our own program in that place (o_no): it only notes "it said no", and
// goes on behind the order. And there's a note on the pendrive, golem\speed-trying, while it tries: if the PC freezes in spite of
// all, the next start sees the note and leaves the speed alone.
//
// "speed" says how it is, "speed off" and "speed on" switch it, and it stays that way (golem\speed-off).

// Orders that our C has no words for, written the way the processor reads them. Each is given up to four things, in the boxes
// rcx, rdx, r8, r9.
u8 o_see[4] = { 0x0f, 0x01, 0x09, 0xc3 };    // where is the list of what to do when something happens? Write it to rcx (sidt)
// the net: step over the order that went wrong (it is 2 bytes long), and note a 1 in the box r11
u8 o_no[17] = { 0x48, 0x83, 0xc4, 0x08, 0x48, 0x83, 0x04, 0x24, 0x02, 0x41, 0xbb, 0x01, 0x00, 0x00, 0x00, 0x48, 0xcf };
// Change setting number rcx to rdx. First our own list comes in the place of the usual one (r8 = ours; the usual one is kept at
// r9), and afterwards the usual one is put back. The answer: 0 = done, 1 = it said no.
u8 o_write[31] = {
    0x9c, 0xfa, 0x41, 0x0f, 0x01, 0x09, 0x41, 0x0f, 0x01, 0x18, 0x45, 0x31, 0xdb, 0x48, 0x89, 0xd0, 0x48, 0xc1, 0xea, 0x20, 0x0f,
        0x30, 0x41, 0x0f,
    0x01, 0x19, 0x9d, 0x4c, 0x89, 0xd8, 0xc3
};
// Read setting number rcx, and write it to the place rdx. The same net, the same answer.
u8 o_read[39] = {
    0x9c, 0xfa, 0x41, 0x0f, 0x01, 0x09, 0x41, 0x0f, 0x01, 0x18, 0x45, 0x31, 0xdb, 0x49, 0x89, 0xd2, 0x0f, 0x32, 0x41, 0x0f, 0x01,
        0x19, 0x48, 0xc1,
    0xe2, 0x20, 0x89, 0xc0, 0x48, 0x09, 0xd0, 0x49, 0x89, 0x02, 0x9d, 0x4c, 0x89, 0xd8, 0xc3
};
// The watcher. rdx is where its numbers are: 0 the setting for fast   8 the setting for usual   16 it is too hot when fewer
// degrees than this are left   24 it is cool again when more than this are left   32 is it slowed down now?   40 how many times
// it was   48 the fewest degrees that were ever left
u8 o_watch[89] = {
    0x49, 0x89, 0xd0, 0xb9, 0x9c, 0x01, 0x00, 0x00, 0x0f, 0x32, 0xc1, 0xe8, 0x10, 0x83, 0xe0, 0x7f, 0x49, 0x3b, 0x40, 0x30, 0x73,
        0x04, 0x49, 0x89,
    0x40, 0x30, 0x49, 0x83, 0x78, 0x20, 0x00, 0x75, 0x18, 0x49, 0x3b, 0x40, 0x10, 0x73, 0x31, 0x49, 0xc7, 0x40, 0x20, 0x01, 0x00,
        0x00, 0x00, 0x49,
    0xff, 0x40, 0x28, 0x49, 0x8b, 0x40, 0x08, 0xeb, 0x11, 0x49, 0x3b, 0x40, 0x18, 0x76, 0x19, 0x49, 0xc7, 0x40, 0x20, 0x00, 0x00,
        0x00, 0x00, 0x49,
    0x8b, 0x00, 0x48, 0x89, 0xc2, 0x48, 0xc1, 0xea, 0x20, 0xb9, 0x99, 0x01, 0x00, 0x00, 0x0f, 0x30, 0xc3
};
enum { O_SEE = 0, O_NO = 16, O_WRITE = 48, O_READ = 96, O_WATCH = 144, O_SIZE = 256 };
enum { W_FAST = 0, W_USUAL = 8, W_HOT = 16, W_COOL = 24, W_SLOWED = 32, W_TIMES = 40, W_LEAST = 48 };
// (the two temperatures: heat_slow and heat_fast, golem/keeps/wishes.c. As they came: 85 and 70 degrees)
// The settings we use, by their numbers in Intel's books.
enum { S_KINDS = 0xce, S_WANT = 0x199, S_HEAT = 0x19c, S_HOTTEST = 0x1a2, S_SWITCHES = 0x1a0, S_FASTEST = 0x1ad };

u64 speed_orders, speed_notes, speed_timer;                // where the orders are; the watcher's numbers and our list; its timer
u64 speed_on;                                              // 1 = the faster mode is on
u8 speed_why[200];                                         // if not: why

// speed_net: put the orders into memory that may be run, and make our own list: a copy of the usual one, only number 13 ("that's
// not allowed") leads to o_no.
u64 speed_net()
{
    if (speed_orders) return 1;
    if (ask(boot, 64, 1, O_SIZE, (u64)&speed_orders, 0, 0, 0)) { speed_orders = 0; return 0; }
    u8 *o = (u8 *)speed_orders; copy(o + O_SEE, o_see, 4); copy(o + O_NO, o_no, 17);
    copy(o + O_WRITE, o_write, 31); copy(o + O_READ, o_read, 39); copy(o + O_WATCH, o_watch, 89);
    speed_notes = (u64)take(4352); if (!speed_notes) { give(o); speed_orders = 0; return 0; }
    u64 usual = speed_notes + 64; u64 ours = speed_notes + 80; u64 list_ = speed_notes + 128;
    firmware_function see = (firmware_function)(speed_orders + O_SEE);
    see(usual, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    u64 n = get16(usual) + 1; if (n > 4096 || n < 224) { give(o); give((u8 *)speed_notes); speed_orders = 0; return 0; }
    // (each line has 16 bytes; the place is cut in three)
    copy((u8 *)list_, (u8 *)get64(usual + 2), n); u64 line_ = list_ + 13 * 16;
    u64 to = speed_orders + O_NO; put16(line_, to); put16(line_ + 6, to >> 16);
    put32(line_ + 8, to >> 32);
    put16(ours, n - 1); put64(ours + 2, list_); return 1;
}
// setting_read, setting_write: with the net. 1 = it went well, 0 = the processor said no.
u64 setting_read(u64 which, u64 *to)
{
    firmware_function go = (firmware_function)(speed_orders + O_READ);
    return go(which, (u64)to, speed_notes + 80, speed_notes + 64, 0, 0, 0, 0, 0, 0) == 0;
}
// setting_write: write one of the processor's own settings. If the processor refuses, our net catches that, and the answer is 0
// instead of a frozen PC.
u64 setting_write(u64 which, u64 n)
{
    firmware_function go = (firmware_function)(speed_orders + O_WRITE);
    return go(which, n, speed_notes + 80, speed_notes + 64, 0, 0, 0, 0, 0, 0) == 0;
}

// speed_measure: how fast does it really run, in MHz? Two counters inside: one counts at the usual speed, one at the real one.
// Let it work a moment, and compare. 0 = it has no such counters.
u64 speed_usual;                                           // its usual speed in MHz, found on the way
u64 speed_measure(u64 thousandths)
{
    if (!orders_start()) return 0;
    u8 c[16]; fill(c, 0, 16); do_order(48, 0, (u64)c); if (get32((u64)c) < 6) return 0;
    do_order(48, 6, (u64)c); if (!(c[8] & 1)) return 0;
    u64 s = ticks(); pause(20); u64 each = (ticks() - s) / 20 + 1; speed_usual = each / 1000;
    u64 a = do_order(80, 0xe8, 0); u64 m = do_order(80, 0xe7, 0); s = ticks(); u64 x = 1;
    while (ticks() - s < each * thousandths) for (u64 i = 0; i < 1000; i++) x = x * 31 + i;
    a = do_order(80, 0xe8, 0) - a; m = do_order(80, 0xe7, 0) - m + (x == 0); if (m < 1000) return 0;
    return each * (a / 100) / (m / 100) / 1000;
}

// speed_heat: tell the watcher the two temperatures. It counts the other way round: how many degrees are left until the
// processor would protect itself (speed_hottest). 0 = the faster mode was never on, so there's no watcher.
u64 speed_hottest;
void speed_heat()
{
    if (!speed_hottest) return;
    put64(speed_notes + W_HOT, speed_hottest - heat_slow); put64(speed_notes + W_COOL, speed_hottest - heat_fast);
}
// speed_not: remember why the faster mode isn't on, for whoever asks with speed.
void speed_not(u8 *why) { speed_why[0] = 0; add(speed_why, why); }
// speed_fast: switch it on. Every step can say no; then everything stays as it was, and speed_why says why.
void speed_fast()
{
    speed_on = 0; if (!orders_start() || !speed_net()) { speed_not((u8 *)"there wasn't enough memory"); return; }
    u8 c[16]; fill(c, 0, 16); do_order(48, 0, (u64)c); u64 most = get32((u64)c);
    if (!same_bytes(c + 4, (u8 *)"Genu", 4) || most < 6) {
        speed_not((u8 *)"this isn't an Intel processor that Golem knows");
        return;
    }
    do_order(48, 1, (u64)c); u64 can = c[8] >> 7 & 1; do_order(48, 6, (u64)c);
    if (!can || !(c[0] & 1) || !(c[8] & 1)) {
        speed_not((u8 *)"this processor can't change its speed, or doesn't tell its heat");
        return;
    }
    u64 kinds = 0; u64 fastest = 0; u64 switches = 0; u64 hottest = 0; u64 want = 0;
    if (!setting_read(S_KINDS, &kinds) || !setting_read(S_FASTEST, &fastest) || !setting_read(S_SWITCHES, &switches)
        || !setting_read(S_HOTTEST, &hottest) || !setting_read(S_WANT, &want)) {
        speed_not((u8 *)"this processor doesn't know these settings");
        return;
    }
    u64 usual = kinds >> 8 & 255; u64 fast = fastest & 255; hottest = hottest >> 16 & 127;
    if (!usual || fast <= usual || fast > 80 || hottest < 90 || hottest > 115) {
        speed_not((u8 *)"this processor has no faster mode");
        return;
    }
    // Two switches: 16 = its speed may be changed at all, 38 = "no faster mode".
    u64 right = switches | 1 << 16;
    if (right >> 38 & 1) right = right - ((u64)1 << 38);
    if (right != switches && !setting_write(S_SWITCHES, right)) {
        speed_not((u8 *)"the firmware has locked it");
        return;
    }
    if (!setting_write(S_WANT, fast << 8)) { speed_not((u8 *)"the processor said no"); return; }
    u64 w = speed_notes; put64(w + W_FAST, fast << 8); put64(w + W_USUAL, usual << 8);
    speed_hottest = hottest; speed_heat();
    put64(w + W_SLOWED, 0); put64(w + W_TIMES, 0); put64(w + W_LEAST, 127);
    // Without the watcher it isn't left on.
    if (!speed_timer && ask(boot, 80, 0x80000200, 8, speed_orders + O_WATCH, w, (u64)&speed_timer, 0)) speed_timer = 0;
    if (!speed_timer || ask(boot, 88, speed_timer, 1, 20000000, 0, 0, 0)) {
        setting_write(S_WANT, usual << 8);
        speed_not((u8 *)"the heat can't be watched, so it isn't safe");
        return;
    }
    speed_on = 1; speed_why[0] = 0; ear_part((u8 *)"speed", (u8 *)"made fast", (u8 *)"processor", 0);
}
// speed_slow: back to the usual speed, and the watcher rests.
void speed_slow()
{
    if (speed_on) {
        ask(boot, 88, speed_timer, 0, 0, 0, 0, 0);
        setting_write(S_WANT, get64(speed_notes + W_USUAL));
        ear_part((u8 *)"speed", (u8 *)"made slow", (u8 *)"processor", 0);
    }
    speed_on = 0;
}

// speed_begin: at every start.
// speed_note: the note that lies there while the faster mode is switched on.
u8 *speed_note() { return (u8 *)"golem\\speed-trying"; }
// speed_begin: switch the faster mode on at the start. First a file says "trying": if the PC freezes now, the next start finds it
// and leaves the mode off.
void speed_begin()
{
    if (exists((u8 *)"golem\\speed-off")) { speed_not((u8 *)"you switched it off"); return; }
    if (exists(speed_note())) { speed_not((u8 *)"the PC froze when it was tried last time. To try again: speed on"); return; }
    make_folder((u8 *)"golem");
    if (!write_file(speed_note(), (u8 *)"trying\n", 7)) {
        speed_not((u8 *)"the pendrive can't be written to");
        return;
    }
    speed_fast(); if (speed_on) speed_measure(20);         // let it work a moment while the note is still there
    delete(speed_note());
}

// speed_words: how it is, in one or two sentences.
void speed_words(u8 *to)
{
    if (!speed_on) { add(to, (u8 *)"The faster mode is off: "); add(to, speed_why); add(to, (u8 *)". "); return; }
    u64 n = get64(speed_notes + W_TIMES); add(to, (u8 *)"The faster mode is on. ");
    if (!n) {
        add(to, (u8 *)"It never got above "); add_number(to, heat_slow, 0);
        add(to, (u8 *)" C since the start. ");
        return;
    }
    add(to, (u8 *)"It got above "); add_number(to, heat_slow, 0); add(to, (u8 *)" C ");
    add_number(to, n, 0);
    add(to, (u8 *)" times, and went back to its usual speed until it was cool again. ");
    if (get64(speed_notes + W_SLOWED)) add(to, (u8 *)"Just now it's cooling down. ");
}
// speed: what happens when you type it.
void speed(u8 *what)
{
    if (same(what, (u8 *)"off")) {
        write_file((u8 *)"golem\\speed-off", (u8 *)"off\n", 4); speed_slow();
        speed_not((u8 *)"you switched it off");
    }
    if (same(what, (u8 *)"on")) { delete((u8 *)"golem\\speed-off"); delete(speed_note()); if (!speed_on) speed_begin(); }
    u8 t[500]; t[0] = 0; speed_words(t); show_line(t); u64 now = speed_measure(200);
    if (!now) {
        show_line((u8 *)"This processor doesn't tell how fast it runs.");
        return;
    }
    show((u8 *)"When it works it runs at "); show_number(now);
    show((u8 *)" MHz; its usual speed is "); show_number(speed_usual); show_line((u8 *)" MHz.");
    u8 c[16]; do_order(48, 6, (u64)c);
    if (c[0] & 1) {
        u64 top = do_order(80, S_HOTTEST, 0) >> 16 & 127; show((u8 *)"Its heat now: ");
        show_number(top - (do_order(80, S_HEAT, 0) >> 16 & 127)); show_line((u8 *)" C.");
    }
}
