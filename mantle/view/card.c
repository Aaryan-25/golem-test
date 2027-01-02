// mantle/view/card.c: the room's picture card: its memory, and its doors
// (It goes on in mantle/view/modes.c, mantle/view/paint.c, mantle/view/show.c.)
//
// The picture card (VGA, ports 3c0 to 3df; big pictures): when the room shows pictures instead of letters
//
// A PC's picture card is a piece of memory, and some switches that say how the dots on the glass come out of it. With letters,
// the memory begins at b8000, and mantle/view/screen.c does everything. This script is for pictures.
//
// THE SWITCHES. The card from 1987 (VGA) has about 80 of them, in five groups. Each group has two doors: into the first goes the
// number of the switch, through the second its value.
//   3c0, 3c1 the colours of the 16-colour pictures     3c4, 3c5 the order of the memory     3ce, 3cf how it's written and read     3d4, 3d5 sizes, and where the picture begins (mantle/chips/parts.c keeps those)
//   3c7, 3c8, 3c9 the paint box: 256 colours, each made of red, green and blue from 0 to 63      3da "is the beam at the bottom now?" Programs wait for that before they change the picture
//
// THE KINDS OF PICTURES
//   letters        nothing to do here
//   256 colours    320 by 200, one byte for each dot, one after the other from a0000 on ("mode 13h"). The room writes straight into the card's memory, and nobody is stopped
//   four layers    16 colours ("mode 12h", 640 by 480): each dot has one bit in each of four layers, which all lie at the same place, a0000. The switches say into which layers a byte goes, and what's mixed with it.
//                  That isn't memory any more, so the wall has no page there, and Mantle does each order itself (mantle/chips/decode.c). Also for 256 colours, when a program takes the layers apart ("mode X")
//   old ones       4 or 2 colours, from 1981: ordinary memory at b8000 again
//   big ones       up to 1024 by 768 (1920 by 1200 with "big picture yes"), with 8, 16 or 32 bits for each dot ("VESA"): the whole picture lies in one piece at e0000000, and the room writes straight into it
//
// THE CARD'S MEMORY is the first 4 MB of the room's extra memory, or 16 MB (mantle/chips/extra.c). The four layers lie there side
// by side:
// byte 0 of layer 0, 1, 2, 3, then byte 1 of each. So four bytes that belong together are one number.
// Everything it must remember is in extra memory too, so a room that waits or comes from a save shows the same picture.
//
// ON OUR SCREEN: 30 times a second each line is compared with what was shown last. A line that changed is turned into dots of our
// screen, stretched until the picture fills the whole screen (mantle/view/stretch.c), and given to the firmware.

// What the card remembers, at X_PICTURE_NOTES:
enum { V_ORDER = 0, V_ORDER_AT = 8, V_WRITE = 16, V_WRITE_AT = 32, V_COLOR = 40, V_COLOR_AT = 72, V_COLOR_STEP = 73, V_MISC = 74, V_PAINT_READ = 75, V_PAINT_WRITE = 76, V_PAINT_PART = 77, V_PAINT_MASK = 78, V_PAINT_WAY = 79, V_BLINK = 80,
       V_LATCH = 88, V_BIG = 96, V_WIDE = 104, V_HIGH = 112, V_BITS = 120, V_LINE = 128, V_FROM = 136, V_BANK = 144, V_FINE = 152,
           V_PAINT = 256, V_SIZE = 1024
       };
