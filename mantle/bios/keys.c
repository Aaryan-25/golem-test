// mantle/bios/keys.c: the BIOS of a room: keys, the mouse, and the time
// (It belongs to mantle/bios/tools.c, which says what all of it is about.)

// CALL 9 AND 16: THE KEYS. Line 1 is pulled for each key; call 9 fetches its number, finds the letter, and puts both in a little
// ring at 41e to 43d. Call 16 takes them out there.
// ring_spot: where the ring keeps its two hands: where the next letter goes in, and where it comes out.
u64 ring_spot(u64 at) { if (at < 0x1e || at > 0x3c || at & 1) return 0x1e; return at; }
// ring_next: the next place in the ring of keys that wait.
u64 ring_next(u64 at) { return ring_spot(at + 2); }
// ring_put: put a key there. If the ring is full, it's lost, as on a real PC.
void ring_put(u64 v)
{
    u64 end = ring_spot(pad2(0x1c)); u64 next = ring_next(end);
    if (next == ring_spot(pad2(0x1a))) return;
    pad_put2(end, v); pad_put2(0x1c, next);
}
// hold_key: note that Shift, Ctrl or Alt goes down or up.
void hold_key(u64 bit, u64 up) { u64 f = pad1(0x17); if (up) f = f & (bit ^ 255); else f = f | bit; pad_put1(0x17, f); }
// is_abc: is it a letter?
u64 is_abc(u64 l) { return (l >= 'a' && l <= 'z') || (l >= 'A' && l <= 'Z'); }
// call_key_came: the keyboard pulled its plug: turn the number of the key into a letter, and put both into the ring.
void call_key_came()
{
    u64 fresh = get64(parts + P_FRESH); if (!fresh && !get64(parts + P_COUNT)) return;
    u64 k = get64(parts + P_LAST) & 255; if (!fresh) k = key_take(); mouse_put(M_PULLED, 0);
    // (e0: "one of the far keys", its number follows)
    put64(parts + P_FRESH, 0); if (k == 0xe0) { pad_put1(0x96, pad1(0x96) | 2); return; }
    if (k > 0xf0) return;
    u64 far_ = pad1(0x96) & 2; pad_put1(0x96, pad1(0x96) & 0xfd); u64 up = k >> 7; k = k & 127;
    if (k == 42) { if (!far_) hold_key(2, up); return; }
    if (k == 54) { if (!far_) hold_key(1, up); return; }
    if (k == 29) { hold_key(4, up); return; }
    if (k == 56) { hold_key(8, up); return; }
    if (up) return;
    if (k == 58) { pad_put1(0x17, pad1(0x17) ^ 0x40); return; }
    u64 held = pad1(0x17); u64 l = 0; u8 *t = plain_keys(); if (held & 3) t = shift_keys();
    if (far_) { l = 0xe0; if (k == 28) l = 13; if (k == 53) l = '/'; ring_put(k << 8 | l); return; }
    if (k < 58) { l = t[k]; if (l == ' ') l = 0; }
    if (held & 0x40 && is_abc(l)) l = l ^ 32;
    if (k == 1) l = 27;
    if (k == 14) l = 8;
    if (k == 15) l = 9;
    if (k == 28) l = 13;
    if (k == 57) l = ' ';
    if (k == 55) l = '*';
    if (k == 74) l = '-';
    if (k == 78) l = '+';
    if (held & 4) { if (is_abc(l)) l = l & 31; else if (k == 28) l = 10; }
    if (held & 8) l = 0;
    if (k == 87 || k == 88) k = k + 46;
    ring_put(k << 8 | l);
}
// call_keys: the BIOS's part for keys (call 16): give the next key, look for one, or say which of Shift and Ctrl are held.
u64 call_keys()                                            // 0 = no key yet: wait
{
    u64 what = ah(); u64 first = ring_spot(pad2(0x1a)); u64 none = first == ring_spot(pad2(0x1c)); u64 v = pad2(first);
    if (what == 0 || what == 1 || what == 16 || what == 17) {
        if (what < 2 && (v & 255) == 0xe0) v = v & 0xff00;
        if (none && !(what & 1)) return 0;
        if (what & 1) { flag(64, none); if (none) resting_ = 1; else low_put(B_AX, v); return 1; }  // only looking: the key stays
        pad_put2(0x1a, ring_next(first)); low_put(B_AX, v); return 1;
    }
    if (what == 2) al_put(pad1(0x17));
    if (what == 18) low_put(B_AX, pad1(0x17));
    if (what == 5) { ring_put(low(B_CX)); al_put(0); }
    return 1;
}

