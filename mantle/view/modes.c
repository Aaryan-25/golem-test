// mantle/view/modes.c: the room's picture card: its numbers, and which size it shows
// (It belongs to mantle/view/card.c, which says what all of it is about.)

// card_says: the room reads one of the card's doors.
u64 card_says(u64 port)
{
    u8 *c = card();
    if (port == 0x3c0) return c[V_COLOR_AT]; if (port == 0x3c1) return c[V_COLOR + (c[V_COLOR_AT] & 31)];
    if (port == 0x3c2) return 0x10;
    if (port == 0x3cc) return c[V_MISC];
    if (port == 0x3ca || port == 0x3cd) return 0;
    if (port == 0x3c3) return 1;
    if (port == 0x3c4) return c[V_ORDER_AT]; if (port == 0x3c5) return c[V_ORDER + (c[V_ORDER_AT] & 7)];
    if (port == 0x3ce) return c[V_WRITE_AT]; if (port == 0x3cf) return c[V_WRITE + (c[V_WRITE_AT] & 15)];
    if (port == 0x3c6) return c[V_PAINT_MASK];
    if (port == 0x3c7) return c[V_PAINT_WAY];
    if (port == 0x3c8) return c[V_PAINT_WRITE];
    if (port == 0x3c9) {
        u64 v = c[V_PAINT + c[V_PAINT_READ] * 3 + c[V_PAINT_PART] % 3];
        c[V_PAINT_PART] = (u8)(c[V_PAINT_PART] + 1);
        if (c[V_PAINT_PART] > 2) {
            c[V_PAINT_PART] = 0; c[V_PAINT_READ] = (u8)(c[V_PAINT_READ] + 1);
        }
        return v;
    }
    if (port == 0x3da) {
        // where's the beam? 8 = below the picture, 1 = beside or below it. 70 pictures a second; the side changes with every look
        c[V_COLOR_STEP] = 0; c[V_BLINK] = (u8)(c[V_BLINK] ^ 1); u64 one = ticks_ms * 1000 / 70 + 1;
        if (room_ticks() % one < one / 12) return 9;
        return c[V_BLINK] & 1;
    }
    return 255;
}
// card_told: the room writes to one.
void card_told(u64 port, u64 v)
{
    u8 *c = card();
    if (port == 0x3c0) {  // one door for both: first the number, then the value (3da begins again with the number)
        if (!c[V_COLOR_STEP]) c[V_COLOR_AT] = (u8)(v & 63); else {
            u64 i = c[V_COLOR_AT] & 31;
            if (c[V_COLOR + i] != v) picture_all = 1;
            c[V_COLOR + i] = (u8)v;
        }
        c[V_COLOR_STEP] = (u8)(c[V_COLOR_STEP] ^ 1); return;
    }
    if (port == 0x3c2) c[V_MISC] = (u8)v;
    if (port == 0x3c4) c[V_ORDER_AT] = (u8)v;
    if (port == 0x3ce) c[V_WRITE_AT] = (u8)v;
    if (port == 0x3c6) {
        c[V_PAINT_MASK] = (u8)v; picture_all = 1;
    }
    if (port == 0x3c5) { u64 i = c[V_ORDER_AT] & 7; c[V_ORDER + i] = (u8)v; if (i == 4) picture_wall(); }
    if (port == 0x3cf) { u64 i = c[V_WRITE_AT] & 15; c[V_WRITE + i] = (u8)v; if (i == 5 || i == 6) picture_wall(); }
    if (port == 0x3c7) {
        c[V_PAINT_READ] = (u8)v; c[V_PAINT_PART] = 0; c[V_PAINT_WAY] = 3;
    }
    if (port == 0x3c8) {
        c[V_PAINT_WRITE] = (u8)v; c[V_PAINT_PART] = 0; c[V_PAINT_WAY] = 0;
    }
    if (port == 0x3c9) {
        u64 i = V_PAINT + c[V_PAINT_WRITE] * 3 + c[V_PAINT_PART] % 3;
        if (!c[V_FINE]) v = v & 63;
        if (c[i] != v) picture_all = 1;
        c[i] = (u8)v; c[V_PAINT_PART] = (u8)(c[V_PAINT_PART] + 1);
        if (c[V_PAINT_PART] > 2) {
            c[V_PAINT_PART] = 0; c[V_PAINT_WRITE] = (u8)(c[V_PAINT_WRITE] + 1);
        }
    }
}
// picture_in: the same, for more bytes at once.
u64 picture_in(u64 port, u64 bytes)
{
    u64 v = 0;
    for (u64 i = 0; i < bytes; i++) {
        u64 b = 255;
        if (picture_has(port + i)) b = card_says(port + i);
        v = v | b << i * 8;
    }
    return v;
}
// picture_out: for writing.
void picture_out(u64 port, u64 value, u64 bytes)
{
    for (u64 i = 0; i < bytes; i++) if (picture_has(port + i)) card_told(port + i, value >> i * 8 & 255);
}

