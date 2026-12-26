// mantle/keeping/note.c: saves: what of a room is written down
// (It goes on in mantle/keeping/pipe.c, mantle/keeping/saves.c, mantle/keeping/load.c.)
//
// The room's note: a room that stands still, and saves
//
// Everything about a room besides its memory fits on one page: the note. While the room stands still, note and memory are all
// there is of it. So it can wait while you're in Lantern, and so a save is simple: the note and the memory, in a file. Loading is
// the same backwards. Nothing in the room notices: for it, no time passed.
//
//   THE NOTE   0 "GOLEMROOM-2"   16 where the memory is   24 its size   32 what runs in it (1 = Linux, 2 = whatever is on its disk)   64 the parts (mantle/chips/parts.c)   512 lines of the processor's notebook   40 where the extra memory is (mantle/chips/extra.c)   1024 the chips (mantle/chips/chips.c)   1536 the three drives (mantle/drives/disk.c)   2016 the date of the save   2048 the boxes (mantle/making/room.c)
//   THE FILE   mantle\saves\DATE.room: the note, then each page of memory that isn't empty (its number, then the page), each piece of the disk that was changed (the same, with 10000000000 hex added), the parts' extra memory (with 20000000000), then a fingerprint of everything

// note_mark: the mark at the beginning of a room's note, so that nothing else is taken for one.
u8 *note_mark() { return (u8 *)"GOLEMROOM-2"; }
// note_open: go on with this note.
void note_open(u64 p) { room_note = p; parts = p + NOTE_PARTS; chips = p + NOTE_CHIPS; boxes = p + NOTE_BOXES; }
// note_new: a new one. Everything that a room is, except its memory, hangs on this page.
u64 note_new()
{
    u64 p = 0; room_note = 0;
    if (ask(boot, 40, 0, 2, 1, (u64)&p, 0, 0)) return 0;
    fill((u8 *)p, 0, PAGE); copy((u8 *)p, note_mark(), 12); note_open(p);
    return 1;
}
void keep_end();                                           // further down: mantle/keeping/last.c
// note_wipe: wipe it and give it back.
void note_wipe()
{
    if (room_note) {
        keep_end(); disk_wipe(); extra_wipe(); fill((u8 *)room_note, 0, PAGE);
        ask(boot, 48, room_note, 1, 0, 0, 0, 0); room_note = 0;
    }
}

// The lines of the notebook that say how the room is: its switches, its memory parts, its lists, and where it is in its program.
enum { BOOK_LINES = 51 };
u64 book_lines[51] = { 0x6800, 0x6802, 0x6804, 0x6004, 0x6006, 0x6816, 0x6818, 0x4810, 0x4812, 0x681a, 0x681c, 0x681e, 0x6820, 0x6822, 0x6824, 0x6826, 0x482a, 0x4824, 0x4826, 0x4012, 0x2806,
    0x0800, 0x0802, 0x0804, 0x0806, 0x0808, 0x080a, 0x080c, 0x080e, 0x6806, 0x6808, 0x680a, 0x680c, 0x680e, 0x6810, 0x6812,
        0x6814, 0x4800, 0x4802, 0x4804, 0x4806, 0x4808, 0x480a, 0x480c, 0x480e,
    0x4814, 0x4816, 0x4818, 0x481a, 0x481c, 0x481e };
// book_to_note: copy the lines of the notebook that a save needs into the room's note.
void book_to_note()
{
    for (u64 i = 0; i < BOOK_LINES; i++) put64(room_note + NOTE_BOOK + i * 8, noted(book_lines[i]));
    put64(room_note + NOTE_BOOK + 408, noted(0x4820)); put64(room_note + NOTE_BOOK + 416, noted(0x4822));
    put64(room_note + NOTE_MEMORY, room_at); put64(room_note + NOTE_SIZE, room_size);
}
// book_careful: a save is only a file, and somebody could have written one by hand. Most wrong lines the processor refuses
// itself: then the room doesn't start, and that's all. But some it would take, and they would hurt Golem: how to go in (only "64
// bits or not" is taken from the save), "wait for another processor to call" (then the whole PC would wait for ever), and the
// main switches that aren't the room's.
void book_careful()
{
    note_(0x4012, switches(N_ENTER, 1 << 2 | 1 << 15 | has_kinds << 14) | (noted(0x4012) & 512));
    note_(0x4826, 0); note_(0x681a, noted(0x681a) & 0xffffffff);
    note_(R_CR0, noted(R_CR0) & 0x9fffffff);
    u64 may_ = inside(N_CR4_MAY) & (cr4_not_yours() ^ 0xffffffffffffffff);
    note_(R_CR4, (noted(R_CR4) & may_) | cr4_ours()); note_(0x6006, noted(0x6006) & may_);
    // (the big boxes: mantle/chips/chips.c)
    if (own(OWN_KINDS) & (kinds_big ^ 0xffffffffffffffff) || !(own(OWN_KINDS) & 1)
        || (own(OWN_KINDS) & 6) == 4) own_put(OWN_KINDS, 1);
}
// note_to_book: give the processor the room's state from the note.
void note_to_book()
{
    for (u64 i = 0; i < BOOK_LINES; i++) note_(book_lines[i], get64(room_note + NOTE_BOOK + i * 8));
    note_(0x4820, get64(room_note + NOTE_BOOK + 408)); note_(0x4822, get64(room_note + NOTE_BOOK + 416)); book_careful();
}
// note_find: is a room waiting? "p" is where its note is.
u64 note_find(u64 p)
{
    room_note = 0;
    if (!p || !same((u8 *)p, note_mark())) return 0;
    note_open(p); room_size = get64(p + NOTE_SIZE); ram_look();
    return room_at != 0;
}

u64 shared_put(u8 *name, u64 mark);                        // further down: mantle/drives/shared.c

// all_marks: a fingerprint of everything in a file, so a damaged save is noticed. (golem/code/programs.c explains how it works.)
// marks_on: go on with one, when the bytes come piece by piece.
// marks_first: the number every such fingerprint begins with.
u64 marks_first() { return 0xcbf29ce484222325; }
// marks_on: go on with a fingerprint.
u64 marks_on(u64 h, u8 *p, u64 n) { for (u64 i = 0; i < n; i++) h = (h ^ p[i]) * 0x100000001b3; return h; }
// all_marks: the fingerprint of n bytes.
u64 all_marks(u8 *p, u64 n) { return marks_on(marks_first(), p, n); }
// empty_page_: is this page all zeros? Then it isn't written into a save.
u64 empty_page_(u64 p) { u64 *a = (u64 *)p; for (u64 i = 0; i < PAGE / 8; i++) if (a[i]) return 0; return 1; }
// a page's number, and the page
enum { SAVE_LINE = 4104, NOTE_DATE = 2016, PIPE_ROOM = 1048576 };
// of_disk: the numbers of a save's pieces begin here for its disk.
u64 of_disk()
{
    return (u64)1 << 40;
}
// of_extra: the numbers of a save's pieces begin here for the pretend parts.
u64 of_extra()
{
    return (u64)2 << 40;
}
