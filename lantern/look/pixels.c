// lantern/look/pixels.c: drawing on the screen
//
// The picture is made in ordinary memory, and the firmware puts it on the screen. (Writing into the screen's own memory ourselves
// is quicker, but on the Dell it never reached the glass: the processor kept it in its fast memory.) Only what is different from
// the last picture is handed over: for every strip of 16 lines of dots, the part between the first and the last dot that changed.
//
// The picture is a grid of dots. A dot is one grain of sand: one pixel (on a very big screen 2 by 2). It is one byte: 0 is black,
// 255 is white. Words and pictures are laid out in cells: a cell is 2 by 2 dots. The lines of text at the bottom, and the empty
// lines under them, are not a part of the grid.

u8 name_picture[16] = { 0xde, 0xa9, 0x42, 0x90, 0xdc, 0x23, 0x38, 0x4a, 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a };
u64 picture;                                               // the firmware's list for the picture
u64 screen_wide, screen_high, line_size;                   // in pixels; line_size is in bytes
u64 to_pixels;                                             // our copy of the picture, in pixels
u64 pair;                                                  // how many pixels a dot is wide (1, or 2 on a very big screen)
u64 wide_, high;                                           // the grid: how many cells
u64 fine_wide, fine_high;                                  // the same in dots
// the search bar: its line of text, where the sand ends above it, and the lower edge of its box (in dots)
u64 bar_row, bar_top, bar_base;
u64 floor_line;                                            // where the wall ends and the floor begins (in dots)
u64 sand_left;                                             // the sand stays to the right of this dot (0 = everywhere)
u64 left_;                                                 // the few pixels left over at the side, so the grid is in the middle
u8 *cells; u8 *shown;  // the picture being made, and the one on the screen (a byte for each dot)
u64 shade[256];                                            // the colour of each brightness, twice (two pixels at once)
enum { LETTER_HIGH = 19 };                                 // how many pixels high the firmware's letters are

// hand_over_: op 2 = put this part of our copy on the screen; op 1 = the other way round. (x, y, wide and high in pixels.)
void hand_over_(u64 op, u64 x, u64 y, u64 w, u64 h)
{
    firmware_function go = (firmware_function)get64(picture + 16);
    go(picture, to_pixels, op, x, y, x, y, w, h, line_size);
}

// pixels_start: find the screen, and work out the grid. 0 = this PC has no picture we can draw.
u64 pixels_start()
{
    if (ask(boot, 320, (u64)name_picture, 0, (u64)&picture, 0, 0, 0)) return 0;
    u64 mode = get64(picture + 24); u64 about = get64(mode + 8); 
    screen_wide = get32(about + 4); screen_high = get32(about + 8); line_size = screen_wide * 4;
    if (screen_wide < 640 || screen_high < 400) return 0;
    to_pixels = (u64)take(line_size * screen_high); if (!to_pixels) return 0;
    pair = 1; if (screen_wide > 2000) pair = 2;
    // The grid has to begin at the edge of a letter. show_cells always writes eight dots at once: if some of them were sand and
    // the rest a letter, every moving grain beside a text would wipe a piece out of its first letter. (On the Dell, 1366 dots
    // wide, it was one dot off, and just that happened.)
    left_ = 0; if (screen_wide > columns * 8) left_ = (screen_wide - columns * 8) / 2 % 8;
    wide_ = (screen_wide - left_) / (pair * 2) / 8 * 8;    // 8 cells are looked at together
    // The text: all_rows lines in the middle of the screen's height. The sand ends above the last three we use.
    u64 over = 0; if (screen_high > all_rows * LETTER_HIGH) over = (screen_high - all_rows * LETTER_HIGH) / 2;
    high = (over + (rows - 3) * LETTER_HIGH) / (pair * 2);
    fine_wide = wide_ * 2; fine_high = high * 2;
    bar_row = rows - 5; bar_top = ((over + bar_row * LETTER_HIGH) / pair - 18) / 16 * 16;
    bar_base = (over + (bar_row + 1) * LETTER_HIGH) / pair + 5; floor_line = bar_top - 44;
    cells = take(fine_wide * fine_high + 8); shown = take(fine_wide * fine_high + 8); if (!cells || !shown) return 0;
    // (1 is never used) nothing is on the screen yet, so the first time everything is drawn
    fill(shown, 1, fine_wide * fine_high);
    return 1;
}

