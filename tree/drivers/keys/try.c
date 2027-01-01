// drivers/keys/try.c: the command keys, and keys try
// (It belongs to drivers/keys/bytes.c, which says what all of it is about.)

// ---- The command keys
// keys_name: what is written on the key, behind the text "to".
void keys_name(u8 *to, u64 k)
{
    u8 *n = (u8 *)"";
    if (k == K_ESC) n = (u8 *)"Esc";
    else if (k == K_BACK) n = (u8 *)"Backspace";
    else if (k == K_TAB) n = (u8 *)"Tab";
    else if (k == K_ENTER || k == 156) n = (u8 *)"Enter";
    else if (k == K_SPACE) n = (u8 *)"Space";
    else if (k == K_CTRL) n = (u8 *)"Ctrl";
    else if (k == K_CTRL_RIGHT) n = (u8 *)"right-Ctrl";
    else if (k == K_SHIFT) n = (u8 *)"Shift";
    else if (k == K_SHIFT_RIGHT) n = (u8 *)"right-Shift";
    else if (k == K_ALT) n = (u8 *)"Alt";
    else if (k == K_ALT_RIGHT) n = (u8 *)"right-Alt";
    else if (k == K_CAPS) n = (u8 *)"CapsLock";
    else if (k == 69) n = (u8 *)"NumLock";
    else if (k == 70) n = (u8 *)"ScrollLock";
    else if (k == K_UP) n = (u8 *)"up";
    else if (k == K_DOWN) n = (u8 *)"down";
    else if (k == K_LEFT) n = (u8 *)"left";
    else if (k == K_RIGHT) n = (u8 *)"right";
    else if (k == 199) n = (u8 *)"Home";
    else if (k == 207) n = (u8 *)"End";
    else if (k == 201) n = (u8 *)"page-up";
    else if (k == 209) n = (u8 *)"page-down";
    else if (k == 210) n = (u8 *)"Insert";
    else if (k == 211) n = (u8 *)"Delete";
    else if (k == 219 || k == 220) n = (u8 *)"Windows"; else if (k == 221) n = (u8 *)"Menu"; else if (k == 183) n = (u8 *)"Print";
    if (*n) { add(to, n); return; }
    u64 f = 0; if (k >= K_F1 && k <= 68) f = k - 58; if (k == 87 || k == 88) f = k - 76;
    if (f) { add(to, (u8 *)"F"); add_number(to, f, 0); return; }
    u64 c = keys_letter_of(k, WITH_CAPS); if (c) { u8 t[2]; t[0] = (u8)c; t[1] = 0; add(to, t); return; }
    add(to, (u8 *)"key-"); add_number(to, k, 0);           // no name for it: its number
}
// keys_line: one line of the picture, with spaces behind it so nothing old is left there.
void keys_line(u64 y, u8 *t)
{
    u8 b[128]; u64 w = columns - 1; if (w > 120) w = 120; u64 n = length(t); if (n > w) n = w;
    fill(b, ' ', w); copy(b, t, n); b[w] = 0; cursor(0, y); show(b);
}

// keys_note: the file that says "trying".
u8 *keys_note() { return (u8 *)"golem\\keys-trying"; }
// keys_begin: the note on the pendrive, and the PC's alarm clock: if this freezes, the PC restarts by itself, sees the note, and
// leaves it alone.
// (In a task the alarm clock runs already, and belongs to the task.)
u64 keys_begin()
{
    if (exists(keys_note())) {
        show_line((u8 *)"keys: the PC stopped in the middle of it last time, so it isn't tried again. To try again anyway: keys again");
        return 0;
    }
    make_folder((u8 *)"golem");
    if (!write_file(keys_note(), (u8 *)"trying\n", 7)) {
        show_line((u8 *)"keys: the pendrive can't be written to, so it isn't tried"); return 0;
    }
    if (!record && !quiet) alarm_clock(90);
    return 1;
}
// keys_end: it went well: take the alarm clock and the note away.
void keys_end() { if (!record && !quiet) alarm_clock(0); delete(keys_note()); }

// keys_state: how it is. Only a look.
void keys_state()
{
    if (keys_ours) {
        show((u8 *)"  Golem's own driver has the built-in keyboard, "); show_number(keys_bytes);
        show_line((u8 *)" bytes so far. Give it back: keys off");
        return;
    }
    if (!keys_begin()) return;
    if (!record) pause(500);  // (the Enter you just typed comes up: the firmware should see that, not we)
    if (!keys_doors_open()) { keys_end(); show_line((u8 *)"keys: there isn't enough memory"); return; }
    u64 s = keys_in(KEYS_STATE); u64 c = 256; if (s != 255) c = keys_settings();
    // (door 21: which parts may ring the processor, the old way)
    u64 calls = keys_in(0x21); keys_doors_close(); keys_end();
    if (s == 255) {
        show_line((u8 *)"keys: nobody answers at the door 64. This PC has no such controller, so the keyboard must be reached in another way.");
        return;
    }
    show((u8 *)"  The keyboard's controller is there. State "); show_hex(s, 2); show((u8 *)", settings ");
    if (c > 255) { show_line((u8 *)"unknown: it doesn't tell them, so keys try won't work"); return; }
    show_hex(c, 2); show((u8 *)"\n  keyboard "); if (c & 16) show((u8 *)"switched off"); else show((u8 *)"on");
    show((u8 *)", mouse part "); if (c & 32) show((u8 *)"off"); else show((u8 *)"on");
    show((u8 *)", numbers ");
    if (c & 64) show((u8 *)"translated (set 1, as Golem needs it)");
    else show((u8 *)"not translated (Golem can't read those yet)");
    show((u8 *)"\n  it rings the processor for a key: "); if (c & 1) show((u8 *)"yes"); else show((u8 *)"no");
    if (calls & 2) show_line((u8 *)" (nobody listens the old way)"); else show_line((u8 *)" (and the old way is open)");
    show_line((u8 *)"  The firmware works the keyboard. To see our own driver: keys try");
}

