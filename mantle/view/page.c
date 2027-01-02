// mantle/view/page.c: a room that shows letters, over the whole screen
//
// A PC's text screen is 25 lines of 80 letters. The firmware can only write letters of one size, 8 dots wide and 19 high, so on
// the Dell such a room was a small box in the middle of the black. (His words, 27 Dec 2026: "make the screen bigger inside the
// mantle". Rooms with a picture fill the screen already, mantle/view/stretch.c.) So here the letters are painted, dot by dot, as
// big as the screen allows: on the Dell 17 dots wide and 27 high. "true shape yes" keeps the shape of an old screen, 4 to 3.
//
// WHOSE SHAPES? The firmware's own: once, before the first letter, a line with all of them is written at the top, and read back
// from the screen. If that doesn't work, it's the coarse ones that rooms get from us (rom_letters, mantle/view/letters.c).
//
// Everything is black or white, as before: a light ground turns a letter round. The lines and blocks that old programs draw their
// boxes with aren't letters, and the firmware has no answer for them here: they're drawn as what they are, lines and blocks.
//
// Without a screen that can show pictures it stays as it was: the firmware writes the letters (screen_draw,
// mantle/view/screen.c).

enum { SHAPE_WIDE = 8, SHAPE_HIGH = 19, SHAPES_FIRST = 33, SHAPES_MANY = 94 };
u8 page_shapes[1786];  // 94 letters from ! to ~, 19 rows each; the lowest bit is the dot at the left
u64 page_has;                                              // 1 = they are there
u64 letters_on;                                               // 1 = our screen shows letters painted here, 0 = something else
u64 cell_wide, cell_high, page_x, page_y;                  // how big one letter is, and where the first one begins
u64 page_blink;  // where the cursor stands on our screen now (its place + 1; 0 = nowhere)

u8 shown_[4000];                                           // what we showed last
// our_color: its sixteen colours as our three looks.
u64 our_color(u64 c) { if (c >> 4 & 7) return TURNED; if (c >> 3 & 1) return BRIGHT; return NORMAL; }
// screen_from: which place of the screen's memory is shown at the top left, counted in letters.
u64 screen_from() { u8 *s = (u8 *)parts + P_SCREEN; u64 at = (u64)s[12] << 8 | s[13]; if (at > 14384) at = 0; return at; }
// screen_letters: where its letters lie in its memory.
u8 *screen_letters() { return (u8 *)room_at + 0xb8000 + screen_from() * 2; }

// page_learn: get the shapes. The line is wiped afterwards, because the whole screen is painted next.
void page_learn()
{
    u8 w[200]; page_has = 1; fill(page_shapes, 0, 1786); u64 lit = 0;
    for (u64 i = 0; i < SHAPES_MANY; i++) put16((u64)w + i * 2, SHAPES_FIRST + i);
    put16((u64)w + SHAPES_MANY * 2, 0);
    if (columns > SHAPES_MANY && our_wide >= columns * SHAPE_WIDE && our_high >= all_rows * SHAPE_HIGH) {
        cursor(0, 0); color(NORMAL); ask(screen, 8, screen, (u64)w, 0, 0, 0, 0);
        // (the text stands in the middle of the screen, as in lantern/look/pixels.c)
        u64 x = (our_wide - columns * SHAPE_WIDE) / 2; u64 y = (our_high - all_rows * SHAPE_HIGH) / 2;
        firmware_function go = (firmware_function)get64(to_screen + 16);
        go(to_screen, (u64)picture_dots, 1, x, y, 0, 0, SHAPES_MANY * SHAPE_WIDE, SHAPE_HIGH, our_wide * 4);
        for (u64 i = 0; i < SHAPES_MANY; i++) for (u64 b = 0; b < SHAPE_HIGH; b++) for (u64 a = 0; a < SHAPE_WIDE; a++) {
            u64 dot_ = get32((u64)picture_dots + b * our_wide * 4 + (i * SHAPE_WIDE + a) * 4) >> 8 & 255;
            if (dot_ > 140) { page_shapes[i * SHAPE_HIGH + b] = (u8)(page_shapes[i * SHAPE_HIGH + b] | 1 << a); lit++; }
        }
    }
    // A letter has some 20 to 40 dots. Far fewer, or nearly everything lit: that wasn't our line.
    if (lit > SHAPES_MANY * 8 && lit < SHAPES_MANY * 80) return;
    fill(page_shapes, 0, 1786);
    for (u64 i = 0; i < SHAPES_MANY; i++) for (u64 b = 0; b < 14; b++) for (u64 a = 0; a < SHAPE_WIDE; a++)
        if (rom_letters[(i + 1) * 7 + b / 2] >> (7 - a) & 1) page_shapes[i * SHAPE_HIGH + b + 2] =
            (u8)(page_shapes[i * SHAPE_HIGH + b + 2] | 1 << a);
}

// page_arms: the signs from 179 to 218 are pieces of lines. Which way do they go? 1 = up, 2 = down, 4 = left, 8 = right. (Double
// lines are drawn as thick ones: 16.)
u8 page_arms[40] = { 3, 7, 23, 23, 22, 22, 23, 19, 22, 21, 21, 21, 6, 9, 13, 14, 11, 12, 15, 27, 27, 25, 26, 29, 30, 27, 28, 31, 29,
    29, 30, 30, 25, 25, 26, 26, 31, 31, 5, 10 };
