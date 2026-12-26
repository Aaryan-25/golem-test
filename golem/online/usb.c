// golem/online/usb.c: the phone at the USB port: talking to it, and RNDIS, its language
// (It belongs to golem/online/way.c, which says what all of it is about.)

// ---- USB -----------------------------------------------------------------------------------------------------------------
// The firmware shows every plugged-in USB device as one or more "faces" (interfaces). A tethering phone has two that
// belong together: one for talking about the connection (control), one for the packets themselves (data).
u8 name_usb[16] = { 0xd6, 0x68, 0x2f, 0x2b, 0xd2, 0x0c, 0xcf, 0x44, 0x8e, 0x8b, 0xbb, 0xa2, 0x0b, 0x1b, 0x5b, 0x75 };
u64 control, data;           // the two faces of the phone (0 = none found)
u64 control_number;          // the control face's own number
u64 control_handle, data_handle;       // the firmware's names for the two

// phone_there: is it still plugged in? When the cable is pulled out, the firmware forgets the two faces, and using them then
// would crash us. So this is asked before every single use.
u64 phone_there()
{
    u64 a = 0; u64 b = 0; if (!control) return 0;
    if (ask(boot, 152, control_handle, (u64)name_usb, (u64)&a, 0, 0, 0) == 0 && a == control) {
        if (!data || (ask(boot, 152, data_handle, (u64)name_usb, (u64)&b, 0, 0, 0) == 0 && b == data)) return 1;
    }
    control = 0; data = 0; return 0;
}
u64 pipe_in, pipe_out;       // the data face's two pipes
u64 pipe_size;               // how much fits in one piece of the way out

// usb_say: one question or order to a device, over its control pipe. way: 0 = it answers, 1 = we send.
u64 usb_say(u64 face, u64 kind, u64 order, u64 index, u64 way, u8 *what, u64 size)
{
    if (!phone_there()) return 1;
    u8 q[8]; u8 status[8]; q[0] = (u8)kind; q[1] = (u8)order; put16((u64)q + 2, 0); put16((u64)q + 4, index);
    put16((u64)q + 6, size);
    firmware_function go = (firmware_function)get64(face);
    return go(face, (u64)q, way, 1000, (u64)what, size, (u64)status, 0, 0, 0);
}

// usb_look: go through every face. Finds the phone; with "tell" it also shows them all (so a report says what your phone is).
u64 usb_seen, usb_quiet;  // how many things the firmware knew after the last look; how many looks ago
void usb_look(u64 tell)
{
    u64 count = 0; u64 all = 0; control = 0; data = 0; u64 maker = 0;
    // Let the firmware look at what was plugged in after the start: ask it to connect everything it knows.
    // (That takes a while, and Golem looks often. So by itself it only does that if something was plugged in or out since, and
    // every fifth time.)
    if (ask(boot, 312, 0, 0, 0, (u64)&count, (u64)&all, 0) == 0) {
        usb_quiet++; u64 same_ = count == usb_seen && gives_way == 1 && usb_quiet < 5; if (!same_) usb_quiet = 0;
        for (u64 i = 0; i < count && !same_ && !way_out(); i++) ask(boot, 264, get64(all + i * 8), 0, 0, 1, 0, 0);
        give((u8 *)all); all = 0; if (!same_ && !ask(boot, 312, 0, 0, 0, (u64)&usb_seen, (u64)&all, 0)) give((u8 *)all);
    }
    if (ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) { if (tell) show_line((u8 *)"no USB devices"); return; }
    for (u64 round = 0; round < 2; round++) for (u64 i = 0; i < count; i++) {
        u64 face = 0; u8 device[24]; u8 d[16]; u8 e[8];
        if (ask(boot, 152, get64(all + i * 8), (u64)name_usb, (u64)&face, 0, 0, 0)) continue;
        if (ask(face, 48, face, (u64)device, 0, 0, 0, 0) || ask(face, 64, face, (u64)d, 0, 0, 0, 0)) continue;
        u64 kind = (u64)d[5] << 16 | (u64)d[6] << 8 | d[7]; u64 who = get32((u64)device + 8);
        if (round == 0) {
            if (tell) {
                show((u8 *)"  usb "); show_hex(who & 0xffff, 4); show((u8 *)":"); show_hex(who >> 16, 4); show((u8 *)"  face ");
                show_number(d[2]);
                show((u8 *)"  kind "); show_hex(kind, 6);
                if (kind == 0xe00103 || kind == 0x0202ff || kind == 0xef0401) show((u8 *)"  tethering (RNDIS)");
                if (kind >> 8 == 0x020d) show((u8 *)"  tethering (NCM: not understood yet)");
                if (kind >> 8 == 0x0206) show((u8 *)"  tethering (ECM: not understood yet)");
                show((u8 *)"\n");
            }
            // The control face of an RNDIS phone: these three kinds are the ones used for it.
            if (!control && (kind == 0xe00103 || kind == 0x0202ff || kind == 0xef0401)) {
                control = face; control_handle = get64(all + i * 8); control_number = d[2]; maker = who;
            }
        } else if (control && !data && d[5] == 10 && who == maker) {
            // The data face, on the same device: note its two pipes. (The top bit of a pipe's number means "in".)
            pipe_in = 0; pipe_out = 0;
            for (u64 j = 0; j < d[4]; j++) {
                if (ask(face, 72, face, j, (u64)e, 0, 0, 0) || (e[3] & 3) != 2) continue;
                if (e[2] & 128) pipe_in = e[2]; else { pipe_out = e[2]; pipe_size = get16((u64)e + 4); }
            }
            if (pipe_in && pipe_out) { data = face; data_handle = get64(all + i * 8); }
        }
    }
    give((u8 *)all);
}

