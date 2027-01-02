// mantle/view/show.c: the room's picture card: opening, closing, and each beat
// (It belongs to mantle/view/card.c, which says what all of it is about.)

// picture_out_: hand the firmware some lines of our dots.   picture_black: what's around the picture.
// picture_hand: hand the firmware these lines of our dots (how: 2 = the dots as they are, 0 = one dot, everywhere). 0 = that
// isn't all on our screen, or not all in our buffer: nothing was done.
u64 picture_hand(u64 x, u64 y, u64 w, u64 h, u64 how)
{
    if (!w || !h) return 1;
    if (small_side) return hatch(ASK_SHOW, x | y << 32, w | h << 32, how);
    if (!picture_dots || w > our_wide || x > our_wide - w || h > our_high || y > our_high - h
        || (how && (how != 2 || h > STRIP))) return 0;
    firmware_function go = (firmware_function)get64(to_screen + 16);
    go(to_screen, (u64)picture_dots, how, 0, 0, x, y, w, h, our_wide * 4); return 1;
}
// (picture_was_size: room for the biggest picture that this room's card can show)
u64 picture_was_size;
// picture_close: our own memory for showing it. It holds what the room showed, so it's wiped before it goes back.
void picture_close()
{
    pages_give((u64)picture_was, picture_was_size); pages_give((u64)picture_dots, picture_size);
    stretch_end(); picture_was = 0; picture_dots = 0; to_screen = 0; picture_is = 0;
}
// picture_open: get the real screen ready for the room's picture. (All of its memory is whole pages, so that the small room can
// get exactly those, and nothing that lies beside them: mantle/walls/second.c)
u64 picture_open()
{
    if (picture_dots) return 1;
    if (small_side) return 0;                              // (it was opened before the small room began, or it can't be)
    if (ask(boot, 320, (u64)name_screen, 0, (u64)&to_screen, 0, 0, 0)) to_screen = 0;
    if (!to_screen) return 0;
    u64 about = get64(get64(to_screen + 24) + 8); our_wide = get32(about + 4) / 2 * 2;
    our_high = get32(about + 8);
    if (our_wide < 320 || our_high < 200 || our_wide > 8192) {
        to_screen = 0;
        return 0;
    }
    picture_size = our_wide * STRIP * 4 + 4096; picture_was_size = PICTURE_MEMORY;
    if (extra_more()) picture_was_size = WIDE_MOST * HIGH_MOST * 4;
    picture_was = (u8 *)pages_for(picture_was_size); picture_dots = (u64 *)pages_for(picture_size);
    if (!picture_was || !picture_dots || !stretch_start()) {
        picture_close();
        return 0;
    }
    picture_all = 1; return 1;
}
// picture_pages: which pages of the big picture did the room write on since the last time? The processor notes that in the wall
// (mantle/keeping/notebook.c, wall_notes), and here the notes are read and wiped.
// So a picture that stands still costs nothing: without this, 3 MB are compared 30 times a second. 0 = nobody knows: compare
// everything. That's also done once a second, to be on the safe side, and as long as the room is still in the old way of working,
// where the BIOS draws too.
//
// Only the pages that are on the screen now are asked for. The others keep their notes until they're shown. And when the picture
// begins somewhere else than before (a system with two pictures in the memory, which changes between them), nobody can know:
// compare everything. (Until 2 Jan 2027 that was forgotten, and the new picture could come up to a second late.)
u8 picture_wrote[4096]; u64 picture_blind; u64 picture_knew_from, picture_knew_line;
// wall_wrote: read those notes in the wall, for the pages from "first" to before "end", and wipe them. 0 = the picture isn't
// there, or not that many pages. (Through the hatch of the second wall each page is one bit: mantle/walls/asked.c)
u64 wall_wrote(u64 first, u64 end)
{
    u64 at = pci_place(PCI_PICTURE_, 0); u64 size = picture_memory();
    if (!at || at % size || end > size / PAGE || first >= end) return 0;
    if (small_side) {
        u64 r = hatch(ASK_WROTE, first, end, 0);
        for (u64 i = first; i < end; i++) picture_wrote[i] = box_bytes()[i / 8] >> i % 8 & 1;
        return r;
    }
    // (l: the table that has the lines for these 512 pages)
    u64 some = 0; u64 l = 0; for (u64 i = first; i < end; i++) {
        if (i == first || i % 512 == 0) { l = wall_line(at + i / 512 * 512 * PAGE); if (!l) return 0; }
        u64 *p = (u64 *)l + i % 512; picture_wrote[i] = (u8)(p[0] >> 9 & 1);
        if (picture_wrote[i]) {
            p[0] = p[0] & 0xfffffffffffffdff; some = 1;
        }
    }
    if (some) wall_forget();  // (the processor keeps a copy of each line, and would think that it's noted already)
    return 1;
}
// picture_pages: 1 = picture_wrote says for each page on the screen whether the room wrote there. 0 = compare everything.
// (Also while the room stands still: F5 writes " saving ..." over the picture, and then the room maker is off already. Whoever
// asks its notebook then gets "there's no such order" from the processor, and the whole PC stops: seen on 2 January 2027 on a
// real Intel, and it was so in every Mantle before, for every system with a big picture)
u64 picture_pages()
{
    if (!engine_on || picture_is != K_BIG || !wall_notes() || !(noted(R_CR0) >> 31)) return 0;
    u64 first = picture_from / PAGE; u64 end = (picture_from + picture_line * picture_high) / PAGE + 1;
    if (end > picture_memory() / PAGE) end = picture_memory() / PAGE;
    if (!wall_wrote(first, end)) return 0;
    u64 moved = picture_from != picture_knew_from || picture_line != picture_knew_line;
    picture_knew_from = picture_from; picture_knew_line = picture_line;
    picture_blind++; if (picture_blind >= 30 || picture_all || moved) { picture_blind = 0; return 0; }
    return 1;
}
// picture_draw: show what changed. 0 = the room shows letters now (or our screen can't show pictures).
u64 pictures_shown;                                        // (for tests: how many lines were handed over)
u64 picture_draw(u64 all)
{
    if (!picture_look() || !picture_open()) return 0;
    if (all) picture_all = 1;
    u64 w = picture_wide; u64 h = picture_high; stretch_has[0] = NO_LINE; stretch_has[1] = NO_LINE; if (h > HIGH_MOST) return 0;
    if (picture_all) {
        stretch_fit(w, h);
        // black around it
        fill((u8 *)picture_dots, 0, 8); u64 below = dots_y + stretch_high; u64 beside = dots_x + stretch_wide;
        picture_hand(0, 0, our_wide, dots_y, 0); picture_hand(0, 0, dots_x, our_high, 0);
        if (below < our_high) picture_hand(0, below, our_wide, our_high - below, 0);
        if (beside < our_wide) picture_hand(beside, 0, our_wide - beside, our_high, 0);
        paints_ready();
    }
    // Which lines of the room's picture are different from the last time?
    u64 knows = picture_pages(); dots_more_x = 1; paint_wide = w; stretch_new[h] = 0;
    for (u64 y = 0; y < h; y++) {
        u64 at = picture_place(y); u8 *was = picture_was + y * picture_long; u64 new_ = picture_all;
        if (at) {
            u64 o = at - picture_mem(0);
            if (!new_ && (!knows || picture_wrote[o / PAGE]
                || picture_wrote[(o + picture_long - 1) / PAGE])) new_ = !same_bytes((u8 *)at, was, picture_long);
        } else if (picture_all) fill(was, 0, picture_long);
        if (new_ && at) copy(was, (u8 *)at, picture_long);
        stretch_new[y] = (u8)new_; if (new_) pictures_shown++;
    }
    // And which lines of our screen show something of them? Those are made anew, up to 32 side by side.
    u64 lines_ = 0; u64 first = 0;
    for (u64 y = 0; y < stretch_high; y++) {
        u64 new_ = stretch_needs(y);
        if (lines_ && (!new_ || lines_ == STRIP)) { picture_hand(dots_x, dots_y + first, stretch_wide, lines_, 2); lines_ = 0; }
        if (!new_) continue;
        if (!lines_) first = y;
        stretch_line(y, picture_dots + lines_ * our_wide / 2); lines_++;
    }
    if (lines_) picture_hand(dots_x, dots_y + first, stretch_wide, lines_, 2);
    picture_all = 0; return 1;
}