// ONLY BLACK AND ONLY WHITE. Two faces. Shadow: black, with white sand. Paper: white, with black sand.
u64 paper;                                                 // 1 = the paper face
// ink_plain: the colour for ordinary text.   ink_bright: for bright text. Both follow the face: white on black, or black on
// white.
u64 ink_plain() { return NORMAL; }  // ordinary text, and the text that matters: both come out white (or black on paper)
// ink_bright: the colour of a text that is to be noticed.
u64 ink_bright() { return BRIGHT; }
// set_shades: the 256 steps from black to white, ready for the screen. On white paper they are the other way round.
void set_shades()
{
    for (u64 i = 0; i < 256; i++) {
        u64 c = i << 16 | i << 8 | i;
        if (paper) c = 0xffffff - c;
        shade[i] = c | c << 32;
    }
}
// WHAT IS BEHIND THE SAND: usually nothing, only black. But when a room of Mantle's waits, it's the last picture that the room
// showed, four times darker (mantle/view/typing.c made it): Lantern lies over it.
// Each dot without sand shows the dot of that picture.
u64 behind;  // where it is, as big as the screen, 4 bytes for each dot. 0 = there is none
// behind_look: there's such a picture: take it, and draw it under the sand from now on.
void behind_look(u64 at)
{
    behind = 0;
    if (at && !paper && get64(at + 8) == screen_wide && get64(at + 16) == screen_high) behind = at + 24;
}
// behind_dot: the dot of the picture that lies behind the sand (the last one of a room that waits).
u64 behind_dot(u64 x, u64 y) { return get32(behind + y * line_size + x * 4); }
// behind_eight: eight dots of the grid over the picture behind, at x and y; "a" says which of them are black.
void behind_eight(u8 *a, u64 x, u64 y)                     // eight dots of the grid, of which these are black
{
    for (u64 k = 0; k < 8; k++) if (!a[k]) for (u64 l = 0; l < pair; l++) for (u64 i = 0; i < pair; i++) {
        u64 b = left_ + (x + k) * pair + i;
        put32(to_pixels + (y * pair + l) * line_size + b * 4, behind_dot(b, y * pair + l));
    }
}
// wipe: the whole screen in the colour of the face. (The firmware's own "clear" can only do grey for the paper.)
u64 wipes;                                                 // how often, so a page knows that its text is gone
void wipe()
{
    wipes++;
    u64 *p = (u64 *)to_pixels; u64 n = line_size * screen_high / 8; for (u64 i = 0; i < n; i++) p[i] = shade[0];
    if (behind) copy((u8 *)p, (u8 *)behind, line_size * screen_high);
    clear(); hand_over_(2, 0, 0, screen_wide, screen_high);
    fill(shown, 0, fine_wide * fine_high);                 // so nothing has to be drawn where there's no sand
}
// edges_clear: Lantern closes. The firmware's text doesn't reach the very edges of the screen (on the Dell a strip of a few dots
// at every side), so nobody would wipe our sand away there. We do.
u64 edge_shade;                                            // in this colour
// edge_clear: one such strip, in one colour.
void edge_clear(u64 x, u64 y, u64 w, u64 h)
{
    if (!w || !h) return;
    for (u64 b = y; b < y + h; b++) for (u64 a = x; a < x + w; a++) put32(to_pixels + b * line_size + a * 4, edge_shade);
    hand_over_(2, x, y, w, h);
}
// edges_clear: wipe the strips round the text, where the firmware never writes. plain: 1 = the black screen where you type comes
// next, so they get black too (a white frame stayed around it, when the face was white).
void edges_clear(u64 plain)
{
    edge_shade = shade[0]; if (plain) edge_shade = 0;
    u64 a = 0; if (screen_wide > columns * 8) a = (screen_wide - columns * 8) / 2;
    u64 b = 0; if (screen_high > all_rows * LETTER_HIGH) b = (screen_high - all_rows * LETTER_HIGH) / 2;
    edge_clear(0, 0, screen_wide, b); edge_clear(0, screen_high - b, screen_wide, b);
    edge_clear(0, 0, a, screen_high); edge_clear(screen_wide - a, 0, a, screen_high);
}
// set_face: black or white: change the paper, and wipe.
void set_face(u64 paper_) { paper = paper_; if (paper) behind = 0; color(BRIGHT); set_shades(); wipe(); }
// pure_text: the firmware writes its letters grey or white on black. This takes a piece of a line of text (in letters) and makes
// every dot of it pure black or pure white; "turned" gives the line you're on, the other way round.
u64 thin;  // 0 = whole letters; 1, 2 ... = only some of their dots, so they look faint
// text_over: how many dots lie above the first line of the firmware's text.
u64 text_over() { if (screen_high > all_rows * LETTER_HIGH) return (screen_high - all_rows * LETTER_HIGH) / 2; return 0; }
// pure_text: make a line of text purely black and white: the firmware writes its letters in grey. The colours are swapped here if
// the line is turned round.
void pure_text(u64 x, u64 y, u64 wide, u64 turned)
{
    u64 left = 0; if (screen_wide > columns * 8) left = (screen_wide - columns * 8) / 2;
    u64 a = left + x * 8; u64 b = text_over() + y * LETTER_HIGH; u64 w = wide * 8;
    if (a + w > screen_wide || b + LETTER_HIGH > screen_high) return;
    hand_over_(1, a, b, w, LETTER_HIGH); u64 other = paper != turned;
    for (u64 l = 0; l < LETTER_HIGH; l++) {
        u8 *p = (u8 *)(to_pixels + (b + l) * line_size + a * 4);
        for (u64 i = 0; i < w; i++) {
            u64 c = 0; u64 letter = p[i * 4 + 1] > 80;
            if (thin && (i + l * 2) % (thin + 1)) letter = 0;
        if (letter != other) c = 0xffffff; else if (behind) c = behind_dot(a + i, b + l); put32((u64)p + i * 4, c); } }
    hand_over_(2, a, b, w, LETTER_HIGH);
}

