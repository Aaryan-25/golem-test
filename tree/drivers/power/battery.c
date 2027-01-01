// drivers/power/battery.c: how full the battery is, if it's charging, and how worn it is
//
// The maker's own small programs in the firmware's tables know how to ask it (drivers/tongue/things.c reads them). Three are
// used, and they're called the same in every laptop:
//   _STA   is one in?      _BIF or _BIX   what it could hold when it was new, and what it can hold now      _BST   what it does now, and what is left
// While it's tried a note lies on the pendrive (golem\battery-trying). If the PC freezes, the next try sees the note and leaves
// it alone.

// does: bit 0 = it's being used up, bit 1 = it's being charged
u64 battery_there, battery_full, battery_new, battery_left, battery_does, battery_rate, battery_volt, battery_rounds;
// 0 = the numbers are thousandths of a watt hour, 1 = of an ampere hour
u64 battery_unit;
u64 charger_in;                                            // 0 no, 1 yes, 2 can't tell
u8 battery_name[60];
u8 battery_why[160];
enum { DONT_KNOW = 0x7fffffff };
// list_number: number i of a list. Laptops write ffffffff for "I don't know".
u64 list_number(u64 x, u64 i)
{
    if (sort_(x) != T_LIST || i >= get64(x + 16)) return DONT_KNOW;
    u64 e = plain_(get64(get64(x + 8) + i * 8)); if (sort_(e) != T_NUMBER) return DONT_KNOW;
    u64 n = get64(e + 8) & 0xffffffff; if (n > DONT_KNOW) return DONT_KNOW;
    return n;
}

// battery_look: ask everything. 1 = there's a battery and it answered.
u64 battery_look()
{
    battery_there = 0; battery_why[0] = 0; battery_name[0] = 0; charger_in = 2; battery_full = DONT_KNOW; battery_new = DONT_KNOW;
    battery_left = DONT_KNOW; battery_rounds = DONT_KNOW; battery_volt = DONT_KNOW; battery_rate = DONT_KNOW; battery_does = 0;
    if (!tongue_start()) { add(battery_why, t_wrong); return 0; }
    ec_start(); u64 n = t_find_kind(t_root, 0x0a0cd041, (u8 *)"PNP0C0A");
    while (n) {
        u64 in_ = 31; t_dry = 1; if (t_name_is(n, (u8 *)"_STA")) in_ = number_of(t_ask(n, (u8 *)"_STA", 0, 0));
        t_dry = 0;
        if (!t_wrong[0] && in_ & 16) break;
        if (t_wrong[0] && !battery_why[0]) add(battery_why, t_wrong);
        t_wrong[0] = 0; n = t_find_kind(n, 0x0a0cd041, (u8 *)"PNP0C0A");      // some have room for two
    }
    if (n) {
        // The battery's card. Newer tables have the long one (_BIX), older ones the short one (_BIF). In the long one everything
        // stands one place further.
        u64 b = 0; u64 x = plain_(t_ask(n, (u8 *)"_BIX", 0, 0));
        if (sort_(x) == T_LIST && !t_wrong[0]) { b = 1; battery_rounds = list_number(x, 8); }
        else { t_wrong[0] = 0; x = plain_(t_ask(n, (u8 *)"_BIF", 0, 0)); }
        if (t_wrong[0] || sort_(x) != T_LIST) {
            battery_why[0] = 0; add(battery_why, (u8 *)"it doesn't tell about itself "); add(battery_why, t_wrong);
        }
        else {
            battery_unit = list_number(x, b); battery_new = list_number(x, b + 1); battery_full = list_number(x, b + 2);
            u64 where_ = 9; if (b) where_ = 16;
            if (get64(x + 16) > where_) {
                u64 m = plain_(get64(get64(x + 8) + where_ * 8));
                if (sort_(m) == T_TEXT) {
                    u64 l = get64(m + 16); if (l > 50) l = 50; copy(battery_name, (u8 *)get64(m + 8), l); battery_name[l] = 0;
                }
            }
            // How it is now: does it charge, how fast, how much is left, and how strong it is.
            x = plain_(t_ask(n, (u8 *)"_BST", 0, 0));
            if (t_wrong[0] || sort_(x) != T_LIST) {
                battery_why[0] = 0; add(battery_why, (u8 *)"it doesn't tell how full it is "); add(battery_why, t_wrong);
            }
            else {
                battery_does = list_number(x, 0) & 3; battery_rate = list_number(x, 1); battery_left = list_number(x, 2);
                battery_volt = list_number(x, 3); battery_there = 1;
            }
        }
    } else if (!battery_why[0]) add(battery_why, (u8 *)"there is none in this PC, or it isn't put in");
    // The charger is a device of its own.
    t_wrong[0] = 0; n = t_find_kind(t_root, 0, (u8 *)"ACPI0003");
    if (n) { t_dry = 1; u64 x = t_ask(n, (u8 *)"_PSR", 0, 0); t_dry = 0; if (!t_wrong[0] && x) charger_in = number_of(x) != 0; }
    tongue_end(); return battery_there;
}
// battery_percent: how full, compared with what it can hold now.   battery_worn: what it can still hold, compared with when it
// was new. DONT_KNOW = can't tell.
u64 battery_percent()
{
    if (battery_left == DONT_KNOW || battery_full == DONT_KNOW || !battery_full) return DONT_KNOW;
    u64 p = battery_left * 100 / battery_full; if (p > 100) p = 100; return p;
}
// battery_worn: how much the battery can still hold, in hundredths of what it could when it was new.
u64 battery_worn()
{
    if (battery_new == DONT_KNOW || battery_full == DONT_KNOW || !battery_new) return DONT_KNOW;
    u64 p = battery_full * 100 / battery_new; if (p > 100) p = 100; return p;
}
// add_hours: an amount of energy with its unit. The tables say in which one this battery counts.
void add_hours(u8 *to, u64 n)
{
    add_number(to, n / 1000, 0); add(to, (u8 *)"."); add_number(to, n % 1000 / 100, 0);
    if (battery_unit) add(to, (u8 *)" Ah"); else add(to, (u8 *)" Wh");
}

