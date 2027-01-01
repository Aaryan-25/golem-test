// golem/play.c: pressing keys by itself, for testing on the real laptop
//
// A task can have a line like:   play lantern<enter><wait 4><photo><down><enter><wait 2><photo>
// Golem, Needle and Lantern then get these keys as if you had pressed them, one after the other, and you see it all happen. A
// photo is a copy of the screen, sent to golem-reports afterwards. If you press any key yourself, it stops at once. It only works
// inside a task, and while it runs the token file can't be opened.
//
// Letters are typed as they are. In < > can be: enter esc up down left right tab back hold (Esc held down: Lantern over a room)
// pageup pagedown save (Ctrl+S), f1 to f12, ctrl and a letter, wait and a number of seconds (at most 1200), and photo.
// In a room also the room's own mouse: click (the left button), and move 10 -20 (so far to the right and down; below zero: back).
// Some boxes of Windows XP hear no key at all, only a click (26 Dec 2026).
//
// THE NOTE where all of this is written down lies on the desk, so whichever program is open finds it ("play" in golem/tools.c is
// where it is, 0 = nothing is being played):
enum { PLAY_TEXT = 0, PLAY_AT = 8, PLAY_TIMER = 16, PLAY_STATE = 24, PLAY_SHOTS = 32, PLAY_WIDE = 40, PLAY_HIGH = 48,
    PLAY_YOU = 56, PLAY_FIRST = 64, PLAY_LEFT = 160, PLAY_MOST = 12 };

enum { PLAY_CLICK = 601, PLAY_MOVE = 602 };  // two keys that no keyboard has; only a room knows them (mantle/view/screen.c)
u64 play_x, play_y;                                        // how far to move
// play_far: a number that may have a minus in front.   "at" is where it begins in w, and then where it ended.
u64 play_far(u8 *w, u64 *at)
{
    u64 i = *at; while (w[i] == ' ') i++;
    u64 back = w[i] == '-'; if (back) i++;
    u64 n = 0; while (is_number(w[i]) && n < 1000) { n = n * 10 + w[i] - '0'; i++; }
    *at = i; if (back) return 0 - n;
    return n;
}
// play_over: has the task pressed its last key?
u64 play_over() { return play && get64(play + PLAY_STATE) == 2; }
// play_wait: set the clock for the next key of the task.
void play_wait(u64 thousandths) { ask(boot, 88, get64(play + PLAY_TIMER), 2, thousandths * 10000, 0, 0, 0); }

// screen_copy: the whole screen as the firmware has drawn it, 4 bytes for each dot. 0 = it can't be read. How wide and high it
// is, is left in copy_wide and copy_high.
u8 name_screen[16] = { 0xde, 0xa9, 0x42, 0x90, 0xdc, 0x23, 0x38, 0x4a, 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a };
// your token, or something else that is only yours (a network's name, your notes), is on the screen: no photo until it's cleared
u64 token_shown;
u64 token_under;  // the same, for the page that Lantern still shows while the next command works
u64 copy_wide, copy_high;
u8 *screen_copy()
{
    u64 p = 0; if (ask(boot, 320, (u64)name_screen, 0, (u64)&p, 0, 0, 0)) return 0;
    u64 mode = get64(p + 24); u64 about = get64(mode + 8); u64 w = get32(about + 4); u64 h = get32(about + 8);
    if (!w || !h || w > 8000 || h > 8000) return 0;
    u8 *dots = take(w * h * 4 + 8); if (!dots) return 0;
    copy_wide = w; copy_high = h;
    firmware_function go = (firmware_function)get64(p + 16);
    if (go(p, (u64)dots, 1, 0, 0, 0, 0, w, h, 0)) { give(dots); return 0; }
    return dots;
}
// play_photo: copy the screen, and note where the copy is. Golem makes a PNG of it later, so the sand doesn't have to wait.
void play_photo()
{
    u64 n = get64(play + PLAY_SHOTS); if (n >= PLAY_MOST || token_shown || token_under) return;
    u8 *dots = screen_copy(); if (!dots) return;
    put64(play + PLAY_FIRST + n * 8, (u64)dots); put64(play + PLAY_SHOTS, n + 1); put64(play + PLAY_WIDE, copy_wide);
    put64(play + PLAY_HIGH, copy_high);
}

// play_key: the next key, if it's time for it. 0 = not yet. When everything has been played it gives Esc again and again, so
// whatever is open closes.
u64 play_key()
{
    if (play_over()) return 279;
    if (ask(boot, 120, get64(play + PLAY_TIMER), 0, 0, 0, 0, 0)) return 0;              // the timer hasn't rung
    // A long wait goes in pieces of at most a minute. At each one the PC's alarm clock is wound up again: else it would think
    // that Golem hangs, and restart.
    u64 left = get64(play + PLAY_LEFT);
    if (left) {
        u64 part = left;
        if (part > 60) part = 60;
        put64(play + PLAY_LEFT, left - part); play_wait(part * 1000 + 1); alarm_clock(300);
        return 0;
    }
    u8 *t = (u8 *)get64(play + PLAY_TEXT) + get64(play + PLAY_AT); if (!t[0]) { put64(play + PLAY_STATE, 2); return 279; }
    play_wait(120); if (t[0] != '<') { put64(play + PLAY_AT, get64(play + PLAY_AT) + 1); return t[0]; }
    u8 w[20]; u64 n = 0; u64 i = 1; while (t[i] && t[i] != '>') { if (n < 19) { w[n] = t[i]; n++; } i++; }
    w[n] = 0; if (t[i]) i++;
    put64(play + PLAY_AT, get64(play + PLAY_AT) + i);
    if (starts(w, (u8 *)"wait ")) {
        u64 s = 0; for (u64 k = 5; is_number(w[k]); k++) s = s * 10 + w[k] - '0'; if (s > 1200) s = 1200;
        put64(play + PLAY_LEFT, s); return 0;              // (it begins at the next look, a tenth of a second from now)
    }
    if (same(w, (u8 *)"photo")) { play_photo(); return 0; }
    if (same(w, (u8 *)"enter")) return 13;
    if (same(w, (u8 *)"esc")) return 279;
    if (same(w, (u8 *)"hold")) return 600;
    if (same(w, (u8 *)"up")) return 257;
    if (same(w, (u8 *)"down")) return 258;
    if (same(w, (u8 *)"right")) return 259;
    if (same(w, (u8 *)"left")) return 260;
    if (same(w, (u8 *)"pageup")) return 265;
    if (same(w, (u8 *)"pagedown")) return 266;
    if (same(w, (u8 *)"tab")) return 9;
    if (same(w, (u8 *)"back")) return 8;
    if (same(w, (u8 *)"save")) return 19;
    if (same(w, (u8 *)"click")) return PLAY_CLICK;
    if (starts(w, (u8 *)"move ")) { u64 k = 5; play_x = play_far(w, &k); play_y = play_far(w, &k); return PLAY_MOVE; }
    if (starts(w, (u8 *)"ctrl ")) return w[5] & 31;
    // f1 to f12
    if (w[0] == 'f' && is_number(w[1])) {
        u64 f = w[1] - '0'; if (is_number(w[2])) f = f * 10 + w[2] - '0'; if (f > 0 && f < 13) return 266 + f;
    }
    return 0;
}
// play_stopped: you pressed a key yourself: that's the end of it.
void play_stopped() { put64(play + PLAY_STATE, 2); put64(play + PLAY_YOU, 1); }