enum { PICTURE_AT = 0xa0000, PICTURE_END = 0xb0000, PICTURE_MEMORY = 0x400000, LAYERS = 0x40000 };
enum { K_LETTERS = 0, K_LAYERS = 1, K_BYTES = 2, K_APART = 3, K_FOUR = 4, K_TWO = 5, K_BIG = 6 };
// picture_big_at: where the room finds a big picture. Other systems may move it: it's one of the wishes in the list of parts
// (mantle/chips/pci.c).
enum { PCI_PICTURE_ = 4 };
u64 is_uefi(); u64 pci_place(u64 which, u64 n); void pci_part(u64 which, u64 who, u64 kind);
void pci_wants(u64 which, u64 n, u64 size, u64 kind, u64 at);
u64 picture_big_at() { u64 at = pci_place(PCI_PICTURE_, 0); if (!at) at = 0xe0000000; return at; }
// picture_memory: how much memory this room's card has: 4 MB, or 16.   picture_mem: where byte so-and-so of it lies for us.
u64 picture_memory() { return PICTURE_MEMORY + extra_more(); }
u64 picture_mem(u64 at) { return extra(X_PICTURE) - extra_more() + at; }
// picture_banks: how many pieces of 64 KB that is. One of them lies at a0000.
u64 picture_banks() { return picture_memory() / 65536; }
// THE BIGGEST PICTURES. With 4 MB as ever: 1280 by 1024 at most, if they fit. With 16 MB: 1920 by 1200. WIDE_MOST and HIGH_MOST
// are also how much room the drawing has for a line, and for the picture that was shown last (mantle/view/show.c).
enum { WIDE_MOST = 1920, HIGH_MOST = 1200 };
// picture_widest: how many dots a line may have on this room's card.
u64 picture_widest() { if (extra_more()) return WIDE_MOST; return 1280; }
// picture_highest: how many lines a picture may have.
u64 picture_highest() { if (extra_more()) return HIGH_MOST; return 1024; }
// picture_fits: can this card show a picture of this size? The room chooses it, or a save says it: so this is asked each time it
// matters. (The sizes are looked at before anything is multiplied.)
u64 picture_fits(u64 w, u64 h, u64 bits)
{
    if ((bits != 8 && bits != 16 && bits != 32) || w < 64 || h < 64 || w > picture_widest() || h > picture_highest()) return 0;
    return w * h * bits / 8 <= picture_memory();
}
// card: the numbers of the pretend graphics card.
u8 *card() { return (u8 *)extra(X_PICTURE_NOTES); }
// card_big: one of the bigger ones.
u64 card_big(u64 at) { return get64(extra(X_PICTURE_NOTES) + at); }
// card_big_put: write it.
void card_big_put(u64 at, u64 v) { put64(extra(X_PICTURE_NOTES) + at, v); }
u64 picture_all;                                           // 1 = everything must be drawn again

// picture_kind: which kind of picture is it now? The switches say so, whoever set them.
u64 picture_kind()
{
    u8 *c = card(); if (card_big(V_BIG)) return K_BIG;
    if (!(c[V_WRITE + 6] & 1)) return K_LETTERS;
    if (c[V_WRITE + 5] & 0x40) { if (c[V_ORDER + 4] & 8) return K_BYTES; return K_APART; }
    if (c[V_WRITE + 5] & 0x20) return K_FOUR;
    if ((c[V_WRITE + 6] >> 2 & 3) == 3) return K_TWO;
    return K_LAYERS;
}

// THE WALL. What the room finds at a0000: its ordinary memory (letters), the card's memory (256 colours), or no page, so that
// it's stopped (four layers).
u64 wall_kind;                                             // what's there now: 0 its memory, 1 the card's, 2 nothing
u64 wall_bank;                                             // which piece of the card's memory
u64 wall_open;  // 1 = for a moment there's an ordinary page, because of an order that decode doesn't know
// wall_says: the big side did something to the wall, and says how it is now (mantle/walls/hatch.c).
void wall_says() { wall_kind = box_more(3); wall_bank = box_more(4); wall_open = box_more(5); }
// picture_wall: put behind a0000 what belongs there now.
void picture_wall()
{
    u64 k = picture_kind(); u64 want = 0; u64 bank = 0; if (k == K_BYTES) want = 1; if (k == K_LAYERS || k == K_APART) want = 2;
    if (k == K_BIG) { want = 1; bank = card_big(V_BANK) % picture_banks(); }
    if (want == wall_kind && bank == wall_bank && !wall_open) return;
    if (room_size < PICTURE_END) return;
    if (small_side) { hatch(ASK_PICTURE_WALL, 0, 0, 0); wall_says(); return; }
    for (u64 p = PICTURE_AT; p < PICTURE_END; p = p + PAGE) {
        u64 l = wall_line(p); if (!l) return; u64 v = 0;
        if (want == 0) v = (room_at + p) | MAY_READ | MAY_WRITE | MAY_RUN | ORDINARY;
        if (want == 1) v = picture_mem(bank * 65536 + p - PICTURE_AT) | MAY_READ | MAY_WRITE | ORDINARY;
        put64(l, v);
    }
    wall_kind = want; wall_bank = bank; wall_open = 0; wall_forget();
}