// battery_words: all of it in sentences. (Never its serial number.)
void battery_words(u8 *to)
{
    // Each sentence only if the battery really said so. A number it doesn't know is left out, not guessed.
    if (!battery_there) { add(to, (u8 *)"Can't tell: "); add(to, battery_why); add(to, (u8 *)". "); }
    else {
        u64 p = battery_percent();
        if (p == DONT_KNOW) add(to, (u8 *)"It doesn't say how full it is. ");
        else {
            add_number(to, p, 0); add(to, (u8 *)"% full");
            if (battery_does & 2) add(to, (u8 *)", and charging");
            else if (battery_does & 1) add(to, (u8 *)", and being used up");
            add(to, (u8 *)". ");
        }
        if (battery_does & 1 && battery_rate != DONT_KNOW && battery_rate && battery_left != DONT_KNOW) {
            u64 m = battery_left * 60 / battery_rate; add(to, (u8 *)"At this pace it lasts "); add_number(to, m / 60, 0);
            add(to, (u8 *)" h "); add_number(to, m % 60, 0); add(to, (u8 *)" min. ");
        }
        u64 w = battery_worn();
        if (w != DONT_KNOW) {
            add(to, (u8 *)"It can still hold "); add_number(to, w, 0); add(to, (u8 *)"% of what it could when it was new (");
            add_hours(to, battery_full); add(to, (u8 *)" of "); add_hours(to, battery_new); add(to, (u8 *)"). ");
            if (w < 40) add(to, (u8 *)"IT IS WORN OUT, or its gauge is wrong. ");
        }
        if (battery_rounds != DONT_KNOW && battery_rounds) {
            add(to, (u8 *)"It was charged "); add_number(to, battery_rounds, 0); add(to, (u8 *)" times. ");
        }
        if (battery_volt != DONT_KNOW) {
            add_number(to, battery_volt / 1000, 0); add(to, (u8 *)"."); add_number(to, battery_volt % 1000 / 100, 0);
            add(to, (u8 *)" V. ");
        }
        if (battery_name[0]) { add(to, (u8 *)"It's a "); add(to, battery_name); add(to, (u8 *)". "); }
    }
    if (charger_in == 1) add(to, (u8 *)"The charger is in.");
    if (charger_in == 0) add(to, (u8 *)"The charger isn't in.");
}
// battery_seen: a note that it answered once on this pendrive. From then on HEALTH asks it too; before that only the command
// does.
u8 *battery_seen() { return (u8 *)"golem\\battery-works"; }
// battery_try: with the note around it. 0 = it may not be tried.
// battery_note: the note that lies there while the battery is asked. If it's still there at the next start, it isn't asked again
// by itself.
u8 *battery_note() { return (u8 *)"golem\\battery-trying"; }
// battery_try: ask the battery. A file says "trying" meanwhile: if the PC stops, it isn't asked again until you say so.
u64 battery_try()
{
    if (exists(battery_note())) {
        battery_there = 0; battery_why[0] = 0; charger_in = 2;
        add(battery_why, (u8 *)"the PC stopped in the middle of it last time, so it isn't tried again (battery again: try it anyway)");
        return 0;
    }
    make_folder((u8 *)"golem");
    if (!write_file(battery_note(), (u8 *)"trying\n", 7)) {
        battery_there = 0; battery_why[0] = 0; charger_in = 2;
        add(battery_why, (u8 *)"the pendrive can't be written to, so it isn't tried"); return 0;
    }
    if (battery_look()) write_file(battery_seen(), (u8 *)"yes\n", 4);
    delete(battery_note()); return 1;
}
// battery: what happens when you type it.
void battery(u8 *what)
{
    if (same(what, (u8 *)"again")) delete(battery_note());
    battery_try(); u8 t[900]; t[0] = 0; battery_words(t); show_line(t);
}

