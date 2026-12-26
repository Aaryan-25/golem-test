// select: marks a piece of text, to copy, cut and paste it
// touches: text, mark, open, change, key before, key after, end
// key: begin = Ctrl+B  Begin marking here, then move
// key: all = Ctrl+A  Mark everything
// key: copy = Ctrl+C  Copy
// key: cut = Ctrl+X  Cut
// key: paste = Ctrl+V  Paste
// setting: nothing = line [line|off]  Copy or cut with nothing marked: take the whole line
// setting: keep = on [on|off]  Keep what you copied on the pendrive, for other texts and after a restart
// info: Press Ctrl+B, move with the arrows (or Page down, or even find), then copy or cut. Esc stops marking.
// info: What you type while something is marked comes in its place. Backspace takes it away.
// info: Shift with the arrows doesn't work: the PC's firmware doesn't tell Golem that Shift is held.
// info: What you copied lies in extensions\copied.txt. A copy out of a token file never goes there.

// 1 = something is marked, from here up to there (last_ moves with the cursor)
u64 marking; u64 first_, last_;
u8 *held; u64 held_size;                                   // what was copied
u64 held_line;                                             // 1 = it's a whole line, taken with nothing marked

// low: where the marked piece begins, whichever way you marked it.
u64 low() { if (first_ < last_) return first_; return last_; }
// high: where it ends.
u64 high() { if (first_ < last_) return last_; return first_; }
// stop_marking: nothing is marked any more.
void stop_marking() { marking = 0; mark(0, 0); }

// held_file: what you copied is kept here, so it's still there after a restart.
u8 *held_file() { return (u8 *)"extensions\\copied.txt"; }
// secret: is the open file a token? Then its text doesn't go into another file.
u64 secret()
{
    u8 *t = file_name(); u64 last = 0; for (u64 i = 0; t[i]; i++) if (t[i] == '\\' || t[i] == '/') last = i + 1; t = t + last;
    return lower(t[0]) == 't' && lower(t[1]) == 'o' && lower(t[2]) == 'k';
}

// take_it: copy the marked piece, or cut it out. If nothing is marked, it takes the whole line.
void take_it(u64 cut)
{
    u64 a = low(); u64 z = high(); u64 whole = !marking || a == z;
    if (whole) {
        if (setting_is((u8 *)"nothing", (u8 *)"off")) { tell((u8 *)"nothing is marked: Ctrl+B begins"); return; }
        a = line_start(at); z = line_end(at); if (z < text_length) z++;      // the whole line, and its end too
        if (a == z) { tell((u8 *)"this line is empty"); return; }
    }
    // (the last line of a text has no end of its own. The copy gets one, or it would run into the line it's pasted before)
    u64 more = whole && text[z - 1] != '\n';
    u8 *t = take(z - a + 2); if (!t) { tell((u8 *)"not enough memory"); return; }
    copy(t, text + a, z - a); if (more) t[z - a] = '\n';
    give(held); held = t; held_size = z - a + more; held_line = whole;
    u64 on_disk = 1; if (setting_is((u8 *)"keep", (u8 *)"on") && !secret()) on_disk = write_file(held_file(), held, held_size);
    stop_marking(); if (cut) change_text(a, z - a, (u8 *)"", 0);
    u8 b[90]; b[0] = 0; if (cut) add(b, (u8 *)"cut, "); else add(b, (u8 *)"copied, "); add_number(b, held_size - more, 0);
    add(b, (u8 *)" letters"); if (!on_disk) add(b, (u8 *)" (but NOT onto the pendrive)"); tell(b);
}

// paste: put it in where you stand. If something is marked, it takes its place. A whole line becomes a line of its own again: it
// comes above the one you're on, and the cursor stays in its line.
void paste()
{
    if (!held && setting_is((u8 *)"keep", (u8 *)"on")) { held = read_file(held_file()); if (held) held_size = file_size; }
    if (!held || !held_size) { tell((u8 *)"nothing was copied yet"); return; }
    u64 a = at; u64 n = 0; u64 stood = 0; if (held_line && !marking) { a = line_start(at); stood = at - a; }
    if (marking) { a = low(); n = high() - a; }
    stop_marking(); if (change_text(a, n, held, held_size)) at = a + held_size + stood; else tell((u8 *)"there's no room for it");
}

// touch: its keys, and every step you make while marking.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(held); held = 0; return; }
    if (when == WHEN_OPEN || when == WHEN_CHANGE) stop_marking();
    if (when == WHEN_ACTION) {
        if (what == 1) {
            if (marking) stop_marking();
            else { marking = 1; first_ = at; last_ = at; tell((u8 *)"marking: move, then copy or cut. Esc: stop"); }
        }
        if (what == 2) { marking = 1; first_ = 0; at = text_length; last_ = at; mark(low(), high()); }
        if (what == 3) take_it(0);
        if (what == 4) take_it(1);
        if (what == 5) paste();
    }
    if (when != WHEN_KEY || !marking) return;
    if (!before()) { if (marking) { last_ = at; mark(low(), high()); } return; }      // the cursor has moved: mark up to there
    u64 a = low(); u64 n = high() - a;
    if (what == ESC) { stop_marking(); skip(); }
    else if (what == 8 || what == DELETE) { if (n) { stop_marking(); change_text(a, n, (u8 *)"", 0); at = a; skip(); } }
    // and then Needle types it
    else if ((what >= 32 && what < 127) || what == 13 || what == 9) {
        stop_marking(); if (n) { change_text(a, n, (u8 *)"", 0); at = a; }
    }
}
