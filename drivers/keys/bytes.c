// drivers/keys/bytes.c: our own keyboard driver: understanding the bytes
// (It goes on in drivers/keys/doors.c, drivers/keys/try.c, drivers/keys/keys.c.)
//
// The keyboard, with our own driver
//
// THE PART: between the keys and the processor sits an old, simple controller, the "i8042". Every PC with a built-in keyboard
// still has one, or a small chip that plays one.
// It has two doors (ports). Door 64: how is it? Bit 0 = "a byte lies here for you", bit 1 = "I haven't taken yours yet", bit 5 =
// "that byte is from a mouse". Door 60: the byte.
// For every key that goes down it gives one number, and when the key comes up the same number + 128. Newer keys (the arrows, the
// right Ctrl) have e0 in front.
//
// WHY OUR OWN: the firmware only tells which letter was typed. It never says when a key comes up, and nothing about Shift alone
// or two keys together. A game needs that.
//
// TWO WHO WANT THE SAME BYTE: the firmware looks at these doors too, each time its clock ticks, and who reads the byte first has
// it. So while we work, we raise our own importance (the firmware calls it the TPL):
//   - to 31, for about 2 thousandths of a second at a time: nothing may interrupt us, and we look at the doors many times. Nobody can take a byte away.
//   - then for a moment back to normal, so the clock, the USB sockets and the PC's alarm clock go on. The firmware looks too then, but we emptied the controller just before.
//   - to 16 while something is written on the screen: the firmware's own look at the keys has to wait, the screen still works.
// What is typed meanwhile isn't lost: a keyboard keeps a few bytes back until the controller is free.
//
// WHAT THAT COSTS: a byte that we read never reaches the firmware. So it's only done while you try it (keys try), and for the
// settings (keys): that question takes the next byte, and if you press a key or touch the touchpad at that very moment, it can be
// yours. Nothing else in Golem or Mantle reads door 60: Lantern, Needle and the rooms get their keys from the firmware.
//
// WHAT WE NEVER DO: we only read. The one order we give the controller is 20, "tell me your settings". Nothing is switched, so
// there is nothing to put back, and the keyboard can't be left switched off. With "keys on" it is also the keyboard that Golem
// uses (see THE KEYBOARD FOR EVERYBODY, further down).
//
// Typing it:   keys             how the controller is
//              keys try         shows which keys are down, for 30 seconds or until Esc
//              keys again       after a freeze: it may be tried again
//              keys on, off     our driver is the keyboard, for everything, until the PC restarts        keys keep   ... and at every start
//
// FOR OTHER PROGRAMS:
//   if (keys_take()) {                       the keyboard is ours now
//       while (...) {
//           keys_look(10);                   collect what happens, for 10 thousandths of a second. Call it often: in between the firmware can take bytes
//           u64 e; while ((e = keys_next())) ...      what happened, one after the other: the key is e & 255, and see KEY_UP, KEY_AGAIN, keys_letter, keys_with
//           if (keys_held(K_LEFT)) ...       is this key down now?
//           keys_hold(); ... keys_free();    around painting a picture. No files in between. keys_look may stand in between too: the fewer breaths the firmware gets, the less it
//                                            can take. keys_try below does it like that, with a breath five times a second
//       }
//       keys_give();                         always: the firmware gets it back
//   }

enum { KEYS_BYTE = 0x60, KEYS_STATE = 0x64 };              // the two doors
// A key's number: what the controller says, and + 128 if there was an e0 in front.
enum { K_ESC = 1, K_BACK = 14, K_TAB = 15, K_ENTER = 28, K_CTRL = 29, K_SHIFT = 42, K_SHIFT_RIGHT = 54, K_ALT = 56, K_SPACE = 57,
    K_CAPS = 58, K_F1 = 59, K_CTRL_RIGHT = 157, K_ALT_RIGHT = 184, K_UP = 200, K_LEFT = 203, K_RIGHT = 205, K_DOWN = 208 };
// What happened: the key's number, and these. Bits 16 to 23 are the letter (0 = none), bits 24 to 27 what was held with it.
enum { KEY_UP = 256, KEY_AGAIN = 512 };  // it came up; it is still down and repeats itself. Neither = it went down
enum { WITH_SHIFT = 1, WITH_CTRL = 2, WITH_ALT = 4, WITH_CAPS = 8 };

// ---- Understanding the bytes
u64 keys_down[4];                                          // 256 bits, one for each key: 1 = it is down
// was the last byte an e0; so many bytes don't matter; is Caps Lock on (we count it ourselves, from off)
u64 keys_e0, keys_skip, keys_caps;
enum { KEYS_ROW = 64 };
// what happened and nobody asked for yet: a ring. keys_lost: it was full, or the keyboard itself said so
u64 keys_row[64]; u64 keys_first, keys_many, keys_lost;

