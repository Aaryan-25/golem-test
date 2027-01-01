// drivers/screen/light.c: how bright the lamp behind the screen is
//
// HOW A LAMP IS DIMMED: it isn't made weaker. It's switched on and off, hundreds of times a second, too quickly to see. If it is
// on for half of the time, it looks half as bright. The graphics chip does the switching, and two of its numbers say how:
//   FULL   how long one round of on and off takes (counted in ticks of the chip's clock)
//   ON     for how many of those ticks the lamp is on
// So the brightness is ON out of FULL: 300 of 400 is 75%.
//
// WHERE THOSE NUMBERS ARE: that differs from one kind of graphics chip to another, so only the kind that is in the Dell is known
// here (Intel 5a84 and 5a85, "Apollo Lake").
// It has two such switchers, and a maker can use either one. The one that is switched on is the one with the lamp on it. The
// places are from Intel's open Linux driver (drivers/gpu/drm/i915/display/intel_backlight_regs.h, there called BXT_BLC_PWM).
//
// CHANGING IT is writing one number: ON. Three things keep you from sitting in the dark:
//   - it never goes below 10%,
//   - it only writes if everything light_look finds makes sense, and reads the number back afterwards,
//   - the old brightness comes back by itself after 10 seconds, unless you press y.
// What you kept with y is remembered (golem\light), and set again at every start. "light forget": the firmware chooses again.

// the two switchers; FULL and ON lie 4 and 8 behind each; the wire that the second one goes out on
enum { LIGHT_A = 0xc8250, LIGHT_B = 0xc8350, LIGHT_FULL = 4, LIGHT_ON = 8, LIGHT_PIN = 0x48400 };

u64 light_chip;                                            // the graphics chip. 0 = none that we know
u64 light_at;                                              // the switcher with the lamp on it, LIGHT_A or LIGHT_B. 0 = can't tell
u64 light_full, light_now;                                 // its two numbers
u8 *light_why;                                             // if light_at is 0: why

// light_switcher: is this one running, with numbers that make sense? (All bits 1 is what you read when nobody answers. The
// highest bit of the first number means "on".)
u64 light_switcher(u64 at)
{
    u64 s = chip_read(light_chip, 0, at); if (chip_no || s == 0xffffffff || !(s >> 31)) return 0;
    u64 full = chip_read(light_chip, 0, at + LIGHT_FULL); if (chip_no) return 0;
    u64 on_ = chip_read(light_chip, 0, at + LIGHT_ON); if (chip_no) return 0;
    return full >= 100 && on_ <= full;
}

// light_look: find the lamp's numbers. 1 = found. If anything is odd the answer is 0, and nobody may touch the lamp.
u64 light_look()
{
    light_at = 0; light_full = 0; light_now = 0;
    light_chip = chip_find(0x8086, 0x5a85); if (!light_chip) light_chip = chip_find(0x8086, 0x5a84);
    if (!light_chip) { light_why = (u8 *)"Golem doesn't know this PC's graphics chip"; return 0; }
    if (!(chip_card(light_chip, CARD_SWITCHES) & 2) || chip_no) {
        light_why = (u8 *)"the graphics chip's places are switched off"; return 0;
    }
    u64 a = light_switcher(LIGHT_A); u64 b = light_switcher(LIGHT_B);
    if (a && b) { light_why = (u8 *)"both switchers are running, so it isn't clear which one has the lamp"; return 0; }
    if (!a && !b) { light_why = (u8 *)"neither switcher is running, so the lamp must hang on something else"; return 0; }
    light_at = LIGHT_A; if (b) light_at = LIGHT_B;
    light_full = chip_read(light_chip, 0, light_at + LIGHT_FULL); light_now = chip_read(light_chip, 0, light_at + LIGHT_ON);
    return 1;
}
// light_percent: ON out of FULL, rounded.
u64 light_percent() { return (light_now * 100 + light_full / 2) / light_full; }

// light_raw: the numbers as they are in the chip, for the report.
// light_raw_one: one of these numbers, with its name.
void light_raw_one(u8 *name, u64 at)
{
    u64 n = chip_read(light_chip, 0, at); show(name); if (chip_no) show((u8 *)"no answer"); else show_hex(n, 8);
}
// light_raw: the numbers of the chip as they are, for a report.
void light_raw()
{
    light_raw_one((u8 *)"  switcher 1: switches ", LIGHT_A); light_raw_one((u8 *)"  full ", LIGHT_A + LIGHT_FULL);
    light_raw_one((u8 *)"  on ", LIGHT_A + LIGHT_ON);
    light_raw_one((u8 *)"\n  switcher 2: switches ", LIGHT_B); light_raw_one((u8 *)"  full ", LIGHT_B + LIGHT_FULL);
    light_raw_one((u8 *)"  on ", LIGHT_B + LIGHT_ON);
    light_raw_one((u8 *)"\n  the wire of switcher 2: ", LIGHT_PIN); show((u8 *)"\n");
}

// light_write: put this number into ON, and see if it's really there. 1 = yes.
u64 light_write(u64 n)
{
    return chip_write(light_chip, 0, light_at + LIGHT_ON, n) && chip_read(light_chip, 0, light_at + LIGHT_ON) == n && !chip_no;
}

