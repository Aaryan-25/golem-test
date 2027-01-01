// drivers/wifi/wifi.c: beginning and ending, and looking who is there
// (It belongs to drivers/wifi/chip.c, which says what all of it is about.)

// ---- Beginning and ending

// wf_note: the file that says "trying".
u8 *wf_note() { return (u8 *)"golem\\wifi-trying"; }
// wf_stuck: how often in a row did the PC stop in the middle of it? The note counts. Mostly that's somebody who switched the
// laptop off just then (joining by itself takes ten seconds). Three times or more may mean that something really hangs. Then
// Golem goes on trying, but seldom (wifi_again), and says so. It never gives up: it once did, without a word, and the Dell stayed
// offline.
enum { STUCK_MOST = 3 };
u64 wf_stuck()
{
    u8 *t = read_file(wf_note()); if (!t) return 0; u64 n = 1; if (is_number(t[0])) n = t[0] - '0'; give(t); return n;
}
// wf_find: the chip, or a word about why not.
u64 wf_find()
{
    wf_chip = chip_of_kind(0x0280); if (!wf_chip) { show_line((u8 *)"wifi: this PC has no Wi-Fi chip"); return 0; }
    if ((chip_card(wf_chip, CARD_NUMBERS) & 0xffff) != 0x8086) {
        show_line((u8 *)"wifi: it isn't one of Intel's, and Golem only knows those"); return 0;
    }
    return 1;
}
// wf_begin: note, alarm clock, memory. 1 = the chip may be used. Afterwards always wf_end.
u64 wf_begin()
{
    if (!wf_find()) return 0;
    u64 which = chip_card(wf_chip, CARD_NUMBERS) >> 16;
    if (which != 0x095a && which != 0x095b) {
        show_line((u8 *)"wifi: this is another chip than the Dell's, and the file doesn't fit it"); return 0;
    }
    u64 stuck = wf_stuck();
    if (stuck > 8) stuck = 8;                              // (one digit)
    if (!wf_need_file()) { show((u8 *)"wifi: "); show_line(wf_why); return 0; }
    make_folder((u8 *)"golem"); u8 count[2]; count[0] = (u8)(stuck + 49); count[1] = 0;
    if (!write_file(wf_note(), count, 1)) {
        show_line((u8 *)"wifi: the pendrive can't be written to, so it isn't tried"); return 0;
    }
    wf_block = 0xffffffff;
    if (ask(boot, 40, 1, 4, WB_ALL / 4096, (u64)&wf_block, 0, 0)) {
        wf_block = 0; delete(wf_note()); show_line((u8 *)"wifi: there isn't enough memory"); return 0;
    }
    fill((u8 *)wf_block, 0, WB_ALL); alarm_clock(120);
    // Allow it: its places may be used (2), it may read and write memory by itself (4). And its wire to the processor is cut
    // (0x400): we look for news ourselves, nobody else would understand it.
    wf_was = chip_card(wf_chip, CARD_SWITCHES); ask(wf_chip, 120, wf_chip, 2, 0x600, 0, 0, 0);
    u8 b[8]; put64((u64)b, (chip_card(wf_chip, CARD_SWITCHES) & 0xffff) | 0x400);
    ask(wf_chip, 56, wf_chip, 1, CARD_SWITCHES, 1, (u64)b, 0); return 1;
}
// wf_end: the chip asleep, everything as it was. The memory only goes back if the chip has really let go of it.
// wf_safe: it went well: the note away, and the alarm clock back to what it was.
// (Inside a task the alarm clock goes on. And while auto looks, or puts an update in, alarm_clock(0) goes back to auto's own:
// golem/tools.c, alarm_under.)
void wf_safe() { delete(wf_note()); if (record || quiet) alarm_clock(1800); else alarm_clock(0); }
// wf_end: stop the chip, and put its card back as the firmware had it.
void wf_end()
{
    u64 stopped = wf_stop(); if (!(wf_was & 4)) ask(wf_chip, 120, wf_chip, 3, 0x400, 0, 0, 0);
    if (!(wf_was & 2)) ask(wf_chip, 120, wf_chip, 3, 0x200, 0, 0, 0);
    u8 b[8]; u64 now = chip_card(wf_chip, CARD_SWITCHES) & 0xfbff; put64((u64)b, now | (wf_was & 0x400));
    ask(wf_chip, 56, wf_chip, 1, CARD_SWITCHES, 1, (u64)b, 0);
    if (stopped) ask(boot, 48, wf_block, WB_ALL / 4096, 0, 0, 0, 0);
    else show_line((u8 *)"(the chip didn't say that it stopped, so its memory stays its own until the next start)");
    wf_block = 0; wf_safe();
}
void wf_tell(u8 *t);                                       // further down: drivers/wifi/join.c: how far joining came
// wf_word: a few words and a number, for the lines below.
void wf_word(u8 *t, u8 *words, u64 n)
{
    add(t, words); u64 k = length(t);
    for (u64 i = 0; i < 8; i++) {
        u64 d = n >> (28 - i * 4) & 15; u8 c = (u8)('0' + d); if (d > 9) c = (u8)('a' + d - 10); t[k + i] = c;
    }
    t[k + 8] = 0;
}
// wf_failed: what went wrong, on the screen, and in golem\wifi-last.txt, so that a task can fetch it. (Never a name or a
// password.)
void wf_failed()
{
    u8 t[900]; t[0] = 0; add(t, (u8 *)"wifi: "); add(t, wf_why); wf_word(t, (u8 *)"\n  (news ", wf_get(WF_NEWS));
    wf_word(t, (u8 *)", rows ", wf_get(WF_ROWS)); wf_word(t, (u8 *)", power ", wf_get(WF_POWER));
    wf_word(t, (u8 *)", ready ", wf_get(WF_READY)); add(t, (u8 *)", letters "); add_number(t, wf_letters, 0);
    add(t, (u8 *)", boxes "); add_number(t, wf_box, 0); wf_tell(t); add(t, (u8 *)")\n");
    // Its program keeps a diary: the first number says that there is something in it, the second which error it was, and further
    // on stands the last letter it read. For whoever looks for the mistake.
    if (wf_diary && wf_get(WF_NEWS) & WF_BROKE) {
        wf_put(0x40c, wf_diary); add(t, (u8 *)"  its diary:"); for (u64 i = 0; i < 40; i++) wf_word(t, (u8 *)" ", wf_get(0x41c));
        add(t, (u8 *)"\n");
    }
    show(t); make_folder((u8 *)"golem"); write_file((u8 *)"golem\\wifi-last.txt", t, length(t));
}

