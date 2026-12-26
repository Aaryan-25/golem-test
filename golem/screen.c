// golem/screen.c: the screen and the keys
// Shows text, reads keys, and reads a whole line you type.

u64 screen, keys;            // the firmware's lists for them
u64 columns, rows;           // how many letters fit
u8 *record;                  // when a task runs, everything shown is written here too
u64 record_length;
enum { RECORD_SIZE = 262144 };

// The bottom lines of the screen stay empty: the Dell's screen has a dent there. (A setting: PC, SCREEN. lines_empty in
// golem/files.c reads it.)
u64 lines_free = 4;
u64 all_rows;                // the lines the screen really has; "rows" is without the empty ones

// A PAGE: while Lantern is open, what a command shows doesn't go to the screen. It's collected here, and Lantern shows it
// afterwards, so you never leave Lantern. While there is a page, nothing touches the screen: Lantern's last picture stays. 0 =
// there is no page, everything is shown as usual.
u8 *page_text; u64 page_length;
u64 page_on;                 // 1 = a page was begun and not ended yet (it can be gone already: see page_drop)
// GOLEM AND LANTERN AT THE SAME TIME: Lantern stays open while Golem does a command, and calls Golem for it
// (golem/open/program.c). They call each other at the place where the other one begins, with CALLED in place of what the firmware
// gives, so it knows that this is no real start.
enum { CALLED = 0x4c414e54, ASK_YES = 1, STOP_DRAWING = 2, ASKS_EYE = 3 };
u64 page_silent;             // 1 = Eye is open underneath, and draws the whole screen: nobody may write on it
u64 page_stop;               // where Lantern begins, while it is open underneath a command (0 = it isn't)
// call_other: call the other program (Lantern, or Golem) at the place where it begins.
u64 call_other(u64 where, u64 what)
{
    firmware_function go = (firmware_function)where; return go(CALLED, what, 0, 0, 0, 0, 0, 0, 0, 0);
}
u64 page_face;               // is Lantern black on white now? Then the one line of page_tell is too

// cursor: put the cursor at letter x of line y, both counted from 0. The next text appears there.
void cursor(u64 x, u64 y) { if (!page_text) ask(screen, 56, screen, x, y, 0, 0, 0); }
// cursor_row: on which line is the cursor now? The firmware keeps that in a note, 16 bytes from its start.
u64 cursor_row() { return get32(get64(screen + 72) + 16); }

