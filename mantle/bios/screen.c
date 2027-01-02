// mantle/bios/screen.c: the BIOS of a room: the screen
// (It belongs to mantle/bios/tools.c, which says what all of it is about.)

// slide: move a piece of the screen up (or down) by n lines; what comes free gets this colour. n = 0: empty all of it.
void slide(u64 page, u64 n, u64 color_, u64 top, u64 left, u64 bottom, u64 right, u64 down)
{
    if (picture_kind()) { if (!down) letters_up(n); return; }      // (in a picture only the whole of it goes up)
    if (bottom > 24) bottom = 24;
    if (right > 79) right = 79;
    if (top > bottom || left > right) return;
    u64 high = bottom - top + 1; if (!n || n > high) n = high;
    for (u64 i = 0; i < high; i++) {
        u64 y = top + i; if (down) y = bottom - i;
        for (u64 x = left; x <= right; x++) {
            u8 *to = (u8 *)room_at + page_place(page) + (y * 80 + x) * 2;
            if (i + n < high) { u8 *from = to + n * 160; if (down) from = to - n * 160; to[0] = from[0]; to[1] = from[1]; }
            else { to[0] = ' '; to[1] = (u8)color_; }
        }
    }
}
// screen_empty: wipe all eight pages.
void screen_empty() { for (u64 i = 0; i < 8; i++) slide(i, 0, 7, 0, 0, 24, 79, 0); }
// tell_letter: write a letter where the cursor is, and go on. 13, 10, 8 and 7 mean: to the left, one down, one back, ring.
void tell_letter(u64 page, u64 l, u64 color_, u64 with_color)
{
    page = page & 7; u64 c = pad2(0x50 + page * 2); u64 x = c & 255; u64 y = c >> 8; u64 wide_ = 80;
    u64 last = 24; u64 dots = picture_kind();
    if (dots) { wide_ = pad1(0x4a); last = pad1(0x84); if (!wide_ || wide_ > 128) wide_ = 80; }
    if (x >= wide_) x = wide_ - 1;
    if (y > last) y = last;
    if (l == 13) x = 0;
    else if (l == 10) y++;
    else if (l == 8) { if (x) x--; }
    else if (l != 7 && dots) { letter_draw(l, x, y, color_); x++; }
    else if (l != 7) {
        u8 *to = (u8 *)room_at + page_place(page) + (y * 80 + x) * 2; to[0] = (u8)l;
        if (with_color) to[1] = (u8)color_;
        x++;
    }
    if (x >= wide_) { x = 0; y++; }
    if (y > last && dots) { y = last; letters_up(1); }
    if (y > last) { y = 24; u8 *end = (u8 *)room_at + page_place(page) + 24 * 160 + 1; slide(page, 1, end[0], 0, 0, 24, 79, 0); }
    pad_put2(0x50 + page * 2, y << 8 | x); if (!dots) cursor_shows();
}
// bios_says: the BIOS itself writes a text.
void bios_says(u8 *t) { while (*t) { if (*t == 10) tell_letter(0, 13, 7, 1); tell_letter(0, *t, 7, 1); t++; } }
// screen_new: the screen as it is after switching on: 80 letters in 25 lines.
void screen_new()
{
    pad_put1(0x49, 3); pad_put2(0x4a, 80); pad_put2(0x4c, 4096); pad_put2(0x4e, 0);
    for (u64 i = 0; i < 8; i++) pad_put2(0x50 + i * 2, 0);
    pad_put2(0x60, 0x0607); pad_put1(0x62, 0); pad_put2(0x63, 0x3d4); pad_put1(0x84, 24); pad_put2(0x85, 16); cursor_shows();
}
// PICTURES (mantle/view/paint.c does the work).
// dot_there: one dot of the picture, read or written by the BIOS: slow, but some
// programs do it.
u64 dot_there(u64 x, u64 y, u64 v, u64 to_write)
{
    if (!picture_look() || x >= picture_wide || y >= picture_high) return 0;
    u64 m = picture_place(y); if (!m) return 0;
    u8 *p = (u8 *)m; u64 how = v >> 7 & 1;  // (bit 128: mix it with what is there, so that doing it twice takes it away again)
    if (picture_is == K_BYTES || picture_is == K_APART || (picture_is == K_BIG && card_big(V_BITS) == 8)) {
        if (to_write) p[x] = (u8)v;
        return p[x];
    }
    if (picture_is == K_BIG) return 0;
    if (picture_is == K_LAYERS) {
        p = p + x / 8 * 4; u64 bit = 7 - (x & 7); u64 is = 0; for (u64 i = 0; i < 4; i++) is = is | (u64)(p[i] >> bit & 1) << i;
        if (to_write) {
            if (how) v = v ^ is;
            for (u64 i = 0; i < 4; i++) p[i] = (u8)((p[i] & ((1 << bit) ^ 255)) | (v >> i & 1) << bit);
        }
        return is;
    }
    u64 bits = 1; if (picture_is == K_FOUR) bits = 2;
    u64 low_ = (8 / bits - 1 - x % (8 / bits)) * bits; u64 m_ = (bits * bits - bits + 1);
    p = p + x * bits / 8; u64 is = p[0] >> low_ & m_;
    if (to_write) { v = v & m_; if (how) v = v ^ is; p[0] = (u8)((p[0] & ((m_ << low_) ^ 255)) | v << low_); }
    return is;
}
// screen_mode: letters or pictures, whatever the program asks for. "keep" = don't wipe what is there.
void screen_mode(u64 mode, u64 keep)
{
    if (!picture_mode(mode, keep)) return;
    u64 letters_ = mode < 4 || mode == 7; if (letters_ && !keep) screen_empty();
    screen_new(); if (letters_) return;
    pad_put1(0x49, mode); if (mode == 4 || mode == 5 || mode == 13 || mode == 19) pad_put2(0x4a, 40);
    if (mode == 17 || mode == 18) pad_put1(0x84, 29); else { if (mode != 16) pad_put2(0x85, 8); else pad_put2(0x85, 14); }
    screen_number(12, 0); screen_number(14, 0); if (mode == 16) pad_put1(0x84, 24);
}
// The paint box, by the BIOS: call 10 with 10 in ah.
// call_paint: the paint box: which colours the room mixes.
void call_paint()
{
    u64 what = al(); u64 bx = low(B_BX); u64 cx = low(B_CX); u64 dx = low(B_DX);
    u64 at = place_in(SEG_ES, dx); u8 *c = card(); picture_all = 1;
    if (what == 0 && (bx & 255) < 21) c[V_COLOR + (bx & 255)] = (u8)(bx >> 8);
    if (what == 1) c[V_COLOR + 17] = (u8)(bx >> 8);
    if (what == 2) for (u64 i = 0; i < 17; i++) { u64 to = i; if (i == 16) to = 17; c[V_COLOR + to] = (u8)peek1(at + i); }
    if (what == 7 && (bx & 255) < 21) low_put(B_BX, (bx & 255) | (u64)c[V_COLOR + (bx & 255)] << 8);
    if (what == 9) for (u64 i = 0; i < 17; i++) { u64 from = i; if (i == 16) from = 17; poke1(at + i, c[V_COLOR + from]); }
    if (what == 16) paint(bx, dx >> 8 & 63, cx >> 8 & 63, cx & 63);
    if (what == 21) {
        u8 *p = c + V_PAINT + (bx & 255) * 3; low_put(B_DX, (u64)p[0] << 8 | (dx & 255));
        low_put(B_CX, (u64)p[1] << 8 | p[2]);
    }
    if (what == 18 || what == 23) for (u64 i = 0; i < cx && bx + i < 256; i++) for (u64 k = 0; k < 3; k++) {
        u8 *p = c + V_PAINT + (bx + i) * 3 + k;
        if (what == 18) p[0] = (u8)(peek1(at + i * 3 + k) & 63); else poke1(at + i * 3 + k, p[0]);
    }
}
// The big pictures: call 10 with 4f in ah. ("VESA" is the club of makers that agreed on it.) The answer 4f in ax means "done",
// 14f "that didn't work".
// call_big: the calls for big pictures.
void call_big()
{
    u64 what = al(); u64 bx = low(B_BX); u64 cx = low(B_CX); u64 dx = low(B_DX); u64 bl = bx & 255;
    u64 to = place_in(SEG_ES, low(B_DI)); u64 went = 0; u64 now = card_big(V_BIG);
    if (what == 0) {
        // what can you do? Version 2, how much memory (in pieces of 64 KB), and the list of the modes, which lies in the same
        // answer
        u64 newer = peek4(to) == 0x32454256; u64 long_ = 256;
        if (newer) long_ = 512;
        for (u64 i = 0; i < long_; i++) poke1(to + i, 0);
        poke4(to, 0x41534556); poke2(to + 4, 0x200); poke2(to + 6, low(B_DI) + 0x40);
        poke2(to + 8, noted(0x0800)); poke4(to + 10, 1); poke2(to + 14, low(B_DI) + 0x50);
        poke2(to + 16, noted(0x0800)); poke2(to + 18, picture_banks());
        // ("VGA BIOS")
        poke4(to + 0x40, 0x20414756); poke4(to + 0x44, 0x534f4942);
        for (u64 i = 0; i < 3; i++) {
            poke2(to + 22 + i * 4, low(B_DI) + 0x40); poke2(to + 24 + i * 4, noted(0x0800));
        }
        for (u64 i = 0; i < big_many_(); i++) poke2(to + 0x50 + i * 2, 256 + (u64)big_numbers[i]);
        poke2(to + 0x50 + big_many_() * 2, 0xffff); went = 1;
    }
    if (what == 1 && big_mode(cx & 0x1ff)) {               // what is this mode like?
        for (u64 i = 0; i < 256; i++) poke1(to + i, 0);
        poke2(to, 0x9b); poke1(to + 2, 7); poke2(to + 4, 64); poke2(to + 6, 64);
        poke2(to + 8, 0xa000); poke2(to + 16, big_line()); poke2(to + 18, big_wide);
        poke2(to + 20, big_high); poke1(to + 22, 8); poke1(to + 23, 16); poke1(to + 24, 1);
        poke1(to + 25, big_bits); poke1(to + 26, 1);
        u64 pages_ = picture_memory() / (big_line() * big_high) - 1;
        poke1(to + 29, pages_); poke1(to + 30, 1); poke4(to + 40, picture_big_at());
        poke2(to + 50, big_line()); poke1(to + 52, pages_); poke1(to + 53, pages_);
        if (big_bits == 8) poke1(to + 27, 4); else {
            // which bits of a dot are red, green and blue: how many, and from which one on. (The same twice, for old and new
            // programs)
            poke1(to + 27, 6);
            for (u64 i = 31; i < 55; i = i + 23) {
                if (big_bits == 16) {
                    poke4(to + i, 0x05060b05); poke2(to + i + 4, 5);
                } else {
                    poke4(to + i, 0x08081008); poke4(to + i + 4, 0x18080008);
                }
            }
        }
        poke4(to + 62, 100000000); went = 1;
    }
    if (what == 2) {
        u64 n = bx & 0x1ff;
        if (n < 256) {
            screen_mode(n, bx >> 15); went = 1;
        } else if (picture_big(n, bx >> 15)) {
            pad_put1(0x49, 0x6a); went = 1;
        }
    }
    if (what == 3) { if (now) low_put(B_BX, now | 0x4000); else low_put(B_BX, pad1(0x49)); went = 1; }
    // which piece of the picture lies at a0000
    if (what == 5 && now) {
        if (bx >> 8) low_put(B_DX, card_big(V_BANK)); else if (!bl && dx < picture_banks()) {
            card_big_put(V_BANK, dx); picture_wall();
        }
        went = 1;
        if (!(bx >> 8) && (bl || dx >= picture_banks())) went = 0;
    }
    if (what == 6 && now) {                                // how far is it from line to line?
        u64 each = card_big(V_BITS) / 8; u64 n = 0; if (bl == 0) n = cx * each; if (bl == 2) n = cx; if (bl == 3) n = 0;
        went = bl == 1 || bl == 3;
        if (n >= card_big(V_WIDE) * each && n * card_big(V_HIGH) <= picture_memory()) {
            card_big_put(V_LINE, (n + 7) / 8 * 8); went = 1;
        }
        u64 is = card_big(V_LINE); if (bl == 3) is = picture_memory() / card_big(V_HIGH) / 8 * 8;
        low_put(B_BX, is); low_put(B_CX, is / each); low_put(B_DX, picture_memory() / is);
    }
    if (what == 7 && now) {
        // where in the memory does the picture begin? (Two pictures there, and changing between them: no flicker)
        u64 each = card_big(V_BITS) / 8; u64 is = card_big(V_LINE);
        if ((bl & 127) == 0) {
            u64 from = dx * is + cx * each;
            if (from + is * card_big(V_HIGH) <= picture_memory()) {
                card_big_put(V_FROM, from); went = 1;
            }
        }
        if (bl == 1) {
            low_put(B_BX, 0); low_put(B_DX, card_big(V_FROM) / is);
            low_put(B_CX, card_big(V_FROM) % is / each); went = 1;
        }
    }
    // does the paint box count to 63 or to 255?
    if (what == 8) {
        u8 *c = card();
        if (!bl) c[V_FINE] = (u8)((bx >> 8) > 7);
        if (c[V_FINE]) low_put(B_BX, 0x800 | bl); else low_put(B_BX, 0x600 | bl);
        went = 1;
    }
    if (what == 9 && dx + cx <= 256) {                     // the paint box: here each paint is blue, green, red, nothing
        u8 *c = card();
        for (u64 i = 0; i < cx; i++) for (u64 k = 0; k < 3; k++) {
            u8 *p = c + V_PAINT + (dx + i) * 3 + 2 - k;
            if ((bl & 127) == 0) {
                u64 v = peek1(to + i * 4 + k);
                if (!c[V_FINE]) v = v & 63;
                p[0] = (u8)v;
            } else poke1(to + i * 4 + k, p[0]);
        }
        picture_all = 1; went = 1;
    }
    if (went) low_put(B_AX, 0x4f); else low_put(B_AX, 0x14f);      // (also for 15, "which screen hangs on the wire?")
}
// call_screen: call 0x10: everything a program can ask about the screen.
void call_screen()
{
    u64 what = ah(); u64 page = low(B_BX) >> 8 & 7; u64 cx = low(B_CX); u64 dx = low(B_DX);
    u64 bl = low(B_BX) & 255; u64 here = 0x50 + page * 2;
    if (what == 0) { screen_mode(al() & 127, al() >> 7); al_put(0x30); return; }
    if (what == 0x4f) { call_big(); return; }
    if (what == 0x10) { call_paint(); return; }
    if (what == 12) { dot_there(cx, dx, al(), 1); return; }
    if (what == 13) { al_put(dot_there(cx, dx, 0, 0)); return; }
    if (what == 1) { pad_put2(0x60, cx); return; }
    if (what == 2) { pad_put2(here, dx); if (!picture_kind()) cursor_shows(); return; }
    if (what == 3) { low_put(B_CX, pad2(0x60)); low_put(B_DX, pad2(here)); return; }
    if (what == 5 && picture_kind()) {                     // another page of the picture: how big a page is depends on the mode
        u64 m = pad1(0x49); u64 each = 0; if (m == 13) each = 32; if (m == 14) each = 64; if (m == 16) each = 128;
        if (each && (al() + 1) * each <= 256) { pad_put1(0x62, al()); screen_number(12, al() * each); } return;
    }
    if (what == 5) { pad_put1(0x62, al() & 7); pad_put2(0x4e, (al() & 7) * 4096); cursor_shows(); return; }
    if (what == 6 || what == 7) {
        slide(pad1(0x62), al(), low(B_BX) >> 8, cx >> 8, cx & 255, dx >> 8, dx & 255, what == 7);
        return;
    }
    u64 c = pad2(here); u64 at = (c >> 8) * 80 + (c & 255); if (at > 1999) at = 1999;
    u8 *to = (u8 *)room_at + page_place(page) + at * 2;
    if (what == 8) { low_put(B_AX, (u64)to[1] << 8 | to[0]); return; }
    if ((what == 9 || what == 10) && picture_kind()) {
        for (u64 i = 0; i < cx && i < 128; i++) letter_draw(al(), (c & 255) + i, c >> 8, bl);
        return;
    }
    if (what == 9 || what == 10) {
        for (u64 i = 0; i < cx && at + i < 2000; i++) {
            to[i * 2] = (u8)al();
            if (what == 9) to[i * 2 + 1] = (u8)bl;
        }
        return;
    }
    if (what == 14) { u64 co = 7; if (picture_kind()) co = bl; tell_letter(pad1(0x62), al(), co, 0); return; }
    if (what == 15) { low_put(B_AX, pad1(0x4a) << 8 | pad1(0x49)); low_put(B_BX, pad1(0x62) << 8 | bl); return; }
    if (what == 0x11 && al() == 0x30) {                    // where do the shapes of the letters lie? (mantle/view/letters.c)
        u64 which = low(B_BX) >> 8; u64 at_ = SHAPES_16;
        if (which == 0 || which == 4) at_ = SHAPES_8 + 1024;
        if (which == 3 || (which == 1 && picture_kind() && letters_step() == 8)) at_ = SHAPES_8;
        part_real(SEG_ES, 0xf000); low_put(B_BP, at_ - 0xf0000); low_put(B_CX, pad2(0x85));
        low_put(B_DX, (dx & 0xff00) | pad1(0x84));
        return;
    }
    if (what == 0x12 && bl == 0x10) { low_put(B_BX, 3); low_put(B_CX, 9); return; }
    if (what == 0x1a && al() == 0) { al_put(0x1a); low_put(B_BX, 8); return; }
    if (what == 0x13) {  // a whole line of words. 1 = the cursor goes along; 2 = each letter has its colour behind it
        u64 from = place_in(SEG_ES, low(B_BP)); u64 way = al(); u64 was = pad2(here);
        pad_put2(here, dx);
        // (4000 letters fill the screen twice. But 4000 times "one line down" in a big picture would move 3 MB up 4000 times, and
        // Esc and F12 would wait for seconds. After 100 lines up, nothing of the beginning is left to see: there the text ends)
        if (cx > 4000) cx = 4000;
        letters_rows = 0;
        for (u64 i = 0; i < cx && letters_rows < 100; i++) {
            u64 l = peek1(from); from++; u64 co = bl;
            if (way & 2) {
                co = peek1(from); from++;
            }
            tell_letter(page, l, co, 1);
        }
        if (!(way & 1)) { pad_put2(here, was); cursor_shows(); }
    }
}
