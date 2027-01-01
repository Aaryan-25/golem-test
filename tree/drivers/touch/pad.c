// drivers/touch/pad.c: the touchpad: finding it, waking it, and reading it
// (It goes on in drivers/touch/touch.c.)
//
// The touchpad
//
// THE WAY TO IT: in newer laptops the touchpad hangs on a "small line": two wires, over which one byte after the other goes (it's
// called I2C). A chip on the board drives the line: we give it bytes to send, and it says what came back. On the line sit up to
// 100 little parts, each with an address of its own.
//   Which chip, and which address? Both stand in the firmware's tables (drivers/tongue/things.c).
//
// ITS LANGUAGE is the same for all of them (the standard is called "HID over I2C"). At a place that also stands in the tables
// lies a card of 30 bytes: who it is, and where its other places are. Then there's a longer text that says what its messages look
// like: which bits are the buttons, which ones say how far the finger moved. So we never have to know the touchpad itself: it
// explains itself.
//
// After it's switched on a touchpad plays a mouse: each message says "so far to the right, so far down, this button". That's what
// we use. (It can also tell where every finger is. That's for later.)
//
// Reading its messages is in drivers/touch/finger.c, because Lantern and Spider do that too.
//
//   touch on, touch off   other programs may use it (that is how it is by itself), or not
//   touch         find it, and show what it says about itself      touch try     a pointer that follows your finger, until you press a key

// line_wake: switch the chip on, and set how fast the line goes: at most 400 thousand steps a second. The numbers are ticks of
// its own clock (133 million a second in this kind): how long the wire stays up, how long down.
u64 line_wake()
{
    ask(line_chip, 120, line_chip, 2, 0x200, 0, 0, 0);     // its places may be used
    // Is it asleep? On its card is a chain of extra cards; the one with number 1 is about power. The lowest two bits there: 0 =
    // fully awake.
    u64 at = chip_card(line_chip, 0x34) & 0xfc;
    for (u64 i = 0; at && i < 16; i++) {
        u64 c = chip_card(line_chip, at);
        if ((c & 255) == 1) {
            u64 s = chip_card(line_chip, at + 4);
            if (s & 3) { u8 b[8]; put64((u64)b, s & 0xfffc); ask(line_chip, 56, line_chip, 1, at + 4, 1, (u64)b, 0); pause(20); }
        }
        at = c >> 8 & 0xfc;
    }
    l_put(I_RESET, 0); l_put(I_RESET, 7); pause(1);
    if (l_get(I_KIND) != 0x44570140) {
        touch_why = (u8 *)"the chip of the small line isn't of the kind that Golem knows"; return 0;
    }
    l_put(I_ON, 0); if (!l_wait(I_IS_ON, 1, 0)) { touch_why = (u8 *)"the small line doesn't stop"; return 0; }
    // 65: we lead, 400 thousand, beginning anew is allowed, and we're never the one who is led
    l_put(I_HOW, 0x65); l_put(I_UP, 130); l_put(I_DOWN, 250); l_put(I_HOLD, 6); l_put(I_CALLS, 0); l_put(I_TO, line_to);
    l_put(I_ON, 1); if (!l_wait(I_IS_ON, 1, 1)) { touch_why = (u8 *)"the small line doesn't start"; return 0; }
    return 1;
}
// line_sleep: switch the touchpad's line off.
void line_sleep() { if (line_chip) { l_put(I_ON, 0); l_wait(I_IS_ON, 1, 0); } }