// keys_held: is this key held down now?
u64 keys_held(u64 k) { return keys_down[k / 64 & 3] >> (k & 63) & 1; }
// keys_letter: the letter in what a key told us.
u64 keys_letter(u64 e) { return e >> 16 & 255; }
// keys_with: which of Shift, Ctrl and Alt were held with it.
u64 keys_with(u64 e) { return e >> 24 & 15; }
// keys_any: is any key down at all?
u64 keys_any() { return (keys_down[0] | keys_down[1] | keys_down[2] | keys_down[3]) != 0; }
// keys_now_with: Shift, Ctrl, Alt, Caps Lock, as they are now. (Fn never arrives: the keyboard's own chip keeps it, and sends
// other numbers for the keys pressed with it.)
u64 keys_now_with()
{
    u64 w = 0; if (keys_held(K_SHIFT) || keys_held(K_SHIFT_RIGHT)) w = w | WITH_SHIFT;
    if (keys_held(K_CTRL) || keys_held(K_CTRL_RIGHT)) w = w | WITH_CTRL;
    if (keys_held(K_ALT) || keys_held(K_ALT_RIGHT)) w = w | WITH_ALT;
    if (keys_caps) w = w | WITH_CAPS;
    return w;
}
// keys_forget: start from nothing: no key is down, nothing happened.
void keys_forget() { for (u64 i = 0; i < 4; i++) keys_down[i] = 0; keys_e0 = 0; keys_skip = 0; keys_first = 0; keys_many = 0; }

// keys_letter_of: which letter is on this key (American keys). The rows are written as they lie on the keyboard; a space in a row
// means "no letter here". 0 = none.
u64 keys_letter_of(u64 k, u64 with)
{
    if (k == K_ESC) return 27; if (k == K_BACK) return 8; if (k == K_TAB) return 9;
    if (k == K_ENTER || k == K_ENTER + 128) return 13; if (k == K_SPACE) return ' ';
    if (k == 181) return '/';                              // the / of a number pad
    // the two sorts of quotation marks
    if (k == 40) { if (with & WITH_SHIFT) return 34; return 39; }
    if (k == 41) { if (with & WITH_SHIFT) return '~'; return 96; }
    if (k == 43) { if (with & WITH_SHIFT) return '|'; return 92; }
    if (k < 2 || k > 83) return 0;
    u8 *plain   = (u8 *)"1234567890-=  qwertyuiop[]  asdfghjkl;    zxcvbnm,./ *               789-456+1230.";
    u8 *shifted = (u8 *)"!@#$%^&*()_+  QWERTYUIOP{}  ASDFGHJKL:    ZXCVBNM<>? *               789-456+1230.";
    u64 c = plain[k - 2]; if (c == ' ') return 0;
    // Caps Lock turns only letters round
    u64 big = with & WITH_SHIFT; if (c >= 'a' && c <= 'z' && (with & WITH_CAPS)) big = !big;
    if (big) c = shifted[k - 2];
    return c;
}

// keys_happened: put it into the ring.
void keys_happened(u64 e)
{
    if (keys_many >= KEYS_ROW) { keys_lost++; return; } keys_row[(keys_first + keys_many) % KEYS_ROW] = e; keys_many++;
}
// keys_next: the oldest thing that happened and wasn't asked for yet. 0 = nothing.
u64 keys_next()
{
    if (!keys_many) return 0; u64 e = keys_row[keys_first]; keys_first = (keys_first + 1) % KEYS_ROW; keys_many--; return e;
}

// keys_understand: one byte from the controller.
void keys_understand(u64 b)
{
    if (keys_skip) { keys_skip--; return; }
    if (b == 0xe0) { keys_e0 = 1; return; }
    // the key Pause: e1 and two more, twice. It never says when it comes up, so it is left out
    if (b == 0xe1) { keys_skip = 2; keys_e0 = 0; return; }
    u64 far_ = keys_e0; keys_e0 = 0;
    // "too many keys at once, I lost some": then nobody knows what is down any more. So everything comes up
    if (b == 0 || b == 0xff) {
        keys_lost++;
        for (u64 k = 0; k < 256; k++) if (keys_held(k)) {
            keys_down[k / 64] = keys_down[k / 64] - ((u64)1 << (k & 63)); keys_happened(k | KEY_UP | keys_now_with() << 24);
        }
        return;
    }
    // answers to an order somebody gave the keyboard: no keys
    if (!far_ && (b == 0xfa || b == 0xfe || b == 0xee)) return;
    // a pretended Shift, that old keyboards put around the arrows
    u64 n = b & 127; if (far_ && (n == K_SHIFT || n == K_SHIFT_RIGHT)) return;
    u64 k = n + far_ * 128; u64 was = keys_held(k); u64 bit = (u64)1 << (k & 63); u64 e = k;
    // (it comes up, but we never saw it go down: that was before us)
    if (b & 128) { if (!was) return; keys_down[k / 64] = keys_down[k / 64] - bit; e = e | KEY_UP; }
    else {
        keys_down[k / 64] = keys_down[k / 64] | bit; if (was) e = e | KEY_AGAIN; else if (k == K_CAPS) keys_caps = !keys_caps;
    }
    u64 w = keys_now_with(); keys_happened(e | keys_letter_of(k, w) << 16 | w << 24);
}
