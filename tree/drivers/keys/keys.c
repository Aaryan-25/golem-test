// drivers/keys/keys.c: keys on: our driver reads the keyboard for everybody
// (It belongs to drivers/keys/bytes.c, which says what all of it is about.)

// ---- THE KEYBOARD FOR EVERYBODY: keys on
//
// "keys try" worked on the Dell (his words, 24 Dec, 13:58). This part is new, and NOT TRIED YET.
//
// NOBODY HAS TO CHANGE: Lantern, Needle, Eye and the rooms all ask the firmware's list for the next key ("keys", place 8). We put
// our own place there. So a question for a key comes to Golem first (golem/start.c, efi_main), and gets a key from our driver. If
// we have none, we ask the firmware's old place, so a USB keyboard goes on working.
//
// NOBODY TAKES A BYTE AWAY: two who read the same door would tear keys apart. So the firmware's own driver for this one keyboard
// is told to let go (an official order), and we look if it really did. If not, nothing is changed.
//
// YOU MUST NEVER BE LOCKED OUT: a restart always gives the keyboard back to the firmware, and so does pulling the plug. With
// "keys keep" a note lies on the pendrive from the start until the first key comes through our driver. If the next start still
// finds it, our driver isn't started again.
//
// What it can't do: the little light of Caps Lock doesn't change (for that we'd have to write to the keyboard), and it takes Caps
// Lock to be off when it begins.

u8 name_typing[16] = { 0xc1, 0x77, 0x74, 0x38, 0xc7, 0x69, 0xd2, 0x11, 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b };
// how the firmware's notes call a built-in keyboard (PNP0303); where "the next key" is in its list
enum { KEYS_CARD = 0x030341d0, KEYS_PLACE = 8 };
u64 keys_list, keys_old, keys_part;  // the firmware's list, what stood there before, and its name for the keyboard
u64 keys_first_one;                                        // 1 = the note is still there: no key came yet
// keys_kept: the note that says: you want our own keyboard driver at every start.
u8 *keys_kept() { return (u8 *)"golem\\keys-ours"; }

