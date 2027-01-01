// drivers/pointer/arrow.c: the arrow: how it looks, and how it's put on the screen
// (It goes on in drivers/pointer/mouse.c, drivers/pointer/moves.c.)
//
// The pointer: a small sign that follows the touchpad or a mouse
//
// Lantern and Needle use it. They wait for a key with pointer_wait (or ask pointer_look between two pictures), and get one more
// kind of "key" back:
//   P_CLICK   the left button went down      P_DRAG   it moved with the button held      P_MOVE   it only moved (just for who asks for it)
//   P_UP, P_DOWN   the wheel               P_RIGHT  the right button: back, like Esc (but in a text it does nothing, so nobody leaves one by mistake)
// Where it is then stands in pointer_x and pointer_y, in dots of the screen.
//
// WHERE THE MOVES COME FROM, the first one that is there:
//   1. the touchpad, through our own driver (drivers/touch/finger.c)
//   2. the firmware's own mouse, if this PC's firmware has one
//   3. a USB mouse, asked by ourselves: the firmware only carries the question ("any news?") and the answer. Every mouse knows one simple language
//      for that (the "boot" way): one byte for the buttons, one for how far to the side, one for how far down, and often one for the wheel
// The touchpad and one mouse work at the same time.
//
// pointer_here: is it on the screen now?
// IT LIES over everything. What is under it is copied first and put back before anything is drawn there, so nothing gets a hole.
// It comes when you move, and goes when you type or leave it alone for three seconds.

enum { P_CLICK = 1000, P_DRAG = 1001, P_MOVE = 1002, P_UP = 1003, P_DOWN = 1004, P_RIGHT = 1005 };
enum { P_WIDE = 31, P_HIGH = 31 };
u64 p_goes = 3000;  // the arrow goes away after so many thousandths of a second (a setting)
u8 name_dots[16] = { 0xde, 0xa9, 0x42, 0x90, 0xdc, 0x23, 0x38, 0x4a, 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a };
u64 p_screen, p_ready;  // the firmware's picture part; 0 = not begun, 1 = it works, 2 = it can't
u64 pointer_x, pointer_y, p_most_x, p_most_y;              // where it points; the last place at the right and at the bottom
u64 p_screen_w, p_screen_h;
// what lies under it, the arrow, is it on the screen, and where was it drawn
u8 *p_under; u8 *p_dots; u64 p_shown, p_at_x, p_at_y;
u64 p_own;                                                 // 1 = somebody else draws it now (needle/own/bigspider.c)
u64 p_buttons;                                             // which buttons are down (1 left, 2 right)
u64 p_still;                                               // how long it has been lying still, in thousandths of a second

