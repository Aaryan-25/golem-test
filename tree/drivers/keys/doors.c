// drivers/keys/doors.c: the two doors of the keyboard's chip, and taking it and giving it back
// (It belongs to drivers/keys/bytes.c, which says what all of it is about.)

// ---- The two doors
// the orders "read a door" and "write to a door" (from drivers/tongue/hardware.c), in our own memory that may be run
u64 keys_doors;
// keys_in: read one of the two doors.   keys_order: write to one.
u64 keys_in(u64 port) { firmware_function go = (firmware_function)keys_doors; return go(port, 0, 0, 0, 0, 0, 0, 0, 0, 0) & 255; }
// keys_order: tell the keyboard's chip something.
void keys_order(u64 n) { firmware_function go = (firmware_function)(keys_doors + 16); go(KEYS_STATE, n, 0, 0, 0, 0, 0, 0, 0, 0); }
// keys_doors_open: two tiny programs that read and write the PC's doors: our C can't say that.
u64 keys_doors_open()
{
    if (keys_doors) return 1;
    if (ask(boot, 64, 1, 32, (u64)&keys_doors, 0, 0, 0)) { keys_doors = 0; return 0; }
    copy((u8 *)keys_doors, o_doors, 16); copy((u8 *)keys_doors + 16, o_doors + 48, 16); return 1;
}
u64 keys_ours;                                             // 1 = our driver has the keyboard all the time (keys on, further down)
// keys_doors_close: give the memory of the doors back, unless our driver has the keyboard for good.
void keys_doors_close() { if (keys_ours) return; give((u8 *)keys_doors); keys_doors = 0; }
// keys_raise: raise our importance, and say what it was.   keys_lower: back to that.   keys_moment: wait so many millionths of a
// second.
u64 keys_raise(u64 to) { return ask(boot, 24, to, 0, 0, 0, 0, 0); }
// keys_lower: let the others interrupt again.
void keys_lower(u64 to) { ask(boot, 32, to, 0, 0, 0, 0, 0); }
// keys_moment: wait so many millionths of a second.
void keys_moment(u64 millionths) { ask(boot, 248, millionths, 0, 0, 0, 0, 0); }

// counted: bytes from the keyboard, bytes from a mouse, and how often in a row the controller wouldn't get empty
u64 keys_bytes, keys_mouse, keys_full;
// keys_empty: take everything that lies in the controller. At most 32 at once, so a broken one can't keep us here.
void keys_empty()
{
    for (u64 i = 0; i < 32; i++) {
        u64 s = keys_in(KEYS_STATE); if (s == 255 || !(s & 1)) { keys_full = 0; return; }
        u64 b = keys_in(KEYS_BYTE); if (s & 32) keys_mouse++; else { keys_bytes++; keys_understand(b); }
    }
    keys_full++;
}

u8 *keys_why;                                              // if something didn't work: what
u64 keys_was;                                              // what our importance was before
// keys_settings: ask the controller for its settings byte. An ordinary key can come in between, so it's asked until it says the
// same twice. 256 = it doesn't say.
u64 keys_settings()
{
    u64 last_ = 256;
    for (u64 i = 0; i < 12; i++) {
        u64 was = keys_raise(31); u64 n = 256; u64 s = keys_in(KEYS_STATE);
        if (!(s & 3)) {                                    // it's empty, and listens
            keys_order(0x20);
            // (Up to 10 thousandths of a second: an answer that comes when we've gone would be a key for the firmware. A byte
            // with bit 5 is from the touchpad, and not the answer.)
            for (u64 t = 0; t < 500; t++) {
                keys_moment(20); s = keys_in(KEYS_STATE);
                if (s & 1) {
                    u64 b = keys_in(KEYS_BYTE);
                    if (!(s & 32)) {
                        n = b; break;
                    }
                }
            }
        }
        keys_lower(was); if (n < 256 && n == last_) return n;
        last_ = n; pause(20);                              // (if a key lay in it: the firmware fetches it now)
    }
    return 256;
}

// ---- Taking the keyboard, and giving it back
u64 keys_before;                                           // the settings, as they were when we came
// keys_take: from now on the keys are ours. 0 = it can't be done, and keys_why says why.
u64 keys_take()
{
    keys_why = (u8 *)"there isn't enough memory"; if (!keys_doors_open()) return 0;
    keys_why = (u8 *)"this PC has no such controller"; if (keys_in(KEYS_STATE) == 255) { keys_doors_close(); return 0; }
    keys_before = keys_settings(); keys_why = (u8 *)"the controller doesn't tell its settings, so Golem leaves it alone";
    if (keys_before > 255) { keys_doors_close(); return 0; }
    keys_why = (u8 *)"the controller passes on another sort of numbers (not translated), which Golem can't read yet";
    if (!(keys_before & 64)) { keys_doors_close(); return 0; }
    keys_why = (u8 *)"the keyboard is switched off in the controller, and Golem doesn't switch it";
    if (keys_before & 16) { keys_doors_close(); return 0; }
    keys_forget(); keys_caps = 0; keys_lost = 0; keys_bytes = 0; keys_mouse = 0; keys_full = 0; keys_why = (u8 *)""; return 1;
}
// keys_look: watch the doors for so many thousandths of a second. In pieces of 2, with a short breath for the firmware between
// them. 0 = the controller has gone mad: stop.
u64 keys_look(u64 thousandths)
{
    for (u64 t = 0; t < thousandths; t = t + 2) {
        u64 was = keys_raise(31); for (u64 i = 0; i < 20; i++) { keys_empty(); if (keys_full) break; keys_moment(100); }
        keys_empty(); keys_lower(was);                     // (emptied right before the firmware may look again)
        if (keys_full > 20) { keys_why = (u8 *)"the controller gives bytes without end"; return 0; }
    }
    return 1;
}
// keys_hold, keys_free: around everything that takes a while, like painting: the firmware's own look at the keys has to wait so
// long. Keep it under a fifth of a second, and no files in between. What came meanwhile is fetched at the end, before the
// firmware may look. (A byte that comes just while the firmware looks can still get lost. If it was "came up", the key seems to
// be down until it's pressed again.)
void keys_hold() { keys_was = keys_raise(16); }
// keys_free: take what lies in the chip while nobody can interrupt.
void keys_free() { keys_raise(31); keys_empty(); keys_lower(keys_was); }
// keys_give: give it back. Keys that are still down get up to 3 seconds to come up, so the firmware doesn't see half of it. Then
// what the firmware caught by the way is thrown away:
// the answer is how many keys that were. (0 is what we want: nobody took anything from us.)
u64 keys_give()
{
    for (u64 t = 0; t < 300 && keys_any(); t++) if (!keys_look(10)) break;
    keys_look(20); pause(120); u64 n = 0; while (n < 64) { u8 k[8]; if (ask(keys, 8, keys, (u64)k, 0, 0, 0, 0)) break; n++; }
    keys_forget(); keys_doors_close(); return n;
}