// THE MODES, as the BIOS sets them. For each one: its number, then 25 sizes (for 3d4), 4 orders of the memory (from 1 on), 9 for
// writing and reading, 5 for the colours (from 16 on), and which paint box.
// (These numbers are facts about the card: every BIOS puts in the same ones, because old screens needed exactly these times for
// their beam.)
enum { MODES = 9, MODE_ROW = 45 };
u8 modes_[405] = {
    0x03, 0x5f, 0x4f, 0x50, 0x82, 0x55, 0x81, 0xbf, 0x1f, 0x00, 0x4f, 0x0d, 0x0e, 0, 0, 0, 0, 0x9c, 0x8e, 0x8f, 0x28, 0x1f, 0x96,
        0xb9, 0xa3, 0xff, 0x00, 0x03, 0x00, 0x02, 0, 0, 0, 0, 0, 0x10, 0x0e, 0x0f, 0xff, 0x0c, 0x00, 0x0f, 0x08, 0x00, 0,
    0x04, 0x2d, 0x27, 0x28, 0x90, 0x2b, 0x80, 0xbf, 0x1f, 0x00, 0xc1, 0x00, 0x00, 0, 0, 0, 0, 0x9c, 0x8e, 0x8f, 0x14, 0x00, 0x96,
        0xb9, 0xa2, 0xff, 0x09, 0x03, 0x00, 0x02, 0, 0, 0, 0, 0, 0x30, 0x0f, 0x00, 0xff, 0x01, 0x00, 0x03, 0x00, 0x00, 1,
    0x06, 0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0x00, 0xc1, 0x00, 0x00, 0, 0, 0, 0, 0x9c, 0x8e, 0x8f, 0x28, 0x00, 0x96,
        0xb9, 0xc2, 0xff, 0x01, 0x01, 0x00, 0x06, 0, 0, 0, 0, 0, 0x00, 0x0d, 0x00, 0xff, 0x01, 0x00, 0x01, 0x00, 0x00, 1,
    0x0d, 0x2d, 0x27, 0x28, 0x90, 0x2b, 0x80, 0xbf, 0x1f, 0x00, 0xc0, 0x00, 0x00, 0, 0, 0, 0, 0x9c, 0x8e, 0x8f, 0x14, 0x00, 0x96,
        0xb9, 0xe3, 0xff, 0x09, 0x0f, 0x00, 0x06, 0, 0, 0, 0, 0, 0x00, 0x05, 0x0f, 0xff, 0x01, 0x00, 0x0f, 0x00, 0x00, 1,
    0x0e, 0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0x00, 0xc0, 0x00, 0x00, 0, 0, 0, 0, 0x9c, 0x8e, 0x8f, 0x28, 0x00, 0x96,
        0xb9, 0xe3, 0xff, 0x01, 0x0f, 0x00, 0x06, 0, 0, 0, 0, 0, 0x00, 0x05, 0x0f, 0xff, 0x01, 0x00, 0x0f, 0x00, 0x00, 1,
    0x10, 0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0x00, 0x40, 0x00, 0x00, 0, 0, 0, 0, 0x83, 0x85, 0x5d, 0x28, 0x0f, 0x63,
        0xba, 0xe3, 0xff, 0x01, 0x0f, 0x00, 0x06, 0, 0, 0, 0, 0, 0x00, 0x05, 0x0f, 0xff, 0x01, 0x00, 0x0f, 0x00, 0x00, 0,
    0x11, 0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0x0b, 0x3e, 0x00, 0x40, 0x00, 0x00, 0, 0, 0, 0, 0xea, 0x8c, 0xdf, 0x28, 0x00, 0xe7,
        0x04, 0xe3, 0xff, 0x01, 0x0f, 0x00, 0x06, 0, 0, 0, 0, 0, 0x00, 0x05, 0x01, 0xff, 0x01, 0x00, 0x0f, 0x00, 0x00, 0,
    0x12, 0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0x0b, 0x3e, 0x00, 0x40, 0x00, 0x00, 0, 0, 0, 0, 0xea, 0x8c, 0xdf, 0x28, 0x00, 0xe7,
        0x04, 0xe3, 0xff, 0x01, 0x0f, 0x00, 0x06, 0, 0, 0, 0, 0, 0x00, 0x05, 0x0f, 0xff, 0x01, 0x00, 0x0f, 0x00, 0x00, 0,
    0x13, 0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0x00, 0x41, 0x00, 0x00, 0, 0, 0, 0, 0x9c, 0x8e, 0x8f, 0x28, 0x40, 0x96,
        0xb9, 0xa3, 0xff, 0x01, 0x0f, 0x00, 0x0e, 0, 0, 0, 0, 0, 0x40, 0x05, 0x0f, 0xff, 0x41, 0x00, 0x0f, 0x00, 0x00, 2
};
u8 mode_greys[16] = { 0, 5, 8, 11, 14, 17, 20, 24, 28, 32, 36, 40, 45, 50, 56, 63 };
// nine ways from pale to strong: bright, middle, dark; each strong, soft, softer
u8 mode_steps[45] = { 0, 16, 31, 47, 63, 31, 39, 47, 55, 63, 45, 49, 54, 58, 63, 0, 7, 14, 21, 28, 14, 17, 21, 24, 28, 20, 22, 24,
    26, 28, 0, 4, 8, 12, 16, 8, 10, 12, 14, 16, 11, 12, 13, 15, 16 };