// light_wanted: what you typed, as percent: a number, up, or down (to the next ten). 0 = it's none of these.
enum { LIGHT_LEAST = 10 };
u64 light_wanted(u8 *what)
{
    u64 now = light_percent(); u64 n = 0; u64 i = 0;
    if (same(what, (u8 *)"up")) n = now / 10 * 10 + 10;
    else if (same(what, (u8 *)"down")) { if (now > LIGHT_LEAST) n = (now - 1) / 10 * 10; else n = LIGHT_LEAST; }
    else {
        while (is_number(what[i]) && i < 4) { n = n * 10 + what[i] - '0'; i++; }
        if (!i || (what[i] && !same(what + i, (u8 *)"%"))) return 0;
    }
    if (n < LIGHT_LEAST) n = LIGHT_LEAST;
    if (n > 100) n = 100;
    return n;
}

// light_seen: a note on the pendrive that you pressed y once: you saw that it works. Then the page DRIVERS says that Golem runs
// it (carapace/health/found.c).
u8 *light_seen() { return (u8 *)"golem\\light-works"; }
// light_works: has it once worked on this PC?
u64 light_works() { return exists(light_seen()) && light_look(); }

// light_kept: your brightness, for the next start.
u8 *light_kept() { return (u8 *)"golem\\light"; }
// light_begin: at every start: the brightness you kept. Only if you pressed y once, so it's known to work on this PC.
void light_begin()
{
    u8 *t = read_file(light_kept()); if (!t) return;
    u64 want = 0; for (u64 i = 0; i < 3 && is_number(t[i]); i++) want = want * 10 + t[i] - '0';
    give(t); if (want < LIGHT_LEAST || want > 100 || !light_works()) return;
    u64 old = light_now; if (!light_write(light_full * want / 100)) light_write(old);
}
// light_change: set it, and ask if it's good. In a task nobody can answer, so there it always goes back, after 3 seconds.
void light_change(u8 *what)
{
    u64 want = light_wanted(what); if (!want) { show_line((u8 *)"light: a number from 10 to 100, or up, or down"); return; }
    if (page_text) page_drop();                            // a question needs the plain screen, not a page in Lantern
    u64 old = light_now; u64 was = light_percent(); u64 good = light_write(light_full * want / 100);
    if (!good) { light_write(old); show_line((u8 *)"light: the chip didn't take the number, so it was put back"); return; }
    ear_part((u8 *)"light", (u8 *)"set", (u8 *)"screen lamp", 0);
    show((u8 *)"The screen went from "); show_number(was); show((u8 *)"% to "); show_number(want); show_line((u8 *)"%.");
    u64 keep = 0;
    if (record && !play) pause(3000);
    else {
        show((u8 *)"Press y to keep it. Any other key, or 10 seconds, brings the old one back. ");
        keep = lower(key_within(10000)) == 'y'; show((u8 *)"\n");
    }
    if (keep) {
        make_folder((u8 *)"golem"); write_file(light_seen(), (u8 *)"yes\n", 4); u8 t[24]; t[0] = 0; add_number(t, want, 0);
        if (write_file(light_kept(), t, length(t))) show_line((u8 *)"It stays, also after a restart.");
        else show_line((u8 *)"It stays, until the next restart.");
        return;
    }
    if (light_write(old)) { show((u8 *)"Back to "); show_number(was); show_line((u8 *)"%."); }
    else show_line((u8 *)"light: it couldn't be put back. A restart does it.");
}

// light_quietly: "light set 60": what SETTINGS says when you press left or right there. No question, because each step is small,
// it never goes below 10%, and it only works once you've said y to "light" on this PC: so it's known that this lamp obeys.
void light_quietly(u8 *what)
{
    u64 want = light_wanted(what); if (!want || !exists(light_seen())) { show_line((u8 *)"light: first type: light 60"); return; }
    if (!light_write(light_full * want / 100)) {
        light_write(light_now); show_line((u8 *)"light: the chip didn't take it");
        return;
    }
    if (record && !play) { pause(500); light_write(light_now); return; }      // (a task leaves nothing changed)
    u8 t[24]; t[0] = 0; add_number(t, want, 0); write_file(light_kept(), t, length(t));
}
// light: what happens when you type it. Alone it only looks.
void light(u8 *what)
{
    if (!light_look()) { show((u8 *)"light: can't tell: "); show_line(light_why); if (light_chip) light_raw(); return; }
    if (same(what, (u8 *)"forget")) {
        delete(light_kept()); show_line((u8 *)"light: from the next start on the firmware chooses again"); return;
    }
    if (starts(what, (u8 *)"set ")) { light_quietly(what + 4); return; }
    if (*what) { light_change(what); return; }
    show((u8 *)"The screen is at "); show_number(light_percent()); show((u8 *)"% of its brightness (switcher ");
    if (light_at == LIGHT_A) show((u8 *)"1"); else show((u8 *)"2"); show_line((u8 *)")."); light_raw();
    show_line((u8 *)"To change it: light 60, light up, light down. (light forget: not remembered any more)");
}
