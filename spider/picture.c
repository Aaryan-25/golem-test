// spider/picture.c: from the joints to a picture made of letters
//
// HOW IT WORKS, in two steps:
//   1. The spider is painted, very small, into a grid of brightness: one cell of the grid is a third of a letter wide. Nobody sees this picture.
//   2. For every letter's place on the screen, the four cells under it are added up. The brighter, the fuller the letter: from . to @
// So the shades come from the letters alone, and every dot on the screen is pure black or pure white. The letters stand on fixed
// places, so they don't tremble when the spider moves. How bright each part is, is the brightness its colour has in the original.

enum { DARK_RED = 43, DEEP_RED = 69, RED = 102, PINK = 169, GREY = 200, PALE = 240, WHITE = 248 };
enum { CELL_WIDE = 6, CELL_HIGH = 9, LETTERS = 12 };
// The letters . , : ; - ~ = + * # % @, each 6 dots wide and 9 high: the lowest bit is the dot at the top left. And from which sum
// on each is used.
u64 cell_letters[12] = { 0x6180000000, 0x86180000000, 0x6180186000, 0x86180186000, 0x1f000000, 0x356000000, 0x7c07c0000,
    0x411f104000, 0x54e7ce540, 0xa7ca29f280, 0x1968210b4c0, 0x781755751380 };
u64 bright_from[12] = { 57, 88, 144, 205, 269, 336, 405, 476, 550, 625, 702, 781 };
u64 ground_wide, ground_high;                              // how big the place is where it walks, in dots
u8 *grid; u64 grid_wide, grid_high, grid_most;             // the small picture, 0 (black) to 255 for each cell
u64 grid_x, grid_y;                                        // where on the screen its top left corner is
u64 *row_left, *row_right;                                       // for painting: how far a shape goes in each row

// letters_start: memory for it. 0 = there isn't enough.
u64 letters_start()
{
    grid_most = (ground_wide / CELL_WIDE + 2) * 2 * ((ground_high / CELL_HIGH + 2) * 2);
    grid = take(grid_most); row_left = (u64 *)take(ground_high * 8);
    row_right = (u64 *)take(ground_high * 8);
    return grid && row_left && row_right;
}

// on_grid_x: a place on the screen, as a place on the grid. (Two cells for the 6 dots of a letter, two for its 9 dots in height.)
u64 on_grid_x(u64 x) { return part(x - grid_x * ONE, 3); }
// on_grid_y: how high this place lies in the grid of the big spider.
u64 on_grid_y(u64 y) { return part((y - grid_y * ONE) * 2, 9); }
// grid_dot: a dot in that grid.
void grid_dot(u64 x, u64 y, u64 bright) { if (x < grid_wide && y < grid_high) grid[y * grid_wide + x] = (u8)bright; }

// PAINTING A SHAPE with corners, all bulging outwards: walk along its edge, and note for each row the leftmost and the rightmost
// place. Then fill everything in between.
u64 row_first, row_last;
// shape_start: begin a new shape.
void shape_start() { row_first = grid_high; row_last = 0; }
enum { NOWHERE = 1000000 };  // a row without any place yet: its left is far right, and its right far left
// row_empty: this row of the shape has nothing in it yet.
void row_empty(u64 y) { row_left[y] = NOWHERE; row_right[y] = 0 - NOWHERE; }
// shape_row: this row of the shape reaches at least to x.
void shape_row(u64 x, u64 y)
{
    if (y >= grid_high) return;
    if (row_first > row_last) { row_first = y; row_last = y; row_empty(y); }
    while (row_first > y) { row_first--; row_empty(row_first); }
    while (row_last < y) { row_last++; row_empty(row_last); }
    if (below(x, row_left[y])) row_left[y] = x;
    if (below(row_right[y], x)) row_right[y] = x;
}
// lower_part: a / b, rounded down, also below zero (the original rounds so).
u64 lower_part(u64 a, u64 b) { if (a >> 63) return 0 - (0 - a + b - 1) / b; return a / b; }
// shape_edge: from one corner to the next (whole cells).
void shape_edge(u64 x, u64 y, u64 to_x, u64 to_y)
{
    if (below(to_y, y)) { u64 t = x; x = to_x; to_x = t; t = y; y = to_y; to_y = t; }
    u64 n = to_y - y; if (n > 4000) return;
    shape_row(x, y); shape_row(to_x, to_y); if (!n) return;
    for (u64 i = 1; i < n; i++) shape_row(x + lower_part((to_x - x) * i, n), y + i);
}
// shape_fill: fill the shape, row by row, from its left edge to its right one.
void shape_fill(u64 bright)
{
    for (u64 y = row_first; y <= row_last && y < grid_high; y++) {
        u64 a = most_(row_left[y], 0); u64 b = row_right[y];
        if (b >> 63) continue;
        if (b >= grid_wide) b = grid_wide - 1;
        for (u64 x = a; x <= b; x++) grid[y * grid_wide + x] = (u8)bright;
    }
}

