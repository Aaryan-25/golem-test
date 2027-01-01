// mantle/view/stretch.c: the room's picture card: the picture over the whole screen
// (It belongs to mantle/view/card.c, which says what all of it is about.)
//
// A room's picture is mostly smaller than our screen: Windows XP shows 800 by 600 dots, the Dell has 1366 by 768. So it's
// stretched until it fills the whole screen, down to the empty lines at the bottom (the dent). With "true shape yes" in the
// room's settings it keeps its shape instead, and stays black at the sides.
//
// HOW: each dot of our screen covers a small piece of the room's picture. Mostly that piece lies inside one of its dots, and
// takes its colour. Where it lies across the border of two, the colours are mixed, as much of each as is covered. So letters stay
// sharp, and all their lines are equally thick. Which dot, and how much of the next one, is worked out once for each column and
// each line of our screen (stretch_x, stretch_y: the lower half is the number of the dot, the upper half how much of the next
// one, 0 to 256).
// First a line is stretched to the side, then two such lines are mixed. Lines that are needed again are kept.
u64 *stretch_x; u64 *stretch_y; u8 *stretch_new; u8 *stretch_raw; u8 *stretch_rows;
u64 stretch_has[2];                                        // which lines of the room's picture lie ready in stretch_rows
u64 stretch_wide, stretch_high;                            // so big it is on our screen
enum { RAW_ROOM = 12288, NEW_ROOM = 1032, NO_LINE = 99999 };
// stretch_end: give the memory back, wiped: it held a bit of what the room showed.
void stretch_end()
{
    pages_give((u64)stretch_x, our_wide * 8 + 8); pages_give((u64)stretch_y, our_high * 8 + 8);
    pages_give((u64)stretch_new, NEW_ROOM); pages_give((u64)stretch_raw, RAW_ROOM + 8);
    pages_give((u64)stretch_rows, our_wide * 8 + 64);
    stretch_x = 0; stretch_y = 0; stretch_new = 0; stretch_raw = 0; stretch_rows = 0;
}
// stretch_start: the memory for it. 0 = there isn't enough.
u64 stretch_start()
{
    stretch_x = (u64 *)pages_for(our_wide * 8 + 8); stretch_y = (u64 *)pages_for(our_high * 8 + 8);
    stretch_new = (u8 *)pages_for(NEW_ROOM); stretch_raw = (u8 *)pages_for(RAW_ROOM + 8);
    stretch_rows = (u8 *)pages_for(our_wide * 8 + 64);
    if (stretch_x && stretch_y && stretch_new && stretch_raw && stretch_rows) return 1;
    stretch_end(); return 0;
}
// stretch_list: n dots become m: for each of the m, which of the n, and how much of the next one.
void stretch_list(u64 *t, u64 n, u64 m)
{
    for (u64 i = 0; i < m; i++) {
        u64 a = i * n / m; u64 border = (a + 1) * m; u64 end = (i + 1) * n; u64 over = 0; if (end > border) over = end - border;
        if (over > m) over = m;
        t[i] = a | over * 256 / n << 32;
    }
}
// stretch_fit: how big does it get, and where does it lie? Then the two lists.
void stretch_fit(u64 w, u64 h)
{
    u64 low = our_high; if (all_rows && rows < all_rows) low = our_high * rows / all_rows;
    stretch_wide = our_wide; stretch_high = low;
    if (may_shape()) {
        // (the old kinds of pictures had dots that weren't square: they always filled a glass of 4 to 3)
        u64 a = w; u64 b = h; if (picture_is != K_BIG) { a = 4; b = 3; }
        if (low * a / b < our_wide) stretch_wide = low * a / b; else stretch_high = our_wide * b / a;
    }
    dots_x = (our_wide - stretch_wide) / 2; dots_y = (low - stretch_high) / 2;
    stretch_list(stretch_x, w, stretch_wide); stretch_list(stretch_y, h, stretch_high);
}
// stretch_mix: two colours, two dots at once: so much of the second (0 to 256).
u64 stretch_mix(u64 a, u64 b, u64 much)
{
    u64 m = 0xff00ff00ff00ff; u64 less_ = 256 - much;
    return (((a & m) * less_ + (b & m) * much) >> 8 & m) | (((a >> 8 & m) * less_ + (b >> 8 & m) * much) & 0xff00ff00ff00ff00);
}
// stretch_row: line y of the room's picture, stretched to the side. Two of them are kept: line y and the next one always have
// different places.
u64 *stretch_row(u64 y)
{
    u8 *to = stretch_rows + (y & 1) * our_wide * 4; if (stretch_has[y & 1] == y) return (u64 *)to;
    stretch_has[y & 1] = y; picture_paint(picture_was + y * picture_long, (u64 *)stretch_raw); u64 raw = (u64)stretch_raw;
    if (stretch_wide == picture_wide) { copy(to, stretch_raw, stretch_wide * 4); return (u64 *)to; }
    // (two dots at once go out. Reading 8 bytes where 4 are wanted is quicker than 4 single ones, and behind the line there's
    // room)
    u64 *out_ = (u64 *)to; u64 half = 0;
    for (u64 x = 0; x < stretch_wide; x++) {
        u64 t = stretch_x[x]; u64 *at = (u64 *)(raw + (t & 0xffffffff) * 4); u64 c = at[0];
        if (t >> 32) c = stretch_mix(c & 0xffffffff, c >> 32, t >> 32);
        if (x & 1) out_[x / 2] = half | c << 32; else half = c & 0xffffffff;
    }
    if (stretch_wide & 1) out_[stretch_wide / 2] = half;
    return (u64 *)to;
}
// stretch_line: line y of our screen into "to".   stretch_needs: does it show something of a line that changed?
u64 stretch_needs(u64 y)
{
    u64 t = stretch_y[y]; u64 a = t & 0xffffffff;
    return stretch_new[a] || (t >> 32 && stretch_new[a + 1]);
}
void stretch_line(u64 y, u64 *to)
{
    u64 t = stretch_y[y]; u64 a = t & 0xffffffff; u64 much = t >> 32; u64 *one = stretch_row(a);
    if (!much) { copy((u8 *)to, (u8 *)one, stretch_wide * 4); return; }
    u64 *two = stretch_row(a + 1); for (u64 x = 0; x < (stretch_wide + 1) / 2; x++) to[x] = stretch_mix(one[x], two[x], much);
}
