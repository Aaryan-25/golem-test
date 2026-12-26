// drivers/blue/talk.c: talking to the Bluetooth chip
// (It goes on in drivers/blue/chip.c, drivers/blue/blue.c.)
//
// Bluetooth, for the chip in the Dell: 8087:0a2a, the Bluetooth half of Intel's 7265. This script talks to it, gives it its
// maker's repairs, and asks who is around.
//
// THE CHIP hangs on USB, inside the PC, and the firmware's own USB already reaches it (golem/online/way.c talks to the phone in
// the same way). So no USB driver of our own is needed. We only ever talk to its first face; nothing is reset or plugged in anew,
// because the pendrive and the phone hang on the same USB.
//
// TALKING: we send an ORDER (two bytes with its number, one with the length, then the content) over the control pipe. What the
// chip has to say comes back as NEWS over a small pipe of its own: one byte with the kind, one with the length, then the content.
// Long news come in pieces of 64 bytes. News nobody asked for may come in between. This language (HCI) is the same for every
// Bluetooth chip.
//
// THE MAKER'S FILE: the chip has its program built in, but with mistakes. Intel gives out a file with repairs for each version of
// it (drivers/ibt-hw-..., unchanged, closed code, with its licence beside it).
// It is a row of orders, each with the news that has to come back. The orders are only taken while the chip is in the MAKER'S
// MODE, so whatever happens, we lead it out of there again. The repairs last until the PC is switched off. How it goes, and which
// file fits, is from Linux's open driver (btintel.c, btusb.c).
//
// HEADPHONES (calling, pairing, sound): drivers/blue/pipes.c goes on from here. A Bluetooth mouse would need the same beginning,
// and then its own small language (HID): that isn't there yet.
//
// WHAT CAN GO WRONG: as with Wi-Fi, a note lies on the pendrive while we try (golem\blue-trying), and the PC's alarm clock runs.
// If everything freezes, the PC restarts by itself, and the next try sees the note.
//
// Typing it:  blue         is the chip there, what is it?          blue start   give it its maker's repairs
//             blue list    who is around? (about half a minute)    blue again   after a freeze: it may be tried again

enum { BL_DONE = 14, BL_BEGUN = 15, BL_MAKERS = 255 };      // kinds of news: "order done", "order begun", and Intel's own
enum { BL_RESET = 0x0c03, BL_VERSION = 0x1001, BL_ADDRESS = 0x1009, BL_INTEL_VERSION = 0xfc05, BL_MODE = 0xfc11,
    BL_REPAIR = 0xfc8e, BL_INTEL_NEWS = 0xfc52 };
// the chip's face, the firmware's name for it, the pipe for news, and how big a piece of news is
u64 bl_face, bl_handle, bl_pipe, bl_piece;
u8 bl_in[2048]; u64 bl_have;                               // the pieces that came, and how many bytes of them wait
u8 bl_e[300];                                              // the news we're looking at
// what went wrong: in words, at which order, what the firmware said, what the chip said
u8 *bl_why; u64 bl_order, bl_code, bl_said;
// Intel's version bytes: 1 to 3 the hardware, 4 to 8 the program in it, 9 how many repairs it has
u8 bl_v[10];
u8 bl_address[6];                                          // its own address, last byte first
void bl_heard();                                           // further down: did the news say who is around?

// ---- Talking

// bl_there: is the face still there? (If the firmware lost the chip, using it would crash us.)
u64 bl_there()
{
    u64 a = 0; if (bl_face && ask(boot, 152, bl_handle, (u64)name_usb, (u64)&a, 0, 0, 0) == 0 && a == bl_face) return 1;
    bl_face = 0; return 0;
}

// bl_find: look for the chip among the USB faces the firmware knows. It has two faces of the same kind: the second is only for
// telephone sound; ours is number 0, with the pipe for news.
u64 bl_find()
{
    u64 count = 0; u64 all = 0; bl_face = 0; bl_have = 0; u64 other = 0;
    if (ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) {
        show_line((u8 *)"blue: the firmware shows no USB devices"); return 0;
    }
    for (u64 i = 0; i < count && !bl_face; i++) {
        u64 face = 0; u8 device[24]; u8 d[16]; u8 e[8];
        if (ask(boot, 152, get64(all + i * 8), (u64)name_usb, (u64)&face, 0, 0, 0)) continue;
        if (ask(face, 48, face, (u64)device, 0, 0, 0, 0) || ask(face, 64, face, (u64)d, 0, 0, 0, 0)) continue;
        if (d[5] != 0xe0 || d[6] != 1 || d[7] != 1 || d[2]) continue;
        if (get32((u64)device + 8) != 0x0a2a8087) { other = 1; continue; }
        for (u64 j = 0; j < d[4]; j++) {
            if (ask(face, 72, face, j, (u64)e, 0, 0, 0) || (e[3] & 3) != 3 || !(e[2] & 128)) continue;
            bl_pipe = e[2]; bl_piece = get16((u64)e + 4) & 0x7ff;
            if (bl_piece && bl_piece <= 1024) { bl_face = face; bl_handle = get64(all + i * 8); }
        }
    }
    give((u8 *)all); if (bl_face) return 1;
    if (other) show_line((u8 *)"blue: there's a Bluetooth chip, but not the Dell's (8087:0a2a), and Golem only knows that one");
    else show_line((u8 *)"blue: no Bluetooth chip here (or it's switched off in the firmware's settings)");
    return 0;
}