// leg_piece: a piece of a leg: it goes from place p to place q, and is "thick" at the start and "thin" at the end (half of it, in
// cells).
void leg_piece(u64 p, u64 q, u64 thick, u64 thin, u64 bright)
{
    u64 x = on_grid_x(place_x[p]); u64 y = on_grid_y(place_y[p]); u64 u = on_grid_x(place_x[q]);
    u64 v = on_grid_y(place_y[q]); u64 l = far_(u - x, v - y);
    if (l < ONE / 2) return;
    u64 a = 0 - over(v - y, l); u64 b = over(u - x, l); u64 cx[4]; u64 cy[4];
    cx[0] = dot_of(x + times(a, thick)); cy[0] = dot_of(y + times(b, thick));
    cx[1] = dot_of(u + times(a, thin)); cy[1] = dot_of(v + times(b, thin));
    cx[2] = dot_of(u - times(a, thin)); cy[2] = dot_of(v - times(b, thin));
    cx[3] = dot_of(x - times(a, thick)); cy[3] = dot_of(y - times(b, thick));
    shape_start(); for (u64 i = 0; i < 4; i++) shape_edge(cx[i], cy[i], cx[(i + 1) & 3], cy[(i + 1) & 3]); shape_fill(bright);
}
// ball: a round spot, "r" cells from its middle to its edge.
void ball(u64 p, u64 r, u64 bright)
{
    u64 x = dot_of(on_grid_x(place_x[p])); u64 y = dot_of(on_grid_y(place_y[p]));
    for (u64 j = 0; j < r * 2; j++) for (u64 i = 0; i < r * 2; i++) {
        u64 a = size_(i * 2 + 1 - r * 2); u64 b = size_(j * 2 + 1 - r * 2);
        if (a * a + b * b <= (r * 2 - 1) * (r * 2 - 1) + 1) grid_dot(x + i - r, y + j - r, bright);
    }
}
// egg: a part of the body: an oval around a place, so long and so wide, turned this way, with this many corners.   "rim": only
// its edge, this many cells thick (0 = the whole of it).
void egg(u64 p, u64 way, u64 long_, u64 wide_half, u64 corners, u64 rim, u64 bright)
{
    u64 c = cos_(way); u64 s = sin_(way); u64 was_x = 0; u64 was_y = 0;
    long_ = times(long_, it[BIG]); wide_half = times(wide_half, it[BIG]); shape_start();
    for (u64 i = 0; i <= corners; i++) {
        u64 a = TURN * (i % corners) / corners; u64 l = times(cos_(a), long_); u64 w = times(sin_(a), wide_half);
        u64 x = dot_of(on_grid_x(place_x[p] + times(l, c) - times(w, s)));
        u64 y = dot_of(on_grid_y(place_y[p] + times(l, s) + times(w, c)));
        if (i && !rim) shape_edge(was_x, was_y, x, y);
        if (i && rim) {                                    // the edge: a line in the grid
            u64 dx = x - was_x; u64 dy = y - was_y; u64 n = size_(dx); u64 flat = 1;
            if (size_(dy) > n) {
                n = size_(dy); flat = 0;
            }
            for (u64 k = 0; k <= n && n < 4000; k++) {
                u64 u = x; u64 v = y;
                if (n) {
                    u = was_x + part(dx * k, n); v = was_y + part(dy * k, n);
                }
                grid_dot(u, v, bright);
                if (rim > 1) {
                    if (flat) grid_dot(u, v + 1, bright); else grid_dot(u + 1, v, bright);
                }
            }
        }
        was_x = x; was_y = y;
    }
    if (!rim) shape_fill(bright);
}
// hourglass_half: the mark on the back: a triangle from the middle of it to one end.
void hourglass_half(u64 p)
{
    u64 a = 0 - times(sin_(it[TAIL]), it[BIG] * 16); u64 b = times(cos_(it[TAIL]), it[BIG] * 16);
    u64 x = place_x[p]; u64 y = place_y[p];
    u64 mx = dot_of(on_grid_x(down(place_x[P_MARK_FRONT] + place_x[P_MARK_BACK], 1)));
    u64 my = dot_of(on_grid_y(down(place_y[P_MARK_FRONT] + place_y[P_MARK_BACK], 1)));
    u64 ax = dot_of(on_grid_x(x + a)); u64 ay = dot_of(on_grid_y(y + b));
    u64 bx = dot_of(on_grid_x(x - a)); u64 by = dot_of(on_grid_y(y - b));
    shape_start(); shape_edge(mx, my, ax, ay); shape_edge(ax, ay, bx, by); shape_edge(bx, by, mx, my); shape_fill(RED);
}