// ---- Finding it in the tables
// the question "where is your card?" has this long number
u8 touch_question[16] = { 0xf7, 0xf6, 0xdf, 0x3c, 0x67, 0x42, 0x55, 0x45, 0xad, 0x05, 0xb3, 0x0a, 0x3d, 0x89, 0x38, 0xde };
u64 touch_place;                                           // where its card is
u8 touch_name[100];
// touch_wires: in a list of what a part uses, look for the entry "small line" (8e, sort 1). It says the address, and the name of
// the chip that drives the line. 1 = found.
u64 touch_wires(u64 x)
{
    x = plain_(x); if (sort_(x) != T_BYTES) return 0;
    u64 b = get64(x + 8); u64 n = get64(x + 16); u64 i = 0; u8 *p = (u8 *)b;
    while (i + 2 < n && p[i] != 0x79) {
        if (!(p[i] & 128)) { i = i + 1 + (p[i] & 7); continue; }
        u64 l = get16(b + i + 1) + 3; if (i + l > n) return 0;
        if (p[i] == 0x8e && p[i + 5] == 1 && l > 20) {
            line_to = get16(b + i + 16); u64 k = t_from_path((u8 *)b + i + 12 + get16(b + i + 10)); if (!k) return 0;
            u64 where_ = number_of(t_ask(k, (u8 *)"_ADR", 0, 0)); if (t_wrong[0]) return 0;
            u64 all = chips_ask(); line_chip = 0;          // the chip that sits at this place on the board
            for (u64 c = 0; c < chips_many; c++) {
                u64 o = chip_open(all, c); u8 w[32]; fill(w, 0, 32); u64 at = (u64)w;
                if (o && ask(o, 112, o, at, at + 8, at + 16, at + 24, 0) == 0 && !get64(at + 8) && get64(at + 16) == where_ >> 16
                    && get64(at + 24) == (where_ & 0xffff)) line_chip = o;
            }
            give((u8 *)all); return line_chip != 0;
        }
        i = i + l;
    }
    return 0;
}
// touch_find: look for the touchpad in the firmware's tables. 1 = found, and the tables are closed again.
u64 touch_find()
{
    line_chip = 0; touch_name[0] = 0;
    if (!tongue_start()) { touch_why = (u8 *)"this PC's firmware has no tables that Golem can read"; return 0; }
    t_dry = 1; u64 n = t_find_kind(t_root, 0x500cd041, (u8 *)"PNP0C50");
    touch_why = (u8 *)"the tables know of no touchpad on a small line";
    while (n) {
        if (t_there(n)) {
            u64 k = name_real(t_name_is(n, (u8 *)"_DSM")); touch_place = 1;
            if (k && get64(k + N_KIND) == K_PROGRAM) {
                u64 given[8]; for (u64 i = 0; i < 8; i++) given[i] = number_(1);
                given[0] = thing(T_BYTES, (u64)touch_question, 16); given[3] = thing(T_LIST, t_take(8), 0);
                u64 x = t_run(k, (u64)given); if (!t_wrong[0] && x) touch_place = number_of(x); t_wrong[0] = 0;
            }
            u64 ok = touch_wires(t_ask(n, (u8 *)"_CRS", 0, 0)); t_wrong[0] = 0;
            // Some laptops only tell a Windows about it. Then the list still lies there under another name: look through all
            // names below this one.
            u64 b = get64(n + N_FIRST);
            while (b && !ok) {
                if (get64(b + N_KIND) == K_NAME) ok = touch_wires(get64(b + N_A)); t_wrong[0] = 0; b = get64(b + N_NEXT);
            }
            if (ok) { t_path(touch_name, n); break; }
            touch_why = (u8 *)"it's in the tables, but not on which line it hangs";
        }
        n = t_find_kind(n, 0x500cd041, (u8 *)"PNP0C50");
    }
    t_dry = 0; tongue_end(); return line_chip != 0;
}

// ---- What it says about itself
// the card. After 2 bytes each: 4 how long the text is, 6 where it is, 8 where its messages come, 10 how long they can be, 16
// where orders go, 20 and 22 who it is
u8 touch_card[32];
u8 *touch_text; u64 touch_text_long;
// card_: one number (two bytes) of the card with which the touchpad describes itself.
u64 card_(u64 at) { return get16((u64)touch_card + at); }
// touch_read: read from the touchpad, from this place on.
u64 touch_read(u64 place_, u8 *to, u64 n) { u8 w[2]; put16((u64)w, place_); return line_talk(w, 2, to, n); }
// touch_order: an order to the touchpad.
u64 touch_order(u64 n) { u8 w[4]; put16((u64)w, card_(16)); put16((u64)w + 2, n); return line_talk(w, 4, 0, 0); }

