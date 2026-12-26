// mantle/chips/extra.c: extra memory for the pretend parts
//
// The note of a room is one page. Some parts need much more: a picture card has memory of its own, a network card too. So every
// room gets 12 MB of extra memory, which the room doesn't see (unless a part shows it a piece: wall_shows). It's wiped, saved and
// loaded along with the room. Where it is stands in the note, at NOTE_EXTRA.
//   0 to 4 MB   the picture card's memory (mantle/view/card.c)
//   then 64 KB for each part: see the numbers
//   8 to 12 MB  the firmware of a room with a UEFI (mantle/making/uefi.c)
// (0x480000: mantle/web/e1000.c)
enum { EXTRA_SIZE = 12582912, X_PICTURE = 0, X_IDE = 0x400000, X_PICTURE_NOTES = 0x410000, X_MOUSE = 0x420000, X_NET = 0x430000,
    X_PCI = 0x440000, X_APIC = 0x450000, X_MAY = 0x460000, X_CLOCK = 0x470000 };
// extra: where this place of the room's extra memory lies for us.
u64 extra(u64 at) { return get64(room_note + NOTE_EXTRA) + at; }      // the place in our memory
// extra_take: the memory for all pretend parts of a room, wiped.
u64 extra_take()
{
    u64 at = 0;
    if (ask(boot, 40, 0, 2, EXTRA_SIZE / PAGE, (u64)&at, 0, 0)) return 0;
    fill((u8 *)at, 0, EXTRA_SIZE); put64(room_note + NOTE_EXTRA, at);
    return 1;
}
// extra_wipe: wipe it, and give it back.
void extra_wipe()
{
    u64 at = get64(room_note + NOTE_EXTRA);
    if (at) {
        fill((u8 *)at, 0, EXTRA_SIZE); ask(boot, 48, at, EXTRA_SIZE / PAGE, 0, 0, 0, 0);
        put64(room_note + NOTE_EXTRA, 0);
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
