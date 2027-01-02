// mantle/view/screen.c: the room's screen on ours, and your keys into the room
//
// THE SCREEN: a PC's text screen is 25 lines of 80 letters, and lies in its memory at b8000: two bytes for each, the letter and
// its colour. 30 times a second Mantle compares it with what it showed last, and shows only what changed. Colours become black
// and white: a dark ground stays black, a light one turns the letter round.
//
// Linux moves the picture up by telling the screen "begin further down", instead of moving all letters. Where it begins is in the
// screen's numbers 12 and 13.
//
// THE KEYS: the firmware gives us letters, but a room wants what a real keyboard says: the number of the key, first pressed (n),
// then let go (n + 128), and the Shift or Ctrl key around it. So each letter is turned into that. A few keys are Mantle's own;
// the line under the room says which.
// Esc is both: short it's the room's, held it calls Lantern (further down).

enum { ROOM_WIDE = 80, ROOM_HIGH = 25, F1 = 267, F5 = 271, F7 = 273, F9 = 275, F10 = 276, F12 = 278 };
// THE PENDRIVE IS GONE: Golem notices that (carapace), and writes a 1 onto the desk. Then the room stands still at once, its last
// moment is saved, and the answer is 2 = saved, or 3 = it couldn't be. HURRY is a key that no keyboard has.
u8 *desk; enum { DESK_BEHIND = 5528, DESK_HURRY = 5568, HURRY = 603 };      // (golem/open/program.c: what lies where on the desk)
u8 *under_line;                                            // what the line under the room says
u64 left_, top_;                                           // where the room begins on our screen
u64 in_picture;  // 1 = our screen shows a picture of the room now, or its letters painted (whole_draw)
// screen_place: where on our screen the room's 80 by 25 letters stand.
void screen_place()
{
    left_ = 0;
    if (columns > ROOM_WIDE) left_ = (columns - ROOM_WIDE) / 2;
    top_ = 0;
    if (rows > ROOM_HIGH + 2) top_ = (rows - ROOM_HIGH - 2) / 2;
    letters_on = 0; in_picture = 0;                         // (the screen is empty now)
}
// screen_line: the line at the bottom of the screen that belongs to Mantle.
void screen_line(u8 *t)
{
    under_line = t;
    if (in_picture && whole_draw(1)) {
        text_says(0, rows - 1, NORMAL, t, length(t)); line_until = ticks() + 5000 * ticks_ms;
        return;
    }
    if (rows > top_ + ROOM_HIGH + 1) {
        u8 l[100]; u64 n = length(t); if (n > 99) n = 99;
        copy(l, t, n); while (n < ROOM_WIDE) { l[n] = ' '; n++; }
        text_says(left_, top_ + ROOM_HIGH + 1, NORMAL, l, n);
    }
}

// screen_draw: show what changed (or everything). Letters next to each other with the same colour go together: every question to
// the firmware takes time.
void screen_draw(u64 all)
{
    if (line_until && ticks() > line_until) { line_until = 0; all = 1; }
    // (no blinking cursor of the firmware's in a picture)
    if (whole_draw(all)) {
        if (!in_picture) {
            in_picture = 1; text_blinks(0);
            if (under_line) screen_line(under_line);
        }
        return;
    }
    // back to letters, on a screen that can't show pictures
    if (in_picture) {
        in_picture = 0; line_until = 0; text_blinks(1); text_clears(); all = 1;
        if (under_line) screen_line(under_line);
    }
    u8 *now = screen_letters(); u8 run_[81];
    for (u64 y = 0; y < ROOM_HIGH && top_ + y < rows; y++) {
        u64 x = 0;
        while (x < ROOM_WIDE) {
            u64 i = (y * ROOM_WIDE + x) * 2; if (!all && now[i] == shown_[i] && now[i + 1] == shown_[i + 1]) { x++; continue; }
            u64 c = our_color(now[i + 1]); u64 n = 0; u64 from = x;
            while (x < ROOM_WIDE && our_color(now[i + 1]) == c && (all || now[i] != shown_[i] || now[i + 1] != shown_[i + 1])) {
                u8 l = now[i];
                if (!l || l == 255) l = ' ';
                if (l < 32) l = '.';
                shown_[i] = now[i]; shown_[i + 1] = now[i + 1]; run_[n] = l; n++; x++; i = i + 2;
            }
            if (left_ + from + n > columns - 1) { if (left_ + from >= columns - 1) continue; n = columns - 1 - left_ - from; }
            text_says(left_ + from, top_ + y, c, run_, n);
        }
    }
    u8 *s = (u8 *)parts + P_SCREEN; u64 at = ((u64)s[14] << 8 | s[15]) - screen_from();
    if (at < 2000 && top_ + at / 80 < rows) text_cursor(left_ + at % 80, top_ + at / 80);
}