// touch_understand: walk through the text. It's a row of little notes: "the next things are so many bits", "so many of them",
// "they mean this", and then "here they are".
u64 touch_understand(u8 *t, u64 n)
{
    u64 page = 0; u64 bits = 0; u64 many = 0; u64 number_now = 0; u64 at = 0; u64 use[16]; u64 uses = 0; u64 use_from = 0;
    u64 mouse = 0; u64 deep = 0; u64 got_x = 0; u64 got_y = 0; u64 got_b = 0; m_number = 0;
    u64 i = 0; while (i < n) {
        u64 c = t[i]; u64 s = c & 3; if (s == 3) s = 4;
        u64 v = 0; for (u64 k = 0; k < s && i + 1 + k < n; k++) v = v | (u64)t[i + 1 + k] << (k * 8);
        i = i + 1 + s; c = c & 0xfc;
        if (c == 0x04) page = v;                           // from which book the meanings are: 1 = pointers, 9 = buttons
        else if (c == 0x74) bits = v;
        else if (c == 0x94) many = v;
        else if (c == 0x84) { number_now = v; at = 8; }    // a new kind of message. Its number is its first byte
        else if (c == 0x08) { if (s < 4) v = v | page << 16; if (uses < 16) { use[uses] = v; uses++; } }
        else if (c == 0x18) { use_from = v; if (s < 4) use_from = v | page << 16; }
        // a group begins. 1 0002 = "this is a mouse"
        else if (c == 0xa0) { if (!deep) mouse = uses && use[0] == 0x10002; deep++; uses = 0; use_from = 0; }
        else if (c == 0xc0) { if (deep) deep = deep - 1; if (got_x && got_y) return 1; }
        else if (c == 0x80) {                              // here they are
            if (mouse && !(v & 1)) for (u64 k = 0; k < many; k++) {
                u64 u = 0; if (use_from) u = use_from + k; else if (uses) { u64 q = k; if (q >= uses) q = uses - 1; u = use[q]; }
                if (u == 0x10030 && v & 4) { m_x = at + k * bits; m_x_bits = bits; got_x = 1; m_number = number_now; }
                if (u == 0x10031 && v & 4) { m_y = at + k * bits; m_y_bits = bits; got_y = 1; }
                if (u == 0x90001 && !got_b) { m_button = at + k * bits; got_b = 1; }
            }
            at = at + bits * many; uses = 0; use_from = 0;
        }
        // things that go the other way, to the touchpad
        else if (c == 0x90 || c == 0xb0) { uses = 0; use_from = 0; }
    }
    return got_x && got_y;
}
// touch_wake: find it, read its card and its text, and switch it on. 1 = messages can come.
u64 touch_ready;                                           // 1 = it plays a mouse, and we know how to read that
u64 touch_wake()
{
    touch_ready = 0; if (!touch_find() || !line_wake()) return 0;
    if (!touch_read(touch_place, touch_card, 30)) return 0;
    if (card_(0) != 30 || card_(4) > 4096 || card_(4) < 10) { touch_why = (u8 *)"what lies at its place isn't a card"; return 0; }
    if (!touch_order(0x0800)) return 0;                    // 8 = power, 0 = on
    // 1 = begin from the start. It says when it's done with an empty message
    pause(20); if (!touch_order(0x0100)) return 0;
    u8 two[2]; for (u64 i = 0; i < 20; i++) { pause(10); if (touch_read(card_(8), two, 2) && !get16((u64)two)) break; }
    touch_text_long = card_(4); touch_text = take(touch_text_long + 8);
    if (!touch_text || !touch_read(card_(6), touch_text, touch_text_long)) return 0;
    m_long = card_(10); touch_ready = touch_understand(touch_text, touch_text_long);
    // (a message has 80 bytes at most: an odd text may not lead us out of it)
    if (m_x_bits - 1 > 31 || m_y_bits - 1 > 31 || m_x > 592 || m_y > 592 || m_button > 615) touch_ready = 0;
    return 1;
}
// touch_sleep: let it rest, and give its memory back.
void touch_sleep() { line_sleep(); give(touch_text); touch_text = 0; }
