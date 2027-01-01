// drivers/usb/own.c: our own USB driver: one device in our hand, from taking it to giving it back
// (It belongs to drivers/usb/look.c, which says what all of it is about.)

// hand_new: a new note to hand over about the device. "which" says which parts of it count.   hand_pipe: the part about one pipe.
// "kind": 4 = orders, 6 = bulk in, 2 = bulk out.
void hand_new(u64 which) { fill((u8 *)(xm + XM_HAND), 0, 4096); put32(xm + XM_HAND + 4, which); }
// hand_pipe: describe one of a device's pipes to the chip: which list, how big its pieces are.
void hand_pipe(u64 where, u64 kind, u64 size, u64 r)
{
    // (6 = try three times)
    u64 p = xm + XM_HAND + (where + 1) * xh_note_size; put32(p + 4, 6 | kind << 3 | size << 16); put64(p + 8, row_place(r) | 1);
    put32(p + 16, size);
}

// xh_begin: a device at port i gets its number and its address. 1 = it can be talked to.
u64 xh_device_on;                                          // 1 = it has a number, which must be given back
u64 xh_begin(u64 i)
{
    // (keep: the bits that may be written back as they are. Some of the others switch something off when you write a 1)
    u64 at = xh_base + XH_PORTS + i * 16; u64 keep = 0x0e00c200; u64 s = xh_get(at); xh_device_on = 0;
    // not switched on yet: shake it awake (USB 2; USB 3 ports do it by themselves)
    if (!(s & 2)) {
        xh_put(at, (s & keep) | 16);
        if (!xh_until(at, 0x200000, 0x200000, 500)) { xh_why = (u8 *)"the port doesn't come back after its reset"; return 0; }
        xh_put(at, (xh_get(at) & keep) | 0x200000); pause(20); s = xh_get(at);
        if (!(s & 2)) { xh_why = (u8 *)"the port doesn't switch on"; return 0; }
    }
    u64 speed_ = s >> 10 & 15; u64 size = 64; if (speed_ == 1 || speed_ == 2) size = 8; if (speed_ > 3) size = 512;
    if (!xh_order(0, (u64)XN_SLOT << 10)) { xh_why = (u8 *)"the controller gives it no number"; return 0; }
    xh_slot = xa_control >> 24;
    if (!xh_slot || xh_slot > xh_slots) { xh_why = (u8 *)"the controller gives it a number that makes no sense"; return 0; }
    xh_device_on = 1; row_new(ROW_TALK); row_new(ROW_IN); row_new(ROW_OUT); fill((u8 *)(xm + XM_KEPT), 0, 4096);
    put64(xm + XM_DEVICES + xh_slot * 8, xm + XM_KEPT);
    hand_new(3); u64 p = xm + XM_HAND + xh_note_size; put32(p, speed_ << 20 | 1 << 27); put32(p + 4, (i + 1) << 16);
    hand_pipe(1, 4, size, ROW_TALK);
    if (!xh_order(xm + XM_HAND, (u64)XN_ADDRESS << 10 | xh_slot << 24)) { xh_why = (u8 *)"it doesn't take an address"; return 0; }
    pause(5); if (!xh_ask(128, 6, 256, 0, 8)) { xh_why = (u8 *)"it doesn't answer"; return 0; }
    // Slow devices say only now how big a piece may be on the pipe for orders. If it isn't what we thought, tell the controller.
    u64 real = ((u8 *)(xm + XM_DATA))[7]; if (speed_ < 3 && real != size) {
        if (real != 16 && real != 32 && real != 64 && real != 8) {
            xh_why = (u8 *)"it says a size that makes no sense"; return 0;
        }
        hand_new(2); hand_pipe(1, 4, real, ROW_TALK);
        if (!xh_order(xm + XM_HAND, (u64)XN_BETTER << 10 | xh_slot << 24)) {
            xh_why = (u8 *)"the controller doesn't take the right size"; return 0;
        }
    }
    return 1;
}
// xh_finish: give the device's number back, so that the memory is free for the next one. 0 = the controller doesn't answer any
// more, then stop.
u64 xh_finish()
{
    if (!xh_device_on) return 1; xh_device_on = 0; if (!xh_order(0, (u64)XN_SLOT_OFF << 10 | xh_slot << 24)) return 0;
    put64(xm + XM_DEVICES + xh_slot * 8, 0); return 1;
}