// keys_special: the firmware's number for a key without a letter. 0 = it has none.
u64 keys_special(u64 k)
{
    if (k == K_ESC) return 23;
    if (k == K_UP) return 1;
    if (k == K_DOWN) return 2;
    if (k == K_RIGHT) return 3;
    if (k == K_LEFT) return 4;
    if (k == 199) return 5;
    if (k == 207) return 6;
    if (k == 210) return 7;
    if (k == 211) return 8;
    if (k == 201) return 9;
    if (k == 209) return 10;
    if (k >= K_F1 && k <= 68) return k - K_F1 + 11; if (k == 87 || k == 88) return k - 87 + 21; return 0;
}
// loud_key: the keys for silent (160), quieter (174) and louder (176). They only come through our own driver: the firmware keeps
// them to itself. Silent remembers how loud it was, for the next press.
u64 loud_before;
void loud_key(u64 k)
{
    delete(sound_off_note()); u64 l = sound_loud();        // (these keys bring the sound back, if SETTINGS had it off)
    if (k == 174) {
        if (l > 10) l = l - 10; else l = 0;
    }
    if (k == 176) {
        l = l + 10;
        if (l > 100) l = 100;
    }
    if (k == 160) { if (l) { loud_before = l; l = 0; } else { l = loud_before; if (!l) l = 30; } }
    u8 t[24]; t[0] = 0; add_number(t, l, 0); write_file(loud_note(), t, length(t));
}
// keys_stroke: somebody asks for the next key. It's written to "to" as the firmware does it: two bytes for a special key, two for
// a letter. 0 = there is one.
u64 keys_stroke(u64 to)
{
    keys_empty(); u64 e;
    while ((e = keys_next())) {
        if (e & KEY_UP) continue;
        if ((e & 255) == 160 || (e & 255) == 174 || (e & 255) == 176) { loud_key(e & 255); continue; }
        u64 special = keys_special(e & 255); u64 c = keys_letter(e); if (special) c = 0; if (!special && !c) continue;
        if ((keys_with(e) & WITH_CTRL) && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) c = c & 31;
        put16(to, special); put16(to + 2, c); if (keys_first_one) { keys_first_one = 0; delete(keys_note()); } return 0;
    }
    firmware_function go = (firmware_function)keys_old; return go(keys_list, to, 0, 0, 0, 0, 0, 0, 0, 0);
}
// keys_find: the firmware's name for the built-in keyboard: something that gives keys, and whose way leads over the card PNP0303.
u64 keys_find()
{
    u64 count = 0; u64 all = 0; u64 it = 0; if (ask(boot, 312, 2, (u64)name_typing, 0, (u64)&count, (u64)&all, 0)) return 0;
    for (u64 i = 0; i < count && !it; i++) {
        u64 h = get64(all + i * 8); u64 w = way_of(h); if (!w) continue;
        for (u64 k = 0; k < 32 && !way_ends(w); k++) {
            if (get16(w) == 0x0102 && get32(w + 4) == KEYS_CARD) it = h;
            u64 l = get16(w + 2);
            if (l < 4) break;
            w = w + l;
        }
    }
    give((u8 *)all); return it;
}
// keys_on: take it. 1 = it's ours; else everything is as it was, and keys_why says why.
u64 keys_on()
{
    if (keys_ours) return 1;
    keys_why = (u8 *)"the firmware doesn't say which one the built-in keyboard is";
    keys_part = keys_find();
    if (!keys_part) return 0;
    u64 face = 0; u64 no = ask(boot, 272, keys_part, 0, 0, 0, 0, 0);
    keys_why = (u8 *)"the firmware doesn't let go of the keyboard";
    u64 good = !no && ask(boot, 152, keys_part, (u64)name_typing, (u64)&face, 0, 0, 0) != 0;
    if (good) good = keys_take();                          // (it says itself why not)
    if (!good) { ask(boot, 264, keys_part, 0, 0, 1, 0, 0); return 0; }
    keys_list = keys; keys_old = get64(keys_list + KEYS_PLACE); keys_ours = 1;
    put64(keys_list + KEYS_PLACE, my_entry()); ear_part((u8 *)"keys", (u8 *)"took over", (u8 *)"keyboard", 0);
    return 1;
}
// keys_off: give the keyboard back to the firmware. All keys have to be let go first, or it would think they're still held.
void keys_off()
{
    if (!keys_ours) return;
    for (u64 t = 0; t < 300 && keys_any(); t++) { keys_empty(); pause(10); }      // (what is down comes up first)
    put64(keys_list + KEYS_PLACE, keys_old); keys_ours = 0; keys_forget(); keys_doors_close();
    ask(boot, 264, keys_part, 0, 0, 1, 0, 0); ear_part((u8 *)"keys", (u8 *)"gave back", (u8 *)"keyboard", 0);
}
// keys_start: at every start, if you typed "keys keep" once.
void keys_start()
{
    if (!exists(keys_kept()) || exists(keys_note()) || !write_file(keys_note(), (u8 *)"trying\n", 7)) return;
    if (keys_on()) keys_first_one = 1; else delete(keys_note());
}
// keys_well: the PC is switched off or restarted properly. Nobody pressed a key since the start? Then the note is still there,
// but only because nobody was at the keyboard (an update restarts the PC by itself). That's no reason to leave our driver out
// next time. If the keyboard really is dead, you hold the power button, this never runs, and the note stays.
void keys_well() { if (keys_first_one) { keys_first_one = 0; delete(keys_note()); } }
// keys_switch: keys on, keys off. Never from inside a task.
void keys_switch(u8 *what)
{
    if (record) { show_line((u8 *)"keys: not from inside a task"); return; }
    if (same(what, (u8 *)"off")) {
        delete(keys_kept());
        if (keys_first_one) {
            keys_first_one = 0; delete(keys_note());
        }
        keys_off(); show_line((u8 *)"keys: the firmware has the keyboard.");
        return;
    }
    if (same(what, (u8 *)"keep")) {
        if (!keys_ours) show_line((u8 *)"keys: first try it: keys on. If everything types well: keys keep");
        else if (write_file(keys_kept(), (u8 *)"on\n",
            3)) show_line((u8 *)"keys: from now on our driver has the keyboard at every start. (keys off: not any more)");
        else show_line((u8 *)"keys: the pendrive can't be written to");
        return;
    }
    if (!keys_ours) pause(500);                            // (the Enter you just typed comes up)
    if (keys_on()) show_line((u8 *)"keys: Golem's own driver is the keyboard now. If a key is wrong, or nothing comes: hold the power button. A restart gives it back to the firmware.");
    else { show((u8 *)"keys: it stays the firmware's: "); show_line(keys_why); }
}

// keys_command: what happens when you type it. (The word keys itself is the firmware's list for the keys: golem/screen.c)
void keys_command(u8 *what)
{
    if (!*what) keys_state();
    else if (same(what, (u8 *)"again")) { delete(keys_note()); show_line((u8 *)"keys: it may be tried again"); }
    else if (same(what, (u8 *)"try")) keys_try();
    else if (same(what, (u8 *)"on") || same(what, (u8 *)"off") || same(what, (u8 *)"keep")) keys_switch(what);
    else show_line((u8 *)"keys: how it is.   keys try: see which keys are down.   keys on, off, keep: our driver is the keyboard.   keys again: after a freeze");
}

// keys_waiting: is there a key that nobody has read yet? It stays where it is. (For way_out in golem/online/way.c. The firmware
// has an event for that; our own driver looks through its row, where a key coming up doesn't count.)
u64 keys_waiting()
{
    if (keys_ours) {
        keys_empty();
        for (u64 i = 0; i < keys_many; i++) if (!(keys_row[(keys_first + i) % KEYS_ROW] & KEY_UP)) return 1;
        return 0;
    }
    return ask(boot, 120, get64(keys + 16), 0, 0, 0, 0, 0) == 0;
}
