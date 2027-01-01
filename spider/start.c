// spider/start.c: the start, the keys and the messages
//
// Round and round: a key, a bit of life, a picture. As many pictures in a second as the PC can make, at most 60.

// The desk: the piece of memory that Golem and Spider share. (golem/open/program.c has the other half; the numbers must be the
// same.) While Spider is closed for a moment, because Golem looks on GitHub, the spider itself waits there too.
enum { DESK_WANTS = 8, DESK_WAIT = 16, DESK_TYPED = 24, DESK_LINE = 64, DESK_PLAY = 5200, DESK_FACE = 5440, DESK_SPIDER = 6000 };
enum { WANTS_LOOK = 2, WANTS_NEEDLE = 4 };
u8 *desk;

// The pointer: an arrow, white with a black edge. In each row: how many dots are white, after one black one.
u64 arrow_rows[17] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 6, 6, 2, 1, 0, 0 };
// pointer_draw: draw the arrow, which the spider hunts.
void pointer_draw()
{
    u64 x = dot_of(it[POINT_X]); u64 y = dot_of(it[POINT_Y]);
    for (u64 j = 0; j < 15; j++) {
        u64 n = arrow_rows[j]; ink = 0; dot(x, y + j); dot(x + n + 1, y + j);
        if (j == 11) for (u64 i = 7; i < 13; i++) dot(x + i, y + j);
        ink = 255;
        for (u64 i = 1; i <= n; i++) dot(x + i, y + j);
    }
    for (u64 j = 12; j < 18; j++) {
        u64 s = x + 5 + (j - 12) / 2; ink = 0; dot(s - 1, y + j); dot(s + 3, y + j); ink = 255;
        dot(s, y + j); dot(s + 1, y + j); dot(s + 2, y + j);
    }
}
// message_draw: the line at the top, in a box. (The original has it at the bottom, but there is the dent.)
void message_draw()
{
    if (!message_time) return;
    u64 w = length(message) * 8 + 30; u64 x = 0;
    if (wide_ > w) x = (wide_ - w) / 2;
    box_empty(x, 16, w, 32); edge(x, 16, w, 32, 256); words(x + 15, 24, message, 99);
}
// turn_page: black and white change places: Lantern is black on white, so this is too.
void turn_page()
{
    u64 *p = (u64 *)page; u64 n = across * high / 8;
    for (u64 i = 0; i < n; i++) p[i] = p[i] ^ 0xffffffffffffffff;
}
// picture_draw: everything, from the back to the front.
void picture_draw()
{
    empty_page(); ink = 255; scars_draw(); shape_all();
    if (grid_place()) { spider_paint(); letters_draw(); threads_draw(it[HOLDS] || it[GRAB] > num(550)); }
    pointer_draw(); message_draw(); if (get64((u64)desk + DESK_FACE)) turn_page();
    show_page();
}

// spider_size: bigger or smaller, while it walks. (Everything about its legs is worked out from its size, so nothing else has to
// change.)
void spider_size(u64 more)
{
    it[BIG] = keep(it[BIG] + more, num(350), 2 * ONE); u8 t[40]; t[0] = 0; add(t, (u8 *)"SIZE ");
    u64 n = (it[BIG] * 100 + ONE / 2) >> 16; add_number(t, n / 100, 0); add(t, (u8 *)".");
    add_number(t, n % 100, 2); spider_tell(t, num(2200));
}

// spider_key: what a key does. 1 = leave.
u64 spider_key(u64 k)
{
    u64 c = k; if (k < 256) c = lower(k);
    if (k == ESC) return 1;
    if (c == 'w') pointer_pull(0, 0 - PULL);
    if (c == 's') pointer_pull(0, PULL);
    if (c == 'a') pointer_pull(0 - PULL, 0);
    if (c == 'd') pointer_pull(PULL, 0);
    if (k == UP) spider_size(num(120));
    if (k == DOWN) spider_size(0 - num(120));
    if (c == 'p' || c == ' ') {
        it[STILL] = !it[STILL]; it[HOLDS] = 0;
        if (it[STILL]) spider_tell((u8 *)"PAUSED", num(2200));
        else spider_tell((u8 *)"GOING ON", num(2200));
    }
    if (c == 'h') {
        it[MAY_GRAB] = !it[MAY_GRAB]; it[HOLDS] = 0;
        if (it[MAY_GRAB]) spider_tell((u8 *)"HIJACK: ON (pull twice to escape)", num(2200));
        else spider_tell((u8 *)"HIJACK: OFF", num(2200));
    }
    return 0;
}

// mouse_pull: the pointer it hunts is your real one, when you have a touchpad or a mouse. While it holds the pointer you have to
// pull: each 80 dots count like one key.
// 1 = the right button: leave.
u64 pulled_x, pulled_y;
u64 mouse_pull(u64 ms)
{
    pointer_x = dot_of(it[POINT_X]); pointer_y = dot_of(it[POINT_Y]); u64 x = pointer_x;
    u64 y = pointer_y; u64 k = pointer_look(ms);
    if (!k) return 0;
    typed = 1; if (k == P_RIGHT) return 1; if (k == P_UP) spider_size(num(120)); if (k == P_DOWN) spider_size(0 - num(120));
    if (it[HOLDS]) {
        pulled_x = pulled_x + pointer_x - x; pulled_y = pulled_y + pointer_y - y;
        if (size_(pulled_x) + size_(pulled_y) > 80) { pointer_pull(pulled_x, pulled_y); pulled_x = 0; pulled_y = 0; }
        return 0;
    }
    pulled_x = 0; pulled_y = 0; it[ALONE] = 0;
    if (pointer_x != x || pointer_y != y) {
        it[POINT_X] = pointer_x * ONE; it[POINT_Y] = pointer_y * ONE; it[PULL_X] = it[POINT_X];
        it[PULL_Y] = it[POINT_Y];
    }
    return 0;
}

