// drivers/power/nap.c: sleep: dark and at rest, until a key
// (It goes on in drivers/power/sleep.c.)
//
// Sleep: the screen goes dark, and the processor rests as deeply as it can, until you press a key
//
// WHAT THIS IS, AND WHAT IT ISN'T: when you close a laptop with Windows on it, nearly every chip loses its power, and only the
// memory stays awake ("S3"). On waking, every chip must be started again from nothing: that was the firmware's work, and it
// doesn't do it a second time for us. So that is not tried here, and nothing is written to the places that would do it.
// Instead everything stays on, but with as little to do as possible: the lamp behind the screen is off (that needs the most of
// all), Wi-Fi is left, the processor goes back to its usual speed, and rests. It costs more battery than true sleep, but nothing
// can get lost.
//
//   sleep         until a key is pressed         sleep again   if the PC stopped in the middle of it once: try it fully again
//   sleep test    5 seconds, by itself. Also inside a task; there the lamp only goes down to 10%, and Wi-Fi stays (the report needs it)
//   sleep look    what the firmware's tables say about true sleep. It only reads
//
// HOW DEEP CAN A PROCESSOR REST? With the order hlt it stops working, but stays warm and ready. Newer ones know a pair of orders,
// monitor and mwait: "watch this place in memory, and rest until somebody writes there, or something interrupts". With it goes a
// number that says how deep: at 20 (Intel calls it C6) a core puts its notes away and switches its own power off. Nobody ever
// writes to the place we give, so only an interruption wakes it: the firmware's clock, about 18 times a second. Then we look for
// a key. (On this family of processors the watching itself has a known mistake, a write isn't always noticed. That doesn't matter
// here, because we don't wait for one.) Still deeper numbers aren't used: they also switch off things around the processor.
//
// YOU MUST NEVER BE LEFT IN THE DARK. So:
//   - The lamp goes off all the way, its power too (nap_dark; that part isn't tried yet). Only inside a task, and after a sleep that went wrong, it goes down to 10%.
//   - First it rests for a moment with the lamp still on. If resting goes wrong, it goes wrong there, where you can see it.
//   - Any key ends it. Then the lamp's old number is written back and read again, several times if needed. If it's still dark after that, the PC is restarted: the firmware sets the lamp anew.
//   - The PC's alarm clock is set to 5 minutes, and set again every minute. If Golem hangs, nobody sets it, and the PC restarts.
//   - A note on the pendrive, golem\sleep-trying, is there as long as it sleeps. If the next sleep finds one, the last sleep ended badly: then only the gentle way is used (10%, and hlt).

// The deep rest, as the processor reads it. rcx = the place to watch, rdx = how deep. Like o_rest (golem/screen.c) it first looks
// whether it can be woken at all.
//    0: 9c              pushf                  7: 48 89 c8        mov  %rcx,%rax            14: 44 89 c0     mov  %r8d,%eax      (how deep)
//    1: 58              pop    %rax            a: 49 89 d0        mov  %rdx,%r8             17: 31 c9        xor  %ecx,%ecx
//    2: f6 c4 02        test   $0x2,%ah        d: 31 c9           xor  %ecx,%ecx           19: 0f 01 c9     mwait
//    5: 74 15           je     1c              f: 31 d2           xor  %edx,%edx            1c: c3           ret
//                                             11: 0f 01 c8        monitor                   (the place is in rax)
u8 o_nap[29] = { 0x9c, 0x58, 0xf6, 0xc4, 0x02, 0x74, 0x15, 0x48, 0x89, 0xc8, 0x49, 0x89, 0xd0, 0x31, 0xc9, 0x31, 0xd2, 0x0f, 0x01,
    0xc8, 0x44, 0x89, 0xc0, 0x31, 0xc9, 0x0f, 0x01, 0xc9, 0xc3 };
enum { NAP_WATCHED = 256, NAP_ROOM = 512, NAP_DEEPEST = 2, NAP_HLT = 255, NAP_TEST = 5000, NAP_C6 = 0x3fd };
u64 nap_at;                                                // where the order lies. The place to watch is 256 bytes behind it
u64 nap_how;                                               // how deep: 0 = 00 (C1), 1 = 10, 2 = 20 (C6). NAP_HLT = with hlt
u64 nap_wakes;                                             // how many times it was woken

