// drivers/pointer/mouse.c: a USB mouse, asked by ourselves
// (It belongs to drivers/pointer/arrow.c, which says what all of it is about.)

// ---- A USB mouse, asked by ourselves
u8 name_usb_face[16] = { 0xd6, 0x68, 0x2f, 0x2b, 0xd2, 0x0c, 0xcf, 0x44, 0x8e, 0x8b, 0xbb, 0xa2, 0x0b, 0x1b, 0x5b, 0x75 };
// its face, the firmware's name for it, the pipe its news come through, and how long one is
u64 mouse_face, mouse_handle, mouse_pipe, mouse_long_;
u64 mouse_wait_;                                           // how long until we look again whether one was plugged in
// THE LISTENER: the firmware asks the mouse every 8 thousandths of a second, and calls this tiny program with what it said. It
// adds it up: 0 how many messages came, 8 how far to the side, 16 down, 24 the wheel, 32 the buttons now, 40 every button that
// was down since we last looked (so a quick click isn't lost).
// (Asking ourselves, a thousandth of a second at a time, went wrong now and then: the mouse then stayed silent. Found on 24 Dec.)
u8 o_mouse[66] = {
    // nothing there, a mistake, or shorter than 3 bytes? Then leave
    0x48, 0x85, 0xc9, 0x74, 0x3a,  0x45, 0x85, 0xc9, 0x75, 0x35,  0x48, 0x83, 0xfa, 0x03, 0x72, 0x2f,
    // the side and down: bytes 1 and 2, with their sign
    0x48, 0x0f, 0xbe, 0x41, 0x01,  0x49, 0x01, 0x40, 0x08,  0x48, 0x0f, 0xbe, 0x41, 0x02,  0x49, 0x01, 0x40, 0x10,
    // the wheel, if there is a byte for it
    0x48, 0x83, 0xfa, 0x04, 0x72, 0x09,  0x48, 0x0f, 0xbe, 0x41, 0x03,  0x49, 0x01, 0x40, 0x18,
    // the buttons; one more message; done
    0x0f, 0xb6, 0x01,  0x49, 0x89, 0x40, 0x20,  0x49, 0x09, 0x40, 0x28,  0x49, 0xff, 0x00,  0x31, 0xc0, 0xc3
};
u64 mouse_ear, mouse_hears;  // where the listener is (its numbers lie 128 bytes behind it); 1 = it's at work
// mouse_listen: put the little listener into memory that may be run, and let the firmware call it whenever the mouse says
// something.
void mouse_listen()
{
    // (memory that may be run)
    mouse_hears = 0; if (!mouse_ear && ask(boot, 64, 1, 256, (u64)&mouse_ear, 0, 0, 0)) { mouse_ear = 0; return; }
    copy((u8 *)mouse_ear, o_mouse, 66); fill((u8 *)mouse_ear + 128, 0, 64);
    firmware_function go = (firmware_function)get64(mouse_face + 16);
    if (!go(mouse_face, mouse_pipe, 1, 8, mouse_long_, mouse_ear, mouse_ear + 128, 0, 0, 0)) mouse_hears = 1;
}
// mouse_deaf: stop listening: before the program closes
void mouse_deaf()
{
    if (mouse_hears && mouse_face) {
        firmware_function go = (firmware_function)get64(mouse_face + 16);
        go(mouse_face, mouse_pipe, 0, 0, 0, 0, 0, 0, 0, 0);
    }
    mouse_hears = 0; mouse_face = 0; if (mouse_ear) ask(boot, 72, mouse_ear, 0, 0, 0, 0, 0); mouse_ear = 0;
}
// mouse_find: look through everything on USB for a mouse, and take the first one that speaks the simple mouse language.
void mouse_find()
{
    u64 count = 0; u64 all = 0; mouse_face = 0; if (ask(boot, 312, 2, (u64)name_usb_face, 0, (u64)&count, (u64)&all, 0)) return;
    for (u64 i = 0; i < count && !mouse_face; i++) {
        u64 f = 0; u8 d[16];
        if (ask(boot, 152, get64(all + i * 8), (u64)name_usb_face, (u64)&f, 0, 0, 0)
            || ask(f, 64, f, (u64)d, 0, 0, 0, 0)) continue;
        // 3 = something for your hands, 1 = it knows the simple language, 2 = a mouse
        if (d[5] != 3 || d[6] != 1 || d[7] != 2) continue;
        for (u64 e = 0; e < d[4] && !mouse_face; e++) {
            // the pipe for news, towards us
            u8 p[8]; if (ask(f, 72, f, e, (u64)p, 0, 0, 0) || (p[3] & 3) != 3 || !(p[2] & 128)) continue;
            // "Speak the simple language" (order 11, 0).
            u8 q[8]; u8 s[8]; put64((u64)s, 0); q[0] = 0x21; q[1] = 11; put16((u64)q + 2, 0);
            put16((u64)q + 4, d[2]); put16((u64)q + 6, 0);
            firmware_function go = (firmware_function)get64(f); go(f, (u64)q, 2, 500, 0, 0, (u64)s, 0, 0, 0);
            mouse_face = f; mouse_handle = get64(all + i * 8); mouse_pipe = p[2];
            mouse_long_ = get16((u64)p + 4) & 2047;
            if (mouse_long_ > 64) mouse_long_ = 64;
        }
    }
    give((u8 *)all); if (mouse_face) mouse_listen();
}