// battery_warn: a line for Lantern when the battery runs low, and only while the charger isn't in (his decision, 24 Dec, 14:05).
// Asked while nobody types, at most once a minute; it says it once for each 5% less, as it came.
// "to" gets the words. 1 = there is something to say. Only if the battery answered on this PC before.
// (below how much, and after how much less it's said again: battery_low and battery_step, golem/keeps/wishes.c)
u64 charger_was = 2;                                       // for Eye: was the charger in, the last time? 2 = not asked yet
u64 battery_said, battery_asked;                           // the step that was told last; when it was asked
u64 battery_warn(u8 *to)
{
    if (record || play || !exists(battery_seen()) || exists(battery_note())) return 0;
    if (!orders_start()) return 0;
    if (!ticks_each) { u64 s = ticks(); pause(20); ticks_each = (ticks() - s) / 20 + 1; }
    if (battery_asked && since(battery_asked) < 60000) return 0;
    // (if the question hangs, the PC restarts after a minute)
    battery_asked = ticks(); alarm_clock(60); u64 told = battery_look(); alarm_clock(0); if (!told) return 0;
    if (charger_was != 2 && charger_was != (charger_in != 0)) {
        if (charger_in) ear_part((u8 *)"battery", (u8 *)"got", (u8 *)"charger", 0);
        else ear_part((u8 *)"battery", (u8 *)"lost", (u8 *)"charger", 0);
    }
    charger_was = charger_in != 0;
    u64 p = battery_percent(); if (charger_in || p == DONT_KNOW || p > battery_low) { battery_said = 0; return 0; }
    u64 step = p / battery_step + 1; if (battery_said && step >= battery_said) return 0;
    ear_part((u8 *)"battery", (u8 *)"is low in", (u8 *)"battery", 0); battery_said = step;
    to[0] = 0; add(to, (u8 *)"the battery is at "); add_number(to, p, 0);
    add(to, (u8 *)"%: put the charger in");
    return 1;
}
// battery_short: for the history of HEALTH.
void battery_short(u8 *to)
{
    u64 w = DONT_KNOW; u64 p = DONT_KNOW;
    if (battery_there) {
        w = battery_worn(); p = battery_percent();
    }
    add(to, (u8 *)"   battery holds ");
    if (w == DONT_KNOW) add(to, (u8 *)"?"); else {
        add_number(to, w, 0); add(to, (u8 *)"%");
    }
    add(to, (u8 *)" of new, full ");
    if (p == DONT_KNOW) add(to, (u8 *)"?"); else {
        add_number(to, p, 0); add(to, (u8 *)"%");
    }
}