// paint: give number i of the palette its colour.
void paint(u64 i, u64 r, u64 g, u64 b) { u8 *c = card() + V_PAINT + (i & 255) * 3; c[0] = (u8)r; c[1] = (u8)g; c[2] = (u8)b; }
// paint_box: fill the paint box. 0 = 64 mixtures (each of red, green, blue has a strong bit and a weak one)   1 = the 16 old
// colours   2 = those, 16 greys, and then nine circles of 24 colours: from blue over red and green back to blue.
void paint_box(u64 which)
{
    for (u64 i = 0; i < 256; i++) {
        u64 j = i & 63; u64 weak = j >> 3;
        if (which) {
            j = i & 7; weak = (i >> 4 & 1) * 7;
            if (which == 2) weak = (i >> 3 & 1) * 7;
            if (j == 6 && !weak) {
                j = 4; weak = 2;
            }
        }
        paint(i, (j >> 2 & 1) * 42 + (weak >> 2 & 1) * 21, (j >> 1 & 1) * 42 + (weak >> 1 & 1) * 21,
            (j & 1) * 42 + (weak & 1) * 21);
        if (which < 2) continue;
        if (i > 15 && i < 32) { u64 g = mode_greys[i - 16]; paint(i, g, g, g); }
        if (i > 247) paint(i, 0, 0, 0);
        if (i > 31 && i < 248) {
            u8 *s = mode_steps + (i - 32) / 72 * 15 + (i - 32) / 24 % 3 * 5; u64 h = (i - 32) % 24;
            u64 part = h / 4; h = h & 3; u64 up = s[h]; u64 down = s[4 - h]; u64 no = s[0];
            u64 full = s[4];
            if (part == 0) paint(i, up, no, full);
            if (part == 1) paint(i, full, no, down);
            if (part == 2) paint(i, full, up, no);
            if (part == 3) paint(i, down, full, no);
            if (part == 4) paint(i, no, full, up);
            if (part == 5) paint(i, no, down, full);
        }
    }
}
// picture_mode: set all switches for this mode. 0 = there's no such mode.   keep: leave the card's memory as it is.
u64 picture_mode(u64 mode, u64 keep)
{
    u64 want = mode; if (mode < 3 || mode == 7) want = 3; if (mode == 5) want = 4;
    // (its settings may say: letters only)
    u8 *r = 0;
    for (u64 i = 0; i < MODES; i++) if (modes_[i * MODE_ROW] == want) r = modes_ + i * MODE_ROW;
    if (!r || (want != 3 && may_not_draw())) return 0;
    u8 *c = card(); fill(c, 0, V_PAINT); copy((u8 *)parts + P_SCREEN, r + 1, 25); c[V_ORDER] = 3;
    copy(c + V_ORDER + 1, r + 26, 4); copy(c + V_WRITE, r + 30, 9);
    copy(c + V_COLOR + 16, r + 39, 5); c[V_MISC] = 0x67; c[V_PAINT_MASK] = 255;
    // which 16 paints: usually the 64 mixtures' own old colours; for the old pictures others
    u64 box = r[44];
    for (u64 i = 0; i < 16; i++) {
        u64 p = i;
        if (box != 2) {
            p = i & 7;
            if (box == 1) {
                if (i > 7) p = p + 16;
            } else {
                if (p == 6) p = 20;
                if (i > 7) p = (i & 7) + 56;
            }
        }
        c[V_COLOR + i] = (u8)p;
    }
    if (want == 4) {
        c[V_COLOR + 1] = 19; c[V_COLOR + 2] = 21; c[V_COLOR + 3] = 23;
    }
    if (want == 6) c[V_COLOR + 1] = 23;
    if (want == 0x11) for (u64 i = 1; i < 16; i++) c[V_COLOR + i] = 63;
    paint_box(box);
    if (!keep && want != 3) {
        if (want == 4 || want == 6) fill((u8 *)room_at + 0xb8000, 0, 0x8000);
        else fill((u8 *)picture_mem(0), 0, LAYERS);
    }
    picture_all = 1; picture_wall(); return 1;
}
// The big modes: numbers 101 to 118 (hex): 640 by 480, 800 by 600, 1024 by 768, each with 8, 16 and 32 bits. 0 = no such mode.
// Only with the big card: 1280 by 1024 with 8, 16 and 32 bits (107, 11a, 11b), and with 16 and 32 bits 1366 by 768 (the Dell's
// own
// screen: 1a0, 1a2) and 1920 by 1080 (190, 192). The first twelve numbers are agreed on by all makers. For the last four there's
// no agreement: a system reads from the list what there is.
// big_wide, big_high, big_bits: what it is.
enum { BIG_OLD = 9, BIG_ALL = 16 };
u8 big_numbers[16] = { 0x01, 0x03, 0x05, 0x11, 0x14, 0x17, 0x12, 0x15, 0x18, 0x07, 0x1a, 0x1b, 0xa0, 0xa2, 0x90, 0x92 };
// big_many_: how many of them this room's card has.
u64 big_many_() { if (extra_more()) return BIG_ALL; return BIG_OLD; }
u64 big_wide, big_high, big_bits;
// big_mode: how wide, how high and how many colours big mode number so and so has. 0 = there's none.
u64 big_mode(u64 n)
{
    for (u64 i = 0; i < big_many_(); i++) if (n == 256 + (u64)big_numbers[i]) {
        if (i >= BIG_OLD) {
            big_wide = 1280; big_high = 1024; big_bits = 8 << (i - BIG_OLD);
            if (i > 11) { big_wide = 1366; big_high = 768; big_bits = 16 << i % 2; }
            if (i > 13) { big_wide = 1920; big_high = 1080; }
            return 1;
        }
        big_wide = 640; big_high = 480;
        if (i % 3 == 1) {
            big_wide = 800; big_high = 600;
        }
        if (i % 3 == 2) {
            big_wide = 1024; big_high = 768;
        }
        big_bits = 8 << i / 3; return 1;
    }
    return 0;
}
// big_line: how many bytes from line to line: round by 8, for programs that write 8 at once. (Only 1366 dots of 16 bits aren't
// that already.)
u64 big_line() { return (big_wide * big_bits / 8 + 7) / 8 * 8; }
// picture_empty: a new big picture is on: all black. (The whole old card, as ever. Of the big one only what this picture shows:
// 16 MB each time would take a slow PC a while.)
void picture_empty(u64 size) { if (size < PICTURE_MEMORY) size = PICTURE_MEMORY; fill((u8 *)picture_mem(0), 0, size); }
// picture_big: switch to one of the big pictures.
u64 picture_big(u64 n, u64 keep)
{
    if (!big_mode(n) || may_not_draw()) return 0;
    picture_mode(0x13, 1);
    if (!keep) picture_empty(big_line() * big_high);
    card_big_put(V_BIG, n); card_big_put(V_WIDE, big_wide); card_big_put(V_HIGH, big_high);
    card_big_put(V_BITS, big_bits); card_big_put(V_LINE, big_line());
    card_big_put(V_FROM, 0); card_big_put(V_BANK, 0);
    picture_wall(); return 1;
}
