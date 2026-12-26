// drivers/usb/cam.c: the webcam. Only a look: what could it do?
//
// THIS TAKES NO PICTURE, and the webcam's little light stays off. It only asks the webcam what it can do, with the same harmless
// question that the firmware asks everything that is plugged in: "tell me about yourself". The firmware carries the question
// (golem/online/way.c says how).
//
// WHAT COMES BACK is a row of notes, one behind the other. Each note begins with its own length (1 byte) and its kind (1 byte),
// so we walk from one to the next. Every length is checked before it is believed: a webcam can be broken, and the row can be cut
// off. The rules for webcams are open and the same for all makers (they're called UVC).
//
// FACES, SETTINGS, PIPES: a webcam has two faces: one for orders, one for pictures. The picture face has several SETTINGS. In
// setting 0 nothing flows; in the others a pipe is open, and every setting keeps more room free on the USB wire than the one
// before. There are two kinds of pipes:
//   bulk          everything arrives, but nobody promises when. The firmware can carry this kind
//   isochronous   a piece at every tick of the clock, 8000 a second, whether somebody is ready or not. What is missed is gone
// WHY THE FIRMWARE CAN'T CARRY THE SECOND KIND: its list of USB offers does have two lines for it (at 32 and 40). But the
// well-known firmware that most others are made from only answers "I can't do that" there, for this kind of USB controller, and
// no part of a firmware needs it. We don't try it out here. That is read and thought, not measured on the Dell.
// So a webcam with isochronous pipes needs a USB driver of our own (drivers/usb/own.c), and that one may not run as long as
// Golem's pendrive hangs on the same controller.

enum { CAM_MOST = 16384 };                                 // no longer than this may the row of notes be

// cam_ask: one question to a device about its notes. "kind" 1 = the device itself, 2 = the whole row. 1 = it answered.
u64 cam_ask(u64 face, u64 kind, u64 which, u8 *to, u64 size)
{
    u8 q[8]; u8 status[8]; put64((u64)status, 0); q[0] = 128; q[1] = 6; q[2] = (u8)which; q[3] = (u8)kind; put16((u64)q + 4, 0);
    put16((u64)q + 6, size);
    firmware_function go = (firmware_function)get64(face);
    return go(face, (u64)q, 0, 1000, (u64)to, size, (u64)status, 0, 0, 0) == 0;
}

// cam_letters: four letters that name a kind of picture, like YUY2. Anything that isn't a letter becomes a point.
void cam_letters(u8 *p)
{
    u8 t[5]; for (u64 i = 0; i < 4; i++) { t[i] = p[i]; if (t[i] < 33 || t[i] > 126) t[i] = '.'; } t[4] = 0; show(t);
}

// cam_rate: how many pictures a second. The webcam says how long one takes, counted in ten-millionths of a second.
void cam_rate(u64 each)
{
    if (!each) { show((u8 *)"?"); return; } u64 n = (100000000 / each + 5) / 10;
    if (n) show_number(n); else show((u8 *)"less than 1");
}

// cam_size: one size of picture. "p" is its note, "l" how long the note is, "at" where the times are in it (this differs between
// the kinds).
void cam_size(u8 *p, u64 l, u64 first, u64 many, u64 at)
{
    if (l < at) { show_line((u8 *)"      (a size whose note is too short)"); return; }
    show((u8 *)"      "); show_number(get16((u64)p + 5)); show((u8 *)" by "); show_number(get16((u64)p + 7));
    show((u8 *)"   pictures a second: ");
    u64 n = p[many];
    if (n) {                                               // a list of times
        u64 i = 0; while (i < n && at + i * 4 + 4 <= l) { if (i) show((u8 *)", "); cam_rate(get32((u64)p + at + i * 4)); i++; }
        if (i < n) show((u8 *)" (the note is cut off)");
    // the shortest and the longest time
    } else if (at + 8 <= l) { cam_rate(get32((u64)p + at + 4)); show((u8 *)" to "); cam_rate(get32((u64)p + at)); }
    else { cam_rate(get32((u64)p + first)); show((u8 *)" (usual)"); }
    show((u8 *)"\n");
}

// cam_pipe: one pipe of the picture face in one setting.
u64 cam_steady, cam_bulk, cam_best;                        // was there an isochronous pipe, a bulk pipe; the most bytes a tick
void cam_pipe(u8 *p, u64 setting)
{
    // (a pipe may carry up to three pieces at each tick)
    u64 kind = p[3] & 3; u64 w = get16((u64)p + 4); u64 size = (w & 2047) * ((w >> 11 & 3) + 1);
    show((u8 *)"    setting "); show_number(setting); show((u8 *)": pipe "); show_hex(p[2], 2);
    if (p[2] & 128) show((u8 *)" in, "); else show((u8 *)" out, ");
    if (kind == 1) {
        show((u8 *)"isochronous, "); show_number(size); show((u8 *)" bytes at a time"); cam_steady = 1;
        if (size > cam_best) cam_best = size; if (p[6] != 1) { show((u8 *)" (pace "); show_number(p[6]); show((u8 *)")"); }
    }
    else if (kind == 2) { show((u8 *)"bulk, pieces of "); show_number(size); show((u8 *)" bytes"); if (p[2] & 128) cam_bulk = 1; }
    else if (kind == 3) show((u8 *)"for small news (a button, for example)");
    else show((u8 *)"for orders");
    show((u8 *)"\n");
}

