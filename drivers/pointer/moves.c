// drivers/pointer/moves.c: what moved: the finger, the mouse and the firmware's pointers, together
// (It belongs to drivers/pointer/arrow.c, which says what all of it is about.)

// ---- What moved?
u64 p_side, p_down_, p_wheel, p_news;  // how far (numbers below zero: back), the wheel, and was there anything
u8 name_pointer[16] = { 0x87, 0x8c, 0x87, 0x31, 0x75, 0x0b, 0xd5, 0x11, 0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d };
u64 p_firm, p_firm_looked, p_pad, p_other;  // the firmware's mouse; and the buttons of the touchpad and of the mouse
// quick_: a quick move goes further than a slow one, so you can cross the screen and still hit a small place.
u64 quick_(u64 d)
{
    u64 back = d >> 63;
    if (back) d = 0 - d;
    u64 n = d;
    if (d > 4) n = d + (d - 4) * (d - 4) / 16;
    if (n > d * 3) n = d * 3;
    if (back) return 0 - n;
    return n;
}
// signed_: a number of so many bits that may be below 0, as our C counts it (it has only numbers from 0 up).
u64 signed_(u64 v, u64 bits) { if (v >> (bits - 1) & 1) return v | ((u64)0 - ((u64)1 << bits)); return v; }
// news_all: collect all that touchpad, mouse and the firmware's own pointer have to say since the last time: how far, which
// buttons, how far the wheel.
void news_all()
{
    p_side = 0; p_down_ = 0; p_wheel = 0; p_news = 0;
    for (u64 i = 0; i < 6 && finger_moved(); i++) {
        u64 x = touch_x; u64 y = touch_y; if (touch_left) x = 0 - x; if (touch_up) y = 0 - y;
        // (a press must not get lost behind the next message)
        p_side = p_side + quick_(x); p_down_ = p_down_ + quick_(y); p_pad = touch_press & 3;
        p_news = 1;
        if (p_pad != p_buttons - (p_buttons & p_other)) i = 9;
    }
    if (play) return;
    if (!p_firm_looked) { p_firm_looked = 1; if (ask(boot, 320, (u64)name_pointer, 0, (u64)&p_firm, 0, 0, 0)) p_firm = 0; }
    if (p_firm) {
        u8 s[16]; fill(s, 0, 16);
        if (!ask(p_firm, 8, p_firm, (u64)s, 0, 0, 0, 0)) {
            // It says how many of its counts make a millimetre; without that, a count is a dot.
            u64 m = get64(p_firm + 24); u64 rx = 0; u64 ry = 0;
            if (m) {
                rx = get64(m); ry = get64(m + 8);
            }
            u64 x = signed_(get32((u64)s), 32); u64 y = signed_(get32((u64)s + 4), 32);
            if (rx > 16) {
                u64 a = x;
                if (x >> 63) a = 0 - x;
                a = a * 8 / rx;
                if (x >> 63) x = 0 - a; else x = a;
            }
            if (ry > 16) {
                u64 a = y;
                if (y >> 63) a = 0 - y;
                a = a * 8 / ry;
                if (y >> 63) y = 0 - a; else y = a;
            }
            p_side = p_side + quick_(x); p_down_ = p_down_ + quick_(y); p_other = s[12] | s[13] << 1; p_news = 1;
        }
    }
    if (!mouse_face) { if (mouse_wait_) mouse_wait_--; else { mouse_find(); mouse_wait_ = 150; } if (!mouse_face) return; }
    // it was pulled out
    u64 f = 0;
    if (ask(boot, 152, mouse_handle, (u64)name_usb_face, (u64)&f, 0, 0, 0) || f != mouse_face) {
        mouse_face = 0; mouse_hears = 0; p_other = 0;
        return;
    }
    if (mouse_hears) {
        u64 m = mouse_ear + 128; if (!get64(m)) return;
        u64 was = ask(boot, 24, 16, 0, 0, 0, 0, 0); u64 x = get64(m + 8); u64 y = get64(m + 16);
        p_wheel = get64(m + 24); p_other = (get64(m + 32) | get64(m + 40)) & 3;
        u64 late = (get64(m + 32) & 3) != p_other;
        // (24 and 32: nobody may come in between. late: a button is up again already, that's told next time)
        fill((u8 *)m, 0, 32); put64(m + 40, 0); if (late) put64(m, 1); ask(boot, 32, was, 0, 0, 0, 0, 0);
        p_side = p_side + quick_(x); p_down_ = p_down_ + quick_(y); p_news = 1; return;
    }
    u8 b[64]; u8 n[8]; u8 s[8]; fill(b, 0, 64); put64((u64)n, mouse_long_); put64((u64)s, 0);
    if (ask(mouse_face, 24, mouse_face, mouse_pipe, (u64)b, (u64)n, 1, (u64)s) || get64((u64)n) < 3) return;      // no news
    p_side = p_side + quick_(signed_(b[1], 8)); p_down_ = p_down_ + quick_(signed_(b[2], 8));
    if (get64((u64)n) > 3) p_wheel = signed_(b[3], 8);
    p_other = b[0] & 3; p_news = 1;
}

