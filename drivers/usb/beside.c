// drivers/usb/beside.c: beside the firmware's driver: one device, and a borrowed row of orders
// (It goes on in drivers/usb/pipe.c, drivers/usb/faces.c.)
//
// One more pipe on the USB controller, beside the firmware
//
// WHY: a USB loudspeaker and a webcam need a steady stream: a piece at every tick of the clock. The firmware can't carry that.
// Our own driver (drivers/usb/own.c) could, but it takes the whole controller, and Golem's own pendrive hangs on the only one the
// Dell has. So here the firmware KEEPS the controller, and the pendrive. We only add one pipe to a device that the firmware has
// set up already.
//
// NOT TRIED YET, on no PC and on no pretend PC: written on 24 Dec 2026. If it goes wrong, the controller can stop, and the
// pendrive with it. So nothing here writes until you typed "usb beside on" once.
//
// HOW IT STAYS OUT OF THE FIRMWARE'S WAY
//   OUR PIPE has its own row of notes, in our own memory. Only the bell of that pipe is rung.
//   ITS ANSWERS go into a row of answers of our own. The controller has several places to put answers ("interrupters"). The firmware uses number 0; we use number 1, and say so in every note.
//   ORDERS to the controller ("this device gets one more pipe") are the difficult part: there is only one row for them, and it's the firmware's. We don't write a new order into it, because the firmware wouldn't know, and would
//   write over it. Instead, for a few thousandths of a second:
//     1. stop the row of orders. The controller then says in an answer where it stood (number 24, "stopped").
//     2. point it to a small row of our own, and give our orders there.
//     3. stop it again, and point it back to where it stood. A row may only begin at a multiple of 64 bytes, so up to three old, finished orders in front are turned into "do nothing", and those run once more.
//   Meanwhile the firmware may not run (we raise our importance to the highest, with keys_raise from drivers/keys/doors.c). But a HIDDEN part of the firmware (SMM) can't be held back by anybody, and on the Dell it says that it holds this
//   controller. If it gives an order in those few moments, there is trouble. That is the risk that is left, and only trying it can tell how big it is.
//
//   usb look beside     only reads: are all places there?       usb beside on, off     may it be used?

// numbers of special answers and orders; states of a pipe
enum { XN_STREAM = 5, XN_STOP_PIPE = 15, XN_NOTHING = 23, XC_STOPPED = 24, BE_RUNS = 1 };
// Our memory, counted from a multiple of 65536: orders, the row of the pipe, the row of answers, the note about it, what we hand
// over, and from 65536 on one page for each piece of the stream.
enum { BM_ORDERS = 0, BM_ROW = 16384, BM_ANSWERS = 32768, BM_NOTE = 49152, BM_HAND = 53248, BM_PIECES = 65536, BE_MANY = 1023,
    BE_ANSWERS = 1024, BM_ALL = 4325376 };
u64 bm, be_on;  // our memory: taken once, and kept until the PC restarts; 1 = our pipe is open
u64 be_stuck;  // 1 = the controller may still use our memory: then never again until a restart
u64 be_slot, be_kept, be_where;  // the device's number, what the controller keeps about it, and our pipe's number
// How far our row of orders is used. It is never used twice: the answer about an old order at the same place would look like the
// answer about a new one.
u64 be_order;
u64 be_at, be_turn, be_seen, be_seen_turn;  // the next free place in the row of the pipe, and the next answer, each with its turn
u64 be_clock;                                              // where the clockwork of number 1 is
u8 *be_before; u64 be_table, be_tables;  // a copy of the firmware's row of answers; where its list of pieces is, and how many
u64 be_broken;                                             // 1 = the row of orders couldn't be put back

// be_long: read eight bytes of the chip.
u64 be_long(u64 at) { return xh_get(at) | xh_get(at + 4) << 32; }
// be_note: the file that says "trying".
u8 *be_note() { return (u8 *)"golem\\usb-beside"; }