// ---- RNDIS ---------------------------------------------------------------------------------------------------------------
u8 our_card[6];              // our card number (the phone gives it)
u64 question;                // each question to the phone has a number
u8 rndis[1024];

// rndis_ask: send what's in "rndis", then wait for the answer (it lands in "rndis" too).
u64 rndis_ask()
{
    u64 kind = get32((u64)rndis); question++; put32((u64)rndis + 8, question);
    if (usb_say(control, 0x21, 0, control_number, 1, rndis, get32((u64)rndis + 4))) return 0;
    // At most 3 seconds. (Each question may take a whole second, if the phone is asleep or half unplugged. Fifty of them were
    // nearly a minute in which nobody answered your keys.)
    alarm_set(3000);
    for (u64 i = 0; i < 50 && !waited(); i++) {
        pause(10); fill(rndis, 0, 1024);
        usb_say(control, 0xa1, 1, control_number, 0, rndis, 1024);
        if (get32((u64)rndis) == (kind | 0x80000000) && get32((u64)rndis + 8) == question) return get32((u64)rndis + 12) == 0;
    }
    return 0;
}

// rndis_new: start a new message to the phone: which kind it is, and how long.
void rndis_new(u64 kind, u64 size) { fill(rndis, 0, 1024); put32((u64)rndis, kind); put32((u64)rndis + 4, size); }
// rndis_start: the first talk with the phone, three questions one after the other. The numbers are fixed by the RNDIS language.
u64 rndis_start()
{
    rndis_new(2, 24); put32((u64)rndis + 12, 1); put32((u64)rndis + 20, 16384);           // "hello, I speak version 1"
    if (!rndis_ask()) return 0;
    // "my card number?"
    rndis_new(4, 76); put32((u64)rndis + 12, 0x01010101); put32((u64)rndis + 16, 48); put32((u64)rndis + 20, 20);
    if (!rndis_ask() || get32((u64)rndis + 16) != 6 || get32((u64)rndis + 20) > 1010) return 0;
    copy(our_card, rndis + 8 + get32((u64)rndis + 20), 6);
    rndis_new(5, 32); put32((u64)rndis + 12, 0x0001010e); put32((u64)rndis + 16, 4); put32((u64)rndis + 20, 20);
    put32((u64)rndis + 28, 13);
    return rndis_ask();                                    // "give me packets for me, and those for everyone"
}
