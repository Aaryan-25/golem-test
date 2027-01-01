// drivers/usb/look.c: the USB ports: looking, and the command usb
// (It goes on in drivers/usb/rows.c, drivers/usb/own.c.)
//
// The USB controller. A look at it, and a driver of our own
//
// THE CONTROLLER is the chip that everything on USB hangs on. All of today's work the same way, whoever made them (kind 0c03, and
// the rules are called xHCI), so this is one driver for every PC.
//
// THE DANGER: only one can drive it. Now that is the firmware, and through it Golem reads its own pendrive. If we took the
// controller away from the firmware, the pendrive would be gone in the middle of everything, and the phone and the keys that hang
// on it too. The Dell has only one such controller. So there are two halves here:
//   usb        only looks. It READS the controller's places and writes nothing at all. Safe on every PC, always
//   usb own    our own driver. It only starts on a controller that Golem didn't come from and that has no storage on it. On the Dell it therefore always says no, and that is right
//
// WHERE ITS PLACES ARE: all in part 0. First what it can do; how long that piece is, its first byte says. Behind it the switches,
// and one row of 16 bytes for each port. Further on the bells and the clockwork; where those are is written in the first piece.

enum { XH_KIND = 0x0c03, XH_WAY = 0x30 };                  // USB, and the way of working: 30 = xHCI
// The first piece: its length and version, three lines of facts, what else it can do, where the bells are, where the clockwork
// is.
enum { XH_FIRST = 0, XH_FACTS = 4, XH_FACTS2 = 8, XH_CAN = 16, XH_BELLS = 20, XH_CLOCK = 24 };
// The switches, counted from the end of the first piece: main switch, state, page sizes, the row of orders, the list of devices,
// how many devices, the ports.
enum { XH_MAIN = 0, XH_STATE = 4, XH_PAGES = 8, XH_ORDERS = 24, XH_DEVICES = 48, XH_SLOTS = 56, XH_PORTS = 1024 };

u64 xh, xh_handle;                                         // the controller, and the firmware's name for it
u64 xh_base, xh_ports, xh_slots;                           // where the switches begin, how many ports, how many devices at most
// xh_get: read one of the controller's switches.
u64 xh_get(u64 at) { return chip_read(xh, 0, at); }
// xh_port: the state of port number i, counted from 0
u64 xh_port(u64 i) { return xh_get(xh_base + XH_PORTS + i * 16); }

// ---- The way to a thing: the firmware writes down for each thing where it hangs, as a row of notes: this bridge, this chip,
// this port ... ---------------

// xh_way: that row for one of the firmware's things. 0 = it has none.
u64 xh_way(u64 handle) { u64 w = 0; if (!handle || ask(boot, 152, handle, (u64)name_way, (u64)&w, 0, 0, 0)) return 0; return w; }
// xh_way_long: how many bytes it has, without the end mark (kind 7f). 0 = it makes no sense.
u64 xh_way_long(u64 w)
{
    u64 n = 0; if (!w) return 0;
    while (get16(w + n) != 0xff7f) {
        u64 l = get16(w + n + 2); if (l < 4 || n + l > 4000 || (get16(w + n) & 127) == 127) return 0; n = n + l;
    }
    return n;
}
// xh_hangs_on: does this thing hang on that controller? Then its way begins with the controller's whole way.
u64 xh_hangs_on(u64 handle, u64 controller)
{
    u64 a = xh_way(handle); u64 b = xh_way(controller); u64 n = xh_way_long(b); if (!n || xh_way_long(a) < n) return 0;
    return same_bytes((u8 *)a, (u8 *)b, n);
}

// ---- Looking

// xh_open: take a chip in hand and find its pieces. It only reads. 1 = its places can be read and make sense.
u64 xh_open(u64 c)
{
    xh = c;
    if (!(chip_card(c, CARD_SWITCHES) & 2)) {
        show_line((u8 *)"  its places are switched off, so there is nothing to read"); return 0;
    }
    u64 first = xh_get(XH_FIRST); xh_base = first & 255; u64 f = xh_get(XH_FACTS); xh_slots = f & 255; xh_ports = f >> 24;
    if (chip_no || first == 0xffffffff || xh_base < 32 || !xh_ports) {
        show_line((u8 *)"  it doesn't answer (asleep?)"); return 0;
    }
    return 1;
}