// CALL 74: the mouse pulled line 12. If a program left a place to be called at, go there: the message lies on the stack, as four
// numbers, and under it the way back: to a little piece at f010, which tidies up.
// call_mouse_came: carry the mouse's message to the program that waits for it.
u64 call_mouse_came()                                      // 1 = on the way to that place
{
    u64 to = mouse_(M_HANDLER); u64 n = mouse_(M_COUNT); if (n < 3 || !to) { while (n) { mouse_take(); n--; } return 0; }
    u64 b = mouse_take(); u64 x = mouse_take(); u64 y = mouse_take(); u64 sp = noted(R_RSP);
    u64 v[6]; v[0] = b; v[1] = x; v[2] = y; v[3] = 0; v[4] = 0xf000; v[5] = 0xf010;
    for (u64 i = 0; i < 6; i++) { sp = (sp - 2) & 0xffff; poke2(part_at(SEG_SS) + sp, v[i]); }
    note_(R_RSP, sp); part_real(SEG_CS, to >> 16); note_(R_RIP, to & 0xffff); return 1;
}

// CALL 1A: THE CLOCK. It counts 18.2 beats a second since midnight (call 8 adds one each time), and knows the date.
enum { DAY_BEATS = 1573040 };
// beats_today: how many beats since midnight.
u64 beats_today() { return pad2(0x6c) | pad2(0x6e) << 16; }
// beats_today_put: the clock's beats since midnight.
void beats_today_put(u64 n) { pad_put2(0x6c, n); pad_put2(0x6e, n >> 16); }
// call_beat: 18 times a second: one beat more. At midnight it begins again.
void call_beat() { u64 n = beats_today() + 1; if (n >= DAY_BEATS) { n = 0; pad_put1(0x70, 1); } beats_today_put(n); }
// call_parts: b1 in ah: the list of parts (mantle/chips/pci.c), asked for through the BIOS. ReactOS's and Windows' own starters
// look here whether there is such a list at all, and leave a note for the system. Without it, the system never looks for the
// newer parts. (bx: which part: bus, place and piece; di: which byte of its page)
u64 pci_in(u64 port, u64 bytes); void pci_out(u64 port, u64 value, u64 bytes);      // further down: mantle/chips/pci.c
void call_parts()
{
    // 81 = no such call
    u64 what = al(); u64 at = low(B_DI); u64 was = pci_in(0xcf8, 4); u64 bx = low(B_BX); u64 good_ = 0; u64 why = 0x81;
    // yes: ports cf8 and cfc, version 2.1, only bus 0; and "PCI "
    if (what == 1) {
        low_put(B_AX, 1); low_put(B_BX, 0x210); low_put(B_CX, 0); put64(boxes + B_DX, 0x20494350);
        went_wrong(0);
        return;
    }
    if (what == 2 || what == 3) {
        // look for a part: by who made it (dx) and which one it is (cx), or by its kind (cx, three bytes). si: skip so many
        u64 skip = low(B_SI); why = 0x86; u64 want = low(B_CX) << 16 | low(B_DX); if (what == 3) want = box32(B_CX) & 0xffffff;
        for (u64 i = 0; i < 256 && !good_; i++) {
            pci_out(0xcf8, 0x80000000 | i << 8, 4); u64 who = pci_in(0xcfc, 4); if (who == 0xffffffff) continue;
            if (what == 3) { pci_out(0xcf8, 0x80000008 | i << 8, 4); who = pci_in(0xcfc, 4) >> 8; }
            if (who == want) { if (skip) skip--; else { low_put(B_BX, i); good_ = 1; } }
        }
    }
    if (what >= 8 && what <= 13) {                         // 8, 9, 10: read one, two, four bytes; 11, 12, 13: write them
        u64 n = 1; if (what == 9 || what == 12) n = 2; if (what == 10 || what == 13) n = 4;
        why = 0x87; if (at < 256 && !(at & (n - 1))) {
            pci_out(0xcf8, 0x80000000 | bx << 8 | (at & 0xfc), 4); u64 port = 0xcfc + (at & 3); good_ = 1;
            if (what > 10) pci_out(port, box32(B_CX), n);
            else {
                u64 v = pci_in(port, n);
                if (n == 1) low_put(B_CX, (low(B_CX) & 0xff00) | (v & 255));
                if (n == 2) low_put(B_CX, v);
                if (n == 4) put64(boxes + B_CX, v & 0xffffffff);
            }
        }
    }
    pci_out(0xcf8, was, 4); if (good_) why = 0; ah_put(why); went_wrong(!good_);
}
// from_two: two digits in one byte, as a number.
u64 from_two(u64 v) { return (v >> 4) * 10 + (v & 15); }
// call_clock: call 0x1a: time and date.
void call_clock()
{
    u64 what = ah(); if (what == 0xb1) { call_parts(); return; } went_wrong(0);
    if (what == 0) {
        u64 n = beats_today(); low_put(B_CX, n >> 16); low_put(B_DX, n); al_put(pad1(0x70));
        pad_put1(0x70, 0);
        return;
    }
    if (what == 1) { beats_today_put(low(B_CX) << 16 | low(B_DX)); return; }
    if (what == 2) { low_put(B_CX, clock_says(4) << 8 | clock_says(2)); low_put(B_DX, clock_says(0) << 8); return; }
    if (what == 4) {
        low_put(B_CX, clock_says(50) << 8 | clock_says(9));
        low_put(B_DX, clock_says(8) << 8 | clock_says(7));
        return;
    }
    went_wrong(1);
}
