// mantle/chips/mouse.c: a mouse at the keyboard's chip (line 12)
//
// Since 1987 the mouse hangs on the same chip as the keyboard, and uses the same two doors: 64 for orders to the chip and "what's
// new?", 60 for the bytes themselves. So this script has the two doors now. What belongs to the keyboard it hands on to
// mantle/chips/parts.c. A bit in the answer of 64 (32) says that the next byte comes from the mouse. "d4" into 64 means: the next
// byte I give you is for the mouse, not for you.
//
// THE MOUSE has a small language of its own: ff begin anew, f4 tell me when you move, f5 be quiet, f2 what are you, f3 so many
// messages a second, and so on. To each byte it first says fa ("understood").
// When it moves it sends three bytes: the buttons and the directions, how far to the right, how far UP. A mouse with a wheel
// sends a fourth. How does a system find out about the wheel? A secret knock: it asks for 200, then 100, then 80 messages a
// second, and then "what are you?". A mouse with a wheel now says 3 instead of 0.
//
// WHERE THE MOVES COME FROM: Golem's own touchpad driver, if it found one (drivers/touch/finger.c), or else the firmware's mouse,
// if it has one. With neither, the mouse is there, but never moves.

// What it remembers, at X_MOUSE: a row of bytes that wait to be fetched, and how it's set.
enum { M_ROW = 0, M_FIRST = 64, M_COUNT = 72, M_FOR_MOUSE = 80, M_WAITS = 88, M_ON = 96, M_RATE = 104, M_FINE = 112, M_TWICE = 120, M_KNOCK = 128, M_WHEEL = 136, M_NOW = 144, M_PULLED = 152,
       M_X = 160, M_Y = 168, M_Z = 176, M_BUTTONS = 184, M_TOLD = 192, M_LAST = 200, M_ASKED_ONLY = 208, M_HANDLER = 216,
           M_SIZE = 256
       };
// mouse_: one of the numbers the mouse remembers.   mouse_put: change it.
u64 mouse_(u64 at) { return get64(extra(X_MOUSE + at)); }
// mouse_put: write one of the pretend mouse's numbers.
void mouse_put(u64 at, u64 v) { put64(extra(X_MOUSE + at), v); }
// mouse_settings: the chip's settings: 1, 2 = pull line 1, line 12; 32 = the mouse is cut off
u64 mouse_settings() { u64 is = chip(C_KEYS); if (!is) is = 0x45; return is; }

// mouse_byte: the mouse has a byte for the room. 0 = the row is full.   mouse_take: the room fetches it.
u64 mouse_byte(u64 v)
{
    u64 c = mouse_(M_COUNT);
    if (c >= 60) return 0;
    u8 *r = (u8 *)extra(X_MOUSE); r[(mouse_(M_FIRST) + c) % 64] = (u8)v; mouse_put(M_COUNT, c + 1);
    return 1;
}
// mouse_take: the oldest byte that the mouse has to say.
u64 mouse_take()
{
    u64 c = mouse_(M_COUNT);
    if (!c || c > 64) {
        mouse_put(M_COUNT, 0);
        return 0;
    }
    u8 *r = (u8 *)extra(X_MOUSE); u64 f = mouse_(M_FIRST) % 64;
    mouse_put(M_FIRST, (f + 1) % 64); mouse_put(M_COUNT, c - 1); mouse_put(M_PULLED, 0); return r[f];
}
// mouse_waiting: is there a byte from the mouse? The keyboard goes first.   mouse_pull: then pull line 12, once for each byte.
u64 mouse_waiting() { return mouse_(M_COUNT) && !get64(parts + P_COUNT) && !(mouse_settings() & 32); }
// mouse_pull: pull its plug, if it has something to say and the room listens.
void mouse_pull() { if (chip(C_KEYS) & 2 && !mouse_(M_PULLED) && mouse_waiting()) { mouse_put(M_PULLED, 1); pull(12); } }
// mouse_whose: from whom is the next byte? 0 nobody, 1 keyboard, 2 mouse. Once the room was told, it stays so until it has
// fetched the byte: something may come in between.
u64 mouse_whose()
{
    u64 now = mouse_(M_NOW); if (now == 1 && !get64(parts + P_COUNT)) now = 0; if (now == 2 && !mouse_(M_COUNT)) now = 0;
    if (!now) { if (get64(parts + P_COUNT)) now = 1; else if (mouse_waiting()) now = 2; mouse_put(M_NOW, now); }
    return now;
}

