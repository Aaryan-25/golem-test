// mantle/view/paint.c: the room's picture card: drawing what it shows
// (It belongs to mantle/view/card.c, which says what all of it is about.)

// ON OUR SCREEN.
// the kind; dots; how far from line to line; where it begins; how many bytes a line has
u64 picture_is, picture_wide, picture_high, picture_line, picture_from, picture_long;
// from this line on the picture begins again at the start of the memory (old games keep their bar with the points there)
u64 picture_split;
u64 to_screen, our_wide, our_high;                         // the firmware's list for pictures, and our screen in dots
// what we showed last (the card's own bytes); and up to 32 lines of our screen
u8 *picture_was; u64 *picture_dots; u64 picture_size;
u64 picture_paints[256];                                   // the paint box, in our screen's colours
u64 paint_wide;                                            // how many dots of a line fit on our screen
u64 dots_x, dots_y, dots_more_x;                           // where it lies on our screen, and how often each dot is put out
enum { STRIP = 32 };
// picture_look: which picture does the room show now? 0 = letters.
u64 picture_look()
{
    u64 k = picture_kind();
    if (!k || may_not_draw()) return 0;
    // How big is the picture? The big ones say it themselves.
    u8 *s = (u8 *)parts + P_SCREEN; u64 w = 0; u64 h = 0; u64 line_ = 0; u64 from = 0;
    u64 long_ = 0; u64 split = 0xffff;
    if (k == K_BIG) {
        w = card_big(V_WIDE); h = card_big(V_HIGH); line_ = card_big(V_LINE);
        from = card_big(V_FROM); long_ = w * card_big(V_BITS) / 8;
        if (w > 1280 || h > 1024 || long_ > 5120 || w * h * card_big(V_BITS) / 8 > PICTURE_MEMORY) return 0;
    }
    // For the old ones it has to be worked out from the numbers that once steered a glass tube.
    else {
        w = ((u64)s[1] + 1) * 8;
        h = ((u64)s[18] | (u64)(s[7] >> 1 & 1) << 8 | (u64)(s[7] >> 6 & 1) << 9) + 1;
        split = ((u64)s[24] | (u64)(s[7] >> 4 & 1) << 8 | (u64)(s[9] >> 6 & 1) << 9) + 1;
        u64 each = (s[9] & 31) + 1;
        if (s[9] >> 7) each = each * 2;
        if (k == K_FOUR || k == K_TWO) {
            each = 2;
            if (k == K_FOUR) w = w & 0xfff;
        }
        h = h / each; split = split / each;
        line_ = (u64)s[19] * 8; from = ((u64)s[12] << 8 | s[13]) * 4; if (w > 800) w = 800; if (h > 768) h = 768; if (!h) h = 1;
        if (k == K_BYTES || k == K_APART) {
            w = w / 2; long_ = w;
        }
        if (k == K_LAYERS) long_ = w / 2;
        if (k == K_FOUR) long_ = w / 4;
        if (k == K_TWO) long_ = w / 8;
    }
    // Something is different from before: then all of it is drawn again.
    if (k != picture_is || w != picture_wide || h != picture_high) { picture_all = 1; }
    picture_is = k; picture_wide = w; picture_high = h; picture_line = line_; picture_from = from;
    picture_long = long_; picture_split = split;
    return 1;
}
// picture_place: where line y of the picture lies in our memory. 0 = nowhere (then it's black).
u64 picture_place(u64 y)
{
    // (the old ones: first all even lines, then all odd ones)
    if (picture_is == K_FOUR || picture_is == K_TWO) return room_at + 0xb8000 + (y & 1) * 8192 + (y / 2 * 80) % 8192;
    u64 at = picture_from + y * picture_line;
    if (picture_is != K_BIG) {
        if (y >= picture_split) at = (y - picture_split) * picture_line;
        at = at % LAYERS;
        if (at + picture_long > LAYERS) return 0;
    }
    if (at + picture_long > PICTURE_MEMORY) return 0;
    return extra(X_PICTURE) + at;
}
// The dots of a line go out through here: each one so many times.
u64 dot_n; u64 *dot_to;
// dot: put a dot of this colour out, as often as the picture is made bigger.
void dot(u64 c)
{
    for (u64 i = 0; i < dots_more_x; i++) {
        u64 *p = dot_to + dot_n / 2;
        if (dot_n & 1) p[0] = p[0] | c << 32; else p[0] = c;
        dot_n++;
    }
}
// picture_paint: turn one line into dots of our screen.
void picture_paint(u8 *m, u64 *to)
{
    dot_n = 0; dot_to = to; u64 w = paint_wide; u64 bits = card_big(V_BITS);
    if (picture_is == K_BIG && bits == 32) {
        if (dots_more_x == 1) copy((u8 *)to, m, w * 4);
        else for (u64 x = 0; x < w; x++) dot(get32((u64)m + x * 4) & 0xffffff);
        return;
    }
    if (picture_is == K_BIG && bits == 16) {
        for (u64 x = 0; x < w; x++) {
            u64 v = get16((u64)m + x * 2);
            dot(((v >> 11) * 527 + 23) >> 6 << 16 | ((v >> 5 & 63) * 259 + 33) >> 6 << 8 | ((v & 31) * 527 + 23) >> 6);
        }
        return;
    }
    if (picture_is == K_FOUR) { for (u64 x = 0; x < w; x++) dot(picture_paints[m[x / 4] >> (6 - (x & 3) * 2) & 3]); return; }
    if (picture_is == K_TWO) { for (u64 x = 0; x < w; x++) dot(picture_paints[m[x / 8] >> (7 - (x & 7)) & 1]); return; }
    if (picture_is != K_LAYERS) { for (u64 x = 0; x < w; x++) dot(picture_paints[m[x]]); return; }
    for (u64 x = 0; x < w; x = x + 8) {
        u64 v = get32((u64)m + x / 2);
        for (u64 i = 0; i < 8; i++) {
            dot(picture_paints[(v >> 7 & 1) | (v >> 14 & 2) | (v >> 21 & 4) | (v >> 28 & 8)]);
            v = v << 1;
        }
    }
}
// paints_ready: our screen's colours for the paint box. With 16 colours or fewer there's a list in between: colour n is paint
// so-and-so.
void paints_ready()
{
    u8 *c = card(); u64 few = picture_is == K_LAYERS || picture_is == K_FOUR || picture_is == K_TWO;
    for (u64 i = 0; i < 256; i++) {
        u64 n = i;
        if (few) {
            n = c[V_COLOR + (i & c[V_COLOR + 18] & 15)] & 63;
            if (c[V_COLOR + 16] >> 7) n = (n & 15) | (u64)(c[V_COLOR + 20] & 15) << 4;
            else n = n | (u64)(c[V_COLOR + 20] >> 2 & 3) << 6;
        }
        n = n & c[V_PAINT_MASK]; u8 *p = c + V_PAINT + n * 3;
        if (c[V_FINE]) picture_paints[i] = (u64)p[0] << 16 | (u64)p[1] << 8 | p[2];
        else picture_paints[i] = ((u64)(p[0] & 63) * 259 + 33) >> 6 << 16 | ((u64)(p[1] & 63) * 259 + 33) >> 6 << 8 | ((u64)(p[2] & 63) * 259 + 33) >> 6;
    }
}