u8 wide[1024];               // the firmware wants two bytes per letter
// show_wide: put the line that lies ready on the screen, and keep the bottom lines empty.
void show_wide(u64 w)        // show what's in "wide" (w bytes), and keep the bottom lines empty
{
    put16((u64)wide + w, 0); if (w) ask(screen, 8, screen, (u64)wide, 0, 0, 0, 0);
    while (cursor_row() >= rows && rows < all_rows) {      // too low? A new line at the very bottom moves everything up by one
        u64 x = get32(get64(screen + 72) + 12); u64 y = cursor_row(); u8 line[8]; put32((u64)line, 0x000a000d);
        put16((u64)line + 4, 0);
        cursor(0, all_rows - 1); ask(screen, 8, screen, (u64)line, 0, 0, 0, 0); cursor(x, y - 1);
    }
}
u64 quiet;                   // 1 = show nothing (while "auto" only looks if there's something new)
u8 quiet_note[200];          // the last line that wasn't shown: if something is wrong, it says what
u64 quiet_at;
// show_n: show n letters. Everything that ever appears on the screen comes through here, so this is the one place that
//   - keeps quiet when "quiet" is on (it only remembers the last line),
//   - writes along in "record" when a task runs,
//   - puts it on the page instead, if there is one,
//   - turns letters the screen may not have into a ?.
// The letters are collected in "wide" and go to the firmware a line at a time, because every question to it takes time.
void show_n(u8 *t, u64 n)
{
    u64 w = 0;
    if (quiet) {
        for (u64 i = 0; i < n; i++) {
            if (t[i] == '\n') quiet_at = 0;
            else { if (quiet_at < 150) { quiet_note[quiet_at] = t[i]; quiet_at++; } quiet_note[quiet_at] = 0; }
        }
        return;
    }
    for (u64 i = 0; i < n; i++) {
        u64 c = t[i];
        if (record && record_length < RECORD_SIZE) { record[record_length] = (u8)c; record_length++; }
        if (page_text) {                                        // (a step back takes the last letter away)
            if (c == 8) { if (page_length > 0) page_length--; }
            else if (c != 13 && page_length < RECORD_SIZE) { page_text[page_length] = (u8)c; page_length++; }
            continue;
        }
        if (c == 9) c = ' ';
        // the firmware needs "go to the left" as well
        if (c == '\n') { put16((u64)wide + w, 13); put16((u64)wide + w + 2, 10); show_wide(w + 4); w = 0; continue; }
        // A letter beyond English: whole, if the firmware has a picture of it; else one ?
        if (c > 126 && c != 127) {
            u64 used = 1;
            if (i + 2 < n || (i + 1 < n && c < 0xe0)) c = letter_at(t + i, &used);
            i = i + used - 1; u8 one[4]; put16((u64)one, c); put16((u64)one + 2, 0);
            if (c < 160 || (used == 1) || ask(screen, 16, screen, (u64)one, 0, 0, 0, 0)) c = '?';
        }
        if (c == 127 || (c < 32 && c != 13 && c != 8)) c = '?';      // letters it may not have
        if (c != 13) { put16((u64)wide + w, c); w = w + 2; }
        if (w >= columns * 2 || w > 1000) { show_wide(w); w = 0; }
    }
    if (w) show_wide(w);
}

// show: a whole text.   show_number: a number.   show_line: a text, and go to the next line.
void show(u8 *t) { show_n(t, length(t)); }
// show_number: show a number, without anything around it.
void show_number(u64 n) { u8 t[24]; t[0] = 0; add_number(t, n, 0); show(t); }
// show_line: show a text, and go to the next line.
void show_line(u8 *t) { show(t); show((u8 *)"\n"); }
// clear: empty the screen.   color: which colours the next text gets (see NORMAL, BRIGHT, TURNED below).
void clear() { if (!page_text) ask(screen, 48, screen, 0, 0, 0, 0, 0); }
// (There is no grey: ordinary text, 0x07, is written in pure white too, 0x0f. On the realm of shadows there is only black and
// white.)
void color(u64 c) { if (c == 0x07) c = 0x0f; if (!page_text) ask(screen, 40, screen, c, 0, 0, 0, 0); }
enum { NORMAL = 0x07, BRIGHT = 0x0f, TURNED = 0x70 };      // light on black, white on black, black on light