// mouse_new: as after switching on.
void mouse_new()
{
    mouse_put(M_ON, 0); mouse_put(M_RATE, 100); mouse_put(M_FINE, 2); mouse_put(M_TWICE, 0);
    mouse_put(M_KNOCK, 0); mouse_put(M_WAITS, 0); mouse_put(M_ASKED_ONLY, 0); mouse_put(M_X, 0);
    mouse_put(M_Y, 0); mouse_put(M_Z, 0);
}
// mouse_packet: the message "I moved". At most 255 to each side; the rest comes with the next one. (A number "below zero" is a
// very big one here.)
// mouse_part: how far to this side, for the next message. What doesn't fit into it stays for the one after.
u64 mouse_part(u64 which, u64 most)
{
    u64 v = mouse_(which); u64 r = v;
    if (v >> 63) {
        if (0 - v > most) r = 0 - most;
    } else if (v > most) r = most;
    mouse_put(which, v - r);
    return r;
}
// mouse_packet: a movement is three bytes: buttons, sideways, up and down.
void mouse_packet()
{
    if (mouse_(M_COUNT) > 56) return;
    u64 x = mouse_part(M_X, 255); u64 y = mouse_part(M_Y, 255); u64 b = mouse_(M_BUTTONS) & 7; mouse_put(M_TOLD, b);
    mouse_byte(b | 8 | (x >> 63) << 4 | (y >> 63) << 5); mouse_byte(x); mouse_byte(y);
    if (mouse_(M_WHEEL)) mouse_byte(mouse_part(M_Z, 7)); else mouse_put(M_Z, 0);
}
// mouse_told: the room says something to the mouse.
void mouse_told(u64 v)
{
    u64 waits = mouse_(M_WAITS); mouse_put(M_WAITS, 0);
    // (c8 64 50 = 200, 100, 80: the knock)
    if (waits == 0xf3) {
        mouse_byte(0xfa); mouse_put(M_RATE, v);
        mouse_put(M_KNOCK, (mouse_(M_KNOCK) << 8 | v) & 0xffffff);
        if (mouse_(M_KNOCK) == 0xc86450) mouse_put(M_WHEEL, 1);
        return;
    }
    if (waits == 0xe8) { mouse_byte(0xfa); mouse_put(M_FINE, v & 3); return; }
    if (v == 0xff) {
        mouse_put(M_COUNT, 0); mouse_put(M_PULLED, 0); mouse_put(M_WHEEL, 0); mouse_new();
        mouse_byte(0xfa); mouse_byte(0xaa); mouse_byte(0);
        return;
    }
    if (v == 0xfe) { mouse_byte(mouse_(M_LAST)); return; }
    if (v < 0xe6 || v == 0xef || v == 0xf1 || (v > 0xf6)) { mouse_byte(0xfe); return; }      // "what?"
    mouse_byte(0xfa);
    if (v == 0xf6) mouse_new();
    if (v == 0xf5) mouse_put(M_ON, 0);
    if (v == 0xf4) { mouse_put(M_ON, 1); mouse_put(M_X, 0); mouse_put(M_Y, 0); mouse_put(M_Z, 0); }
    if (v == 0xf3 || v == 0xe8) mouse_put(M_WAITS, v);
    if (v == 0xf2) { if (mouse_(M_WHEEL)) mouse_byte(3); else mouse_byte(0); }
    if (v == 0xf0) mouse_put(M_ASKED_ONLY, 1);
    if (v == 0xea) mouse_put(M_ASKED_ONLY, 0);
    if (v == 0xeb) mouse_packet();
    if (v == 0xe9) {
        u64 b = mouse_(M_BUTTONS);
        mouse_byte((b >> 1 & 1) | (b >> 2 & 1) << 1 | (b & 1) << 2 | mouse_(M_TWICE) << 4 | mouse_(M_ON) << 5 | mouse_(M_ASKED_ONLY) << 6);
        mouse_byte(mouse_(M_FINE)); mouse_byte(mouse_(M_RATE));
    }
    if (v == 0xe7) mouse_put(M_TWICE, 1);
    if (v == 0xe6) mouse_put(M_TWICE, 0);
}

