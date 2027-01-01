// drivers/touch/touch.c: a pointer that follows your finger, and the command touch
// (It belongs to drivers/touch/pad.c, which says what all of it is about.)

// ---- The pointer
// pointer_draw: a small arrow of 12 by 12 dots. What lies under it is copied first, and put back before it moves.
enum { ARROW = 12 };
u64 pointer_screen, pointer_x, pointer_y, pointer_wide, pointer_high; u8 *pointer_under; u8 *pointer_dots;
// blt: the firmware's order for pictures, for our little arrow: from the screen, or onto it.
u64 blt(u8 *dots, u64 how, u64 fx, u64 fy, u64 tx, u64 ty)
{
    firmware_function go = (firmware_function)get64(pointer_screen + 16);
    return go(pointer_screen, (u64)dots, how, fx, fy, tx, ty, ARROW, ARROW, 0);
}
// pointer_hide: put back what lay under the arrow. (For the test page touch.)
void pointer_hide() { blt(pointer_under, 2, 0, 0, pointer_x, pointer_y); }
// pointer_draw: keep what lies there, and draw the arrow.
void pointer_draw()
{
    blt(pointer_under, 1, pointer_x, pointer_y, 0, 0); copy(pointer_dots, pointer_under, ARROW * ARROW * 4);
    for (u64 y = 0; y < ARROW; y++) for (u64 x = 0; x <= y; x++) {
        u64 c = 0xffffff; if (x == 0 || x == y || y == ARROW - 1) c = 0; put32((u64)pointer_dots + (y * ARROW + x) * 4, c);
    }
    if (touch_press) for (u64 i = 0; i < ARROW * ARROW; i++) put32((u64)pointer_dots + i * 4, 0xffffff);
    blt(pointer_dots, 2, 0, 0, pointer_x, pointer_y);
}
// touch_try: the pointer follows the finger, until you press a key. In a task: for 5 seconds.
void touch_try()
{
    if (page_text) page_drop();
    if (ask(boot, 320, (u64)name_picture, 0, (u64)&pointer_screen, 0, 0, 0)) {
        show_line((u8 *)"touch: this screen can't be painted"); return;
    }
    u64 about = get64(get64(pointer_screen + 24) + 8); pointer_wide = get32(about + 4) - ARROW;
    pointer_high = get32(about + 8) - ARROW; pointer_x = pointer_wide / 2; pointer_y = pointer_high / 2;
    pointer_under = take(ARROW * ARROW * 4); pointer_dots = take(ARROW * ARROW * 4); if (!pointer_under || !pointer_dots) return;
    show_line((u8 *)"Move your finger on the touchpad. Any key: enough."); touch_press = 0; pointer_draw(); u64 came = 0;
    u64 presses = 0; u64 was = 0; u64 time = 0;
    while (1) {
        if (touch_message()) {
            came++; if (touch_press && !was) presses++;
            was = touch_press; pointer_hide();
            if (touch_left) { if (touch_x > pointer_x) pointer_x = 0; else pointer_x = pointer_x - touch_x; }
            else { pointer_x = pointer_x + touch_x; if (pointer_x > pointer_wide) pointer_x = pointer_wide; }
            if (touch_up) { if (touch_y > pointer_y) pointer_y = 0; else pointer_y = pointer_y - touch_y; }
            else { pointer_y = pointer_y + touch_y; if (pointer_y > pointer_high) pointer_y = pointer_high; }
            pointer_draw();
        } else pause(5);
        time = time + 5; if (record && !play) { if (time > 5000) break; } else if (key_now()) break;
    }
    pointer_hide(); give(pointer_under); give(pointer_dots); show_number(came);
    show((u8 *)" messages came from the touchpad, and "); show_number(presses); show_line((u8 *)" presses.");
}

