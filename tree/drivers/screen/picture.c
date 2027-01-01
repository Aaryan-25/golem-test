// drivers/screen/picture.c: the way to the screen, many times quicker
//
// WHY IT WAS SLOW: a picture is a piece of memory in the graphics chip, and the processor writes the dots into it. Memory of a
// chip is usually "strict": every write goes out alone, and the processor waits until it has arrived, because for a chip's
// switches the order matters. For a picture it doesn't. So the processor also knows "gathering": it collects 64 bytes and sends
// them together. On the Dell one whole picture took 69 thousandths of a second the strict way (measured on 23 Dec 2026).
//
// HOW: we don't change the processor's settings ourselves. The firmware has an official order for it ("this piece of memory:
// gathering", in its processor part), and says no if it can't. Then everything stays as it was. It lasts until the PC restarts,
// and Lantern, Spider and Eye get it too.
//
// If the PC freezes while it's tried, a note stays on the pendrive (golem\picture-trying), and the next start leaves it alone.
// Typing it:  picture   how it is      picture off, picture on

u8 name_processor[16] = { 0xb1, 0xcc, 0xba, 0x26, 0x42, 0x6f, 0xd4, 0x11, 0xbc, 0xe7, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81 };
enum { GATHERING = 2 };
u64 picture_on; u8 *picture_why; u64 picture_no;                // picture_no: the firmware's number for its no
// picture_note: the note that lies there while the quick way is tried for the first time.
u8 *picture_note() { return (u8 *)"golem\\picture-trying"; }
// picture_off: the file that says: you switched it off.
u8 *picture_off() { return (u8 *)"golem\\picture-off"; }

// picture_fast: make the memory of the screen fast to write to: the processor collects many dots, and sends them together.
void picture_fast()
{
    picture_on = 0; u64 p = 0; u64 processor = 0;
    if (ask(boot, 320, (u64)name_screen, 0, (u64)&p, 0, 0, 0)) {
        picture_why = (u8 *)"the firmware doesn't show its picture memory"; return;
    }
    if (ask(boot, 320, (u64)name_processor, 0, (u64)&processor, 0, 0, 0)) {
        picture_why = (u8 *)"this firmware has no order for it"; return;
    }
    u64 mode = get64(p + 24); u64 lies = get64(mode + 24); u64 size = get64(mode + 32);
    if (!lies || !size || get32(get64(mode + 8) + 12) > 2) { picture_why = (u8 *)"this screen has no picture memory"; return; }
    // The processor likes pieces whose size is 4, 8, 16 ... MB, and that begin at a multiple of it. The chip's own piece is far
    // bigger than one picture, so rounding up stays inside.
    u64 round = 4096; while (round < size) round = round * 2;
    if (lies % round) round = (size + 4095) / 4096 * 4096;
    if (lies % 4096) { picture_why = (u8 *)"its picture memory begins at a crooked place"; return; }
    picture_no = ask(processor, 56, processor, lies, round, GATHERING, 0, 0);
    if (picture_no) { picture_why = (u8 *)"the firmware said no"; return; }
    picture_on = 1;
}
// picture_begin: at every start.
void picture_begin()
{
    if (exists(picture_off())) { picture_why = (u8 *)"you switched it off"; return; }
    if (exists(picture_note())) {
        picture_why = (u8 *)"the PC froze when it was tried last time. To try again: picture on"; return;
    }
    if (!write_file(picture_note(), (u8 *)"trying\n", 7)) { picture_why = (u8 *)"the pendrive can't be written to"; return; }
    picture_fast(); delete(picture_note());
}
// picture: picture, picture on, picture off.
void picture(u8 *what)
{
    if (same(what, (u8 *)"off")) {
        write_file(picture_off(), (u8 *)"off\n", 4); show_line((u8 *)"picture: from the next start on it's the slow way again.");
        return;
    }
    if (same(what, (u8 *)"on")) { delete(picture_off()); delete(picture_note()); picture_begin(); }
    if (picture_on) show_line((u8 *)"The quick way to the screen is on.");
    else {
        show((u8 *)"The quick way to the screen is off: "); show(picture_why);
        if (picture_no) { show((u8 *)" (number "); show_number(picture_no & 0xffff); show((u8 *)")"); } show((u8 *)"\n");
    }
}