// nap_choose: ask the processor what it knows (cpuid), before anything is tried. Deep is only allowed if its stopwatch goes on in
// there, and its own timer too: that one may be the firmware's clock, and if it stood still, nothing would wake us.
void nap_choose()
{
    nap_how = NAP_HLT; if (!orders_start()) return;
    u8 c[16]; fill(c, 0, 16); do_order(48, 0, (u64)c); u64 most = get32((u64)c);
    if (most < 6 || !same_bytes(c + 4, (u8 *)"Genu", 4)) return;
    do_order(48, 1, (u64)c); if (!(c[8] >> 3 & 1)) return;                    // does it know monitor and mwait?
    do_order(48, 6, (u64)c); u64 timer = c[0] >> 2 & 1;                       // does its timer always run?
    do_order(48, 0x80000000, (u64)c); u64 watch_ = 0;
    if (get32((u64)c) >= 0x80000007) { do_order(48, 0x80000007, (u64)c); watch_ = c[13] & 1; }
    // for each depth 4 bits: how many kinds of it there are. The first 4 are for "not resting"
    do_order(48, 5, (u64)c); u64 depths = 0; if (c[8] & 1) depths = get32((u64)c + 12);
    if (!nap_at) {
        if (ask(boot, 64, 1, NAP_ROOM, (u64)&nap_at, 0, 0, 0)) { nap_at = 0; return; } fill((u8 *)nap_at, 0, NAP_ROOM);
        copy((u8 *)nap_at, o_nap, 29);
    }
    nap_how = 0; if (timer && watch_) for (u64 i = 1; i <= NAP_DEEPEST; i++) if (depths >> (4 + i * 4) & 15) nap_how = i;
}
// nap_rest: sleep until something happens, as deep as this processor can.
void nap_rest()
{
    nap_wakes++; if (nap_how == NAP_HLT) { rest_now(); return; } firmware_function go = (firmware_function)nap_at;
    go(nap_at + NAP_WATCHED, nap_how << 4, 0, 0, 0, 0, 0, 0, 0, 0);
}

// nap_until: rest until a key is pressed (1), or so many thousandths of a second are over (0; if "most" is 0 there is no end).
// own: the alarm clock is ours, so keep it going.
// While a task presses keys nobody looks for one here: it would be the task's own next key.
u64 nap_until(u64 most, u64 own)
{
    u64 s = ticks(); u64 again = s;
    while (1) {
        if (!play && key_now()) return 1;
        if (most && since(s) >= most) return 0;
        if (own && since(again) > 60000) { alarm_clock(300); again = ticks(); }
        nap_rest();
    }
}

// nap_lamp: the lamp to this number. A few tries, and each time everything about it is looked up anew. 1 = it's there.
u64 nap_lamp(u64 n) { for (u64 i = 0; i < 5; i++) { if (light_look() && light_write(n)) return 1; pause(100); } return 0; }

// THE LAMP'S POWER. On the Dell 0% was only "dimmer, not dark" (his words, 23 Dec): this lamp has a least of its own. So for real
// darkness its power goes off too. That is one bit (4) in the graphics chip's switch for the screen's power; bit 1 says that the
// screen itself has power, and stays. There are two such switches, for two screens; only one that has both bits on is ours. (From
// Intel's open Linux driver: intel_pps.c.)
enum { LAMP_POWER = 0xc7204, LAMP_POWER2 = 0xc7304 };
u64 nap_switch;                                            // which one we switched off. 0 = none
// nap_dark: take the lamp's power away, so the screen is really dark.
void nap_dark()
{
    nap_switch = 0; u64 at = LAMP_POWER; u64 v = chip_read(light_chip, 0, at);
    if (chip_no || (v & 5) != 5 || v == 0xffffffff) {
        at = LAMP_POWER2; v = chip_read(light_chip, 0, at);
    }
    if (chip_no || (v & 5) != 5 || v == 0xffffffff) return;
    nap_switch = at; chip_write(light_chip, 0, at, v - 4);
}
// nap_lit: the power back on. 1 = it's on (or was never off).
u64 nap_lit()
{
    if (!nap_switch) return 1;
    for (u64 i = 0; i < 5; i++) {
        u64 v = chip_read(light_chip, 0, nap_switch);
        if (!chip_no && v != 0xffffffff) {
            if (v & 4) {
                nap_switch = 0;
                return 1;
            }
            chip_write(light_chip, 0, nap_switch, v | 4);
        }
        pause(20);
    }
    return 0;
}

// nap_note: the file that says "trying".
u8 *nap_note() { return (u8 *)"golem\\sleep-trying"; }
// nap_share: a part of the whole, in hundredths with one place.
void nap_share(u64 part_, u64 all)
{
    u64 n = part_ / (all / 1000 + 1); if (n > 1000) n = 1000; show_number(n / 10); show((u8 *)"."); show_number(n % 10);
    show((u8 *)"%");
}

