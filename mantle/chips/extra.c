// mantle/chips/extra.c: extra memory for the pretend parts
//
// The note of a room is one page. Some parts need much more: a picture card has memory of its own, a network card too. So every
// room gets 12 MB of extra memory, which the room doesn't see (unless a part shows it a piece: wall_shows). It's wiped, saved and
// loaded along with the room. Where it is stands in the note, at NOTE_EXTRA.
//   0 to 4 MB   the picture card's memory (mantle/view/card.c)
//   then 64 KB for each part: see the numbers
//   8 to 12 MB  the firmware of a room with a UEFI (mantle/making/uefi.c)
// (0x480000: mantle/web/e1000.c, 0x490000: mantle/chips/voice.c)
//
// A BIGGER PICTURE CARD. A room whose settings say "big picture yes" has 16 MB for pictures instead of 4. All places above stay
// where they are, and the 12 MB more lie IN FRONT of them: so the picture's memory is still one piece, only it begins earlier.
//     with 4 MB:                     | picture 4 MB | parts | firmware |
//     with 16 MB:  | picture, 12 MB  | and 4 MB     | parts | firmware |
// How much lies in front stands in the room's note, at NOTE_MORE. Only extra_take writes it: what a save says there doesn't
// count.
enum { EXTRA_SIZE = 12582912, X_PICTURE = 0, X_IDE = 0x400000, X_PICTURE_NOTES = 0x410000, X_MOUSE = 0x420000, X_NET = 0x430000,
    X_PCI = 0x440000, X_APIC = 0x450000, X_MAY = 0x460000, X_CLOCK = 0x470000, NOTE_MORE = 504, PICTURE_MORE = 12582912 };
// extra: where this place of the room's extra memory lies for us.
u64 extra(u64 at) { return get64(room_note + NOTE_EXTRA) + at; }      // the place in our memory
// extra_more: how much lies in front of it: 12 MB, or nothing. (Never another number, whatever stands in the note.)
u64 extra_more() { if (get64(room_note + NOTE_MORE) == PICTURE_MORE) return PICTURE_MORE; return 0; }
// extra_all: how much it is in all.
u64 extra_all() { return EXTRA_SIZE + extra_more(); }
// extra_piece: for saves: where byte p of all of it lies. First the 12 MB that every room has, so those pages have the same
// numbers in every save there ever was. Then the 12 MB in front, if they're there.
u64 extra_piece(u64 p) { if (p < EXTRA_SIZE) return extra(p); return extra(0) - extra_more() + p - EXTRA_SIZE; }
u64 may_big_next();                                        // further down: mantle/walls/may.c
// extra_take: the memory for all pretend parts of a room, wiped. (The settings for the next room are known already.)
u64 extra_take()
{
    u64 at = 0; u64 more = 0; if (may_big_next()) more = PICTURE_MORE;
    if (ask(boot, 40, 0, 2, (EXTRA_SIZE + more) / PAGE, (u64)&at, 0, 0)) return 0;
    fill((u8 *)at, 0, EXTRA_SIZE + more); put64(room_note + NOTE_EXTRA, at + more); put64(room_note + NOTE_MORE, more);
    return 1;
}
// extra_wipe: wipe it, and give it back.
void extra_wipe()
{
    u64 at = get64(room_note + NOTE_EXTRA);
    if (at) {
        at = at - extra_more(); fill((u8 *)at, 0, extra_all()); ask(boot, 48, at, extra_all() / PAGE, 0, 0, 0, 0);
        put64(room_note + NOTE_EXTRA, 0); put64(room_note + NOTE_MORE, 0);
    }
}
// wall_shows: let the room see a piece of extra memory at a place of its own (both must begin at a page). 0 = no memory for the
// list.
u64 wall_shows(u64 place_, u64 from, u64 size)
{
    for (u64 i = 0; i < size; i = i + PAGE) {
        u64 l = wall_line(place_ + i);
        if (!l) return 0;
        put64(l, (from + i) | MAY_READ | MAY_WRITE | ORDINARY);
    }
    wall_forget(); return 1;
}