// speed_note: how fast it is on this PC, for the report Golem sends when a new Spider has opened. Written once.
u64 pictures, pictures_from;
void speed_note()
{
    if (pictures < 60 || exists((u8 *)"spider\\speed.txt")) return;
    u8 t[100]; t[0] = 0; u64 ms = (ticks() - pictures_from) / ticks_ms + 1;
    add_number(t, pictures * 1000 / ms, 0); add(t, (u8 *)" pictures a second, on a screen of ");
    add_number(t, wide_, 0); add(t, (u8 *)" by "); add_number(t, high, 0); add(t, (u8 *)" dots.\n");
    write_file((u8 *)"spider\\speed.txt", t, length(t));
}

// spider_says: write on the desk what we want from Golem, and tidy up.
u64 spider_says(u64 wants)
{
    speed_note(); pointer_end(); put64((u64)desk + DESK_WANTS, wants); put64((u64)desk + DESK_TYPED, typed); desk[DESK_LINE] = 0;
    if (wants == WANTS_NEEDLE) it[THERE] = 0;              // you left it: the next one is a new one
    copy(desk + DESK_SPIDER, (u8 *)it, IT_SIZE * 8); draw_end(); give(grid); give((u8 *)row_left);
    give((u8 *)row_right); give((u8 *)watch); color(NORMAL); ask(screen, 64, screen, 1, 0, 0, 0, 0);
    if (key_timer) ask(boot, 112, key_timer, 0, 0, 0, 0, 0);
    rest_end();
    files_end();                                          // (both parts of the pendrive)
    return 0;
}

// efi_main: here Spider begins, each time it is opened. Is there really a desk? Was there a spider already? Then go round.
u64 efi_main(u64 handle, u64 table)
{
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88); screen_join();
    if (!files_start()) return 1;
    desk = (u8 *)get64(me + 56); if (get32(me + 48) < 8192 || !desk || !same_bytes(desk, (u8 *)"NEEDLE-1", 8)) return 1;
    if (get64((u64)desk + DESK_PLAY)) play = (u64)desk + DESK_PLAY;
    if (!draw_start() || !watch_start()) return 1;
    ground_wide = wide_; ground_high = high; if (!letters_start()) return 1;
    // The empty lines at the bottom, under the picture: white too, if everything is. (0 = the firmware fills a piece of the
    // screen with one colour.)
    if (get64((u64)desk + DESK_FACE)) {
        u8 white[8]; fill(white, 255, 8);
        firmware_function go = (firmware_function)get64(picture + 16);
        go(picture, (u64)white, 0, 0, 0, 0, high, wide_, lines_free * 19, 0);
    }
    p_own = 1; turn_start(); dice = ticks() | 1; ask(screen, 64, screen, 0, 0, 0, 0, 0);
    copy((u8 *)it, desk + DESK_SPIDER, IT_SIZE * 8);
    if (it[THERE] != VERSION) {
        spider_new(wide_ * ONE / 4, times(high * ONE, num(650))); it[POINT_X] = wide_ * ONE / 2;
        it[POINT_Y] = high * ONE / 2; it[PULL_X] = it[POINT_X]; it[PULL_Y] = it[POINT_Y];
        it[MAY_GRAB] = 1;
        spider_tell((u8 *)"Esc: leave   mouse or W A S D: run from it   H: may it grab?   P: pause   up, down: size", num(4200));
    }
    delete((u8 *)"spider\\trying"); alarm_clock(0);         // it works: the note may go, and the alarm clock too
    u64 last = ticks(); u64 next = last; u64 idle = last; pictures_from = last; typed = 0;
    while (1) {
        if (play_over()) return spider_says(WANTS_LOOK);
        u64 k = key_now();
        while (k) { typed = 1; idle = ticks(); if (spider_key(k)) return spider_says(WANTS_NEEDLE); k = key_now(); }
        // after a stop it goes on where it was
        u64 now = ticks(); u64 ms = (now - last) / ticks_ms; last = last + ms * ticks_ms; if (ms > 50) ms = 50;
        if (mouse_pull(ms)) return spider_says(WANTS_NEEDLE); if (pointer_here() && !p_still) idle = now;
        hunt(ms * ONE / 1000); picture_draw(); pictures++;
        u64 wait = get64((u64)desk + DESK_WAIT); if (wait && (ticks() - idle) / ticks_ms > wait) return spider_says(WANTS_LOOK);
        if (it[STILL] && !message_time) {                  // paused: nothing moves, so the processor may rest until a key comes
            if (wait) k = key_within(wait); else k = key();
            if (!k) return spider_says(WANTS_LOOK);
            typed = 1; if (spider_key(k)) return spider_says(WANTS_NEEDLE);
            last = ticks(); idle = last; next = last; pictures = 0; pictures_from = last; continue;
        }
        next = next + ticks_ms * 16; if (ticks() > next) next = ticks();
        while (ticks() < next) pause(1);
    }
}