// The sockets.
// (In the list of parts it's a plain old picture card, one that systems have no driver of their own for: then they use what every
// card can.)
// picture_start: a new room: the card is as after switching on.
void picture_start()
{
    if (is_uefi()) pci_part(PCI_PICTURE_, 0x11111234, 0x030000);
    else pci_part(PCI_PICTURE_, 0x02051039, 0x030000);
    pci_wants(PCI_PICTURE_, 0, picture_memory(), 8, 0xe0000000);
     // a new room, or it's switched on again: letters
     wall_kind = 9; picture_all = 1; fill(card(), 0, V_SIZE); picture_mode(3, 1);
}
// picture_careful: what is remembered about a big picture may come from a save, and somebody could have written that by hand.
// Golem divides by these numbers, and reads where they say: so only a real mode, whole, is believed.
void picture_careful()
{
    u64 n = card_big(V_BIG);
    if (!n) return;
    u64 l = card_big(V_LINE);
    if (card_big(V_BANK) >= picture_banks()) card_big_put(V_BANK, 0);
    if (n == 0x1ff) {  // a room with a UEFI chooses its size by itself (mantle/making/uefi.c): the same rules as there
        u64 w = card_big(V_WIDE); u64 h = card_big(V_HIGH); u64 bits = card_big(V_BITS); u64 from = card_big(V_FROM);
        u64 fine = picture_fits(w, h, bits) && l >= w * bits / 8 && l <= picture_memory() && from <= picture_memory();
        if (!fine || from + l * h > picture_memory()) card_big_put(V_BIG, 0);
        return;
    }
    if (!big_mode(n) || card_big(V_WIDE) != big_wide || card_big(V_HIGH) != big_high || card_big(V_BITS) != big_bits
        || l < big_wide * big_bits / 8 || l > picture_memory() || card_big(V_FROM) > picture_memory()) card_big_put(V_BIG, 0);
}
// picture_wake: a room goes on: the wall is new, so show it again what it saw
void picture_wake() { picture_careful(); wall_kind = 0; wall_bank = 0; wall_open = 0; picture_all = 1; picture_wall(); }
// picture_beat: an order that decode didn't know had its moment: put the wall for the picture up again.
void picture_beat() { if (wall_open) picture_wall(); }