// pointer_begin: get ready once: how big is the screen, where is its middle, is there a mouse or touchpad? 1 = there is a
// pointer.
u64 pointer_begin()
{
    if (p_ready) return p_ready == 1;
    ear_hush++; u8 *t = read_file(wish_file()); ear_hush--; p_goes = wish(t, (u8 *)"arrow", 3, 1, 60) * 1000; give(t);
    p_ready = 2; if (ask(boot, 320, (u64)name_dots, 0, (u64)&p_screen, 0, 0, 0)) return 0;
    u64 about = get64(get64(p_screen + 24) + 8); u64 w = get32(about + 4); u64 h = get32(about + 8);
    if (w < 100 || h < 100) return 0;
    p_screen_w = w; p_screen_h = h; p_most_x = w - P_WIDE + p_hot_x();
    p_most_y = h - P_HIGH + p_hot_y(); pointer_x = w / 2; pointer_y = h / 3; p_still = p_goes;
    p_under = take(P_WIDE * P_HIGH * 4); p_dots = take(P_WIDE * P_HIGH * 4); if (!p_under || !p_dots) return 0;
    p_ready = 1; return 1;
}
// pointer_here: is the pointer to be seen just now?
u64 pointer_here() { return p_ready == 1 && p_still < p_goes && !play; }
// pointer_end: the program closes.
void pointer_end()
{
    mouse_deaf();
    if (p_ready == 1) {
        pointer_hide(); give(p_under); give(p_dots);
    }
    p_ready = 0; p_under = 0; p_dots = 0;
}
// pointer_look: did something happen? "ms": so long since we looked last. The arrow is moved here; what it means is for who
// asked.
u64 pointer_look(u64 ms)
{
    if (play || !pointer_begin()) return 0;
    news_all();
    // Nothing moved. If that lasts long enough, the pointer goes away.
    if (!p_news) {
        if (p_still < p_goes) {
            p_still = p_still + ms;
            if (p_still >= p_goes) pointer_hide();
        }
        return 0;
    }
    u64 was = p_buttons; p_buttons = p_pad | p_other; u64 moved = p_side || p_down_;
    // Move it, but not over the edge. Below 0 is a very big number here: that's what ">> 63" looks for.
    if (moved) {
        u64 x = pointer_x + p_side;
        if (x >> 63 || x < p_hot_x()) x = p_hot_x();
        if (x > p_most_x) x = p_most_x;
        u64 y = pointer_y + p_down_;
        if (y >> 63 || y < p_hot_y()) y = p_hot_y();
        if (y > p_most_y) y = p_most_y;
        u64 a = x - pointer_x;
        if (a >> 63) a = 0 - a;
        u64 b = y - pointer_y;
        if (b >> 63) b = 0 - b;
        p_walk = p_walk + a + b; pointer_x = x; pointer_y = y;
    }
    // Something happened: show it, and say what. Only one thing at a time: buttons first, then the wheel, then the way.
    if (moved || p_buttons != was || p_wheel) { p_still = 0; pointer_show(); }
    if (p_buttons & 2 && !(was & 2)) return P_RIGHT;
    if (p_buttons & 1 && !(was & 1)) return P_CLICK;
    if (p_wheel) { if (p_wheel >> 63) return P_DOWN; return P_UP; }
    if (moved) { if (p_buttons & 1) return P_DRAG; return P_MOVE; }
    return 0;
}
// pointer_wait: wait for a key or the pointer, at most so many thousandths of a second (0 = for ever). A move alone doesn't come
// back. While the arrow is there we look every few thousandths; else a dozen times a second, and sleep in between, so the laptop
// stays cool.
u64 pointer_wait(u64 most)
{
    if (play) { if (most) return key_within(most); return key(); }
    u64 time = 0; pointer_show();
    while (!most || time < most) {
        u64 k = 0; u64 step = 60;
        if (p_ready == 1 && p_still < p_goes) {
            step = 8; k = key_now();
            if (!k) pause(6);
        } else k = key_within(60);
        if (k) { p_still = p_goes; pointer_hide(); return k; }                   // you type: the arrow goes
        k = pointer_look(step); if (k && k != P_MOVE) { pointer_hide(); return k; }
        time = time + step;
    }
    pointer_hide(); return 0;
}
// pointer_column, pointer_row: over which letter of the firmware's text is it?
u64 pointer_column()
{
    u64 w = p_screen_w; u64 a = 0;
    if (w > columns * 8) a = (w - columns * 8) / 2;
    if (pointer_x < a) return 0;
    return (pointer_x - a) / 8;
}
// pointer_row: on which line of text the pointer stands.
u64 pointer_row()
{
    u64 h = p_screen_h; u64 a = 0;
    if (h > all_rows * 19) a = (h - all_rows * 19) / 2;
    if (pointer_y < a) return 0;
    return (pointer_y - a) / 19;
}