// page_begin: begin a page.   page_drop: something needs you at the keys (the token, for example), and it can't be asked on a
// page: show on the screen what is there so far, and go on as usual.   page_tell: one line at the bottom of Lantern's picture,
// while Golem is busy.
void page_begin() { page_length = 0; page_on = 1; page_text = take(RECORD_SIZE); }
// page_drop: a command that was writing onto Lantern's page needs the real screen now: stop Lantern's drawing, clear, and show
// what the page had so far.
void page_drop()
{
    if (page_stop) call_other(page_stop, STOP_DRAWING); u8 *p = page_text; u8 *r = record; page_text = 0; record = 0;
    color(NORMAL); clear(); show_n(p, page_length); record = r; give(p);
}
// line_turn: turn black and white round in one line of the screen, so many letters wide. The firmware can write white on pure
// black, but for black letters it has only a grey ground, and nothing here may be grey. So the line is written white on black
// first.
void line_turn(u64 line, u64 letters)
{
    u64 p = 0; if (ask(boot, 320, (u64)name_screen, 0, (u64)&p, 0, 0, 0)) return;
    u64 about = get64(get64(p + 24) + 8); u64 w = get32(about + 4); u64 h = get32(about + 8);
    if (w < columns * 8 || h < all_rows * 19) return;  // (a letter is 8 dots wide and 19 high, and all lines lie in the middle)
    u64 x = (w - columns * 8) / 2; u64 y = (h - all_rows * 19) / 2 + line * 19; u64 n = letters * 8;
    u8 *dots = take(n * 19 * 4); if (!dots) return;
    firmware_function go = (firmware_function)get64(p + 16);
    // (1: from the screen into memory, 2: back)
    if (!go(p, (u64)dots, 1, x, y, 0, 0, n, 19, 0)) {
        for (u64 i = 0; i < n * 19 * 4; i++) if (i % 4 < 3) dots[i] = (u8)(255 - dots[i]);
        go(p, (u64)dots, 2, 0, 0, x, y, n, 19, 0);
    }
    give(dots);
}
// page_tell: while a page is being made: one line at the bottom, about what is going on. It isn't part of the page, and not of a
// report.
void page_tell(u8 *t)
{
    if (page_silent) return;
    u8 b[300]; u8 *p = page_text; u8 *r = record; u64 w = columns - 1; if (w > 290) w = 290;
    u64 n = length(t); if (n > w) n = w;
    fill(b, ' ', w); copy(b + (w - n) / 2, t, n); b[w] = 0;
    page_text = 0; record = 0; cursor(0, rows - 1); color(BRIGHT);
    show(b); if (page_face) line_turn(rows - 1, w);
    color(NORMAL); page_text = p; record = r;
}
// page_end: the page isn't needed any more.
void page_end() { if (page_on && !page_text) clear(); give(page_text); page_text = 0; page_on = 0; }

// screen_start: find the screen and the keys in the firmware's list, choose the text size where the most letters fit, and note
// how many that are. "rows" leaves out the empty lines at the bottom, so nothing else has to think of them.
void screen_start()
{
    screen = get64(system_table + 64);
    keys = get64(system_table + 48);
    // The firmware offers several text sizes. Take the one where the most letters fit.
    u64 count = get32(get64(screen + 72)); u64 best = 0; u64 most = 0; u8 size[16];
    for (u64 i = 0; i < count; i++) {
        if (ask(screen, 24, screen, i, (u64)size, (u64)size + 8, 0, 0) == 0) {
            u64 fit = get64((u64)size) * get64((u64)size + 8);
            if (fit > most) { most = fit; best = i; }
        }
    }
    if (ask(screen, 32, screen, best, 0, 0, 0, 0)) { best = 0; ask(screen, 32, screen, 0, 0, 0, 0, 0); }
    columns = 80; rows = 25;
    if (ask(screen, 24, screen, best, (u64)size, (u64)size + 8, 0, 0) == 0) {
        columns = get64((u64)size); rows = get64((u64)size + 8);
    }
    all_rows = rows; rows = rows - lines_free;
    ask(screen, 64, screen, 1, 0, 0, 0, 0);
    color(NORMAL);
    clear();
}

// Keys. A letter comes back as itself; the others as a number from 256 up.
enum { UP = 257, DOWN = 258, RIGHT = 259, LEFT = 260, HOME = 261, END = 262, DELETE = 264, PAGE_UP = 265, PAGE_DOWN = 266,
    F2 = 268, ESC = 279 };
// key_now: is there a key waiting? The firmware gives two numbers: one for special keys (arrows, F2), one for letters.
u64 key_now()                                              // 0 = nothing is pressed
{
    u8 k[8];
    if (ask(keys, 8, keys, (u64)k, 0, 0, 0, 0)) { if (play) return play_key(); return 0; }
    if (play) { play_stopped(); return 0; }                // a real key, while a task is pressing them
    if (get16((u64)k)) return 256 + get16((u64)k);
    return get16((u64)k + 2);
}