// xh_pipes: open the two bulk pipes, and choose the device's setting number "chosen". 1 = open.
u64 xh_pipes(u64 in_, u64 in_size, u64 out_, u64 out_size, u64 chosen)
{
    u64 a = (in_ & 15) * 2 + 1; u64 b = (out_ & 15) * 2; u64 last_ = a; if (b > a) last_ = b;
    hand_new(1 | (u64)1 << a | (u64)1 << b); u64 p = xm + XM_HAND + xh_note_size; copy((u8 *)p, (u8 *)(xm + XM_KEPT), 16);
    put32(p, (get32(p) & 0x7ffffff) | last_ << 27); put32(p + 12, 0); hand_pipe(a, 6, in_size, ROW_IN);
    hand_pipe(b, 2, out_size, ROW_OUT);
    return xh_order(xm + XM_HAND, (u64)XN_PIPES << 10 | xh_slot << 24) && xh_ask(0, 9, chosen, 0, 0);
}

// xh_talk: read what the device says about itself, and show it. With "words", and if it is a plain serial line (0403:6001), send
// them through it and show what comes back.
void xh_talk(u64 i, u8 *words)
{
    u8 *b = (u8 *)(xm + XM_DATA); show((u8 *)"  port "); show_number(i + 1); show((u8 *)": ");
    if (!xh_begin(i)) { show(xh_why); show((u8 *)" (answer "); show_number(xh_code); show((u8 *)")\n"); return; }
    if (!xh_ask(128, 6, 256, 0, 18) || b[0] < 18 || b[1] != 1) { show_line((u8 *)"it doesn't say who it is"); return; }
    u64 maker = get16(xm + XM_DATA + 8); u64 which = get16(xm + XM_DATA + 10); u64 name = b[15];
    show_hex(maker, 4); show((u8 *)":"); show_hex(which, 4); show((u8 *)", number "); show_number(xh_slot); show((u8 *)", ");
    show_line(xh_speed(xh_get(xh_base + XH_PORTS + i * 16) >> 10 & 15));
    if (!xh_ask(128, 6, 512, 0, 9) || b[1] != 2) { show_line((u8 *)"    it doesn't say what it can do"); return; }
    u64 n = get16(xm + XM_DATA + 2);
    if (n < 9 || n > 4096) { show_line((u8 *)"    its notes are too long, or make no sense"); return; }
    if (!xh_ask(128, 6, 512, 0, n)) { show_line((u8 *)"    it doesn't give its notes"); return; }
    // The notes, one behind the other, each with its length first (drivers/usb/cam.c walks the same way).
    u64 at = 0; u64 chosen = b[5]; u64 in_ = 0; u64 out_ = 0; u64 in_size = 0; u64 out_size = 0;
    while (at + 2 <= n) {
        u8 *p = b + at; u64 l = p[0]; if (l < 2 || at + l > n) break;
        if (p[1] == 4 && l >= 9) { show((u8 *)"    face "); show_number(p[2]); show((u8 *)": "); show_line(xh_thing(p[5])); }
        if (p[1] == 5 && l >= 7 && (p[3] & 3) == 2) {
            u64 z = get16((u64)p + 4) & 2047;
            if (p[2] & 128) { if (!in_) { in_ = p[2]; in_size = z; } } else if (!out_) { out_ = p[2]; out_size = z; }
        }
        at = at + l;
    }
    if (*words && maker == 0x0403 && which == 0x6001 && in_ && out_) {
        if (!xh_pipes(in_, in_size, out_, out_size, chosen)) {
            show((u8 *)"    its pipes don't open (answer "); show_number(xh_code); show((u8 *)")\n"); return;
        }
        n = length(words); if (n > 1000) n = 1000; copy(b, words, n); u64 sent = xh_carry(out_, n, 2000); show((u8 *)"    sent ");
        show_number(sent); show((u8 *)" of "); show_number(n); show((u8 *)" bytes\n");
        // (this kind of line puts two bytes about itself in front of each piece)
        for (u64 k = 0; sent && k < 20; k++) {
            fill(b, 0, 4096); u64 got = xh_carry(in_, in_size, 2000);
            if (!xh_code) { show_line((u8 *)"    nothing came back"); return; }
            if (got > 2) {
                show((u8 *)"    came back: ");
                for (u64 j = 2; j < got; j++) {
                    u8 c[2]; c[0] = b[j]; c[1] = 0; if (c[0] < 32 || c[0] > 126) c[0] = '.'; show(c);
                }
                show((u8 *)"\n"); return;
            }
            pause(50);
        }
        return;
    }
    // Its name comes last: some devices don't like the question, and then the pipe for orders stays shut.
    if (name && xh_ask(128, 6, 768 | name, 0x409, 255) && b[1] == 3 && b[0] > 2) {
        show((u8 *)"    it calls itself \"");
        for (u64 j = 2; j + 1 < b[0]; j = j + 2) {
            u8 c[2]; c[0] = b[j]; c[1] = 0; if (b[j + 1] || c[0] < 32 || c[0] > 126) c[0] = '?'; show(c);
        }
        show((u8 *)"\"\n");
    }
}