// THE TWO DOORS.
// mouse_has: is this port one of the two doors of keyboard and mouse, and is it the mouse's turn?
u64 mouse_has(u64 port) { return port == 0x60 || port == 0x64; }
// mouse_in: the room reads the keyboard's chip. The mouse shares it.
u64 mouse_in(u64 port, u64 bytes)
{
    (void)bytes; u64 whose = mouse_whose();
    if (port == 0x64) { if (whose == 2) return 0x35; if (whose) return 0x15; if (!chip(C_KEYS)) resting_ = 1; return 0x14; }
    mouse_put(M_NOW, 0);
    if (whose == 2) {
        u64 v = mouse_take(); mouse_put(M_LAST, v); put64(parts + P_LAST, v); mouse_pull();
        return v;
    }
    if (whose) put64(parts + P_FRESH, 1);
    // (the mouse may have called just before this key came, and been sent away because it was the key's turn. So it may call once
    // more: or it would be silent for ever)
    u64 k = key_take(); mouse_put(M_PULLED, 0); mouse_pull(); return k;
}
// mouse_out: the room writes to it: for the mouse, or for the chip itself.
void mouse_out(u64 port, u64 value, u64 bytes)
{
    (void)bytes; value = value & 255; u64 whom = mouse_(M_FOR_MOUSE);
    if (port == 0x64) {
        mouse_put(M_FOR_MOUSE, 0); if (value == 0xd4 || value == 0xd3) { mouse_put(M_FOR_MOUSE, value); return; }
        if (value == 0xa7) { chip_put(C_KEYS, mouse_settings() | 32); return; }      // cut the mouse off
        if (value == 0xa8) { chip_put(C_KEYS, mouse_settings() & 0xdf); mouse_pull(); return; }
        if (value == 0xa9) { key_put(0); return; }         // "is its wire good?" Yes
        keyboard_told(port, value); return;
    }
    if (!whom) { keyboard_told(port, value); mouse_pull(); return; }
    // (d3: "act as if the mouse had said this". Systems find out with it that there are two rows. And whoever talks to the mouse
    // switches its wire on again, as in a real chip: ReactOS cuts it off, begins the mouse anew, and waits for the answer)
    mouse_put(M_FOR_MOUSE, 0);
    if (whom == 0xd3) mouse_byte(value); else {
        chip_put(C_KEYS, mouse_settings() & 0xdf); mouse_told(value);
    }
    mouse_pull();
}

// WHAT MOVES IT.
// mouse_moved: so far to the right and down (or back: numbers below zero), and which buttons are down (1 left, 2
// right, 4 middle).
void mouse_moved(u64 x, u64 y, u64 buttons)
{
    if (mouse_(M_TWICE)) {
        x = x * 2; y = y * 2;
    }
    mouse_put(M_X, mouse_(M_X) + x); mouse_put(M_Y, mouse_(M_Y) - y);
    mouse_put(M_BUTTONS, buttons & 7);
}
u8 name_mouse[16] = { 0x87, 0x8c, 0x87, 0x31, 0x75, 0x0b, 0xd5, 0x11, 0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d };
u64 mouse_list, mouse_looked;                              // the firmware's list for its mouse; and did we look for it?
// mouse_long: four bytes with a sign, as eight.
u64 mouse_long(u64 v) { v = v & 0xffffffff; if (v >> 31) v = v | 0xffffffff00000000; return v; }
// mouse_hand: what moved since the last look? i below 4: the finger on the touchpad. 4: a mouse of the firmware's, if there's no
// touchpad. 1 = something moved: hand_x and hand_y how far (numbers below zero: back), and hand_buttons.
u64 hand_x, hand_y, hand_buttons;
u64 mouse_hand(u64 i)
{
    if (small_side) {
        u64 r = hatch(ASK_MOUSE, i, 0, 0); hand_x = box_more(0); hand_y = box_more(1); hand_buttons = box_more(2); return r;
    }
    if (i < 4) {
        if (!finger_moved()) return 0;
        hand_x = touch_x; hand_y = touch_y; if (touch_left) hand_x = 0 - hand_x;
        if (touch_up) hand_y = 0 - hand_y;
        hand_buttons = touch_press & 3; return 1;
    }
    if (finger_state == 1) return 0;
    if (!mouse_looked) { mouse_looked = 1; if (ask(boot, 320, (u64)name_mouse, 0, (u64)&mouse_list, 0, 0, 0)) mouse_list = 0; }
    if (!mouse_list) return 0;
    u8 s[16]; fill(s, 0, 16); if (ask(mouse_list, 8, mouse_list, (u64)s, 0, 0, 0, 0)) return 0;    // (no news)
    // (it says how many steps are a millimetre; we make 8 of it)
    u64 mode = get64(mouse_list + 24); u64 far_ = 1; if (mode) far_ = get64(mode) / 8; if (!far_ || far_ > 8192) far_ = 1;
    u64 x = mouse_long(get32((u64)s)); u64 y = mouse_long(get32((u64)s + 4)); u64 back = x >> 63;
    if (back) x = 0 - x;
    x = x / far_;
    if (back) x = 0 - x;
    back = y >> 63;
    if (back) y = 0 - y;
    y = y / far_;
    if (back) y = 0 - y;
    hand_x = x; hand_y = y; hand_buttons = (s[12] != 0) | (u64)(s[13] != 0) << 1; return 1;
}
// mouse_look: 30 times a second, while you're in the room, and only if the room listens to its mouse: did you move something?
void mouse_look()
{
    if (!mouse_(M_ON) || play) return;
    u64 i = 0; while (i < 4 && mouse_hand(i)) { mouse_moved(hand_x, hand_y, hand_buttons); i++; }
    if (mouse_hand(4)) mouse_moved(hand_x, hand_y, hand_buttons);
}