// pause: wait so many thousandths of a second.
void pause(u64 thousandths) { ask(boot, 248, thousandths * 1000, 0, 0, 0, 0, 0); }
// screen_join: for Needle, which is opened while Golem already has the screen: take it as it is, and clear nothing.
void screen_join()
{
    screen = get64(system_table + 64); keys = get64(system_table + 48); u8 size[16]; columns = 80; rows = 25;
    if (ask(screen, 24, screen, get32(get64(screen + 72) + 4), (u64)size, (u64)size + 8, 0, 0) == 0) {
        columns = get64((u64)size); rows = get64((u64)size + 8);
    }
    all_rows = rows; rows = rows - lines_free;
}

// rest: the processor sleeps until something happens. The firmware's own clock wakes it many times a second, so nobody is kept
// waiting for long.
// The firmware has an order "wait until", but on the Dell it runs in circles all the time while it waits (measured on 23 Dec
// 2026: 0% sleep). So Golem sends the processor to sleep itself. That is the order hlt; before it we look whether the processor
// can be woken at all (9c 58 f6 c4 02 74 01: "may I be interrupted? if not, don't").
u8 o_rest[9] = { 0x9c, 0x58, 0xf6, 0xc4, 0x02, 0x74, 0x01, 0xf4, 0xc3 };
u64 rest_at;                                               // where it lies: memory that may be run
// rest_now: let the processor sleep until something happens.
void rest_now()
{
    if (!rest_at) {
        if (ask(boot, 64, 1, 16, (u64)&rest_at, 0, 0, 0)) { rest_at = 0; pause(5); return; } copy((u8 *)rest_at, o_rest, 9);
    }
    firmware_function go = (firmware_function)rest_at; go(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
// rest_end: for the programs that Golem opens and closes: give that little memory back.
void rest_end() { give((u8 *)rest_at); rest_at = 0; }
// ticker: the firmware's own clock, the one that wakes the processor. ticker_each: how long from one tick to the next, in
// ten-millionths of a second. 0 = it doesn't say. (drivers/power/clock.c can make it finer.)
u8 name_ticker[16] = { 0xb3, 0xcc, 0xba, 0x26, 0x42, 0x6f, 0xd4, 0x11, 0xbc, 0xe7, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81 };
u64 ticker() { u64 c = 0; if (ask(boot, 320, (u64)name_ticker, 0, (u64)&c, 0, 0, 0)) return 0; return c; }
// ticker_each: how long the firmware's clock lasts from one tick to the next, in ten-millionths of a second. 0 = it doesn't say.
u64 ticker_each() { u64 c = ticker(); u64 n = 0; if (!c || ask(c, 16, c, (u64)&n, 0, 0, 0, 0)) return 0; return n; }
// happened: did this already happen (a key, a timer)? It only looks.
u64 happened(u64 which) { return ask(boot, 120, which, 0, 0, 0, 0, 0) == 0; }
// key: wait for a key. It looks first; if nothing is there, the processor sleeps until the next tick.
u64 key()
{
    if (page_text) page_drop();
    while (1) {
        u64 k = key_now();
        if (k) return k;
        if (play) { pause(10); continue; }
        rest_now();                                        // (so the laptop stays cool)
    }
}

// key_within: the same, but only wait this long (in thousandths of a second). 0 = no key came. The firmware's timer says when the
// time is over.
u64 key_timer;
u64 key_within(u64 thousandths)
{
    if (play) { for (u64 t = 0; t < thousandths; t = t + 10) { u64 k = key_now(); if (k) return k; pause(10); } return 0; }
    if (!key_timer) ask(boot, 80, 0x80000000, 0, 0, 0, (u64)&key_timer, 0);
    ask(boot, 88, key_timer, 2, thousandths * 10000, 0, 0, 0);
    while (1) {
        u64 k = key_now(); if (k) return k;
        if (happened(key_timer)) return 0;
        rest_now();
    }
}

// history: the last 16 lines you typed, 256 letters each, newest first. The up key brings them back. 0 = there is none.
u8 *history;
u64 typed;                   // was a key pressed since this was last set to 0?

// read_line: what you type, until Enter. "to" may have something in it already (when we come back to a half-typed line); it is
// shown first. For each key: a letter is put behind the line; backspace takes the last one away (one step left, a space over it,
// one step left); up and down bring back older lines.
// "wait": give up after this many thousandths of a second without a key (0 = wait for ever). 1 = Enter was pressed, 0 = gave up;
// then what you typed so far is still in "to".
// 1 = the key Esc ends the line too, and the answer is 2 (back to Lantern); Ctrl+E: the answer is 3 (Needle's menu)
u64 esc_leaves;
u64 read_line(u8 *to, u64 size, u64 wait)
{
    u64 n = length(to); u64 back = 0; u64 k = 0; show(to);
    while (1) {
        if (play_over()) { if (!esc_leaves) to[0] = 0; return 0; }
        if (wait) { k = key_within(wait); if (!k) return 0; } else k = key();
        typed = 1; if (k == 13 || k == 10) break;
        if (k == ESC && esc_leaves) return 2;
        if (k == 5 && esc_leaves) return 3;
        if (k == 8 && n > 0) { n--; to[n] = 0; show((u8 *)"\b \b"); }
        if (history && ((k == UP && back < 16 && history[back * 256]) || (k == DOWN && back > 0))) {
            while (n > 0) { n--; show((u8 *)"\b \b"); }
            to[0] = 0; if (k == UP) back++; else back--;
            if (back > 0) copy(to, history + (back - 1) * 256, 256);
            to[size - 1] = 0; n = length(to); show(to);
        }
        if (k >= 32 && k < 127 && n + 1 < size) { to[n] = (u8)k; n++; to[n] = 0; show_n(to + n - 1, 1); }
    }
    show((u8 *)"\n");
    if (history && to[0] && !same(to, history)) { copy(history + 256, history, 3840); copy(history, to, 256); }
    return 1;
}
// prompt: the word golem> in front of the line you type.
void prompt() { color(BRIGHT); show((u8 *)"golem> "); color(NORMAL); }

// yes: ask for the word yes.
u64 yes()                                                  // only the whole word counts
{
    u8 t[256]; u8 *h = history; history = 0; t[0] = 0; show((u8 *)" Type yes: "); if (!read_line(t, 256, 600000)) t[0] = 0;
    history = h; return same(t, (u8 *)"yes");
}

// show_pages: show a long text one screen at a time.
void show_pages(u8 *t, u64 n)
{
    u64 line = 0; u64 from = 0; u64 x = 0;
    for (u64 i = 0; i < n; i++) {
        x++;
        if (t[i] == '\n' || x == columns) { line++; x = 0; }
        if (line == rows - 2 && !record && !page_text) {
            show_n(t + from, i + 1 - from); from = i + 1; line = 0;
            color(TURNED); show((u8 *)" any key: more    q: stop "); color(NORMAL);
            u64 k = key_within(600000); show((u8 *)"\r"); for (u64 j = 0; j < 27; j++) show((u8 *)" "); show_n((u8 *)"\r", 1);
            cursor(0, cursor_row());
            if (!k || k == 'q' || k == ESC) return;
        }
    }
    show_n(t + from, n - from);
    if (n == 0 || t[n - 1] != '\n') show((u8 *)"\n");
}

// show_hex: a number in hex, with this many digits. Chips and USB devices have their numbers written that way.
void show_hex(u64 n, u64 digits)
{
    while (digits > 0) {
        digits--; u64 d = (n >> (digits * 4)) & 15; u8 c = (u8)('0' + d); if (d > 9) c = (u8)('a' + d - 10); show_n(&c, 1);
    }
}