// page_sign: is this dot of a cell lit, for a sign that is no letter? x, y: which dot of the cell.
u64 page_sign(u64 l, u64 x, u64 y)
{
    u64 low = y >= cell_high / 2; u64 far_ = x >= cell_wide / 2;
    if (l == 219) return 1;
    if (l == 220) return low;
    if (l == 223) return !low;
    if (l == 221) return !far_;
    if (l == 222) return far_;
    if (l == 176) return !(x % 4) && !(y % 4);
    if (l == 177) return (x / 2 + y / 2) & 1;
    if (l == 178) return x % 4 || y % 4;
    if (l < 179 || l > 218) return 0;
    u64 arms = page_arms[l - 179]; u64 thick = 1 + (arms >> 4);
    u64 in_x = x + thick >= cell_wide / 2 && x < cell_wide / 2 + thick;
    u64 in_y = y + thick >= cell_high / 2 && y < cell_high / 2 + thick;
    if (in_x && ((arms & 1 && !low) || (arms & 2 && low) || in_y)) return 1;
    return in_y && ((arms & 4 && !far_) || (arms & 8 && far_));
}
// page_dot: is this dot of letter l lit?
u64 page_dot(u64 l, u64 x, u64 y)
{
    if (l >= SHAPES_FIRST && l < SHAPES_FIRST + SHAPES_MANY)
        return page_shapes[(l - SHAPES_FIRST) * SHAPE_HIGH + y * SHAPE_HIGH / cell_high] >> (x * SHAPE_WIDE / cell_wide) & 1;
    if (l > 127) return page_sign(l, x, y);
    return 0;
}
// page_row: paint n letters of line y, from place x on. "at" is where the cursor is to be seen (its place + 1).
void page_row(u8 *now, u64 x, u64 y, u64 n, u64 at)
{
    for (u64 top = 0; top < cell_high; top = top + STRIP) {
        u64 many = cell_high - top; if (many > STRIP) many = STRIP;
        for (u64 k = 0; k < n; k++) {
            u8 *l = now + (y * 80 + x + k) * 2; u64 turned = our_color(l[1]) == TURNED; u64 here = at == y * 80 + x + k + 1;
            for (u64 b = 0; b < many; b++) {
                u64 to = (u64)picture_dots + b * our_wide * 4 + k * cell_wide * 4;
                u64 under = here && top + b + 4 >= cell_high && top + b + 1 < cell_high;
                for (u64 a = 0; a < cell_wide; a++) {
                    u64 lit = page_dot(l[0], a, top + b) || under; put32(to + a * 4, (lit != turned) * 0xffffff);
                }
            }
        }
        picture_hand(page_x + x * cell_wide, page_y + y * cell_high + top, n * cell_wide, many, 2);
    }
}
// page_fit: how big can a letter be, and where does the page lie? All around it is black.
void page_fit()
{
    u64 low = our_high; if (all_rows && rows < all_rows) low = our_high * rows / all_rows;
    cell_wide = our_wide / 80; cell_high = low / 25;
    if (may_shape() && low * 4 / 3 / 80 < cell_wide) cell_wide = low * 4 / 3 / 80;
    page_x = (our_wide - cell_wide * 80) / 2; page_y = (low - cell_high * 25) / 2;
    fill((u8 *)picture_dots, 0, 8); picture_hand(0, 0, our_wide, our_high, 0);
}
// line_until: over the room's last line lies Mantle's own, about the keys: until when (mantle/view/screen.c).
u64 line_until;
// page_draw: show what changed (or everything). 0 = this screen can't show pictures.
u64 page_draw(u64 all)
{
    if (!picture_open() || our_wide < 640) return 0;
    if (!page_has) page_learn();
    if (!letters_on) { letters_on = 1; page_blink = 0; all = 1; }
    if (all) page_fit();
    // The cursor: half a second there, half a second not. (The room can switch it off: bit 32 of number 10.)
    u8 *s = (u8 *)parts + P_SCREEN; u64 at = ((u64)s[14] << 8 | s[15]) - screen_from() + 1;
    if (at > 2000 || s[10] & 32 || ticks() / ticks_ms / 500 & 1) at = 0;
    u8 *now = screen_letters(); u64 was = page_blink; page_blink = at;
    for (u64 y = 0; y < 25; y++) for (u64 x = 0; x < 80;) {
        // letters beside each other go to the screen together
        u64 n = 0; while (x + n < 80) {
            u64 i = y * 80 + x + n; u64 same_ = now[i * 2] == shown_[i * 2] && now[i * 2 + 1] == shown_[i * 2 + 1];
            if (at != was && (i + 1 == at || i + 1 == was)) same_ = 0;
            if (same_ && !all) break;
            shown_[i * 2] = now[i * 2]; shown_[i * 2 + 1] = now[i * 2 + 1]; n++;
        }
        // (Mantle's own line about the keys lies over the last row for five seconds. After that everything is painted anew)
        if (n && !(line_until && y == 24)) page_row(shown_, x, y, n, at);
        x = x + n + 1;
    }
    return 1;
}
// whole_draw: what the room shows, over the whole screen: its picture, or its letters. 0 = this screen can only show letters of
// the firmware's.
u64 whole_draw(u64 all)
{
    if (!picture_look()) return page_draw(all);
    if (letters_on) { letters_on = 0; all = 1; }  // (there were letters: nothing of them may stay beside the picture)
    return picture_draw(all);
}