// wifi_look: only wake it, read three numbers, and let it sleep again. Needs no file.
void wifi_look()
{
    if (!wf_find()) return;
    // its places may be used
    chip_line(wf_chip); u64 was = chip_card(wf_chip, CARD_SWITCHES); ask(wf_chip, 120, wf_chip, 2, 0x200, 0, 0, 0);
    if (!wf_owned()) show_line((u8 *)"wifi: the chip doesn't answer");
    else {
        wf_on(WF_POWER, WF_START); u64 up = wf_wait(WF_POWER, WF_CLOCK, 30); u64 p = wf_get(WF_POWER);
        show((u8 *)"  it says it is "); show_hex(wf_get(WF_WHO), 8); show((u8 *)", its radio "); show_hex(wf_get(WF_RADIO), 8);
        if (up) show_line((u8 *)", and it woke up"); else show_line((u8 *)", but it didn't wake up");
        if (p & WF_ALLOWED) show_line((u8 *)"  Its radio may be used. Next: wifi start");
        else show_line((u8 *)"  Its radio is switched off by the PC (a key, or the firmware's settings).");
        wf_off(WF_POWER, WF_START);
    }
    if (!(was & 2)) ask(wf_chip, 120, wf_chip, 3, 0x200, 0, 0, 0);
}
// wifi_start: give it its program and see whether it lives. In a report the last half of the address is left out: with it one
// could follow this laptop.
void wifi_start()
{
    if (!wf_begin()) return;
    if (wf_measure(0)) {
        show((u8 *)"It's alive. Its program is version "); show_number(wf_new >> 32); show((u8 *)".");
        // (the whole address: no photo of it)
        show_hex(wf_new & 0xffffffff, 8); show((u8 *)", its address "); if (!record) token_shown = 1;
        for (u64 i = 0; i < 6; i++) {
            if (i) show((u8 *)":"); if (record && i > 2) show((u8 *)"--"); else show_hex(wf_address[i], 2);
        }
        show((u8 *)"\n");
    } else wf_failed();
    wf_end();
}