// xh_speed: the speeds of USB, in words.
u8 *xh_speed(u64 n)
{
    if (n == 1) return (u8 *)"full speed, 12 million bits a second";
    if (n == 2) return (u8 *)"low speed, 1.5 million bits a second";
    if (n == 3) return (u8 *)"high speed, 480 million bits a second";
    if (n == 4) return (u8 *)"super speed, 5000 million bits a second";
    if (n == 5) return (u8 *)"super speed, 10000 million bits a second";
    return (u8 *)"a speed Golem doesn't know";
}

// xh_extras: a chain of notes about special things. Each says how far it is to the next (counted in fours; 0 = the last one). At
// most 64, so it always ends.
void xh_extras()
{
    u64 at = (xh_get(XH_CAN) >> 16) * 4;
    for (u64 i = 0; at && i < 64; i++) {
        u64 v = xh_get(at); if (chip_no || v == 0xffffffff) return;
        u64 kind = v & 255;
        if (kind == 1) {
            show((u8 *)"  who owns it: ");
            if (v >> 24 & 1) show((u8 *)"the running system"); else show((u8 *)"nobody has claimed it for the running system");
            if (v >> 16 & 1) show((u8 *)"; the firmware's hidden part holds it");
            else show((u8 *)"; the firmware's hidden part doesn't hold it");
            show((u8 *)"  ("); show_hex(v, 8); show((u8 *)" "); show_hex(xh_get(at + 4), 8); show((u8 *)")\n");
        } else if (kind == 2) {
            u64 p = xh_get(at + 8); u64 from = p & 255; u64 many = p >> 8 & 255; show((u8 *)"  ports "); show_number(from);
            show((u8 *)" to "); show_number(from + many - (many > 0)); show((u8 *)": USB "); show_hex(v >> 24, 1);
            show((u8 *)"."); show_hex(v >> 20 & 15, 1); show((u8 *)"\n");
        } else {
            show((u8 *)"  special thing number "); show_number(kind);
            if (kind == 10) show((u8 *)" (for finding mistakes over a cable)");
            if (kind >= 192) show((u8 *)" (the maker's own)");
            show((u8 *)"\n");
        }
        if (!(v >> 8 & 255)) return;
        at = at + (v >> 8 & 255) * 4;
    }
}

// xh_thing: what is this, in words? "kind" is the group a face says it belongs to.
u8 *xh_thing(u64 kind)
{
    if (kind == 8) return (u8 *)"storage"; if (kind == 9) return (u8 *)"more ports (a hub)";
    if (kind == 14) return (u8 *)"webcam"; if (kind == 3) return (u8 *)"keys, a mouse or the like";
    if (kind == 1) return (u8 *)"sound"; if (kind == 2 || kind == 10) return (u8 *)"a line for data";
    if (kind == 224) return (u8 *)"wireless, or a phone's internet"; if (kind == 11) return (u8 *)"card reader for chip cards";
    if (kind == 255) return (u8 *)"its maker's own kind";
    return (u8 *)"something else";
}

// xh_known: what the firmware knows on this controller. It only looks into the firmware's own notes. The port is by the
// firmware's count; every number after it is a port of a hub.
void xh_known()
{
    u64 count = 0; u64 all = 0; u64 n = xh_way_long(xh_way(xh_handle));
    if (!n || ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) return;
    for (u64 i = 0; i < count; i++) {
        u64 h = get64(all + i * 8); u64 face = 0; u8 device[24]; u8 d[16]; if (!xh_hangs_on(h, xh_handle)) continue;
        if (ask(boot, 152, h, (u64)name_usb, (u64)&face, 0, 0, 0) || ask(face, 48, face, (u64)device, 0, 0, 0, 0)
            || ask(face, 64, face, (u64)d, 0, 0, 0, 0)) continue;
        show((u8 *)"  the firmware knows "); show_hex(get16((u64)device + 8), 4); show((u8 *)":");
        show_hex(get16((u64)device + 10), 4); show((u8 *)"  at its port"); u64 w = xh_way(h) + n;
        while (get16(w) == 0x0503) { show((u8 *)" "); show_number(((u8 *)w)[4] + 1); w = w + get16(w + 2); }
        show((u8 *)", face "); show_number(d[2]); show((u8 *)": "); show_line(xh_thing(d[5]));
    }
    give((u8 *)all);
}