// xh_reset: stand still, and forget everything. 1 = it did.
u64 xh_reset()
{
    u64 m = xh_base + XH_MAIN; xh_put(m, xh_get(m) & 0xfffffffe); if (!xh_until(xh_base + XH_STATE, 1, 1, 100)) return 0;
    xh_put(m, 2); pause(2); return xh_until(m, 2, 0, 1000) && xh_until(xh_base + XH_STATE, 0x800, 0, 1000);
}
// xh_wake: our memory, the reset, and our rows. The firmware has let go before. 1 = it runs, for us.
u64 xh_wake()
{
    // its places on, and it may use memory
    xm = 0; if (ask(xh, 120, xh, 2, 0x600, 0, 0, 0)) { xh_why = (u8 *)"the firmware doesn't let us use it"; return 0; }
    if (!xh_open(xh)) { xh_why = (u8 *)"it can't be read"; return 0; }
    if (!(xh_get(xh_base + XH_PAGES) & 1)) { xh_why = (u8 *)"it doesn't work with pages of 4096"; return 0; }
    // If the firmware's hidden part holds it, ask for it (bit 24), and wait until bit 16 goes.
    u64 at = (xh_get(XH_CAN) >> 16) * 4;
    for (u64 i = 0; at && i < 64; i++) {
        u64 v = xh_get(at);
        if ((v & 255) == 1 && v >> 16 & 1) {
            xh_put(at, v | 0x1000000);
            if (!xh_until(at, 0x10000, 0, 1000)) {
                xh_put(at, v); xh_why = (u8 *)"the firmware's hidden part doesn't let go of it"; return 0;
            }
        }
        if (!(v >> 8 & 255)) break;
        at = at + (v >> 8 & 255) * 4;
    }
    u64 e = xh_get(XH_FACTS2); u64 extra = (e >> 21 & 31) << 5 | e >> 27; xm_pages = XM_FREE / 4096 + extra; u64 got = 0xffffffff;
    if (ask(boot, 40, 1, 4, xm_pages, (u64)&got, 0, 0)) { xh_why = (u8 *)"there isn't enough memory"; return 0; }
    xm = got; fill((u8 *)xm, 0, xm_pages * 4096);
    if (!xh_reset()) { xh_why = (u8 *)"it doesn't stop and start fresh"; return 0; }
    xh_bells = xh_get(XH_BELLS) & 0xfffffffc; xh_clock = xh_get(XH_CLOCK) & 0xffffffe0; xh_note_size = 32;
    if (xh_get(XH_CAN) & 4) xh_note_size = 64;
    for (u64 i = 0; i < extra; i++) put64(xm + XM_LIST + i * 8, xm + XM_FREE + i * 4096);
    if (extra) put64(xm + XM_DEVICES, xm + XM_LIST);       // (place 0 of the list of devices is for the controller's own pages)
    row_new(ROW_ORDERS); xa_at = 0; xa_turn = 1; put64(xm + XM_NOTE, xm + XM_ANSWERS); put32(xm + XM_NOTE + 8, 256);
    u64 o = xh_base; xh_put(o + XH_SLOTS, xh_slots); xh_put_long(o + XH_DEVICES, xm + XM_DEVICES);
    xh_put_long(o + XH_ORDERS, row_place(ROW_ORDERS) | 1);
    // the answers: one row, up to where we read, where the note about it lies
    xh_put(xh_clock + 0x28, 1); xh_put_long(xh_clock + 0x38, xm + XM_ANSWERS); xh_put_long(xh_clock + 0x30, xm + XM_NOTE);
    // (it may not interrupt the processor: we look ourselves)
    xh_put(o + XH_MAIN, 1); if (!xh_until(o + XH_STATE, 1, 0, 100)) { xh_why = (u8 *)"it doesn't start"; return 0; }
    return 1;
}
// xh_give_back: stop it, and only then give our memory back. If it doesn't stop, it may still write there: then that memory stays
// its own.
void xh_give_back()
{
    if (xm) {
        if (xh_reset()) ask(boot, 48, xm, xm_pages, 0, 0, 0, 0);
        else show_line((u8 *)"  it didn't stop at the end. Better restart the PC");
        xm = 0;
    }
    if (!xh_was) ask(xh, 120, xh, 3, 0x400, 0, 0, 0);
    ask(boot, 264, xh_handle, 0, 0, 1, 0, 0);              // the firmware takes over again, with everything on it
}