// be_open: the controller that this device hangs on. It only reads. 1 = everything that is needed is there, else xh_why says what
// isn't.
u64 be_open(u64 device)
{
    u64 all = chips_ask(); u64 found_ = 0; xh = 0;
    for (u64 i = 0; i < chips_many && !found_; i++) {
        u64 c = chip_open(all, i); u64 h = get64(all + i * 8);
        if (c && xh_is(c) && (!device || xh_hangs_on(device, h))) {
            found_ = c; xh_handle = h;
        }
    }
    give((u8 *)all); xh_why = (u8 *)"no controller of the kind Golem knows"; if (!found_ || !xh_open(found_)) return 0;
    xh_bells = xh_get(XH_BELLS) & 0xfffffffc; xh_clock = xh_get(XH_CLOCK) & 0xffffffe0;
    be_clock = xh_clock + 64; xh_note_size = 32;
    if (xh_get(XH_CAN) & 4) xh_note_size = 64;
    xh_why = (u8 *)"it stands still, or says that it broke down"; if (xh_get(xh_base + XH_STATE) & 0x1005) return 0;
    xh_why = (u8 *)"it doesn't work with pages of 4096"; if (!(xh_get(xh_base + XH_PAGES) & 1)) return 0;
    xh_why = (u8 *)"it has only one place for answers"; if ((xh_get(XH_FACTS) >> 8 & 2047) < 2) return 0;
    xh_why = (u8 *)"somebody uses the second place for answers"; if (xh_get(be_clock + 8) & 0xffff) return 0;
    xh_why = (u8 *)"the row of orders isn't running"; if (!(xh_get(xh_base + XH_ORDERS) & 8)) return 0;
    be_tables = xh_get(xh_clock + 0x28) & 0xffff; be_table = be_long(xh_clock + 0x30) & flip(63);
    xh_why = (u8 *)"the firmware's row of answers isn't where it should be";
    if (!be_tables || be_tables > 8 || !be_table) return 0;
    for (u64 i = 0; i < be_tables; i++) {
        u64 n = get32(be_table + i * 16 + 8) & 0xffff;
        if (!get64(be_table + i * 16) || n < 16 || n > 4096) return 0;
    }
    xh_why = (u8 *)"the list of devices isn't there"; return (be_long(xh_base + XH_DEVICES) & flip(63)) != 0;
}
// be_device: which number did the firmware give the device at this port (counted from 1)? Exactly one must fit, straight at the
// controller and not behind a hub.
u64 be_device(u64 port)
{
    u64 list_ = be_long(xh_base + XH_DEVICES) & flip(63); be_slot = 0; u64 fit = 0;
    for (u64 i = 1; i <= xh_slots; i++) {
        u64 k = get64(list_ + i * 8) & flip(63); if (!k) continue;
        if ((get32(k + 4) >> 16 & 255) != port || get32(k) & 0xfffff || get32(k + 12) >> 27 < 2
            || (get32(k + 12) & 255) == 0) continue;
        fit++; be_slot = i; be_kept = k;
    }
    xh_why = (u8 *)"the device isn't on the controller's list (behind a hub?)"; return fit == 1;
}
// be_port: at which port of the controller is this thing? 0 = behind a hub, or it doesn't say.
u64 be_port(u64 device)
{
    u64 n = xh_way_long(xh_way(xh_handle)); u64 w = xh_way(device);
    if (!n || !w) return 0;
    w = w + n;
    if (get16(w) != 0x0503) return 0;
    u64 port = ((u8 *)w)[4] + 1; if (get16(w + get16(w + 2)) == 0x0503) return 0; return port;
}

