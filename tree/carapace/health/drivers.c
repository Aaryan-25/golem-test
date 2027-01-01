// carapace/health/drivers.c: who runs what: every chip, and its driver
// (It belongs to carapace/health/found.c, which says what all of it is about.)

// ---- Who runs what: the drivers
u64 wifi_fits();                                           // further down: drivers/wifi/pick.c
// driver_row: one line for the page DRIVERS: who runs it, which part, its numbers, a few words, and how hard a driver of our own
// would be.
void driver_row(u8 *who, u8 *part_, u8 *numbers, u8 *words_, u8 *hard)
{
    found_line((u8 *)"driver", who, part_, numbers); found_put((u8 *)"|"); found_put(words_); found_put((u8 *)"|");
    found_put(hard); found_put((u8 *)"\n");
}
// add_hex4: write a number as four signs from 0 to f, the way makers write the number of a chip.
void add_hex4(u8 *to, u64 n)
{
    u8 t[5];
    for (u64 i = 0; i < 4; i++) { u64 d = n >> (12 - i * 4) & 15; t[i] = (u8)('0' + d); if (d > 9) t[i] = (u8)('a' + d - 10); }
    t[4] = 0; add(to, t);
}
// chip_row: what kind of chip is it, who runs it, and what would it need?   n = how many there are of this kind.
void chip_row(u64 kind, u8 *numbers, u64 n)
{
    u64 k = kind >> 8; u8 *f = (u8 *)"firmware"; u8 *no = (u8 *)"nobody"; u8 *idle_ = (u8 *)"idle"; u8 *none = (u8 *)"";
    // (since the install Golem may live on the disk itself)
    u8 *inside = (u8 *)"The firmware can read and write it. Golem lives on the pendrive, and doesn't use it.";
    if (on_disk()) inside = (u8 *)"The firmware reads and writes it. Golem lives on it.";
    if (k == 3) driver_row(f, (u8 *)"Graphics", numbers,
        (u8 *)"The firmware puts our picture on the screen. That's enough for everything Golem shows. A driver of its own would make big pictures quicker and allow 3D and AI, but it's one of the biggest there are.", (u8 *)"very hard");
    else if (kind == 0x0280 && wifi_fits()) driver_row((u8 *)"golem", (u8 *)"Wi-Fi", numbers,
        (u8 *)"Golem's own driver (drivers/wifi/). The program inside the chip is Intel's, closed code. Type: wifi list, wifi join", (u8 *)"");
    else if (kind == 0x0280) driver_row(no, (u8 *)"Wi-Fi", numbers,
        (u8 *)"Golem has a driver for Intel's 7265, but this is another chip: it needs its own maker's file, and other places.",
        (u8 *)"hard");
    else if (k == 2) driver_row(no, (u8 *)"Cable network", numbers,
        (u8 *)"Two rows of packets in memory that the chip reads and fills. The internet part above it is there already.",
        (u8 *)"medium");
    else if (kind == 0x0403) driver_row((u8 *)"golem", (u8 *)"Sound", numbers,
        (u8 *)"Golem's own driver (drivers/sound/). Type: sound tone, or sound FILE.wav", (u8 *)"");
    else if (k == 4) driver_row(no, (u8 *)"Sound", numbers,
        (u8 *)"Not of the usual kind (HD Audio), and Golem only knows that one.", (u8 *)"medium");
    else if (kind == 0x0108) driver_row(f, (u8 *)"Disk (NVMe)", numbers,
        inside,
        (u8 *)"medium");
    else if (k == 1) driver_row(f, (u8 *)"Disk", numbers,
        inside,
        (u8 *)"medium");
    else if (kind == 0x0c03) driver_row(f, (u8 *)"USB", numbers,
        (u8 *)"The firmware talks to everything that is plugged in, and Golem uses it for the pendrive, the keys and the phone.",
        (u8 *)"hard");
    else if (k == 8 && (kind & 255) == 5) driver_row(no, (u8 *)"Card reader or built-in storage", numbers,
        (u8 *)"For memory cards. Some firmwares can already read a card that is in when the PC starts.", (u8 *)"medium");
    else if (k == 0x11) driver_row(no, (u8 *)"Heat control, and small lines", numbers,
        (u8 *)"Chips like this measure heat, or lead to small parts like the touchpad. Heat itself Golem reads from the processor.", (u8 *)"medium");
    else if (kind == 0x0c80 || kind == 0x0780 || k == 7 || kind == 0x0c05) {
        u8 t[40]; t[0] = 0; add(t, (u8 *)"Small lines inside the PC");
        if (n > 1) { add(t, (u8 *)" ("); add_number(t, n, 0); add(t, (u8 *)")"); }
        driver_row(idle_, t, numbers, (u8 *)"They only lead to other parts. A driver for one of those would use them; by themselves they do nothing.", none);
    }
    else {
        u8 t[40]; t[0] = 0; if (k == 6) add(t, (u8 *)"Bridges"); else { add(t, (u8 *)"Other chips, kind "); add_hex4(t, kind); }
        if (n > 1) { add(t, (u8 *)" ("); add_number(t, n, 0); add(t, (u8 *)")"); }
        u8 *w = (u8 *)"They join the other chips together. They work by themselves.";
        if (k != 6) w = (u8 *)"Golem doesn't know what this kind of chip is for. Nothing it does needs it.";
        driver_row(idle_, t, numbers, w, none);
    }
}
// drivers_chips: a line for every chip in the PC: who made it, and who looks after it (we, the firmware, or nobody).
void drivers_chips()
{
    u64 count = 0; u64 all = 0; u64 chip = 0; u64 *kinds = (u64 *)take(1024); u64 *times_ = (u64 *)take(1024);
    u8 *ids = take(128 * 64); u64 n = 0; if (!kinds || !times_ || !ids) return;
    if (ask(boot, 312, 2, (u64)name_chip, 0, (u64)&count, (u64)&all, 0)) count = 0;
    for (u64 i = 0; i < count; i++) {
        u8 c[16];
        if (ask(boot, 152, get64(all + i * 8), (u64)name_chip, (u64)&chip, 0, 0, 0)
            || ask(chip, 48, chip, 2, 0, 4, (u64)c, 0)) continue;
        u64 kind = get16((u64)c + 10); if (kind >> 8 == 6) kind = 0x0600; if (kind >> 8 == 0x0c && kind != 0x0c03) kind = 0x0c80;
        if (kind >> 8 == 7) kind = 0x0c80;
        u64 k = 0; while (k < n && kinds[k] != kind) k++;
        if (k == n) { if (n == 128) continue; kinds[n] = kind; n++; }
        times_[k] = times_[k] + 1;
        if (times_[k] < 5) {
            u8 *t = ids + k * 64; if (t[0]) add(t, (u8 *)" "); add_hex4(t, get16((u64)c)); add(t, (u8 *)":");
            add_hex4(t, get16((u64)c + 2));
        }
    }
    for (u64 k = 0; k < n; k++) chip_row(kinds[k], ids + k * 64, times_[k]);
    if (all) give((u8 *)all);
    give((u8 *)kinds); give((u8 *)times_); give(ids);
}
// drivers_usb: everything that is plugged into USB, inside the PC or outside. Each thing once.
void drivers_usb()
{
    u64 count = 0; u64 all = 0; u64 had[64]; u64 n = 0;
    if (ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) return;
    // What hangs on USB. The same thing can have several faces: it's told only once.
    for (u64 i = 0; i < count; i++) {
        u64 face = 0; u8 device[24]; u8 d[16];
        if (ask(boot, 152, get64(all + i * 8), (u64)name_usb, (u64)&face, 0, 0, 0)
            || ask(face, 48, face, (u64)device, 0, 0, 0, 0) || ask(face, 64, face, (u64)d, 0, 0, 0, 0)) continue;
        u64 kind = (u64)d[5] << 16 | (u64)d[6] << 8 | d[7]; u64 who = get32((u64)device + 8); u64 k = 0;
        while (k < n && had[k] != who) k++;
        if (k < n || n == 64) continue;
        had[n] = who; n++; u8 id[20]; id[0] = 0; add_hex4(id, who & 0xffff); add(id, (u8 *)":"); add_hex4(id, who >> 16);
        // By its kind: who looks after it?
        if (kind == 0xe00103 || kind == 0x0202ff || kind == 0xef0401) driver_row((u8 *)"golem",
            (u8 *)"Internet through the phone", id,
            (u8 *)"Golem's own driver (golem/online/): the phone gives it a network over the USB cable.", (u8 *)"");
        else if (kind == 0xe00101) driver_row((u8 *)"nobody", (u8 *)"Bluetooth", id,
            (u8 *)"Waking it and who is around work (blue list). Headphones are written but not tried yet: blue pair, then blue tone. A Bluetooth mouse is still missing.", (u8 *)"hard");
        else if (d[5] == 14) driver_row((u8 *)"nobody", (u8 *)"Webcam", id,
            (u8 *)"Taking a picture is written but not tried yet: cam photo. It needs a pipe of our own beside the firmware (usb beside on).", (u8 *)"very hard");
        else if (d[5] == 8) driver_row((u8 *)"firmware", (u8 *)"Pendrive", id, (u8 *)"The firmware reads and writes it.",
            (u8 *)"");
        else if (d[5] == 3) driver_row((u8 *)"firmware", (u8 *)"Keyboard or mouse on USB", id,
            (u8 *)"The firmware gives us its keys, and Golem moves the arrow with a mouse.", (u8 *)"");
        else if (d[5] == 9) driver_row((u8 *)"firmware", (u8 *)"USB hub", id, (u8 *)"The firmware looks behind it.", (u8 *)"");
        else driver_row((u8 *)"nobody", (u8 *)"Something on USB", id, (u8 *)"Golem doesn't know what this is.", (u8 *)"");
    }
    give((u8 *)all);
}
u64 light_works();                                         // further down: drivers/screen/light.c
// drivers_rest: parts that no list of chips tells about. A PC without a battery or a touchpad gets these rows too, so they say
// "if it has one".
void drivers_rest()
{
    driver_row((u8 *)"golem", (u8 *)"Heat of the processor", (u8 *)"",
        (u8 *)"Golem reads it from the processor itself (carapace/health/check.c).", (u8 *)"");
    driver_row((u8 *)"firmware", (u8 *)"Keyboard inside", (u8 *)"",
        (u8 *)"The firmware gives us the keys. It doesn't tell when a key is let go, and not every special key: for that we need a driver of our own.", (u8 *)"easy");
    driver_row((u8 *)"firmware", (u8 *)"Clock, restart and off", (u8 *)"", (u8 *)"The firmware does it when we ask.", (u8 *)"");
    if (exists(battery_seen())) driver_row((u8 *)"golem", (u8 *)"Battery", (u8 *)"",
        (u8 *)"Golem reads the maker's own small programs in the firmware's tables, and runs the ones that ask the battery (drivers/tongue/, drivers/power/battery.c).", (u8 *)"");
    else driver_row((u8 *)"nobody", (u8 *)"Battery (if it has one)", (u8 *)"",
        (u8 *)"A small helper chip on the board knows how full it is. How to ask that chip stands in the firmware's tables, which are written in a little language of their own; we need to read that, or find out this laptop's places by trying.", (u8 *)"medium");
    if (light_works()) driver_row((u8 *)"golem", (u8 *)"Brightness", (u8 *)"",
        (u8 *)"Golem's own driver (drivers/screen/light.c): the command light changes it.", (u8 *)"");
    else driver_row((u8 *)"nobody", (u8 *)"Brightness", (u8 *)"",
        (u8 *)"One number in the graphics chip says how bright the lamp behind the screen is. The place differs from one kind of chip to another.", (u8 *)"easy");
    // (the note touch-off is only there if you switched it off: drivers/touch/touch.c)
    if (exists((u8 *)"golem\\touch-off")) driver_row((u8 *)"nobody", (u8 *)"Touchpad", (u8 *)"",
        (u8 *)"Golem has a driver for it, but you switched it off. Type: touch on", (u8 *)"");
    else driver_row((u8 *)"golem", (u8 *)"Touchpad (if it has one)", (u8 *)"",
        (u8 *)"Golem's own driver (drivers/touch/). It's switched on.", (u8 *)"");
    driver_row((u8 *)"golem", (u8 *)"Sleep", (u8 *)"",
        (u8 *)"Golem darkens the screen and rests until a key is pressed (drivers/power/). True sleep, with nearly everything off, is not there yet.", (u8 *)"");
}