// nap: the whole of it. test: 5 seconds, and nothing more than a task may do.
void nap(u64 test)
{
    u64 task_ = record || play; if (page_text) page_drop();
    nap_choose(); if (!orders_start()) { show_line((u8 *)"sleep: there isn't enough memory"); return; }
    // The note. If there is one already, or it can't be written: gently.
    u64 gentle = exists(nap_note());
    if (gentle) show_line((u8 *)"The PC stopped in the middle of its last sleep, so this time it's a light one. To try it fully again: sleep again");
    else {
        make_folder((u8 *)"golem");
        if (!write_file(nap_note(), (u8 *)"trying\n", 7)) {
            gentle = 1; show_line((u8 *)"The pendrive can't be written to, so it's only a light sleep.");
        }
    }
    if (gentle) nap_how = NAP_HLT;
    u64 s = ticks(); pause(50); ticks_each = (ticks() - s) / 50 + 1;
    if (!task_) alarm_clock(300);                          // (in a task the alarm clock is already set by who started it)

    // Where does the lamp go? "back" is what it gets afterwards, never less than 10%.
    u64 lamp = light_look(); u64 back = light_now; u64 least = light_full * LIGHT_LEAST / 100 + 1; u64 down = least;
    if (lamp) { if (back < least) back = least; if (!task_ && !gentle) down = 0; }
    if (!lamp) { show((u8 *)"The lamp stays on: "); show_line(light_why); }
    if (test) show_line((u8 *)"Sleeping for 5 seconds ..."); else show_line((u8 *)"Good night. Any key wakes it.");

    // Wi-Fi and the faster mode. (Wi-Fi comes back by itself as soon as something needs the internet.)
    u64 air_was = !test && air_on; if (air_was) { air_stop(); if (!task_) alarm_clock(300); }
    u64 fast = speed_on; u64 times = 0; u64 fewest = 0;
    if (fast) { times = get64(speed_notes + W_TIMES); fewest = get64(speed_notes + W_LEAST); speed_slow(); }

    // First with the lamp on, a second and a half. Keys don't count yet: your finger may still be on Enter.
    s = ticks(); while (since(s) < 1500) { if (!play) key_now(); nap_rest(); }

    if (lamp && down < light_now) { if (!light_write(down)) nap_lamp(back); else if (!down) nap_dark(); }
    clock_coarse();
    // Two counters tell how it went. One stands still while the processor rests, the other one only runs in the deep rest. (They
    // are read with the net of golem/speed.c.)
    u8 c[16]; fill(c, 0, 16); do_order(48, 0, (u64)c); u64 counts = 0;
    if (get32((u64)c) >= 6) { do_order(48, 6, (u64)c); counts = c[8] & 1; }
    u64 deep = 0; u64 deep_after = 0; u64 tells = nap_how == 2 && speed_net() && setting_read(NAP_C6, &deep);
    u64 busy = 0; if (counts) busy = do_order(80, 0xe7, 0);
    nap_wakes = 0; s = ticks(); u64 most = 0; if (test) most = NAP_TEST;
    u64 key_ = nap_until(most, !task_);
    u64 slept = ticks() - s; if (counts) busy = do_order(80, 0xe7, 0) - busy;
    if (tells) { tells = setting_read(NAP_C6, &deep_after); deep = deep_after - deep; }

    // Awake. The lamp first, everything else after it.
    u64 power = nap_lit(); clock_again(); u64 lit = 1; if (lamp) lit = nap_lamp(back) && power;
    // (the note stays: the next sleep is a light one)
    if (!lit && !task_) { show_line((u8 *)"sleep: the lamp doesn't come back, so the PC restarts"); stop(0); }
    if (fast) { speed_fast(); if (speed_on) { put64(speed_notes + W_TIMES, times); put64(speed_notes + W_LEAST, fewest); } }
    if (!task_) alarm_clock(0);
    if (!gentle) delete(nap_note());
    if (!play) for (u64 i = 0; i < 20 && key_now(); i++) pause(1);      // (the key that woke it isn't meant for anybody)

    ear_part((u8 *)"sleep", (u8 *)"put to sleep", (u8 *)"whole PC", 0);

    // How was it?
    u64 sec = slept / ticks_each / 1000; show((u8 *)"Slept for ");
    if (sec >= 3600) { show_number(sec / 3600); show((u8 *)" h "); }
    if (sec >= 60) { show_number(sec / 60 % 60); show((u8 *)" min "); }
    show_number(sec % 60); show((u8 *)" s"); if (key_) show((u8 *)", until a key was pressed"); show((u8 *)". ");
    if (counts) {
        if (busy > slept) busy = slept; show((u8 *)"The processor rested "); nap_share(slept - busy, slept);
        show((u8 *)" of the time. ");
    }
    else show((u8 *)"This processor doesn't tell how much of it it really rested. ");
    if (tells) { show((u8 *)"In the deep rest: "); nap_share(deep, slept); show((u8 *)". "); }
    show((u8 *)"\n  Way of resting: ");
    if (nap_how == NAP_HLT) show((u8 *)"hlt"); else { show((u8 *)"mwait "); show_hex(nap_how << 4, 2); }
    show((u8 *)"; woken "); show_number(nap_wakes); show((u8 *)" times. Lamp: ");
    if (!lamp) show((u8 *)"not touched");
    else if (!lit) show((u8 *)"IT DIDN'T GO BACK (light 60 may help, or a restart)");
    else { show((u8 *)"back at "); light_now = back; show_number(light_percent()); show((u8 *)"%"); }
    if (fast) {
        if (speed_on) show((u8 *)". Faster mode: on again");
        else { show((u8 *)". The faster mode didn't come back: "); show(speed_why); }
    }
    show_line((u8 *)"."); if (air_was) show_line((u8 *)"  Wi-Fi was left. It joins again by itself when the internet is needed.");
}