// ---- The row of orders, borrowed
// be_row: piece number i of the firmware's answers, copied to be_before (way = 0), or searched for a new "stopped" (way = 1). The
// answer is where the row of orders stood.
u64 be_row(u64 way)
{
    u64 at = 0;
    for (u64 i = 0; i < be_tables; i++) {
        u64 from = get64(be_table + i * 16); u64 n = get32(be_table + i * 16 + 8) & 0xffff;
        if (!way) copy(be_before + at, (u8 *)from, n * 16);
        else for (u64 k = 0; k < n; k++) {
            u64 p = from + k * 16; if ((get32(p + 12) >> 10 & 63) != XN_DONE || get32(p + 8) >> 24 != XC_STOPPED) continue;
            if (!same_bytes((u8 *)p, be_before + at + k * 16, 16)) return get64(p) & flip(15);
        }
        at = at + n * 16;
    }
    return 0;
}
// be_halt: stop the row of orders, and say where it stood. 0 = that isn't known.
u64 be_halt()
{
    be_row(0); xh_put(xh_base + XH_ORDERS, 2); if (!xh_until(xh_base + XH_ORDERS, 8, 0, 100)) return 0;
    for (u64 i = 0; i < 100; i++) { u64 at = be_row(1); if (at) return at; keys_moment(100); } return 0;
}
// be_orders: "many" orders (at most 3) that lie at "list_" (16 bytes each), one after another. 1 = the controller did all of
// them. Our importance is the highest in here: no files, no memory, no words.
u64 be_orders(u64 list_, u64 many)
{
    if (be_broken || be_order + 4 > 1020) {
        xh_why = (u8 *)"the row of orders can't be borrowed any more: restart the PC";
        return 0;
    }
    u64 was = keys_raise(31); u64 stood = be_halt(); u64 good = 0; xh_code = 0;
    if (!stood) {
        // It stopped, but we don't know where: then nobody can put it back.
        be_broken = !(xh_get(xh_base + XH_ORDERS) & 8); keys_lower(was);
        xh_why = (u8 *)"the row of orders doesn't say where it stood";
        return 0;
    }
    // The note where it stood is still an old one, or empty; its turn is the opposite of the turn that counts now.
    u64 turn = !(get32(stood + 12) & 1); u64 base = stood & flip(63); u64 sure = 1;
    for (u64 p = base; p < stood; p = p + 16) if ((get32(p + 12) & 1) != turn || (get32(p + 12) >> 10 & 63) == XN_BACK) sure = 0;
    if (sure) {
        u64 ours = bm + BM_ORDERS + be_order * 16; good = 1;
        for (u64 i = 0; i < many; i++) {
            u64 p = ours + i * 16; put64(p, get64(list_ + i * 16)); put32(p + 8, 0);
            put32(p + 12, get32(list_ + i * 16 + 12) | 1);
        }
        xh_put_long(xh_base + XH_ORDERS, ours | 1); xh_get(xh_base + XH_STATE); xh_put(xh_bells, 0);
        // each order's answer comes into the firmware's row, like all of them. We only read it there
        for (u64 i = 0; i < many && good; i++) {
            xh_code = 0;
            for (u64 t = 0; t < 2000 && !xh_code; t++) {
                for (u64 s = 0; s < be_tables; s++) {
                    u64 from = get64(be_table + s * 16); u64 n = get32(be_table + s * 16 + 8) & 0xffff;
                    for (u64 k = 0; k < n; k++) if (get64(from + k * 16) == ours + i * 16
                        && (get32(from + k * 16 + 12) >> 10 & 63) == XN_DONE) xh_code = get32(from + k * 16 + 8) >> 24;
                }
                keys_moment(100);
            }
            if (xh_code != 1) good = 0;
        }
        be_order = (be_order + many + 3) / 4 * 4;
        // stop our row too
        xh_put(xh_base + XH_ORDERS, 2); if (!xh_until(xh_base + XH_ORDERS, 8, 0, 100)) be_broken = 1;
        for (u64 p = base; p < stood && !be_broken; p = p + 16) {
            put64(p, 0); put32(p + 8, 0); put32(p + 12, (u64)XN_NOTHING << 10 | turn);
        }
    }
    // Back to where it stood. If something didn't fit, nothing was changed but the stop itself; then it begins at the 64 in front
    // only if there is nothing in between.
    if (!be_broken) {
        if (sure || base == stood) {
            xh_put_long(xh_base + XH_ORDERS, base | turn); xh_get(xh_base + XH_STATE);
            xh_put(xh_bells, 0); keys_moment(1000);
        }
        else be_broken = 1;
    }
    keys_lower(was);
    if (be_broken) xh_why = (u8 *)"THE ROW OF ORDERS COULDN'T BE PUT BACK. Please restart the PC now";
    else if (!sure) xh_why = (u8 *)"the row of orders looks different from what Golem expects";
    else if (!good) xh_why = (u8 *)"the controller refused";
    return good && !be_broken;
}
