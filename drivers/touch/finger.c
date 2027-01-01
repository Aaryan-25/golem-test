// drivers/touch/finger.c: your finger on the touchpad, for every program
//
// drivers/touch/pad.c (in Golem) finds the touchpad and wakes it. What is needed to read its messages are ten numbers: which
// chip, which address, and which bits mean what. Golem writes them on a small note in memory, and puts that on the firmware's
// list of things everybody can find. Lantern and Spider find it there, and read the touchpad themselves. Without the note there's
// no finger, and nothing here does anything.
//
// ---- The small line
// The chip's places (Intel builds them after Synopsys' "DesignWare").
enum { I_HOW = 0, I_TO = 4, I_BYTE = 0x10, I_UP = 0x1c, I_DOWN = 0x20, I_CALLS = 0x30, I_NEWS = 0x34, I_SEEN = 0x40,
    I_NO_SEEN = 0x54, I_ON = 0x6c, I_STATE = 0x70, I_CAME = 0x78, I_HOLD = 0x7c, I_WHY = 0x80, I_IS_ON = 0x9c, I_KIND = 0xfc,
    I_RESET = 0x204 };
// together with a byte: "read one instead", "this was the last", "begin anew without letting go of the line"
enum { I_READ = 0x100, I_STOP = 0x200, I_AGAIN = 0x400 };
u64 line_chip, line_to;                                    // the chip, and the address we talk to
u8 *touch_why;                                             // what went wrong
// l_get, l_put: read or write one place of the chip, through the firmware (drivers/board/chip.c says why; here it's done
// directly, so that Lantern and Spider needn't bring that along).
u64 l_get(u64 at) { u8 b[8]; put64((u64)b, 0); ask(line_chip, 16, line_chip, 2, 0, at, 1, (u64)b); return get32((u64)b); }
// l_put: write to the chip that has the touchpad's line.
void l_put(u64 at, u64 n) { u8 b[8]; put64((u64)b, n); ask(line_chip, 24, line_chip, 2, 0, at, 1, (u64)b); }
// l_wait: wait until these bits look like that, at most so long. 0 = they never did.
u64 l_wait(u64 at, u64 bits, u64 want)
{
    for (u64 i = 0; i < 2000; i++) { if ((l_get(at) & bits) == want) return 1; ask(boot, 248, 20, 0, 0, 0, 0, 0); } return 0;
}

// line_talk: send n bytes, then read m. 1 = it went well. The chip can hold a few dozen bytes; so we never ask for more than 32
// ahead.
u64 line_talk(u8 *out, u64 n, u8 *in_, u64 m)
{
    u64 sent = 0; u64 came = 0; u64 idle = 0; u64 all = n + m; l_get(I_SEEN);
    while (sent < all || came < m) {
        u64 did = 0;
        while (sent < all && (sent < n || sent - n - came < 32) && l_get(I_STATE) & 2) {
            u64 b = I_READ; if (sent < n) b = out[sent]; else if (sent == n && n) b = b | I_AGAIN;
            if (sent + 1 == all) b = b | I_STOP;
            l_put(I_BYTE, b); sent++; did = 1;
        }
        while (came < m && l_get(I_CAME)) { in_[came] = (u8)l_get(I_BYTE); came++; did = 1; }
        if (l_get(I_NEWS) & 64) {
            l_get(I_WHY); l_get(I_NO_SEEN); touch_why = (u8 *)"nobody answers at that address on the small line"; return 0;
        }
        if (did) idle = 0;
        else {
            idle++; ask(boot, 248, 20, 0, 0, 0, 0, 0); if (idle > 5000) { touch_why = (u8 *)"the small line hangs"; return 0; }
        }
    }
    // (4 = everything is sent, 1 and 20 = still busy)
    if (!l_wait(I_STATE, 0x25, 4)) { touch_why = (u8 *)"the small line doesn't come to rest"; return 0; }
    if (l_get(I_NEWS) & 64) { l_get(I_NO_SEEN); touch_why = (u8 *)"nobody answers at that address on the small line"; return 0; }
    return 1;
}

// A mouse message: which number the message has, and at which bit each thing begins and how many bits it has.
u64 m_long;                                                // how many bytes a message can have
u64 m_number, m_button, m_x, m_x_bits, m_y, m_y_bits;
// touch_far: a number out of a message. If its highest bit is set it means "back": then the answer is that many, and touch_back
// is 1.
u64 touch_back;
u64 touch_far(u8 *m, u64 at, u64 bits)
{
    touch_back = 0; if (!bits || bits > 32) return 0;      // (a touchpad that doesn't tell this one)
    u64 v = 0; for (u64 i = 0; i < bits; i++) v = v | (u64)(m[(at + i) / 8] >> ((at + i) & 7) & 1) << i;
    touch_back = v >> (bits - 1) & 1; if (touch_back) v = ((u64)1 << bits) - v; return v;
}