// xh_any_disk: is there anything on this controller that the firmware reads and writes as a disk, or storage it doesn't use? When
// something can't be asked, the answer is yes.
u64 xh_any_disk(u64 controller)
{
    u64 yes = 0; u64 count = 0; u64 all = 0;
    if (ask(boot, 312, 2, (u64)name_disk, 0, (u64)&count, (u64)&all, 0) == 0) {
        for (u64 i = 0; i < count; i++) if (xh_hangs_on(get64(all + i * 8), controller)) yes = 1; give((u8 *)all);
    }
    count = 0; all = 0; if (ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) return yes;
    for (u64 i = 0; i < count; i++) {
        u64 h = get64(all + i * 8); u64 face = 0; u8 d[16]; if (!xh_hangs_on(h, controller)) continue;
        if (ask(boot, 152, h, (u64)name_usb, (u64)&face, 0, 0, 0) || ask(face, 64, face, (u64)d, 0, 0, 0, 0)
            || d[5] == 8) yes = 1;
    }
    give((u8 *)all); return yes;
}
// xh_no: why our driver may not have this controller. 0 = it may. "home" says whether we know at all which chip Golem's own
// pendrive hangs on: if we don't, the answer is always no.
u8 *xh_no(u64 controller, u64 home)
{
    if (!home) return (u8 *)"Golem can't tell where its own pendrive hangs, so it touches none";
    if (!xh_way_long(xh_way(controller))) return (u8 *)"the firmware doesn't say where it sits";
    if (xh_hangs_on(get64(me + 24), controller)) return (u8 *)"Golem's own pendrive hangs on it. Taking it over would cut off Golem";
    if (xh_any_disk(controller)) return (u8 *)"there is storage on it, and that could be damaged";
    if (control && xh_hangs_on(control_handle, controller)) return (u8 *)"the phone with the internet hangs on it";
    return 0;
}