// xh_look: everything about one controller. NOTHING here writes to it.
void xh_look(u64 c)
{
    chip_line(c); if (!xh_open(c)) return;
    u64 v = xh_get(XH_FIRST) >> 16; show((u8 *)"  xHCI version "); show_hex(v >> 8, 1); show((u8 *)"."); show_hex(v & 255, 2);
    show((u8 *)", room for "); show_number(xh_slots); show((u8 *)" devices, "); show_number(xh_ports); show((u8 *)" ports\n");
    u64 s = xh_get(xh_base + XH_STATE); u64 m = xh_get(xh_base + XH_MAIN); show((u8 *)"  it is ");
    if (s & 1) show((u8 *)"standing still"); else show((u8 *)"running"); if (s & 4) show((u8 *)", AND SAYS IT BROKE DOWN");
    show((u8 *)" (switches "); show_hex(m, 8); show((u8 *)", state "); show_hex(s, 8); show((u8 *)")\n");
    u64 z = xh_get(xh_base + XH_PAGES) & 0xffff; show((u8 *)"  page sizes:");
    for (u64 i = 0; i < 16; i++) if (z >> i & 1) { show((u8 *)" "); show_number((u64)4096 << i); }
    u64 k = xh_get(XH_CAN); show((u8 *)" bytes; notes of "); if (k & 4) show((u8 *)"64"); else show((u8 *)"32");
    show((u8 *)" bytes; reaches "); if (k & 1) show((u8 *)"all memory"); else show((u8 *)"only the lowest 4 GB");
    u64 e = xh_get(XH_FACTS2); show((u8 *)"; wants "); show_number((e >> 21 & 31) << 5 | e >> 27);
    show((u8 *)" pages for itself\n");
    xh_extras(); u64 empty = 0;
    for (u64 i = 0; i < xh_ports; i++) {
        u64 p = xh_port(i); if (!(p & 1)) { empty++; continue; }
        show((u8 *)"  port "); show_number(i + 1); show((u8 *)": something is plugged in, ");
        if (p & 2) show(xh_speed(p >> 10 & 15)); else show((u8 *)"not switched on"); show((u8 *)"  ("); show_hex(p, 8);
        show((u8 *)")\n");
    }
    show((u8 *)"  "); show_number(empty); show_line((u8 *)" ports are empty"); xh_known();
}

// xh_is: is this chip a controller that works our way?
u64 xh_is(u64 c) { return chip_card(c, CARD_KIND) >> 8 == (XH_KIND << 8 | XH_WAY) && !chip_no; }

void xh_own(u8 *words);                                    // further down
u64 be_command(u8 *w);                                     // further down: drivers/usb/faces.c
// usb: what happens when you type it.
void usb(u8 *what)
{
    if (be_command(what)) return;
    if (starts(what, (u8 *)"own") && (!what[3] || what[3] == ' ')) { xh_own(what + 3); return; }
    if (*what) {
        show_line((u8 *)"usb: only  usb  (a look),  usb look beside,  usb beside on|off  (for a loudspeaker and the webcam), or  usb own  (our own driver, on a second controller)");
        return;
    }
    u64 all = chips_ask(); u64 seen = 0;
    for (u64 i = 0; i < chips_many; i++) {
        u64 c = chip_open(all, i); if (!c || !xh_is(c)) continue; xh_handle = get64(all + i * 8); xh_look(c); seen++;
    }
    give((u8 *)all);
    if (seen) show_line((u8 *)"This was only a look: nothing was written to it.");
    else show_line((u8 *)"usb: this PC has no controller of the kind Golem knows (xHCI)");
}
