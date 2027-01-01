// drivers/usb/faces.c: the safety note, the command usb beside, and finding a face of a device
// (It belongs to drivers/usb/beside.c, which says what all of it is about.)

// ---- Safety, and the words
// be_may: may we write to it at all? Always asked first. It also puts the safety note there; be_over takes it away.
u64 be_may()
{
    if (record) { show_line((u8 *)"usb: not from inside a task"); return 0; }
    if (!exists(be_note())) {
        show_line((u8 *)"usb: this needs a pipe beside the firmware, on the same controller as Golem's own pendrive. IT WAS NEVER TRIED. If it goes wrong,");
        show_line((u8 *)"     the pendrive can stop until the PC is restarted. So make a copy of what matters to you first. To allow it: usb beside on");
        return 0;
    }
    if (exists(xh_note())) {
        show_line((u8 *)"usb: the PC stopped in the middle of it last time, so it isn't tried again. To try again anyway: usb own again");
        return 0;
    }
    make_folder((u8 *)"golem");
    if (!write_file(xh_note(), (u8 *)"trying\n", 7)) {
        show_line((u8 *)"usb: the pendrive can't be written to, so it isn't tried");
        return 0;
    }
    if (!keys_doors_open()) { delete(xh_note()); return 0; } alarm_clock(120); return 1;
}
// be_over: the end, good or bad: close our doors, and take the note away.
void be_over()
{
    // (then the note and the alarm clock stay: the PC restarts by itself)
    keys_doors_close(); if (be_broken) { show((u8 *)"usb: "); show_line(xh_why); return; }
    alarm_clock(0); delete(xh_note());
}
// be_look: usb look beside. NOTHING here writes.
void be_look()
{
    // Is there room for a second place for answers, beside the one the firmware uses?
    if (!be_open(0)) { show((u8 *)"usb: a pipe beside the firmware can't work here: "); show_line(xh_why); return; }
    show((u8 *)"  places for answers: "); show_number(xh_get(XH_FACTS) >> 8 & 2047);
    show((u8 *)", the second one is free; the firmware's own row: ");
    show_number(be_tables); show((u8 *)" piece(s) of "); show_number(get32(be_table + 8) & 0xffff); show_line((u8 *)" answers");
    // What hangs on USB now, and how each device's pipes stand.
    u64 list_ = be_long(xh_base + XH_DEVICES) & flip(63);
    for (u64 i = 1; i <= xh_slots; i++) {
        u64 k = get64(list_ + i * 8) & flip(63); if (!k) continue;
        show((u8 *)"  device "); show_number(i); show((u8 *)": port ");
        show_number(get32(k + 4) >> 16 & 255); show((u8 *)", state ");
        show_number(get32(k + 12) >> 27); show((u8 *)", pipes");
        for (u64 j = 1; j < 32; j++) if (get32(k + j * xh_note_size) & 7) {
            show((u8 *)" "); show_number(j); show((u8 *)":");
            show_number(get32(k + j * xh_note_size) & 7);
        }
        show((u8 *)"\n");
    }
    // What the firmware hasn't taken yet.
    u64 stopped = 0; u64 orders = 0;
    for (u64 k = 0; k < (get32(be_table + 8) & 0xffff); k++) {
        u64 p = get64(be_table) + k * 16;
        if ((get32(p + 12) >> 10 & 63) != XN_DONE) continue;
        orders++;
        if (get32(p + 8) >> 24 == XC_STOPPED) stopped++;
    }
    show((u8 *)"  answers about orders still to be seen there: "); show_number(orders);
    show((u8 *)", \"stopped\": "); show_number(stopped);
    show_line((u8 *)"\n  All places are there. This was only a look: nothing was written.");
}
// be_command: the words of "usb" that belong here. 1 = it was one of them.
u64 be_command(u8 *w)
{
    if (same(w, (u8 *)"look beside")) { be_look(); return 1; }
    if (same(w, (u8 *)"beside on")) {
        make_folder((u8 *)"golem"); write_file(be_note(), (u8 *)"on\n", 3);
        show_line((u8 *)"usb: allowed. Now: sound usb, cam photo. (usb beside off: not any more)");
        return 1;
    }
    if (same(w, (u8 *)"beside off")) {
        delete(be_note()); show_line((u8 *)"usb: no pipe beside the firmware any more.");
        return 1;
    }
    return 0;
}

// ---- Finding a face
// us_find: the first face of this group and kind (14, 2 = a webcam's pictures; 1, 2 = sound that flows). us_row: all the notes of
// its device. 1 = found, and its controller can be used.
u64 us_face, us_handle, us_number, us_row_size, us_speed; u8 *us_row;
u64 us_find(u64 group, u64 kind)
{
    // Look through everything on USB for a device of this kind.
    u64 count = 0; u64 all = 0; us_face = 0; us_row = 0;
    xh_why = (u8 *)"nothing of that kind is plugged in";
    if (ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) return 0;
    for (u64 i = 0; i < count && !us_face; i++) {
        u64 face = 0; u8 d[16];
        if (ask(boot, 152, get64(all + i * 8), (u64)name_usb, (u64)&face, 0, 0, 0)
            || ask(face, 64, face, (u64)d, 0, 0, 0, 0)) continue;
        if (d[5] == group && d[6] == kind) { us_face = face; us_handle = get64(all + i * 8); us_number = d[2]; }
    }
    give((u8 *)all); if (!us_face) return 0;
    // Read its description: first only its head, which says how long all of it is.
    u8 head[16]; fill(head, 0, 16); xh_why = (u8 *)"it doesn't say what it can do";
    if (!cam_ask(us_face, 2, 0, head, 9) || head[1] != 2) return 0;
    us_row_size = get16((u64)head + 2); if (us_row_size < 9 || us_row_size > CAM_MOST) return 0;
    us_row = take(us_row_size);
    if (!us_row || !cam_ask(us_face, 2, 0, us_row, us_row_size)) {
        give(us_row); us_row = 0;
        return 0;
    }
    // A pipe of our own to it, beside the firmware. That only works if there is no hub between.
    u64 good = be_open(us_handle); u64 port = 0;
    if (good) {
        port = be_port(us_handle);
        xh_why = (u8 *)"it hangs behind a hub: plug it straight into the PC";
        good = port && port <= xh_ports;
    }
    if (good) { us_speed = xh_port(port - 1) >> 10 & 15; good = be_device(port); }
    if (!good) { give(us_row); us_row = 0; } return good;
}
// us_order: an order or a question to it, carried by the firmware. 1 = done.
u64 us_order(u64 kind, u64 order, u64 value, u64 index, u8 *what, u64 size)
{
    u8 q[8]; u8 s[8]; q[0] = (u8)kind; q[1] = (u8)order; put16((u64)q + 2, value);
    put16((u64)q + 4, index); put16((u64)q + 6, size); u64 way = 2;
    if (size) way = !(kind >> 7);
    firmware_function go = (firmware_function)get64(us_face);
    return go(us_face, (u64)q, way, 1000, (u64)what, size, (u64)s, 0, 0, 0) == 0;
}
// us_pace: how often is it this pipe's turn? In steps of the controller: 2 to the power of this, in eighths of a thousandth of a
// second.
u64 us_pace(u64 said) { if (!said) said = 1; if (said > 11) said = 11; if (us_speed < 3) return said + 2; return said - 1; }