// THE FOUR LAYERS. "card_four" makes four bytes out of four bits: a 1 becomes 255.
// card_four: four bits become four bytes: a 1 becomes 255.   card_mix: put a new byte into the four layers, as the card is set.
u64 card_four(u64 n) { return ((n & 1) | (n & 2) << 7 | (n & 4) << 14 | (n & 8) << 21) * 255; }
// card_mix: put new dots over old ones: instead of them, or mixed in one of three ways.
u64 card_mix(u64 how, u64 v, u64 old)
{
    if (how == 1) return v & old;
    if (how == 2) return v | old;
    if (how == 3) return v ^ old;
    return v;
}
// layers_write: the room writes a byte. The card has four ways for that: 0 = the byte, or a fixed colour; 1 = what was read last;
// 2 = the byte is a colour; 3 = a fixed colour, and the byte says which dots.
void layers_write(u64 at, u64 v)
{
    u8 *c = card(); u64 m = picture_mem(at * 4); u64 old = get32((u64)c + V_LATCH);
    u64 way = c[V_WRITE + 5] & 3; u64 dots = c[V_WRITE + 8]; u64 fixed = card_four(c[V_WRITE] & 15);
    u64 r = old;
    u64 turn = c[V_WRITE + 3] & 7; u64 mix = c[V_WRITE + 3] >> 3 & 3;
    if (way == 0 || way == 3) v = (v >> turn | v << (8 - turn)) & 255;
    if (way == 0) { u64 on = card_four(c[V_WRITE + 1] & 15); r = (v * 0x1010101 & (on ^ 0xffffffff)) | (fixed & on); }
    if (way == 2) r = card_four(v & 15);
    if (way == 3) { r = fixed; dots = dots & v; }
    if (way != 1) { dots = dots * 0x1010101; r = (card_mix(mix, r, old) & dots) | (old & (dots ^ 0xffffffff)); }
    u64 to = card_four(c[V_ORDER + 2] & 15);
    if (to == 0xffffffff) put32(m, r); else put32(m, (r & to) | (get32(m) & (to ^ 0xffffffff)));
}
// layers_read: the room reads a byte. The card always takes all four, and keeps them; the room gets one, or the answer to "which
// dots have this colour?"
u64 layers_read(u64 at)
{
    u8 *c = card(); u64 v = get32(picture_mem(at * 4)); put32((u64)c + V_LATCH, v);
    if (!(c[V_WRITE + 5] & 8)) return v >> (c[V_WRITE + 4] & 3) * 8 & 255;
    v = (v ^ card_four(c[V_WRITE + 2] & 15)) & card_four(c[V_WRITE + 7] & 15);
    return ((v | v >> 8 | v >> 16 | v >> 24) & 255) ^ 255;
}
// picture_shows: the big picture, page by page, as the room comes by: show it the page that belongs to this place. 0 = nothing of
// the picture is there.
u64 picture_shows(u64 place_)
{
    u64 big = pci_place(PCI_PICTURE_, 0); u64 size = picture_memory(); if (big % size) big = 0;
    if (!big || place_ < big || place_ >= big + size) return 0;
    if (small_side) return hatch(ASK_PICTURE_PAGE, place_, 0, 0);
    u64 p = place_ - place_ % PAGE; return wall_shows(p, picture_mem(p - big), PAGE);
}
// picture_lends: an order on the four layers that Mantle doesn't know. It gets an ordinary page of the room's own for a moment,
// so it can go on; what it writes there isn't seen.
u64 picture_lends(u64 place_)
{
    if (place_ < PICTURE_AT || place_ >= PICTURE_END || room_size < PICTURE_END) return 0;
    if (small_side) { u64 r = hatch(ASK_LEND, place_, 0, 0); wall_says(); return r; }
    u64 l = wall_line(place_); if (!l || get64(l)) return 0;
    put64(l, (room_at + place_ - place_ % PAGE) | MAY_READ | MAY_WRITE | MAY_RUN | ORDINARY); wall_open = 1; return 1;
}
// picture_outside: the room reached for a place without a page. 1 = that was mine, and it's answered.
u64 picture_outside(u64 place_, u64 how)
{
    u64 big = pci_place(PCI_PICTURE_, 0);
    // (the list of parts may come from a save that somebody wrote by hand. A crooked place there would show the room a page of
    // Golem's: seen on the bench, 24 Dec 2026)
    u64 size = picture_memory(); if (big % size) big = 0;
    // the big picture: page by page, as the room comes by
    if (big && place_ >= big && place_ < big + size) {
        if (how & 4) return 0;
        return picture_shows(place_);
    }
    if (place_ < PICTURE_AT || place_ >= PICTURE_END || wall_kind != 2) return 0;
    if (!(how & 4) && (how & 0x180) == 0x180 && decode(PICTURE_AT, PICTURE_END)) {
        while (1) {
            if (decode_reads) {
                u64 v = 0;
                for (u64 i = 0; i < decode_size; i++) v = v | layers_read((decode_from - PICTURE_AT + i) & 0xffff) << i * 8;
                decode_got(v);
            }
            if (decode_writes) for (u64 i = 0; i < decode_size; i++) layers_write((decode_to - PICTURE_AT + i) & 0xffff,
                decode_value >> i * 8 & 255);
            if (!decode_next()) break;
        }
        return 1;
    }
    return picture_lends(place_);                          // (an order I don't know)
}

// THE DOORS.
// picture_has: is this port one of the card's?
u64 picture_has(u64 port) { return (port >= 0x3c0 && port <= 0x3cf) || port == 0x3da; }
