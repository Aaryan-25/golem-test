// drivers/board/chip.c: finding a chip, and talking to it. Every driver of ours starts here (Simple Trick: the PC just works)
//
// WHAT A CHIP LOOKS LIKE TO US
//   Every chip on the board has two numbers: who made it and which one it is, written like 8086:5a85 (8086 is Intel).
//   Its CARD is a small list of facts, the same kind for every chip: those two numbers, what kind of chip it is, and where its places are.
//   Its PLACES are where the work is done. They look like memory, but behind each one is a switch or a gauge: read it and the chip tells
//   something, write it and the chip does something. They lie in up to six PARTS, and we say "part 0, place c8258".
//
// WHY THROUGH THE FIRMWARE, and not straight at the place in memory: a chip wants its places read and written four bytes at once,
// and our small C only knows one byte or eight. The firmware does it with four. It also knows where the parts lie, and says no if
// a place doesn't exist.
//
// The command "chip" lists all chips, and "chip 8086:5a85" shows the card of one. Both only read. Nothing here writes to a chip
// unless a driver calls chip_put or chip_write.

// Where the facts are on a chip's card, counted in bytes.
enum { CARD_NUMBERS = 0, CARD_SWITCHES = 4, CARD_KIND = 8, CARD_SHAPE = 12, CARD_PARTS = 16, CARD_LINE = 60 };

u64 chip_no;                                               // 1 = the last question to a chip wasn't answered

// chip_card: four bytes from a chip's card. "c" is the chip, as chip_find or chip_open gives it. The 2 says "four bytes at once",
// the 1 says "one time".
u64 chip_card(u64 c, u64 at)
{
    u8 b[8]; put64((u64)b, 0); chip_no = ask(c, 48, c, 2, at, 1, (u64)b, 0) != 0; return get32((u64)b);
}
// chip_get, chip_put: read or write one of its places, "size" bytes at once: 1, 2 or 4. (Some places are only one or two bytes
// wide, with others right next to them.) chip_put answers 1 = it went well.   chip_read, chip_write: the usual case, four bytes.
u64 chip_get(u64 c, u64 part_, u64 at, u64 size)
{
    u8 b[8]; put64((u64)b, 0); chip_no = ask(c, 16, c, size / 2, part_, at, 1, (u64)b) != 0; return get32((u64)b);
}
// chip_put: write to a chip, through the firmware.
u64 chip_put(u64 c, u64 part_, u64 at, u64 size, u64 n)
{
    u8 b[8]; put64((u64)b, n); chip_no = ask(c, 24, c, size / 2, part_, at, 1, (u64)b) != 0; return !chip_no;
}
// chip_read: read four bytes.
u64 chip_read(u64 c, u64 part_, u64 at) { return chip_get(c, part_, at, 4); }
// chip_write: write four bytes.
u64 chip_write(u64 c, u64 part_, u64 at, u64 n) { return chip_put(c, part_, at, 4, n); }

// chips_ask: the firmware's list of all chips; "chips_many" says how many. Give it back with give.   chip_open: number i of that
// list. 0 = it can't be asked.
u64 chips_many;
u64 chips_ask()
{
    u64 all = 0; chips_many = 0;
    if (ask(boot, 312, 2, (u64)name_chip, 0, (u64)&chips_many, (u64)&all, 0)) { chips_many = 0; return 0; } return all;
}
// chip_open: the i-th chip of the list.
u64 chip_open(u64 all, u64 i)
{
    u64 c = 0; if (ask(boot, 152, get64(all + i * 8), (u64)name_chip, (u64)&c, 0, 0, 0)) return 0; return c;
}

// chip_find: the first chip with these two numbers. 0 = this PC has none. A driver begins with this, so on another PC it simply
// finds nothing and does nothing.
u64 chip_find(u64 maker, u64 which)
{
    u64 all = chips_ask(); u64 it = 0;
    for (u64 i = 0; i < chips_many && !it; i++) {
        u64 c = chip_open(all, i); if (c && chip_card(c, CARD_NUMBERS) == (maker | which << 16) && !chip_no) it = c;
    }
    give((u8 *)all); return it;
}

// chip_of_kind: the first chip of this kind. For kinds where all makers build the same (sound is one), one driver is enough for
// every PC.
u64 chip_of_kind(u64 kind)
{
    u64 all = chips_ask(); u64 it = 0;
    for (u64 i = 0; i < chips_many && !it; i++) {
        u64 c = chip_open(all, i); if (c && chip_card(c, CARD_KIND) >> 16 == kind && !chip_no) it = c;
    }
    give((u8 *)all); return it;
}

// ---- The command chip