// cam_notes: walk along the row "d", which is "n" bytes long, and say what is in it. 1 = the row was whole.
u64 cam_notes(u8 *d, u64 n)
{
    // "ours": 1 = the notes now are about the orders face, 2 = about the picture face
    u64 at = 0; u64 ours = 0; u64 setting = 0; u64 kinds = 0; cam_steady = 0; cam_bulk = 0; cam_best = 0;
    while (at < n) {
        u8 *p = d + at; u64 l = 0; if (at + 2 <= n) l = p[0];
        if (l < 2 || at + l > n) {
            show((u8 *)"  (the row of notes is broken or cut off at byte "); show_number(at);
            show_line((u8 *)", so there may be more)"); return 0;
        }
        u64 k = p[1]; u64 sort = 0; if (l > 2) sort = p[2];
        if (k == 4 && l >= 9) { ours = 0; if (p[5] == 14 && (p[6] == 1 || p[6] == 2)) ours = p[6]; setting = p[3]; }
        else if (k == 5 && l >= 7 && ours == 2) cam_pipe(p, setting);
        else if (k == 0x24 && ours == 1 && sort == 1 && l >= 5) {
            show((u8 *)"  follows the rules for webcams, version "); show_hex(p[4], 1); show((u8 *)"."); show_hex(p[3], 2);
            show((u8 *)"\n");
        }
        else if (k == 0x24 && ours == 2) {
            // How a picture is packed: 4 = plain points, 6 = MJPEG, 16 = something newer. The note one number further on (5, 7,
            // 17) is a size of that kind.
            if (sort == 4 && l >= 22) {
                kinds++; show((u8 *)"    "); cam_letters(p + 5); show((u8 *)": plain points, "); show_number(p[21]);
                show_line((u8 *)" bits each");
            }
            else if (sort == 6 && l >= 5) { kinds++; show_line((u8 *)"    MJPEG: every picture is a small JPEG of its own"); }
            else if (sort == 16 && l >= 22) {
                kinds++; show((u8 *)"    "); cam_letters(p + 5); show_line((u8 *)": packed as a film");
            }
            else if (sort == 5 || sort == 7) cam_size(p, l, 21, 25, 26);
            else if (sort == 17) cam_size(p, l, 17, 21, 26);
        }
        at = at + l;
    }
    if (!kinds) show_line((u8 *)"  (it names no kind of picture that Golem knows)");
    return 1;
}

// cam_one: one webcam, asked over this face. "d" is what the firmware knows about the device.
void cam_one(u64 face, u8 *d)
{
    show((u8 *)"Webcam "); show_hex(get16((u64)d + 8), 4); show((u8 *)":"); show_hex(get16((u64)d + 10), 4); show((u8 *)"\n");
    u8 head[16]; fill(head, 0, 16);
    if (!cam_ask(face, 2, 0, head, 9) || head[1] != 2) {
        show_line((u8 *)"  it doesn't answer the question about itself"); return;
    }
    u64 n = get16((u64)head + 2);
    if (n < 9 || n > CAM_MOST) {
        show((u8 *)"  it says that its notes are "); show_number(n); show_line((u8 *)" bytes long. That can't be right"); return;
    }
    u8 *all = take(n); if (!all) { show_line((u8 *)"  not enough memory"); return; }
    if (!cam_ask(face, 2, 0, all, n)) show_line((u8 *)"  it doesn't give all its notes");
    else {
        cam_notes(all, n);
        if (cam_steady) {
            show((u8 *)"  Its pictures come over an isochronous pipe, at most "); show_number(cam_best);
            show_line((u8 *)" bytes at a time. The firmware has no way for that:");
            show_line((u8 *)"  taking a picture needs a USB driver of our own (drivers/usb/own.c).");
        }
        if (cam_bulk) show_line((u8 *)"  It has a bulk pipe for pictures. The firmware can carry that, so a picture could be taken without a USB driver of our own.");
        if (!cam_steady && !cam_bulk) show_line((u8 *)"  No pipe for pictures was found.");
    }
    give(all);
}

// cam: what happens when you type it. A webcam is known by its orders face (group 14, kind 1), and each webcam has one of those.
void cam()
{
    u64 count = 0; u64 all = 0; u64 seen = 0;
    if (ask(boot, 312, 2, (u64)name_usb, 0, (u64)&count, (u64)&all, 0)) {
        show_line((u8 *)"cam: the firmware shows no USB devices"); return;
    }
    for (u64 i = 0; i < count; i++) {
        u64 face = 0; u8 device[24]; u8 d[16];
        if (ask(boot, 152, get64(all + i * 8), (u64)name_usb, (u64)&face, 0, 0, 0)) continue;
        if (ask(face, 48, face, (u64)device, 0, 0, 0, 0) || ask(face, 64, face, (u64)d, 0, 0, 0, 0)) continue;
        if (d[5] == 14 && d[6] == 1) { cam_one(face, device); seen++; }
    }
    give((u8 *)all);
    if (seen) show_line((u8 *)"This was only a look: no picture was taken."); else show_line((u8 *)"cam: no webcam found");
}