// xh_note: the file that says "trying".
u8 *xh_note() { return (u8 *)"golem\\usb-trying"; }
// xh_own: the command "usb own". It looks for a controller that is free, says why the others aren't, and drives the first free
// one.
void xh_own(u8 *words)
{
    while (*words == ' ') words++;
    if (same(words, (u8 *)"again")) { delete(xh_note()); show_line((u8 *)"usb: it may be tried again"); return; }
    if (*words && !starts(words, (u8 *)"say ")) {
        show_line((u8 *)"usb: usb own, or usb own say WORDS (through a serial line 0403:6001), or usb own again"); return;
    }
    if (*words) words = words + 4;
    if (record && !play) { show_line((u8 *)"usb own: not from inside a task"); return; }
    if (exists(xh_note())) {
        show_line((u8 *)"usb: the PC stopped in the middle of it last time, so it isn't tried again. To try again anyway: usb own again");
        return;
    }
    // let the firmware look at what is plugged in, so that no storage is overlooked
    usb_look(0);
    u64 all = chips_ask(); u64 many = chips_many; u64 home = 0; u64 free_ = 0; u64 seen = 0;
    // (6 = a bridge: that doesn't say enough)
    // Which of the USB chips has Golem's own pendrive on it? That one is never touched.
    for (u64 i = 0; i < many; i++) {
        u64 h = get64(all + i * 8); u64 c = chip_open(all, i);
        if (c && chip_card(c, CARD_KIND) >> 24 != 6 && !chip_no && xh_hangs_on(get64(me + 24), h)) home = h;
    }
    // Is another one free? It needs one with nothing important on it.
    for (u64 i = 0; i < many; i++) {
        u64 c = chip_open(all, i); if (!c || !xh_is(c)) continue;
        u64 h = get64(all + i * 8); u8 *no = xh_no(h, home); seen++; if (!no && free_) continue;
        chip_line(c);
        if (no) { show((u8 *)"  our driver leaves it alone: "); show_line(no); }
        else { show_line((u8 *)"  it's free: no storage on it, and Golem isn't on it"); free_ = c; xh_handle = h; }
    }
    give((u8 *)all);
    // There's none: say so. That is so on most small laptops.
    if (!free_) {
        if (seen) show_line((u8 *)"usb: so our own driver isn't started. It needs a second USB controller.");
        else show_line((u8 *)"usb: this PC has no controller of the kind Golem knows (xHCI)");
        return;
    }
    // A note says "trying", in case the PC stops.
    make_folder((u8 *)"golem");
    if (!write_file(xh_note(), (u8 *)"trying\n", 7)) {
        show_line((u8 *)"usb: the pendrive can't be written to, so it isn't tried"); return;
    }
    // Take the chip away from the firmware. If the firmware doesn't let go, give up.
    xh = free_; xh_was = chip_card(xh, CARD_SWITCHES) & 4;
    if (ask(boot, 272, xh_handle, 0, 0, 0, 0, 0)) {
        delete(xh_note()); ask(boot, 264, xh_handle, 0, 0, 1, 0, 0); show_line((u8 *)"usb: the firmware doesn't let go of it");
        return;
    }
    if (xh_wake()) {
        show_line((u8 *)"  our own driver runs it now"); pause(300);        // time for the ports to notice what is in them
        for (u64 i = 0; i < xh_ports; i++) {
            if (!(xh_port(i) & 1)) continue; xh_talk(i, words);
            if (!xh_finish()) { show_line((u8 *)"  the controller doesn't answer any more"); break; }
        }
    } else { show((u8 *)"usb: "); show_line(xh_why); }
    xh_give_back(); delete(xh_note()); show_line((u8 *)"The firmware has it back.");
}