// CALL 15, C2 in ah: the mouse, for old programs. They don't talk to the chip: they leave a place with the BIOS, "call me there
// when it moves".
// mouse_bios: the calls of old programs about the mouse.
u64 mouse_bios(u64 al_, u64 bh_)                           // the answer for ah: 0 = done, 1 = no such call
{
    if (al_ == 0) {
        mouse_put(M_ON, bh_ & 1); chip_put(C_KEYS, (mouse_settings() | 2) & 0xdf);
        u64 at = C_LINES + L_SIZE + L_DEAF; chip_put(at, chip(at) & 0xef);
        return 0;
    }
    if (al_ == 1 || al_ == 5) { mouse_new(); mouse_put(M_COUNT, 0); mouse_put(M_PULLED, 0); mouse_put(M_WHEEL, 0); return 0; }
    if (al_ == 2) { u8 *r = (u8 *)"\x0a\x14\x28\x3c\x50\x64\xc8"; if (bh_ > 6) return 2; mouse_put(M_RATE, r[bh_]); return 0; }
    if (al_ == 3) { mouse_put(M_FINE, bh_ & 3); return 0; }
    if (al_ == 4 || (al_ == 6 && bh_ < 3)) { if (bh_) mouse_put(M_TWICE, bh_ - 1); return 0; }
    if (al_ == 7) return 0;
    return 1;
}

// The sockets.
// mouse_outside: the room reached for a place outside its memory. The mouse has none there.
u64 mouse_outside(u64 place_, u64 how) { (void)place_; (void)how; return 0; }
// mouse_start: the mouse as after switching on.
void mouse_start() { fill((u8 *)extra(X_MOUSE), 0, M_SIZE); mouse_new(); }
// (from a save written by hand: more bytes waiting than there's room for; call 74 would fetch them for years. The same for the
// keys: no new one would get in. And "the mouse has called already" isn't believed: at worst it calls once too often)
// mouse_wake: a room goes on: is what was saved about the mouse and the keys in order?
void mouse_wake()
{
    if (mouse_(M_COUNT) > 64) mouse_put(M_COUNT, 0);
    if (get64(parts + P_COUNT) > 64) put64(parts + P_COUNT, 0);
    mouse_put(M_PULLED, 0);
}
u64 mouse_last;
// mouse_beat: is there something to say? Not before the last message was fetched, and at most so many a second as the room wanted
void mouse_beat()
{
    if (mouse_(M_ON) && !mouse_(M_ASKED_ONLY) && !mouse_(M_COUNT)
        && (mouse_(M_X) || mouse_(M_Y) || mouse_(M_BUTTONS) != mouse_(M_TOLD))) {
        u64 t = ticks(); u64 rate = mouse_(M_RATE);
        if (rate < 10) rate = 10;
        if (t - mouse_last > ticks_ms * 1000 / rate) {
            mouse_last = t; mouse_packet();
        }
    }
    mouse_pull();
}