// dot: one dot, if x, y is on the grid.   ink: 255 = we draw sand, 0 = we take it away.
u64 ink;
void dot(u64 x, u64 y) { if (x < fine_wide && y < fine_high) cells[y * fine_wide + x] = (u8)ink; }

// THE LAMP, near by: grains that lie so close to the diamond glow. (Its light on the wall, and the shadows, are in
// lantern/look/light.c.)
enum { LAMP = 44 };                                        // how many cells it reaches
u8 lamp_shape[7921];                                       // 89 by 89
u64 lamp_beat;                                             // it breathes: how bright it is now, of 16
u64 lamp_on, lamp_x, lamp_y;                               // is it lit, and where it is, in 16ths of a cell
// lamp_start: work out how strongly a grain glows, for each distance from the diamond.
void lamp_start()
{
    for (u64 y = 0; y < 89; y++) for (u64 x = 0; x < 89; x++) {
        u64 a = x - LAMP; u64 b = y - LAMP; u64 d = a * a + b * b; u64 l = 0;
        // brightest in the middle, soft at the edge
        if (d < LAMP * LAMP) { l = (LAMP * LAMP - d) * 256 / (LAMP * LAMP); l = l * l >> 8; l = l * 58 >> 8; }
        lamp_shape[y * 89 + x] = (u8)l;
    }
}
// nearer: a step from a to b, a sixth of the way.
u64 nearer(u64 a, u64 b) { if (b > a) return a + (b - a + 5) / 6; return a - (a - b + 5) / 6; }
// fill_grid: make a whole grid black, 8 dots at a time.
void fill_grid(u8 *to) { u64 *a = (u64 *)to; u64 n = fine_wide * fine_high / 8; for (u64 i = 0; i < n; i++) a[i] = 0; }

// show_cells: put the picture on the screen. Eight dots are compared at once; where they're the same as before, nothing is done.
// In a strip of 16 lines there can be several changed pieces; pieces that are far apart are handed over one by one, so the quiet
// part between them costs nothing.
enum { GAP = 12 };                                         // far apart: so many times 8 dots
u8 touched[600];                                           // for each 8 dots of the strip: did something change?
void show_cells()
{
    u64 *now = (u64 *)cells; u64 *old = (u64 *)shown; u64 n = fine_wide / 8; u64 size = pair; if (n > 590) return;
    for (u64 strip = 0; strip < fine_high; strip = strip + 16) {
        u64 end = strip + 16; if (end > fine_high) end = fine_high;
        u64 any = 0;
        for (u64 y = strip; y < end; y++) {
            u64 *a_ = now + y * n; u64 *b_ = old + y * n; u64 line = to_pixels + y * size * line_size + left_ * 4;
            for (u64 i = 0; i < n; i++) {
                u64 v = a_[i]; u64 new_ = v ^ b_[i]; if (!new_) continue;      // new_: which of the eight are different
                b_[i] = v; touched[i] = 1; any = 1; u8 *a = (u8 *)(a_ + i);
                for (u64 l = 0; l < size; l++) {
                    u64 *q = (u64 *)(line + l * line_size + i * 8 * size * 4);
                    if (pair == 1) {
                        for (u64 k = 0; k < 4; k++) q[k] = (shade[a[k * 2]] & 0xffffffff) | shade[a[k * 2 + 1]] << 32;
                    } else {
                        for (u64 k = 0; k < 8; k++) if (new_ >> k * 8 & 255) q[k] = shade[a[k]];
                    }
                }
                // (two pixels a dot: eight dots are two letters, so here only the different ones)
                if (behind) behind_eight(a, i * 8, y);
            }
        }
        if (!any) continue;
        u64 i = 0;
        while (i < n) {
            if (!touched[i]) { i++; continue; }
            u64 first = i; u64 last = i; while (i < n && i <= last + GAP) { if (touched[i]) { last = i; touched[i] = 0; } i++; }
            hand_over_(2, left_ + first * 8 * size, strip * size, (last - first + 1) * 8 * size, (end - strip) * size);
        }
    }
}