// ---- On and off
// touch_share: write the note for the other programs (drivers/touch/finger.c says what is on it), or empty it.
void touch_share(u64 on_)
{
    if (!finger) finger_there();
    if (!finger) {
        if (!on_) return; finger = (u64)take(FINGER_SIZE);
        if (!finger || ask(boot, 192, (u64)name_finger, finger, 0, 0, 0, 0)) { give((u8 *)finger); finger = 0; return; }
    }
    put64(finger, 0); if (!on_) return;
    put64(finger + 8, line_to); put64(finger + 16, m_long); put64(finger + 24, m_number); put64(finger + 32, m_button);
    put64(finger + 40, m_x); put64(finger + 48, m_x_bits); put64(finger + 56, m_y); put64(finger + 64, m_y_bits);
    put64(finger + FINGER_FAILED, 0); put64(finger, line_chip);
}
// It is on by itself since Golem 55 (it works on the Dell: 23 Dec, his finger moved it). "touch off" leaves this note, and then
// it stays off.
// touch_unwanted: the note that says: you switched the touchpad off.
u8 *touch_unwanted() { return (u8 *)"golem\\touch-off"; }
// touch_wished: you haven't switched it off.
u64 touch_wished() { return !exists(touch_unwanted()); }
// touch_note: the file that says "trying".
u8 *touch_note() { return (u8 *)"golem\\touch-trying"; }
// touch_begin: at every start, unless you typed "touch off". With the note on the pendrive around it, like everything that may
// freeze.
void touch_begin()
{
    if (!touch_wished() || exists(touch_note()) || !write_file(touch_note(), (u8 *)"trying\n", 7)) return;
    touch_text = 0;
    if (touch_wake() && touch_ready) {
        give(touch_text); touch_text = 0; touch_share(1);
        ear_part((u8 *)"touch", (u8 *)"woke", (u8 *)"touchpad", 0);
    }
    else touch_sleep();
    delete(touch_note());
}

// ---- The command touch
// touch: the command touch: is the touchpad on, switch it on or off, try it, look at it.
void touch(u8 *what)
{
    // First the words that don't touch the chip.
    if (same(what, (u8 *)"again")) { delete(touch_note()); show_line((u8 *)"touch: it may be tried again"); return; }
    if (same(what, (u8 *)"off")) {
        write_file(touch_unwanted(), (u8 *)"off\n", 4); touch_share(0);
        show_line((u8 *)"The touchpad is off.");
        return;
    }
    // It went wrong the last time: don't try again without being asked.
    if (exists(touch_note())) {
        show_line((u8 *)"touch: the PC stopped in the middle of it last time, so it isn't tried again. To try again anyway: touch again");
        return;
    }
    // A note says "trying" while we speak to it.
    make_folder((u8 *)"golem");
    if (!write_file(touch_note(), (u8 *)"trying\n", 7)) {
        show_line((u8 *)"touch: the pendrive can't be written to, so it isn't tried"); return;
    }
    touch_share(0); touch_text = 0; u64 ok = touch_wake();
    // touch on: from now on it's used, also after a restart.
    if (ok && touch_ready && same(what, (u8 *)"on")) {
        give(touch_text); touch_text = 0; touch_share(1); delete(touch_unwanted()); delete(touch_note());
        show_line((u8 *)"The touchpad is on, also after a restart. Programs that know it can use it now. touch off: switch it off.");
        return;
    }
    // Else it's a look: what was found, and what the touchpad says about itself.
    if (touch_name[0]) {
        show((u8 *)"  "); show((u8 *)touch_name); show((u8 *)"   address "); show_hex(line_to, 2); show((u8 *)", its card at ");
        show_hex(touch_place, 4); show((u8 *)", behind the chip "); u64 c = chip_card(line_chip, 0); show_hex(c & 0xffff, 4);
        show((u8 *)":"); show_hex(c >> 16, 4); show((u8 *)"\n");
    }
    if (!ok) { show((u8 *)"touch: "); show_line(touch_why); }
    else {
        show((u8 *)"  touchpad "); show_hex(card_(20), 4); show((u8 *)":"); show_hex(card_(22), 4);
        show((u8 *)", messages of up to "); show_number(card_(10)); show_line((u8 *)" bytes");
        if (!touch_ready) show_line((u8 *)"touch: it doesn't say how it plays a mouse, so Golem can't use it yet");
        if (!touch_ready || !same(what, (u8 *)"try")) {
            show((u8 *)"  its text:");
            for (u64 i = 0; i < touch_text_long; i++) { if (i % 32 == 0) show((u8 *)"\n  "); show_hex(touch_text[i], 2); }
            show((u8 *)"\n");
        }
        if (touch_ready) {
            if (same(what, (u8 *)"try")) touch_try(); else show_line((u8 *)"It can be used. To see it: touch try");
        }
    }
    touch_sleep(); delete(touch_note()); if (touch_wished()) touch_begin();                    // (it was on: on again)
}