// grid_place: how big must the small picture be, and where? Around all joints, with some room. 0 = nothing of the spider is on
// the screen.
u64 grid_place()
{
    u64 x = place_x[P_WAIST + 1]; u64 to_x = x; u64 y = place_y[P_CHEST]; u64 to_y = y;
    for (u64 p = P_CHEST; p < P_COUNT; p++) {
        if (p > P_BELLY && (p < P_LEGS || (p - P_LEGS) % 5 < 2)) continue;
        x = least(x, place_x[p]); to_x = most_(to_x, place_x[p]); y = least(y, place_y[p]); to_y = most_(to_y, place_y[p]);
    }
    u64 room_ = it[BIG] * 78 >> 16; x = most_(0, dot_of(x) - room_);
    y = most_(0, dot_of(y) - room_); to_x = least(ground_wide, dot_of(to_x) + room_);
    to_y = least(ground_high, dot_of(to_y) + room_);
    if (!below(x, to_x) || !below(y, to_y)) return 0;
    grid_x = x / CELL_WIDE * CELL_WIDE; grid_y = y / CELL_HIGH * CELL_HIGH;
    grid_wide = (to_x - grid_x + CELL_WIDE - 1) / CELL_WIDE * 2;
    grid_high = (to_y - grid_y + CELL_HIGH - 1) / CELL_HIGH * 2;
    return grid_wide * grid_high <= grid_most;
}

// spider_paint: the whole spider into the grid, from the back to the front: what comes later covers what was there.
void spider_paint()
{
    fill(grid, 0, grid_wide * grid_high); u64 big = it[BIG];
    for (u64 n = 0; n < 8; n++) {  // the legs: a dark one, a bright thinner one over it, and a spot at the knee and the claw
        u64 p = P_LEGS + n * 5; u64 w = num(leg_thick[n / 2]); w = times(w, big);
        leg_piece(p, p + 1, times(num(2300), w), times(num(1900), w), DEEP_RED);
        leg_piece(p, p + 1, times(num(1200), w), w, GREY);
        leg_piece(p + 1, p + 2, times(num(2400), w), times(num(1600), w), DEEP_RED);
        leg_piece(p + 1, p + 2, times(num(1400), w), times(num(900), w), PALE);
        leg_piece(p + 2, p + 3, times(num(1800), w), times(num(1100), w), DEEP_RED);
        leg_piece(p + 2, p + 3, times(num(950), w), times(num(550), w), GREY);
        leg_piece(p + 3, p + 4, times(num(1250), w), times(num(450), w), RED);
        ball(p + 2, most_(2, times(num(1900), w) >> 16), RED); ball(p + 2, most_(1, times(num(850), w) >> 16), WHITE);
        u64 flash = it[LEGS + n * LEG + FLASH]; u64 b = RED; if (flash > num(350)) b = PINK;
        ball(p + 4, most_(1, times(num(1300) + times(flash, num(1200)), w) >> 16), b);
    }
    u64 f = it[FACES]; u64 t = it[TAIL];
    egg(P_WAIST, f, 13 * ONE, 10 * ONE, 12, 0, DEEP_RED);
    egg(P_BELLY, t, 52 * ONE, 38 * ONE, 22, 0, DEEP_RED);
    egg(P_BELLY, t, 52 * ONE, 38 * ONE, 22, 2, RED);
    egg(P_BELLY, t, 40 * ONE, 28 * ONE, 22, 0, DARK_RED);
    hourglass_half(P_MARK_FRONT); hourglass_half(P_MARK_BACK);
    egg(P_CHEST, f, 32 * ONE, 25 * ONE, 22, 0, DEEP_RED);
    egg(P_CHEST, f, 32 * ONE, 25 * ONE, 22, 1, RED);
    egg(P_CHEST, f, 25 * ONE, 19 * ONE, 22, 0, GREY);
    egg(P_CHEST, f, 15 * ONE, 11 * ONE, 22, 0, PALE);
    egg(P_HEAD, f, 18 * ONE, 16 * ONE, 22, 0, GREY);
    for (u64 n = 0; n < 2; n++) {
        u64 p = P_FEELERS + n * 4;
        leg_piece(p, p + 1, times(num(1900), big), times(num(1300), big), GREY);
        leg_piece(p + 1, p + 2, times(num(1400), big), times(num(900), big), RED);
        leg_piece(p + 2, p + 3, times(num(900), big), times(num(400), big), PINK);
    }
    for (u64 n = 0; n < 2; n++) {
        u64 p = P_JAWS + n * 3; leg_piece(p, p + 1, 2 * big, times(num(1200), big), RED);
        leg_piece(p + 1, p + 2, times(num(1200), big), times(num(400), big), PINK);
    }
    for (u64 n = 0; n < 8; n++) {
        u64 r = most_(2, times(num(eye_big[n / 2]), big) * 450 / 1000 >> 16);
        ball(P_EYES + n, r, RED); ball(P_EYES + n, r / 2, WHITE);
    }
}