// WHAT IT LOOKS LIKE. In Lantern it's the lantern itself: the diamond that otherwise stands beside a word. In Needle it's a
// spider that walks, with its head at the place you point at (his wish, 24 Dec, 12:46). It is made as a mask: for each dot 0 =
// what is under it shows, 1 = black, 2 = white.
enum { P_ARROW = 0, P_LANTERN = 1, P_SPIDER = 2 };
u64 p_looks; u64 p_walk;                                   // which of them; and how far it has walked, for the spider's legs
u8 p_mask[961];                                            // P_WIDE times P_HIGH
// p_hot_x: which dot of the picture is the one that points, from left to right.   p_hot_y: from top to bottom.
u64 p_hot_x() { if (p_looks) return P_WIDE / 2; return 0; }              // which of its dots points
// p_hot_y: how far below the top edge of the little picture the pointer really points.
u64 p_hot_y() { if (p_looks == P_LANTERN) return P_HIGH / 2; if (p_looks == P_SPIDER) return 6; return 0; }
// p_dot: one white dot of the pointer's picture. (1 is its black edge, 2 is white.)
void p_dot(u64 x, u64 y) { if (x < P_WIDE && y < P_HIGH) p_mask[y * P_WIDE + x] = 2; }
// p_line: a line of white dots, in 16 steps.
void p_line(u64 x, u64 y, u64 to_x, u64 to_y)
{
    for (u64 i = 0; i <= 16; i++) p_dot((x * (16 - i) + to_x * i + 8) / 16, (y * (16 - i) + to_y * i + 8) / 16);
}
// p_make: draw the pointer: a lantern, a spider or an arrow, as white dots, and then a black edge round them, so that it can be
// seen on white too.
void p_make()
{
    fill(p_mask, 0, 961); u64 m = P_WIDE / 2;
    if (p_looks == P_LANTERN) for (u64 y = 0; y < P_HIGH; y++) for (u64 x = 0; x < P_WIDE; x++) {
        // The same diamond as in the menu: a firm edge, a dark line, and inside it sand.
        u64 a = x - m; if (a >> 63) a = 0 - a; u64 b = y - m; if (b >> 63) b = 0 - b; u64 d = a + b;
        if (d <= 15) p_mask[y * P_WIDE + x] = 1;
        if ((d >= 12 && d <= 14) || (d < 10 && ((x + y) % 2 == 0 || d < 5))) p_mask[y * P_WIDE + x] = 2;
    }
    if (p_looks == P_SPIDER) {
        // Eight legs: a hip at the body, a knee outside, a foot. Four step forward while the other four stand, as real ones do.
        u64 step = p_walk / 5 % 4; u64 swing = 1; if (step == 1) swing = 2; if (step == 3) swing = 0;
        for (u64 l = 0; l < 4; l++) for (u64 side = 0; side < 2; side++) {
            u64 mine = swing;
            if ((l + side) % 2) mine = 2 - swing;
            u64 hip = 10 + l; u64 knee = 5 + l * 5 + mine - 1;
            if (l > 1) knee = 8 + l * 4 + mine - 1;
            u64 foot = 1 + l * 8 + mine;
            if (l == 3) foot = 26 + mine;
            u64 far_ = 10; if (l == 1 || l == 2) far_ = 11; u64 out_ = far_ + 3;
            if (side) {
                p_line(m + 2, hip, m + far_ - 2, knee); p_line(m + far_ - 2, knee, m + out_, foot);
            } else {
                p_line(m - 2, hip, m - far_ + 2, knee); p_line(m - far_ + 2, knee, m - out_, foot);
            }
        }
        // The head, with two claws that point, and the big back part.
        for (u64 y = 0; y < P_HIGH; y++) for (u64 x = 0; x < P_WIDE; x++) {
            u64 a = x - m; if (a >> 63) a = 0 - a; u64 b = y - 11; if (b >> 63) b = 0 - b; if (a * a + b * b <= 10) p_dot(x, y);
            b = y - 18; if (b >> 63) b = 0 - b; if (a * a * 3 / 2 + b * b <= 26) p_dot(x, y);
        }
        p_line(m - 2, 9, m - 1, 6); p_line(m + 2, 9, m + 1, 6);
        // Everything gets a black edge, so it can be seen on white letters too.
        for (u64 y = 0; y < P_HIGH; y++) for (u64 x = 0; x < P_WIDE; x++) if (!p_mask[y * P_WIDE + x]) {
            u64 i = y * P_WIDE + x; u64 near_ = 0;
            if (x && p_mask[i - 1] == 2) near_ = 1;
            if (x + 1 < P_WIDE && p_mask[i + 1] == 2) near_ = 1;
            if (y && p_mask[i - P_WIDE] == 2) near_ = 1;
            if (y + 1 < P_HIGH && p_mask[i + P_WIDE] == 2) near_ = 1;
            if (near_) p_mask[i] = 1;
        }
        p_mask[17 * P_WIDE + m] = 1; p_mask[19 * P_WIDE + m - 1] = 1; p_mask[19 * P_WIDE + m + 1] = 1;      // a mark on its back
    }
    if (p_looks == P_ARROW) for (u64 y = 0; y < 18; y++) for (u64 x = 0; x < 12; x++) {
        u64 r = 0;
        if (x <= y && y < 12) {
            r = 2;
            if (!x || x == y || y == 11) r = 1;
        }
        if (y >= 11 && x >= 3 + (y - 11) / 2 && x < 7 + (y - 11) / 2) {
            r = 2;
            if (x == 3 + (y - 11) / 2 || x == 6 + (y - 11) / 2 || y == 17) r = 1;
        }
        p_mask[y * P_WIDE + x] = (u8)r;
    }
}

// p_carry: copy the little square under the pointer: 1 = from the screen into "dots", 2 = the other way.
u64 p_carry(u8 *dots, u64 how, u64 x, u64 y)               // 1 = from the screen into "dots", 2 = the other way
{
    firmware_function go = (firmware_function)get64(p_screen + 16); u64 w = P_WIDE; u64 h = P_HIGH;
    if (how == 1) return go(p_screen, (u64)dots, 1, x, y, 0, 0, w, h, 0); return go(p_screen, (u64)dots, 2, 0, 0, x, y, w, h, 0);
}
// pointer_hide: put back what lay under the pointer. Has to happen before anything else is drawn there.
void pointer_hide() { if (!p_shown) return; p_shown = 0; p_carry(p_under, 2, p_at_x, p_at_y); }
// pointer_show: draw the pointer where it is now: keep what lies there, and put the picture on it.
void pointer_show()
{
    if (p_ready != 1 || p_own || p_still >= p_goes) return;
    u64 x = pointer_x - p_hot_x(); u64 y = pointer_y - p_hot_y();
    if (p_shown && p_at_x == x && p_at_y == y) return;
    pointer_hide(); if (p_carry(p_under, 1, x, y)) return;
    copy(p_dots, p_under, P_WIDE * P_HIGH * 4); p_make();
    for (u64 i = 0; i < P_WIDE * P_HIGH; i++) {
        if (p_mask[i] == 1) put32((u64)p_dots + i * 4, 0);
        if (p_mask[i] == 2) put32((u64)p_dots + i * 4, 0xffffff);
    }
    p_at_x = x; p_at_y = y; p_shown = 1; p_carry(p_dots, 2, p_at_x, p_at_y);
}