// The keys in the order of their numbers, from 0 to 57, without and with Shift. A space = no letter there.
// plain_keys: the letter of key i.   shift_keys: the same with Shift held.
u8 *plain_keys() { return (u8 *)"  1234567890-=  qwertyuiop[]  asdfghjkl;'` \\zxcvbnm,./    "; }
// shift_keys: which letter a key gives together with Shift.
u8 *shift_keys() { return (u8 *)"  !@#$%^&*()_+  QWERTYUIOP{}  ASDFGHJKL:\"~ |ZXCVBNM<>?    "; }
// A real keyboard lets 16 bytes wait, and Linux counts on that: if more are there when it begins, it believes that there's no
// keyboard at all (seen on the bench, 1 January 2027: ten arrows were enough). So a key only goes in if all of it still fits;
// else it's lost, as on a real PC. Behind the 16 there's room for the keyboard's own answers.
enum { KEYS_WAIT = 16 };
// key_fits: is there room for so many bytes of keys?
u64 key_fits(u64 n) { return get64(parts + P_COUNT) + n <= KEYS_WAIT; }
// key_press: press a key, and let it go.
void key_press(u64 n) { if (key_fits(2)) { key_put(n); key_put(n + 128); } }
// far_key: the same for keys that came later (arrows and so on): they have 0xe0 in front.
void far_key(u64 n) { if (key_fits(4)) { key_put(0xe0); key_put(n); key_put(0xe0); key_put(n + 128); } }
// key_into: a key of ours as the keys that a PC keyboard would send for it.
void key_into(u64 k)
{
    if (k == 13) {
        key_press(28);
        return;
    }
    if (k == 8) {
        key_press(14);
        return;
    }
    if (k == 9) {
        key_press(15);
        return;
    }
    if (k == ' ') {
        key_press(57);
        return;
    }
    if (k == UP) {
        far_key(0x48);
        return;
    }
    if (k == DOWN) {
        far_key(0x50);
        return;
    }
    if (k == LEFT) {
        far_key(0x4b);
        return;
    }
    if (k == RIGHT) {
        far_key(0x4d);
        return;
    }
    if (k == HOME) {
        far_key(0x47);
        return;
    }
    if (k == END) {
        far_key(0x4f);
        return;
    }
    if (k == PAGE_UP) {
        far_key(0x49);
        return;
    }
    if (k == PAGE_DOWN) {
        far_key(0x51);
        return;
    }
    if (k == DELETE) {
        far_key(0x53);
        return;
    }
    // F2 to F11. Their numbers follow each other from 60 on, only F11 lies further back. (F1, F5, F9, F10 and F12 never get here:
    // screen_keys_only keeps them. Nor F7, if the room's settings say that it takes pictures. The others are the room's: Windows
    // XP's setup wants F8.)
    if (k > F1 && k <= F10) {
        key_press(59 + k - F1);
        return;
    }
    if (k == F10 + 1) {
        key_press(87);
        return;
    }
    u64 ctrl = 0; if (k < 27) { ctrl = 1; k = k + 96; }    // Ctrl with a letter comes as 1 to 26
    // (Shift or Ctrl go in together with their letter, or not at all: or they would stay down)
    if (k > 126) return;
    u64 both = key_fits(4);
    u8 *a = plain_keys(); u8 *b = shift_keys();
    for (u64 i = 2; i < 58; i++) {
        if (a[i] == k && !ctrl) { key_press(i); return; }
        if (a[i] == k) { if (both) { key_put(29); key_press(i); key_put(29 + 128); } return; }
        if (b[i] == k) { if (both) { key_put(42); key_press(i); key_put(42 + 128); } return; }
    }
}
// ESC, SHORT AND LONG. A short press belongs to the room; held down for half a second it calls Lantern. But the firmware never
// tells when a key comes up. What helps is
//   THE KEYBOARD'S OWN REPEATING: a key that's held comes again after a quarter to half a second, and then about ten times a second. No finger presses like that: first slow, then fast.
// Until it's clear, the Esc waits here (three quarters of a second at most). If another key comes meanwhile, it was a short one,
// and it goes in first: so nothing gets lost, and nothing changes places.
// And if a keyboard never repeats: F12 always calls Lantern, at once, and so do five presses of Esc within two seconds.
// WHAT WE NEVER DO: read the keyboard's own door (port 60). Until 24 Dec 2026 this script did, to see when Esc comes up. But the
// firmware has a driver of its own there, and the touchpad may use the same door: if a byte comes just between our look at door
// 64 and our reading, we have it, and the firmware never sees it. So here the firmware alone reads the keys.
// (drivers/keys/bytes.c does it, but only while you try it.)
enum { HELD = 600, ESC_LONG = 500, ESC_LATEST = 750, ESC_QUICK = 200 };      // (HELD: what a task presses for it, golem/play.c)
u64 esc_first, esc_last, esc_again;  // when it went down (0 = nothing waits); when it came last; how often it came again
u64 esc_row[5];                                            // when the last five came
// esc_ms: how long ago something about Esc happened, in thousandths of a second.
u64 esc_ms(u64 since) { return (ticks() - since) / ticks_ms; }
// esc_short: it was short: into the room with it.
void esc_short()
{
    if (!esc_first) return;
    esc_first = 0;
    for (u64 i = 0; i <= esc_again && i < 4; i++) key_press(1);
    esc_again = 0;
}
// esc_came: the firmware says Esc. 1 = it's clear already: that's for Mantle.
u64 esc_came()
{
    u64 t = ticks();
    if (esc_first) {
        u64 gap = (t - esc_last) / ticks_ms; esc_last = t;
        // the same press, repeating itself
        if ((!esc_again && gap >= ESC_QUICK && gap <= ESC_LATEST) || (esc_again && gap < ESC_QUICK)) { esc_again++; return 0; }
        esc_short();                                       // no: a second press
    }
    esc_first = t; esc_last = t; esc_again = 0;
    for (u64 i = 4; i > 0; i--) esc_row[i] = esc_row[i - 1];
    esc_row[0] = t;
    if (esc_row[4] && t - esc_row[4] < 2000 * ticks_ms) return 1;
    return 0;
}
// esc_held: is it clear by now? 1 = held.
u64 esc_held()
{
    if (!esc_first) return 0;
    if (esc_again >= 2 && esc_ms(esc_first) >= ESC_LONG - 100) return 1;
    if ((!esc_again && esc_ms(esc_first) > ESC_LATEST) || (esc_again && esc_ms(esc_last) > ESC_QUICK * 2)) esc_short();
    return 0;
}
// key_counts: was the same key pressed five times within two and a half seconds? Then key_five is 1. (Only "mantle keys" asks for
// it: in a room you may well type aaaaa.) An Esc that comes less than 150 thousandths after the last one is the key repeating
// itself, not a finger, and doesn't count: so holding it for long isn't "five times".
u64 key_was, key_last, key_five; u64 key_row[5];
void key_counts(u64 k)
{
    u64 t = ticks(); u64 quick = k == key_was && t - key_last < 150 * ticks_ms;
    if (k != key_was) fill((u8 *)key_row, 0, 40);
    key_was = k; key_last = t;
    if (quick && k == ESC) return;
    for (u64 i = 4; i > 0; i--) key_row[i] = key_row[i - 1];
    key_row[0] = t;
    if (key_row[4] && t - key_row[4] < 2500 * ticks_ms) key_five = 1;
}
// esc_over: Lantern is coming. Wait until the key is up, or its repeating would go into Lantern. (At most a second and a half;
// the steps are counted too, so it ends even if the count of ticks stood still.)
void esc_over()
{
    u64 from = ticks(); u64 last_ = from; esc_first = 0; esc_again = 0; fill((u8 *)esc_row, 0, 40); if (play) return;
    for (u64 i = 0; i < 300 && esc_ms(from) < 1500 && esc_ms(last_) <= 250; i++) {
        u64 k = key_now();
        if (k) key_counts(k);
        if (k == ESC || k == F12) last_ = ticks();
        pause(5);
    }
}
// play_up: a task has clicked: when the button comes up again (0 = it isn't down). A tenth of a second, as a finger does it.
u64 play_up;
// screen_keys: take the waiting keys. 1 = one of them was for Mantle; it's in room_key. (Esc there means: Lantern. It was held,
// or it was F12.)
// hurry_heard: was the pendrive pulled out just now? Golem writes a 1 on the desk then, and switches the PC off after 5 seconds
// if nobody answers (golem/keeps/pulled.c). So the answer, a 2, is written at once and not only when the saving is done: a big
// room needs longer than 5 seconds. With the 2 there are 10 minutes for it.
u64 hurry_heard()
{
    if (!desk || get64((u64)desk + DESK_HURRY) != 1) return 0;
    put64((u64)desk + DESK_HURRY, 2); return 1;
}
// hurry_on: is the pendrive out, and we have said that we know it?
u64 hurry_on() { return desk && get64((u64)desk + DESK_HURRY) == 2; }
// hurry_now: is it out, whether we hear it only now, or know it already? It may have been heard by a save that was just being
// written. Then the room still has to stand still and be saved, or it would play on until the PC goes off, and that part would be
// lost. (The desk is Golem's, so the second wall's small side asks through the hatch.)
u64 hurry_now() { if (small_side) return hatch(ASK_STATE, 0, 0, 0); return hurry_heard() || hurry_on(); }
// screen_keys_only: the same without looking at the mouse first.
u64 screen_keys_only()
{
    if (hurry_now()) { room_key = HURRY; return 1; }
    if (play_up && ticks() > play_up) { play_up = 0; mouse_moved(0, 0, 0); }
    for (u64 i = 0; i < 8; i++) {
        if (play_ends()) { room_key = ESC; return 1; }     // (a task has pressed everything it wanted)
        u64 k = key_looks(); if (!k) break; key_counts(k);
        if (k == ESC && play) { key_press(1); continue; }
        if (k == PLAY_CLICK) { mouse_moved(0, 0, 1); play_up = ticks() + 100 * ticks_ms; continue; }
        if (k == PLAY_MOVE) { mouse_moved(play_x, play_y, 0); continue; }
        if (k == HELD || (k == ESC && esc_came())) { room_key = ESC; return 1; }
        if (k == ESC) continue;
        esc_short(); if (k == F12) { room_key = ESC; return 1; } if (k == F5 || k == F9 || k == F10) { room_key = k; return 1; }
        if (k == F7 && may_pictured()) { room_key = k; return 1; }      // (a picture of it: mantle/view/shot.c)
        if (k == F1) key_press(1); else key_into(k);       // F1 is the room's own Esc too
    }
    if (esc_held()) { room_key = ESC; return 1; }
    return 0;
}
// screen_keys: which key was pressed? The mouse is looked at too.
u64 screen_keys() { mouse_look(); return screen_keys_only(); }
// keys_test: "mantle keys": what does this PC tell about Esc? No room is needed. Each Esc you press is shown as Mantle understood
// it. 30 seconds; or F10, or the same key five times.
// THE NOTE: something here once stood still on the real Dell, the owner had to cut the power, and Golem put all of Mantle aside.
// So this has a note of its own (mantle\keys-trying): if it's still there next time, only this command waits for "mantle keys
// again". (What stood still: the pretend keyboard gives its last byte again when nothing new is there, and the loop here waited
// for a 0. So now it asks how many there are.)
// keys_test_note: where that note lies.
u8 *keys_test_note() { return (u8 *)"mantle\\keys-trying"; }
// keys_test: does every letter arrive in a room as the same one?
void keys_test()
{
    u8 *p = take(PAGE); u8 *c = take(PAGE);
    if (!p || !c) {
        give(p); give(c); show_line((u8 *)"mantle keys: not enough memory");
        return;
    }
    u64 parts_were = parts; u64 chips_were = chips; parts = (u64)p; chips = (u64)c;
    u8 *page = page_text; page_text = 0; alarm_clock(60); key_five = 0; key_was = 0; esc_first = 0;
    clear();
    show_line((u8 *)"Press Esc: short, long, twice quickly, and with other keys behind it. 30 seconds. Enough: F10, or the same key five times.");
    u64 from = ticks(); u64 began = 0; u64 again = 0; u64 shorts = 0; u64 helds = 0; u64 others = 0; u64 over = 0;
    for (u64 i = 0; i < 900 && !over && esc_ms(from) < 30000; i++) {
        // (900 steps of 33: so it ends even if the count of ticks stood still)
        // One look at the keys, 30 times a second, as in a real room.
        pause(33); u64 was = esc_first; u64 r = screen_keys_only();
        if (esc_first && esc_first != was) {
            began = esc_first; again = 0;
        }
        if (esc_first && esc_again > again) again = esc_again; u64 five = esc_row[4] && ticks() - esc_row[4] < 2000 * ticks_ms;
        if (r && room_key != ESC) over = 1; if ((r && five) || key_five || play_over()) over = 1;
        u64 out_ = 0; u64 other = 0;
        // What reached the room, and what stayed with us?
        for (u64 n = get64(parts + P_COUNT); n; n--) {
            u64 k = key_take();
            if (k == 1) out_++; else if (k < 128) other++;
        }
        shorts = shorts + out_; others = others + other;
        if (out_) {
            show((u8 *)"  short Esc, for the room x "); show_number(out_);
        }
        // Would Lantern have come now?
        if (r && room_key == ESC) {
            if (key_was == F12) show((u8 *)"  F12: Lantern would come now");
            else if (five) show((u8 *)"  FIVE TIMES Esc: Lantern would come now"); else {
                show((u8 *)"  HELD: Lantern would come now"); helds++;
            }
        }
        if (other) { show((u8 *)"  another key x "); show_number(other); }
        if (began && (out_ || (r && key_was == ESC))) {
            show((u8 *)", after "); show_number(esc_ms(began)); show((u8 *)" ms; it came again ");
            show_number(again); show((u8 *)" times"); began = 0;
        }
        if (r || out_ || other) show((u8 *)"\n"); if (r) { esc_over(); if (key_five) over = 1; }
    }
    // Put back what was borrowed, and say what was counted.
    page_text = page; parts = parts_were; chips = chips_were; give(p); give(c); esc_first = 0;
    show((u8 *)"mantle keys: short "); show_number(shorts); show((u8 *)", held ");
    show_number(helds); show((u8 *)", other keys "); show_number(others); show((u8 *)", in ");
    show_number(esc_ms(from) / 1000);
    show_line((u8 *)" seconds. F12 calls Lantern too, whatever Esc does.");
}