// letter_for: which letter this place on the screen gets: 0 = none, 1 to 12.
u64 letter_for(u64 x, u64 y)
{
    u8 *g = grid + y * 2 * grid_wide + x * 2; u64 sum = (u64)g[0] + g[1] + g[grid_wide] + g[grid_wide + 1];
    u64 n = 0; while (n < LETTERS && sum >= bright_from[n]) n++;
    return n;
}
// letters_draw: step 2: the letters, onto the page.
void letters_draw()
{
    for (u64 y = 0; y < grid_high / 2; y++) for (u64 x = 0; x < grid_wide / 2; x++) {
        u64 n = letter_for(x, y); if (!n) continue;
        u64 b = cell_letters[n - 1]; u64 sx = grid_x + x * CELL_WIDE; u64 sy = grid_y + y * CELL_HIGH;
        for (u64 i = 0; b; i++) { if (b & 1) dot(sx + i % 6, sy + i / 6); b = b >> 1; }
    }
}

// disc: a round spot on the page itself.
void disc(u64 p, u64 r)
{
    u64 x = dot_of(place_x[p]); u64 y = dot_of(place_y[p]);
    for (u64 j = 0; j < r * 2 + 1; j++) for (u64 i = 0; i < r * 2 + 1; i++) if ((i - r) * (i - r) + (j - r) * (j - r) <= r * r) dot(x + i - r, y + j - r);
}
// between_places: a thread of small sparks from one place to another.
void between_places(u64 p, u64 q, u64 pieces, u64 stray, u64 light)
{
    spark_(place_x[p], place_y[p], place_x[q], place_y[q], pieces, stray, 1, light);
}

// threads_draw: the fine lines over the letters: along the legs, a spine on each, sparks when a claw comes down or when it's
// angry. "holding": it has the pointer, and sparks go from the jaws and the front claws to it.
void threads_draw(u64 holding)
{
    u64 big = it[BIG]; u64 angry = it[ANGER];
    for (u64 n = 0; n < 8; n++) {
        u64 k = P_LEGS + n * 5 + 2;
        stroke(place_x[k], place_y[k], place_x[k + 1], place_y[k + 1], 1, 176);
        stroke(place_x[k + 1], place_y[k + 1], place_x[k + 2], place_y[k + 2], 1, 176);
        u64 x = toward(place_x[k], place_x[k + 1], num(450));
        u64 y = toward(place_y[k], place_y[k + 1], num(450));
        u64 way = angle_of(place_y[k + 1] - place_y[k], place_x[k + 1] - place_x[k]) + on_side(n, num(720));
        stroke(x, y, x + times(cos_(way), big * 12), y + times(sin_(way), big * 12), 2, 256);
        if (it[LEGS + n * LEG + FLASH] > ONE / 4 || (angry > num(720) && luck() < num(240))) between_places(k, k + 2, 5,
            times(num(7500), big), 256);
    }
    // from knee to knee
    for (u64 n = 0; n < 6; n++) if (angry > num(350)
        && luck() < num(220) + times(num(350), angry)) between_places(P_LEGS + n * 5 + 2, P_LEGS + (n + 2) * 5 + 2, 4,
        times(num(4500), big), 176);
    if (holding) for (u64 n = 0; n < 2; n++) {
        spark_(place_x[P_JAWS + n * 3 + 2], place_y[P_JAWS + n * 3 + 2], it[POINT_X], it[POINT_Y], 5, 9 * ONE, 2, 256);
        spark_(place_x[P_LEGS + n * 5 + 4], place_y[P_LEGS + n * 5 + 4], it[POINT_X], it[POINT_Y], 4, 5 * ONE, 1, 256);
    }
    // The two biggest eyes: a white point in a black ring. (Red around white in the original; white on white letters nobody would
    // see.)
    for (u64 n = 0; n < 2; n++) {
        ink = 0; disc(P_EYES + n, most_(3, big * 4 >> 16)); ink = 255;
        disc(P_EYES + n, most_(1, times(big, num(1800)) >> 16));
    }
}