// bl_send: one order to the chip. (0x20: "for this kind of device, from us". It gets a second for it.)
u64 bl_send(u64 order, u8 *p, u64 n)
{
    u8 q[8]; u8 status_[8]; u8 t[260]; bl_order = order; bl_code = 0; bl_said = 0; if (n > 255) return 0;
    if (!bl_there()) { bl_why = (u8 *)"the chip has gone from the USB"; return 0; }
    put16((u64)t, order); t[2] = (u8)n; copy(t + 3, p, n); put64((u64)q, 0); q[0] = 0x20; put16((u64)q + 6, n + 3);
    firmware_function go = (firmware_function)get64(bl_face);
    bl_code = go(bl_face, (u64)q, 1, 1000, (u64)t, n + 3, (u64)status_, 0, 0, 0);
    if (bl_code) { bl_why = (u8 *)"the order didn't get through"; return 0; }
    return 1;
}
// bl_news: the next news, whole, into bl_e. 0 = the alarm rang first (alarm_set comes before this). Pieces are put behind each
// other until as much is there as the second byte says.
u64 bl_news()
{
    while (1) {
        if (bl_have >= 2 && bl_have >= 2 + (u64)bl_in[1]) {
            u64 size = 2 + (u64)bl_in[1]; fill(bl_e, 0, 300); copy(bl_e, bl_in, size); bl_have = bl_have - size;
            copy(bl_in, bl_in + size, bl_have); return 1;
        }
        if (alarm_rang()) { bl_have = 0; bl_why = (u8 *)"no answer came"; return 0; }
        if (!bl_there()) { bl_have = 0; bl_why = (u8 *)"the chip has gone from the USB"; return 0; }
        u8 n[8]; u8 status_[8]; put64((u64)n, bl_piece);
        u64 no = ask(bl_face, 24, bl_face, bl_pipe, (u64)bl_in + bl_have, (u64)n, 250, (u64)status_);
        if (!no && get64((u64)n) <= bl_piece) bl_have = bl_have + get64((u64)n);
        if (no) { bl_code = no; if ((no & 255) != 18) pause(5); }      // 18: only "nothing came in this time"
    }
}
// bl_ask: an order, and wait for the news that belongs to it (it's in bl_e then). kind: which kind; for Intel's own news "first"
// is the first byte of the right one. Everything else that comes in between is only looked at for who is around. 0 = the chip
// refused, or said nothing for "most" thousandths of a second.
u64 bl_ask(u64 order, u8 *p, u64 n, u64 kind, u64 first, u64 most)
{
    if (!bl_send(order, p, n)) return 0;
    alarm_set(most);
    while (bl_news()) {
        u64 k = bl_e[0]; u64 ours = 0; u64 no = 0;
        if (k == BL_DONE && bl_e[1] >= 3 && get16((u64)bl_e + 3) == order) { ours = 1; if (bl_e[1] > 3) no = bl_e[5]; }
        if (k == BL_BEGUN && bl_e[1] >= 4 && get16((u64)bl_e + 4) == order) { ours = 1; no = bl_e[2]; }
        if (no) { bl_said = no; bl_why = (u8 *)"the chip refused"; return 0; }
        if (k == kind && (ours || (k == BL_MAKERS && bl_e[2] == first))) return 1;
        if (!ours) bl_heard();
    }
    return 0;
}
// bl_do: an ordinary order: done or not done, within two seconds.
u64 bl_do(u64 order, u8 *p, u64 n) { return bl_ask(order, p, n, BL_DONE, 0, 2000); }
// bl_failed: say what went wrong, with the numbers for whoever looks for the mistake.
void bl_failed()
{
    show((u8 *)"blue: "); show(bl_why); show((u8 *)" (order "); show_hex(bl_order, 4); show((u8 *)", the firmware said ");
    show_hex(bl_code & 255, 2); show((u8 *)", the chip said "); show_hex(bl_said, 2); show_line((u8 *)")");
}

// ---- The safety note

// bl_note: the file that says "trying".
u8 *bl_note() { return (u8 *)"golem\\blue-trying"; }
// bl_begin: find it, then note and alarm clock. 1 = the chip may be used. Afterwards always bl_end.
u64 bl_begin()
{
    if (!bl_find()) return 0;
    if (exists(bl_note())) {
        show_line((u8 *)"blue: the PC stopped in the middle of it last time, so it isn't tried again. To try again anyway: blue again");
        return 0;
    }
    make_folder((u8 *)"golem");
    if (!write_file(bl_note(), (u8 *)"trying\n", 7)) {
        show_line((u8 *)"blue: the pendrive can't be written to, so it isn't tried"); return 0;
    }
    alarm_clock(120); return 1;
}
// bl_end: it went well, or at least nothing froze: the note away, the alarm clock back to what it was. (Inside a task it goes on:
// carapace/updates/auto.c)
void bl_end() { delete(bl_note()); if (record || quiet) alarm_clock(1800); else alarm_clock(0); }