// touch_message: has the finger moved? 1 = yes: touch_x, touch_y how far (touch_left, touch_up: to the other side), touch_press
// the buttons.
u64 touch_x, touch_y, touch_left, touch_up, touch_press;
u64 touch_message()
{
    u8 m[80]; u64 n = m_long; if (n > 80) n = 80;
    fill(m, 0, 80); if (!line_talk(0, 0, m, n)) return 0;
    u64 l = get16((u64)m); if (l < 3 || l > n) return 0;   // nothing new
    if (m_number && m[2] != m_number) return 0;            // another kind of message
    touch_x = touch_far(m + 2, m_x, m_x_bits); touch_left = touch_back; touch_y = touch_far(m + 2, m_y, m_y_bits);
    touch_up = touch_back; touch_press = m[2 + m_button / 8] >> (m_button & 7) & 3; return 1;
}

// ---- The note
// 0 the chip (0 = the touchpad is off)   8 its address   16 how long a message can be   24 its number   32 the button   40, 48 to
// the side: where, how many bits   56, 64 down: the same   72 it failed so many times
u8 name_finger[16] = { 'G', 'O', 'L', 'E', 'M', '-', 'F', 'I', 'N', 'G', 'E', 'R', '-', '0', '0', '1' };
enum { FINGER_FAILED = 72, FINGER_SIZE = 80 };
u64 finger;                                                // where the note is. 0 = there is none
// finger_there: is the touchpad on, and are its numbers there?
u64 finger_there()                                         // 1 = there's a finger to read
{
    if (!finger) {
        u64 n = get64(system_table + 104); u64 row = get64(system_table + 112);
        for (u64 i = 0; i < n; i++) if (same_bytes((u8 *)(row + i * 24), name_finger, 16)) finger = get64(row + i * 24 + 16);
    }
    if (!finger || !get64(finger)) return 0;
    line_chip = get64(finger); line_to = get64(finger + 8); m_long = get64(finger + 16); m_number = get64(finger + 24);
    m_button = get64(finger + 32); m_x = get64(finger + 40); m_x_bits = get64(finger + 48); m_y = get64(finger + 56);
    m_y_bits = get64(finger + 64); return 1;
}
// finger_moved: read a message, if there is one. If the line fails 20 times in a row, the touchpad is given up until the next
// start, so it can't slow everything down.
u64 finger_state;                                          // 0 = not looked yet, 1 = there is one, 2 = there is none
u64 finger_moved()
{
    if (play) return 0;                                    // a task is pressing keys: then your finger doesn't come in between
    if (!finger_state) { finger_state = 2; if (finger_there()) finger_state = 1; }
    if (finger_state == 2) return 0;
    touch_why = 0; u64 moved = touch_message(); if (moved) { put64(finger + FINGER_FAILED, 0); return 1; }
    if (touch_why) {
        u64 n = get64(finger + FINGER_FAILED) + 1; put64(finger + FINGER_FAILED, n);
        if (n >= 20) { put64(finger, 0); finger_state = 2; }
    }
    return 0;
}

// finger_key: the finger as keys, for menus: far enough up or down = the arrow, a press = Enter, a press at the right = Esc
// (back). To the side does nothing: too easy to do by mistake.
enum { FINGER_STEP = 45 };
u64 finger_far, finger_up, finger_held;                    // how far it went, which way, and is it pressed
u64 finger_key()
{
    if (!finger_moved()) return 0;
    if (touch_press && !finger_held) { finger_held = 1; finger_far = 0; if (touch_press & 2) return ESC; return 13; }
    if (!touch_press) finger_held = 0;
    if (touch_press || touch_x > touch_y) return 0;        // it moves while pressed, or more to the side than up and down
    if (touch_up != finger_up) { finger_up = touch_up; finger_far = 0; }
    finger_far = finger_far + touch_y; if (finger_far < FINGER_STEP) return 0;
    finger_far = 0; if (finger_up) return UP;
    return DOWN;
}
// finger_wait: wait for a key or the finger, at most so many thousandths of a second (0 = for ever). Without a touchpad it's the
// usual waiting. With one we look about 15 times a second, and sleep in between.
u64 finger_wait(u64 most)
{
    u64 time = 0; if (!finger_state) finger_moved();
    if (finger_state == 2) { if (most) return key_within(most); return key(); }
    while (!most || time < most) {
        u64 k = key_within(60); if (!k) k = finger_key(); if (k) return k;
        if (finger_state == 2) return finger_wait(most - time * (most > 0)); time = time + 60;
    }
    return 0;
}