// chip_kind: what kind of chip is it, in words? The first two digits are the big group, the last two say it more exactly.
u8 *chip_kind(u64 kind)
{
    u64 k = kind >> 8;
    if (kind == 0x0280) return (u8 *)"Wi-Fi";
    if (kind == 0x0108) return (u8 *)"disk (NVMe)";
    if (kind == 0x0c03) return (u8 *)"USB";
    if (kind == 0x0805) return (u8 *)"card reader, or built-in storage";
    if (k == 1) return (u8 *)"disk";
    if (k == 2) return (u8 *)"cable network";
    if (k == 3) return (u8 *)"graphics";
    if (k == 4) return (u8 *)"sound";
    if (k == 6) return (u8 *)"bridge to other chips";
    if (k == 7 || k == 0x0c) return (u8 *)"small line";
    if (k == 0x11) return (u8 *)"heat, or a small line";
    return (u8 *)"something else";
}

// chip_line: one line about a chip.
void chip_line(u64 c)
{
    u64 n = chip_card(c, CARD_NUMBERS); if (chip_no) { show_line((u8 *)"  (one that doesn't answer)"); return; }
    u64 kind = chip_card(c, CARD_KIND) >> 16; show((u8 *)"  "); show_hex(n & 0xffff, 4); show((u8 *)":"); show_hex(n >> 16, 4);
    show((u8 *)"  kind "); show_hex(kind, 4); show((u8 *)"  "); show_line(chip_kind(kind));
}

// chip_facts: the card of one chip, in words.
void chip_facts(u64 c)
{
    chip_line(c);
    // Where it sits on the board: four numbers.
    u8 w[32]; fill(w, 0, 32); u64 p = (u64)w;
    if (ask(c, 112, c, p, p + 8, p + 16, p + 24, 0) == 0) {
        show((u8 *)"  it sits at "); show_hex(get64(p + 8), 2); show((u8 *)":"); show_hex(get64(p + 16), 2); show((u8 *)".");
        show_number(get64(p + 24)); show((u8 *)"\n");
    }
    // Its first two switches: may its places be used at all?
    u64 s = chip_card(c, CARD_SWITCHES); show((u8 *)"  its places are switched ");
    if (s & 2) show((u8 *)"on"); else show((u8 *)"off"); show((u8 *)"   (switches "); show_hex(s & 0xffff, 4);
    show_line((u8 *)")");
    // Its parts. A bridge has two at most, everything else six. The lowest bits say what sort of part it is: 1 = not memory but
    // numbered doors ("ports"); 4 = its address is so long that it takes two of the six lines. The firmware counts such a pair as
    // one part, and so do we.
    u64 most = 6; if (chip_card(c, CARD_SHAPE) >> 16 & 127) most = 2;
    u64 line_ = 0; u64 n = 0;
    while (line_ < most) {
        u64 v = chip_card(c, CARD_PARTS + line_ * 4); line_++;
        if (v & 1) {
            show((u8 *)"  part "); show_number(n); show((u8 *)": doors from "); show_hex(v & 0xfffc, 4); show((u8 *)"\n");
        }
        else if (v) {
            u64 at = v & 0xfffffff0;
            if ((v & 6) == 4 && line_ < most) { at = at | chip_card(c, CARD_PARTS + line_ * 4) << 32; line_++; }
            show((u8 *)"  part "); show_number(n); show((u8 *)": places from "); show_hex(at, 10); show((u8 *)"\n");
        }
        n++;
    }
    u64 l = chip_card(c, CARD_LINE);
    if (l >> 8 & 255) { show((u8 *)"  it calls the processor on line "); show_number(l & 255); show((u8 *)"\n"); }
}

// chip_number: read four hex digits. The answer is above ffff if they aren't.
u64 chip_number(u8 *t)
{
    u64 n = 0;
    for (u64 i = 0; i < 4; i++) {
        u8 d = lower(t[i]); if (!is_number(d) && !(d >= 'a' && d <= 'f')) return 0x10000; n = n * 16 + hex_value(d);
    }
    return n;
}

// chips: what happens when you type "chip". Several chips can have the same numbers, then all of them are shown.
void chips(u8 *what)
{
    u64 want = 0;
    if (*what) {
        u64 a = chip_number(what); u64 b = 0x10000; if (a < 0x10000 && what[4] == ':') b = chip_number(what + 5);
        if (b > 0xffff || what[9]) { show_line((u8 *)"chip: write its two numbers like this: chip 8086:5a85"); return; }
        want = a | b << 16;
    }
    u64 all = chips_ask(); u64 seen = 0;
    for (u64 i = 0; i < chips_many; i++) {
        u64 c = chip_open(all, i); if (!c) continue;
        if (!*what) { chip_line(c); seen++; }
        else if (chip_card(c, CARD_NUMBERS) == want && !chip_no) { chip_facts(c); seen++; }
    }
    give((u8 *)all);
    if (!seen) show_line((u8 *)"chip: this PC has no such chip");
    else if (!*what) { show_number(seen); show_line((u8 *)" chips. More about one: chip and its numbers, like  chip 8086:5a85"); }
}