// keys_try: show live what is down. It ends when Esc was pressed and has come up again, or after 30 seconds.
void keys_try()
{
    if (record) { show_line((u8 *)"keys try: that needs your fingers, not a task"); return; }
    if (keys_ours) { show_line((u8 *)"keys: our driver has the keyboard already. To see it live, first: keys off"); return; }
    if (page_text) page_drop();
    if (!orders_start()) { show_line((u8 *)"keys: there isn't enough memory"); return; }
    if (!keys_begin()) return;
    // the Enter you just typed comes up: the firmware should still see that
    pause(500);
    if (!keys_take()) { keys_end(); show((u8 *)"keys: "); show_line(keys_why); return; }
    show_line((u8 *)"Golem's own driver has the keyboard now. Press keys, also several at once. Esc, or 30 seconds: enough.\n\n");
    u64 y = cursor_row(); if (y >= 3) y = y - 3;
    u64 s = ticks(); pause(50); u64 each = (ticks() - s) / 50 + 1; s = ticks(); u64 went = 0; u64 came = 0; u64 most = 0;
    u64 over = 0; u64 fresh = 1; u8 t[400]; u8 last_[100]; last_[0] = 0; u64 breath = 0; keys_hold();
    while (!over) {
        if (!keys_look(10)) break;
        // the clock, the USB sockets and the PC's alarm clock get their turn
        breath++; if (breath >= 20) { breath = 0; keys_free(); keys_hold(); }
        if ((ticks() - s) / each > 30000) over = 2;
        u64 e; while ((e = keys_next())) {
            if (e & KEY_AGAIN) continue;                   // (it only repeats itself)
            // What the last key was, in words.
            fresh = 1; last_[0] = 0; keys_name(last_, e & 255);
            if (e & KEY_UP) { came++; add(last_, (u8 *)" came up"); if ((e & 255) == K_ESC) over = 1; }
            else {
                went++; add(last_, (u8 *)" went down"); u64 c = keys_letter(e); u64 w = keys_with(e);
                if (c > 32) { u8 l[2]; l[0] = (u8)c; l[1] = 0; add(last_, (u8 *)", it types  "); add(last_, l); }
                if (w & WITH_CTRL) add(last_, (u8 *)"  with Ctrl"); if (w & WITH_ALT) add(last_, (u8 *)"  with Alt");
                if (w & WITH_SHIFT) add(last_, (u8 *)"  with Shift"); if (w & WITH_CAPS) add(last_, (u8 *)"  CapsLock");
            }
        }
        if (!fresh) continue;
        // What is held down now, and draw both lines.
        fresh = 0; t[0] = 0; add(t, (u8 *)"  down now:"); u64 n = 0;
        for (u64 k = 0; k < 256; k++) if (keys_held(k)) { n++; if (n <= 16) { add(t, (u8 *)"  "); keys_name(t, k); } }
        if (n > most) most = n;
        keys_line(y, t); t[0] = 0; add(t, (u8 *)"  last:      "); add(t, last_); keys_line(y + 1, t); cursor(0, y + 2);
    }
    // Give the keyboard back to the firmware, and look whether its settings are as they were.
    keys_free();
    u64 caught = keys_give(); u8 *why = keys_why;
    u64 after = 256; if (keys_doors_open()) { after = keys_settings(); keys_doors_close(); }
    // Say what was counted.
    keys_end(); cursor(0, y + 2);
    if (*why) { show((u8 *)"keys: "); show_line(why); }
    show_number(went); show((u8 *)" keys went down, "); show_number(came); show((u8 *)" came up, at most "); show_number(most);
    show((u8 *)" at once. "); show_number(keys_bytes); show((u8 *)" bytes; the firmware caught "); show_number(caught);
    show_line((u8 *)" keys.");
    if (keys_lost) { show_number(keys_lost); show_line((u8 *)" times something got lost: too much at once."); }
    if (keys_mouse) { show_number(keys_mouse); show_line((u8 *)" bytes were from a mouse, and not used."); }
    if (!went) show_line((u8 *)"Nothing came through this controller. The built-in keyboard may be joined in another way, or a USB keyboard was used.");
    show((u8 *)"The firmware has the keyboard back. Settings before "); show_hex(keys_before, 2); show((u8 *)", now ");
    if (after > 255) show_line((u8 *)"unknown");
    else {
        show_hex(after, 2);
        if (after == keys_before) show_line((u8 *)": the same."); else show_line((u8 *)": NOT the same! Please restart.");
    }
}
