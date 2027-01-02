// mantle/walls/second.c: THE SECOND WALL: the small room in which Mantle sits while it answers
//
// The first wall (mantle/walls/memory.c) stands around the room, this one around Mantle. What a program can reach is said by a
// tree of pages. Here a second, small one is made. In it lie only: Mantle's orders (to run), the texts that never change (to
// read), a COPY of its shared variables, a pile of its own with an empty page below it, the room's memory, extra memory, note and
// drives, the picture's buffers, the connections' memory, the box of the hatch, and two small lists that the processor needs.
// Golem, the firmware, the lists of the first wall, the processor's notebook, all files and all parts of the PC aren't there. The
// notebook names this tree as the one to wake up in, so Mantle never leaves it, except through the hatch (mantle/walls/hatch.c).
//
// IF MANTLE IS EVER CAUGHT: the room closes at once, and nothing of it is kept (spoiled = 1: no save, no last moment, nothing
// goes into its disk or its shared folder). Golem goes on.
//
// TWO STRENGTHS. "second wall yes" (half A): Mantle keeps the processor's rights in here. So it stops one that is tricked into
// reading or writing at a wrong place, but not one that is tricked into RUNNING foreign orders. "second wall full" (half B): it
// has no rights in here either, and a porter stands between (mantle/walls/porter.c). That stops foreign orders too.
//
// WHAT NEITHER STOPS: a Mantle that spoils the room itself, its disk, its shared folder, or what it says on the internet; and
// mistakes outside of the
// rounds: starting, saving and loading a room happen on the big side.
//
// THE ALARM CLOCK. The PC restarts by itself if nobody winds its alarm clock for a minute. That clock is the firmware's, and it
// only goes on while the firmware is called each time the PC's timer ticks. In the small room there's no firmware. So each time
// the PC wants something (an interrupt), the bridge carries it to the big side, calls the firmware's own piece for it, and comes
// back. While it's there, it also looks at the time: a Mantle that answers longer than second_most says goes round in circles:
// then it's taken out, as if it had been caught. So there are two guards, one behind the other. (Both hang on interrupts.
// Mantle's own orders never leave them off for long; a Mantle that runs foreign orders could.)
//
// THE BRIDGE: pages that lie in both trees at the same place: 0 these orders, 1 the numbers, 2 the list for mishaps, 3 three
// piles for mishaps, 4 the small room's orders, 5 the box, 6 and 7 only with a porter; 8 is empty and not in the small tree; then
// the small room's own pile.
// The bytes come from test/rooms/bridge.asm, where each line is explained (test/rooms/bridge.py puts them here, and compares).
u8 o_bridge[1216] = {
    0x9c, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0xfa, 0x48, 0x89, 0x25, 0x03, 0x10, 0x00,
    0x00, 0x0f, 0x01, 0x1d, 0x34, 0x10, 0x00, 0x00, 0x48, 0x8b, 0x05, 0x05, 0x10, 0x00, 0x00, 0x0f, 0x22, 0xc0, 0x48, 0x8b,
    0x05, 0x03, 0x10, 0x00, 0x00, 0x0f, 0x22, 0xe0, 0x48, 0x8b, 0x25, 0x01, 0x10, 0x00, 0x00, 0x48, 0x8b, 0x05, 0xe2, 0x0f,
    0x00, 0x00, 0x0f, 0x22, 0xd8, 0xe9, 0x87, 0x00, 0x00, 0x00, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x9c, 0xfa, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56,
    0x41, 0x57, 0x48, 0x89, 0xe2, 0x31, 0xc9, 0x48, 0x8b, 0x05, 0x66, 0x0f, 0x00, 0x00, 0x0f, 0x22, 0xd8, 0x48, 0x89, 0x15,
    0x94, 0x0f, 0x00, 0x00, 0x48, 0x89, 0x0d, 0xb5, 0x0f, 0x00, 0x00, 0x48, 0x8b, 0x05, 0x5e, 0x0f, 0x00, 0x00, 0x0f, 0x22,
    0xe0, 0x48, 0x8b, 0x05, 0x4c, 0x0f, 0x00, 0x00, 0x0f, 0x22, 0xc0, 0x48, 0x8b, 0x25, 0x52, 0x0f, 0x00, 0x00, 0x0f, 0x01,
    0x1d, 0x73, 0x0f, 0x00, 0x00, 0x31, 0xc0, 0x41, 0x5f, 0x41, 0x5e, 0x41, 0x5d, 0x41, 0x5c, 0x5f, 0x5e, 0x5d, 0x5b, 0x9d,
    0xc3, 0x59, 0x81, 0xc1, 0x00, 0x01, 0x00, 0x00, 0x41, 0x58, 0x41, 0x59, 0x41, 0x0f, 0x20, 0xd2, 0x48, 0x8b, 0x05, 0x0d,
    0x0f, 0x00, 0x00, 0x0f, 0x22, 0xd8, 0x4c, 0x89, 0x0d, 0x6b, 0x0f, 0x00, 0x00, 0x4c, 0x89, 0x15, 0x6c, 0x0f, 0x00, 0x00,
    0x4c, 0x89, 0x05, 0x6d, 0x0f, 0x00, 0x00, 0xeb, 0x97, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xf0, 0x48, 0xff, 0x05, 0xb8, 0x2e, 0x00, 0x00, 0x48, 0xcf, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x00,
    0xeb, 0x87, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x01, 0xe9, 0x74, 0xff, 0xff,
    0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x02, 0xe9, 0x64, 0xff, 0xff, 0xff, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x03, 0xe9, 0x54, 0xff, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0x6a, 0x00, 0x6a, 0x04, 0xe9, 0x44, 0xff, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x05,
    0xe9, 0x34, 0xff, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x06, 0xe9, 0x24, 0xff, 0xff,
    0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x07, 0xe9, 0x14, 0xff, 0xff, 0xff, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x08, 0xe9, 0x06, 0xff, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0x6a, 0x00, 0x6a, 0x09, 0xe9, 0xf4, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x0a, 0xe9, 0xe6,
    0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x0b, 0xe9, 0xd6, 0xfe, 0xff, 0xff, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x0c, 0xe9, 0xc6, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x0d, 0xe9, 0xb6, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0x6a, 0x0e, 0xe9, 0xa6, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x0f,
    0xe9, 0x94, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x10, 0xe9, 0x84, 0xfe, 0xff,
    0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x11, 0xe9, 0x76, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x12, 0xe9, 0x64, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0x6a, 0x00, 0x6a, 0x13, 0xe9, 0x54, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x14,
    0xe9, 0x44, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x15, 0xe9, 0x36, 0xfe, 0xff, 0xff, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x16, 0xe9, 0x24, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x17, 0xe9, 0x14, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0x6a, 0x00, 0x6a, 0x18, 0xe9, 0x04, 0xfe, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x19,
    0xe9, 0xf4, 0xfd, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x1a, 0xe9, 0xe4, 0xfd, 0xff,
    0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x1b, 0xe9, 0xd4, 0xfd, 0xff, 0xff, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x1c, 0xe9, 0xc4, 0xfd, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0x6a, 0x1d, 0xe9, 0xb6, 0xfd, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x1e, 0xe9, 0xa6,
    0xfd, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x6a, 0x00, 0x6a, 0x1f, 0xe9, 0x94, 0xfd, 0xff,
    0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x48, 0x87, 0x04, 0x24, 0x51, 0x52, 0x53, 0x55, 0x56, 0x57, 0x41, 0x50,
    0x41, 0x51, 0x41, 0x52, 0x41, 0x53, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0xfc, 0x48, 0x8d, 0x0d, 0x4e, 0x01,
    0x00, 0x00, 0x48, 0x29, 0xc8, 0x31, 0xd2, 0xb9, 0x05, 0x00, 0x00, 0x00, 0xf7, 0xf1, 0x8d, 0x58, 0x1f, 0x48, 0x89, 0xe5,
    0x48, 0x8b, 0x05, 0x75, 0x0c, 0x00, 0x00, 0x0f, 0x22, 0xd8, 0x48, 0x8b, 0x25, 0x83, 0x0c, 0x00, 0x00, 0x48, 0x83, 0xe4,
    0xf0, 0x48, 0x8b, 0x05, 0x70, 0x0c, 0x00, 0x00, 0x0f, 0x22, 0xe0, 0x48, 0x8b, 0x05, 0x5e, 0x0c, 0x00, 0x00, 0x0f, 0x22,
    0xc0, 0x0f, 0x01, 0x1d, 0x8c, 0x0c, 0x00, 0x00, 0x48, 0xff, 0x05, 0xcd, 0x0c, 0x00, 0x00, 0xc1, 0xe3, 0x04, 0x0f, 0xb7,
    0x05, 0x7b, 0x0c, 0x00, 0x00, 0x8d, 0x4b, 0x0f, 0x39, 0xc1, 0x77, 0x4b, 0x4c, 0x8b, 0x25, 0x6f, 0x0c, 0x00, 0x00, 0x49,
    0x01, 0xdc, 0x41, 0x8b, 0x44, 0x24, 0x04, 0xf6, 0xc4, 0x80, 0x74, 0x37, 0x41, 0x0f, 0xb7, 0x0c, 0x24, 0x25, 0x00, 0x00,
    0xff, 0xff, 0x09, 0xc8, 0x41, 0x8b, 0x4c, 0x24, 0x08, 0x48, 0xc1, 0xe1, 0x20, 0x48, 0x09, 0xc8, 0x49, 0x89, 0xe5, 0x8c,
    0xd2, 0x52, 0x41, 0x55, 0x9c, 0x48, 0x81, 0x0c, 0x24, 0x00, 0x02, 0x00, 0x00, 0x8c, 0xca, 0x52, 0x48, 0x8d, 0x0d, 0x03,
    0x00, 0x00, 0x00, 0x51, 0xff, 0xe0, 0xfa, 0x0f, 0x31, 0x48, 0xc1, 0xe2, 0x20, 0x48, 0x09, 0xd0, 0x48, 0x3b, 0x05, 0x59,
    0x0c, 0x00, 0x00, 0x77, 0x41, 0x0f, 0x01, 0x1d, 0x20, 0x0c, 0x00, 0x00, 0x48, 0x8b, 0x05, 0xf1, 0x0b, 0x00, 0x00, 0x0f,
    0x22, 0xc0, 0x48, 0x8b, 0x05, 0xef, 0x0b, 0x00, 0x00, 0x0f, 0x22, 0xe0, 0x48, 0x89, 0xec, 0x48, 0x8b, 0x05, 0xd2, 0x0b,
    0x00, 0x00, 0x0f, 0x22, 0xd8, 0x41, 0x5f, 0x41, 0x5e, 0x41, 0x5d, 0x41, 0x5c, 0x41, 0x5b, 0x41, 0x5a, 0x41, 0x59, 0x41,
    0x58, 0x5f, 0x5e, 0x5d, 0x5b, 0x5a, 0x59, 0x58, 0x48, 0xcf, 0x48, 0x8b, 0x45, 0x78, 0x48, 0x89, 0x05, 0xf3, 0x0b, 0x00,
    0x00, 0x31, 0xc0, 0x48, 0x89, 0x05, 0xf2, 0x0b, 0x00, 0x00, 0xb9, 0xff, 0x01, 0x00, 0x00, 0xe9, 0x1c, 0xfc, 0xff, 0xff,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc
};
// writing a line of the notebook, and changing one of the processor's numbers: only what is allowed
u8 o_careful[246] = {
    0x89, 0xc8, 0xd1, 0xe8, 0x0f, 0x82, 0x9e, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x40, 0x00, 0x00, 0x0f, 0x83, 0x93, 0x00, 0x00,
    0x00, 0x0f, 0xa3, 0x05, 0xe4, 0x03, 0x00, 0x00, 0x0f, 0x83, 0x86, 0x00, 0x00, 0x00, 0x81, 0xf9, 0x02, 0x40, 0x00, 0x00,
    0x0f, 0x84, 0x7c, 0x00, 0x00, 0x00, 0x81, 0xf9, 0x12, 0x40, 0x00, 0x00, 0x0f, 0x84, 0x81, 0x00, 0x00, 0x00, 0x81, 0xf9,
    0x26, 0x48, 0x00, 0x00, 0x0f, 0x84, 0x86, 0x00, 0x00, 0x00, 0x81, 0xf9, 0x00, 0x68, 0x00, 0x00, 0x0f, 0x84, 0x82, 0x00,
    0x00, 0x00, 0x81, 0xf9, 0x04, 0x68, 0x00, 0x00, 0x0f, 0x84, 0x80, 0x00, 0x00, 0x00, 0x0f, 0x79, 0xca, 0x0f, 0x96, 0xc0,
    0x0f, 0xb6, 0xc0, 0xc3, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
    0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x8d, 0x81, 0x7f, 0xff, 0xff, 0x3f, 0x83, 0xf8, 0x03, 0x76, 0x13, 0x8d,
    0x81, 0xfe, 0xfe, 0xff, 0x3f, 0x83, 0xf8, 0x01, 0x76, 0x08, 0x81, 0xf9, 0x7a, 0x01, 0x00, 0x00, 0x75, 0x0a, 0x48, 0x89,
    0xd0, 0x48, 0xc1, 0xea, 0x20, 0x0f, 0x30, 0xc3, 0x0f, 0x0b, 0x89, 0xd0, 0x33, 0x05, 0x4e, 0x01, 0x00, 0x00, 0x25, 0xfb,
    0xff, 0xff, 0xf7, 0x75, 0xef, 0xeb, 0xa3, 0x89, 0xd0, 0x33, 0x05, 0x45, 0x01, 0x00, 0x00, 0x25, 0xff, 0xfd, 0xff, 0xff,
    0x75, 0xde, 0xeb, 0x92, 0x48, 0x83, 0xfa, 0x01, 0x77, 0xd6, 0xeb, 0x8a, 0xf7, 0xc2, 0x00, 0x00, 0x00, 0x60, 0x75, 0xcc,
    0xeb, 0x80, 0x48, 0x89, 0xd0, 0x48, 0x23, 0x05, 0x28, 0x01, 0x00, 0x00, 0x48, 0x3b, 0x05, 0x29, 0x01, 0x00, 0x00, 0x75,
    0xb7, 0xe9, 0x68, 0xff, 0xff, 0xff
};

// Where the ways begin in the bridge's first page; the places of its numbers; how big everything is; and in the page with the
// small room's orders: the careful ones, the two numbers they compare with, and the table of lines that may be written.
enum { BRIDGE_OUT = 128, BRIDGE_NMI = 320, BRIDGE_MISHAPS = 336, BRIDGE_CARRY = 848, BRIDGE_CALLS = 1216, N_BIG_CR3 = 0,
    N_BIG_CR0 = 8, N_BIG_CR4 = 16, N_SMALL_CR3 = 32, N_SMALL_CR0 = 40, N_SMALL_CR4 = 48, N_SMALL_PILE = 56, N_BIG_LIST = 64,
    N_SMALL_LIST = 80, N_WHY = 96, N_AT = 104, N_PLACE = 112, N_LIMIT = 128, N_CALLS = 136, 
    CAREFUL = 1024, CAREFUL_NUMBER = 1152, CAREFUL_FIXED = 1536, CAREFUL_TABLE = 2048, TABLES_MOST = 200, TREE_ROWS = 100,
    FELL_LONG = 255, FELL_KEY = 256, FELL_PORTER = 257, FELL_TREE = 300 };
u64 second_always;                                         // 1 = every room gets the second wall (for tests)
u64 second_top, second_used; u64 second_tables[200];       // the small tree: its top, and the pages it's made of
u64 second_row[400]; u64 second_had[400]; u64 second_rows;  // what shall be in it: 4 numbers each; and how it was the last time
u64 second_copy, second_was, second_data, second_long;     // the copy of the shared variables; what it was given; the first ones
// one of the processor's numbers (c0000080), as it was before we changed it. 0 = we didn't
u64 second_nx;
u64 second_most = 20000;                                   // so many thousandths of a second may one answer take at most
u64 second_fell, second_fell_at, second_fell_place;        // the last mishap: which one, where Mantle was, what it reached for
u64 second_calls;                                          // how often the PC wanted something while the small side worked
u64 small_job, small_most, small_from;                     // what the small side shall do: 1 the rounds, 2 hang up

// ---- What shall be in the small tree. First only a list: then it's easy to see whether something changed since the last time.
enum { HOW_RUN = 1, HOW_READ = 2, HOW_WRITE = 3, HOW_PORTER = 4 };
// tree_wants: at this place n bytes that really lie at "real".   tree_has: the same, where it really lies. Nothing at 0: that's
// right too. (With HOW_PORTER: not for Mantle without rights, only for the porter.)
void tree_wants(u64 at, u64 real, u64 n, u64 how)
{
    if (second_rows >= TREE_ROWS) { second_rows = TREE_ROWS + 1; return; }
    u64 *r = second_row + second_rows * 4; r[0] = at; r[1] = real; r[2] = n; r[3] = how; second_rows++;
}
void tree_has(u64 at, u64 n, u64 how) { if (at && n) tree_wants(at, at, n, how); }
// second_program: Mantle's program, part by part, as its beginning in memory says (me + 64: where it lies). "find": only look for
// its shared variables. 0 = it isn't built as it should be: then there's no second wall.
u64 second_program(u64 find)
{
    u64 base = get64(me + 64); u64 h = base + get32(base + 60); u64 many = get16(h + 6); u64 s = h + 24 + get16(h + 20);
    if (!base || base % PAGE || get32(h) != 0x4550) return 0;
    if (find) second_data = 0;
    for (u64 i = 0; i < many; i++) {
        u64 n = get32(s + i * 40 + 8); u64 at = base + get32(s + i * 40 + 12); u64 may_ = get32(s + i * 40 + 36);
        if (may_ >> 25 & 1 || !n) continue;                // (a part that nobody needs any more)
        if (may_ >> 31 & 1) {
            if (may_ >> 29 & 1) return 0;                  // (written and run: never)
            if (!find) { tree_wants(at, second_copy, second_long, HOW_WRITE); continue; }
            if (second_data || at % PAGE) return 0;
            second_data = at; second_long = (n + PAGE - 1) / PAGE * PAGE;
        } else if (!find) { u64 how = HOW_READ; if (may_ >> 29 & 1) how = HOW_RUN; tree_has(at, n, how); }
    }
    return second_data != 0;
}
// second_drives: the room's drives. Of a big disk not the last page (its open files). Of the last moment's table the numbers only
// to read: they say how long it is.
void second_drives()
{
    for (u64 d = 0; d < NO_DRIVE; d++) if (drive_(d, D_AT)) tree_has(drive_(d, D_AT), (drive_pages(d) - drive_big(d)) * PAGE,
        HOW_WRITE);
    u64 k = keep_at(); if (!k) return;
    tree_has(k, PAGE, HOW_READ); tree_has(k + PAGE, keep_bits(keep_(K_DISK)) * PAGE, HOW_WRITE);
}
// second_lists: everything that the small side needs, and nothing else.
// (What the room may do lies in its extra memory: only to read. Or a tricked Mantle could give the room the internet.)
u64 second_lists()
{
    second_rows = 0; u64 b = second_at; if (!second_program(0)) return 0;
    tree_has(b, PAGE, HOW_RUN | HOW_PORTER); tree_has(b + PAGE, PAGE, (HOW_READ + second_full) | HOW_PORTER);
    tree_has(b + 2 * PAGE, PAGE, HOW_READ | HOW_PORTER); tree_has(b + 3 * PAGE, PAGE, HOW_WRITE | HOW_PORTER);
    tree_has(b + 4 * PAGE, PAGE, HOW_RUN); tree_has(b + 5 * PAGE, (1 + second_full * 2) * PAGE, HOW_WRITE);
    tree_has(b + BRIDGE_PAGES * PAGE, PILE_PAGES * PAGE, HOW_WRITE);
    u64 parts_ = my_list;
    if (second_full) parts_ = porter_list();
    tree_has(parts_, PAGE, HOW_READ | HOW_PORTER); tree_has(my_task, PAGE, HOW_READ | HOW_PORTER);
    tree_has(rubbish, PAGE, HOW_WRITE);
    for (u64 i = 0; i < ram_many; i++) tree_has(ram_at[i], ram_run(ram_from[i]), HOW_WRITE);
    u64 e = extra(0); tree_has(room_note, PAGE, HOW_WRITE);
    tree_has(e - extra_more(), extra_more() + X_MAY, HOW_WRITE);
    tree_has(e + X_MAY, PAGE, HOW_READ);
    tree_has(e + X_MAY + PAGE, EXTRA_SIZE - X_MAY - PAGE, HOW_WRITE);
    second_drives(); tree_has((u64)said, SAID_ROOM + 8, HOW_WRITE); tree_has((u64)door_memory, DOOR_MEMORY, HOW_WRITE);
    if (picture_dots) {
        tree_has((u64)picture_was, picture_was_size, HOW_WRITE); tree_has((u64)picture_dots, picture_size, HOW_WRITE);
        tree_has((u64)stretch_x, our_wide * 8 + 8, HOW_WRITE); tree_has((u64)stretch_y, our_high * 8 + 8, HOW_WRITE);
        tree_has((u64)stretch_new, NEW_ROOM, HOW_WRITE); tree_has((u64)stretch_raw, RAW_ROOM + 8, HOW_WRITE);
        tree_has((u64)stretch_rows, our_wide * 8 + 64, HOW_WRITE);
    }
    // (what is read at each way in, on a processor that can't empty its first store by itself: mantle/keeping/fresh.c)
    if (fresh_reads == 1) for (u64 i = 0; i < 16; i++) tree_has(fresh_pages[i], PAGE, HOW_READ | HOW_PORTER);
    return second_rows <= TREE_ROWS;
}

// ---- The small tree itself.
// tree_bits: what stands in a line of it: 1 = there, 2 = may be written, 4 = also for a program without rights, 128 = 2 MB in one
// piece, highest bit = may not be run.
u64 tree_bits(u64 how)
{
    u64 v = 1; if (second_full && !(how & HOW_PORTER)) v = 5; how = how & 3; if (how == HOW_RUN) return v;
    if (how == HOW_WRITE) v = v | 2;
    return v | (u64)1 << 63;
}
// tree_table: one more page for the tree, empty. 0 = no memory.
u64 tree_table()
{
    if (second_used >= TABLES_MOST) return 0;
    if (!second_tables[second_used]) second_tables[second_used] = page_new();
    u64 t = second_tables[second_used]; if (!t) return 0;
    fill((u8 *)t, 0, PAGE); second_used++; return t;
}
// tree_line: the line for this place. "to": 0 = on the last floor, 1 = a line for 2 MB. 0 = no memory, or something is there.
u64 tree_line(u64 at, u64 to)
{
    u64 table = second_top;
    for (u64 floor = 3; floor > to; floor--) {
        u64 l = table + (at >> (12 + floor * 9) & 511) * 8; u64 is = get64(l); if (is & 128) return 0;
        if (!is) { is = tree_table(); if (!is) return 0; is = is | 3 | second_full << 2; put64(l, is); }
        table = is & 0xffffffffff000;
    }
    return table + (at >> (12 + to * 9) & 511) * 8;
}
// tree_shows: one row of the list into the tree. Whole pages only, and never two things at one place.
u64 tree_shows(u64 at, u64 real, u64 n, u64 how)
{
    if (at % PAGE || real % PAGE || !real || real >> 47 || at >> 47) return 0;
    n = (n + PAGE - 1) / PAGE * PAGE;
    while (n) {
        u64 big = at % PAGE_BIG == 0 && real % PAGE_BIG == 0 && n >= PAGE_BIG && how == HOW_WRITE; u64 k = PAGE;
        if (big) k = PAGE_BIG;
        u64 l = tree_line(at, big); if (!l || get64(l)) return 0;
        put64(l, real | tree_bits(how) | big << 7); at = at + k; real = real + k; n = n - k;
    }
    return 1;
}
// second_tree: is the small tree still right? If not, it's made anew. 0 = it can't be made.
u64 second_tree()
{
    if (!second_lists()) return 0;
    u64 n = second_rows * 32; fill((u8 *)second_row + n, 0, TREE_ROWS * 32 - n);
    if (second_top && same_bytes((u8 *)second_row, (u8 *)second_had, TREE_ROWS * 32)) return 1;
    second_used = 0; second_top = tree_table(); if (!second_top) return 0;
    for (u64 i = 0; i < second_rows; i++) {
        u64 *r = second_row + i * 4; if (!tree_shows(r[0], r[1], r[2], r[3])) { second_top = 0; return 0; }
    }
    // (a processor whose trees have one floor more)
    if (cr4_in >> 12 & 1) {
        u64 t = tree_table();
        if (!t) {
            second_top = 0;
            return 0;
        }
        put64(t, second_top | 3 | second_full << 2); second_top = t;
    }
    copy((u8 *)second_had, (u8 *)second_row, TREE_ROWS * 32); return 1;
}

// ---- The places in the room's note: from which byte on, how many. The small side can write on the note, and the big side goes
// by these places. So the big side keeps its own.
u64 places_[14] = { 0, 64, 272, 240, 936, 16, 1536, 128, 1696, 160, 1856, 160, 0, 0 };
u8 places_kept[1024];
// second_places: 0 = remember them, 1 = put them back.
void second_places(u64 back)
{
    u64 k = 0;
    for (u64 i = 0; places_[i + 1]; i = i + 2) {
        u8 *n = (u8 *)room_note + places_[i]; u64 m = places_[i + 1];
        if (back) copy(n, places_kept + k, m); else copy(places_kept + k, n, m);
        k = k + m;
    }
    log_places(back);
}

// ---- The orders that the small side may use. The lines of the notebook that it may write: none of Golem's own, none that names
// a place in our memory. (Of 4002, 4012 and 4826 only a part: the careful order looks.)
u64 small_lines[34] = { 0x4002, 0x4012, 0x4016, 0x4018, 0x401a, 0x401c, 0x482e, 0x4824, 0x4826, 0x482a, 0x2010, 0x2804, 0x2806,
    0x280a, 0x280c, 0x280e, 0x2810, 0x6004, 0x6006, 0x6800, 0x6802, 0x6804, 0x6816, 0x6818, 0x681a, 0x681c, 0x681e, 0x6820,
    0x6822, 0x6824, 0x6826, 0x4810, 0x4812, 0 };
// small_line: a cross in the table: this line may be written.   jump_to: at this place the order "go on over there".
void small_line(u64 l)
{
    if (second_full) { porter_line(l); return; }
    u8 *t = (u8 *)second_at + 4 * PAGE + CAREFUL_TABLE; t[l / 16] = (u8)(t[l / 16] | 1 << (l / 2 & 7));
}
void jump_to(u64 from, u64 to) { u8 *p = (u8 *)from; p[0] = 0xe9; put32(from + 1, to - from - 5); }
// small_lines_: all of them.
void small_lines_()
{
    for (u64 i = 0; small_lines[i]; i++) small_line(small_lines[i]);
    for (u64 i = 0; i < 16; i = i + 2) {
        small_line(0x0800 + i); small_line(0x4800 + i); small_line(0x4814 + i); small_line(0x6806 + i);
    }
}
// second_orders: the page with them. Everything else there is a mishap (cc). (With a porter: only the small room's side of his
// door.)
void second_orders()
{
    u64 p = second_at + 4 * PAGE; u8 *to = (u8 *)p;
    if (second_full) { fill(to, 0xcc, PAGE); copy(to, o_asks, ASKS_LONG); small_lines_(); return; }
    fill(to, 0xcc, CAREFUL_TABLE); fill(to + CAREFUL_TABLE, 0, 2048);
    copy(to + DO_TELL, o_tell, 27); copy(to + DO_TICKS, o_ticks, 10); copy(to + DO_INSIDE, o_inside, 10);
    copy(to + DO_READ, o_read, 6); copy(to + DO_FORGET_ROOM, o_forget_room, 12); copy(to + DO_GET_DEBUG, o_get_debug, 35);
    copy(to + DO_PUT_DEBUG, o_put_debug, 35); copy(to + DO_GO, o_go, 410);
    copy(to + DO_EMPTY, o_empty, 3); copy(to + CAREFUL, o_careful, 246);
    // (the way into the room ends with "interrupts as they were before" (9d c3). Here it's "interrupts on" (59 fb c3), whatever
    // lies on the pile: both guards against circles hang on them)
    to[DO_GO + 408] = 0x59; to[DO_GO + 409] = 0xfb; to[DO_GO + 410] = 0xc3;
    jump_to(p + DO_WRITE, p + CAREFUL); jump_to(p + DO_SET_INSIDE, p + CAREFUL_NUMBER); small_lines_();
}
// second_bridge: the bridge's own orders, and behind them one little call for each thing the PC may want (32 to 255).
void second_bridge()
{
    u8 *to = (u8 *)second_at; fill(to, 0xcc, PAGE); u64 calls = BRIDGE_CALLS; u64 carry_ = BRIDGE_CARRY;
    if (second_full) { calls = PORTER_CALLS; carry_ = PORTER_CARRY; copy(to, o_porter, PORTER_CALLS); }
    else copy(to, o_bridge, BRIDGE_CALLS);
    for (u64 i = 0; i < 224; i++) {
        u64 at = second_at + calls + i * 5; to[calls + i * 5] = 0xe8; put32(at + 1, second_at + carry_ - at - 5);
    }
}
// second_list: the list for mishaps (0 to 31) and for what the PC wants, each with a pile of its own in the task (1; 2 for the
// NMI; 3 for what the PC wants), and the crosses "used" in our list of memory parts: the processor would make them, and can't.
void second_list()
{
    u64 to = second_at + 2 * PAGE; u64 cs = get16((u64)lists_were + 32) & 0xf8; u64 ways = second_at + BRIDGE_MISHAPS;
    u64 nmi = second_at + BRIDGE_NMI; u64 calls = second_at + BRIDGE_CALLS;
    if (second_full) {
        cs = PARTS_AT; ways = second_at + PORTER_MISHAPS; nmi = second_at + PORTER_NMI; calls = second_at + PORTER_CALLS;
    }
    for (u64 i = 0; i < 256; i++) {
        u64 p = ways + i * 16; u64 pile = 1; if (i == 2) { p = nmi; pile = 2; }
        if (i > 31) { p = calls + (i - 32) * 5; pile = 3; }
        put64(to + i * 16, (p & 0xffff) | cs << 16 | pile << 32 | 0x8e0000000000 | (p >> 16 & 0xffff) << 48);
        put64(to + i * 16 + 8, p >> 32);
    }
    put64(my_task + 36, second_at + 4 * PAGE); put64(my_task + 44, second_at + 3 * PAGE + 1024);
    put64(my_task + 52, second_at + 3 * PAGE + 2560);
    for (u64 i = 8; i + 8 <= task_line; i = i + 8) {
        u64 l = get64(my_list + i); if (l >> 44 & 1 && l >> 47 & 1) put64(my_list + i, l | (u64)1 << 40);
    }
    if (second_full) porter_parts(second_at + 2 * PAGE);
}
// second_numbers: the numbers on the bridge, and what the processor puts in when the room stops.   second_leaves: when the room
// stops, it's the big side again.
void second_numbers()
{
    u64 n = second_at + PAGE; u64 c0 = order(DO_GET_CR0, 0, 0, 0); u64 c4 = cr4_in & 0xffffffffffffff7f;
    put64(n + N_BIG_CR3, order(DO_GET_CR3, 0, 0, 0)); put64(n + N_BIG_CR0, c0); put64(n + N_BIG_CR4, cr4_in);
    // (with a porter: "write-protected also for us" on; "the boxes are somebody else's" (8), "there are none" (4) and "complain
    // about crooked places" (262144) off)
    u64 s0 = c0 | 65536; if (second_full) { s0 = s0 & 0xfffffffffffbfff3; c4 = porter_cr4(); }
    put64(n + N_SMALL_CR3, second_top); put64(n + N_SMALL_CR0, s0); put64(n + N_SMALL_CR4, c4);
    copy((u8 *)n + N_BIG_LIST, lists_were + 16, 10); put16(n + N_SMALL_LIST, 4095);
    put64(n + N_SMALL_LIST + 2, second_at + 2 * PAGE);
    u8 fixed[32]; u64 f = (u64)fixed; if (!second_full) f = second_at + 4 * PAGE + CAREFUL_FIXED;
    put64(f, noted(0x4002)); put64(f + 8, noted(ENTER_)); put64(f + 16, cr4_not_yours() | cr4_ours()); put64(f + 24, cr4_ours());
    if (second_full) porter_comes(f);
    note_(0x6c00, s0); note_(0x6c02, second_top); note_(0x6c04, c4); note_(0x6c0e, second_at + 2 * PAGE);
}
void second_leaves()
{
    if (second_full) { porter_goes(); write_golem(); return; }
    u64 n = second_at + PAGE; note_(0x6c00, get64(n + N_BIG_CR0)); note_(0x6c02, get64(n + N_BIG_CR3));
    note_(0x6c04, cr4_in); note_(0x6c0e, get64((u64)lists_were + 18));
}

// ---- Building it, and taking it away.
// second_wants: shall this room have it? (Its settings say "second wall yes", or "full": then it's 2.)
u64 second_wants() { u64 w = may_second(); if (second_always > w) w = second_always; return w; }
// second_cant: it can't be built. Then the room doesn't start: a wall that isn't there is never passed over in silence.
u64 second_cant(u8 *why)
{
    show((u8 *)"The second wall can't be built here: "); show_line(why);
    if (*may_name()) show_line((u8 *)"To start this room without it: SECOND WALL in its PERMISSIONS, MORE (in its settings: second wall no).");
    else show_line((u8 *)"A room of its own can do without it: mantle may new NAME DISK, and in its settings: second wall no.");
    return 0;
}
// second_stop: the small room is taken away, and everything in it is wiped. (Its tree lies in pages of the first wall's:
// wall_stop gives them back.)
void second_stop()
{
    if (second_nx) { order(DO_SET_INSIDE, 0xc0000080, second_nx, 0); second_nx = 0; }
    if (second_at) hatch_box = 0;
    pages_give(second_at, (BRIDGE_PAGES + PILE_PAGES + porter_pages()) * PAGE); pages_give(second_copy, second_long);
    pages_give(second_was, second_long);
    fill((u8 *)second_tables, 0, TABLES_MOST * 8); second_at = 0; second_copy = 0; second_was = 0; second_top = 0;
}
// second_start: build it, if this room shall have it. The engine is on already, and the notebook isn't written yet. 0 = it can't
// be built.
u64 second_start()
{
    second_at = 0; second_copy = 0; second_was = 0; second_top = 0; second_nx = 0; second_fresh = 1; second_fell = 0;
    fill((u8 *)second_tables, 0, TABLES_MOST * 8); second_full = second_wants() == 2; if (!second_wants()) return 1;
    if (what_says(0x80000000, 0, 0) < 0x80000001 || !(what_says(0x80000001, 0, 3) >> 20 & 1))
        return second_cant((u8 *)"this processor (or its BIOS) has no pages that can't be run.");
    if (second_full && !porter_can()) return second_cant((u8 *)"this processor has no door for programs without rights.");
    if (!second_program(1)) return second_cant((u8 *)"Mantle's program isn't laid out for it.");
    u64 n = BRIDGE_PAGES + PILE_PAGES + porter_pages(); u64 p = 0;
    if (!ask(boot, 40, 0, 1, n, (u64)&p, 0, 0)) { fill((u8 *)p, 0, n * PAGE); second_at = p; }
    second_copy = pages_for(second_long); second_was = pages_for(second_long);
    if (!second_at || !second_copy || !second_was) { second_stop(); return second_cant((u8 *)"there isn't enough memory."); }
    // ("pages that may not be run" on. And with a porter: the quick calls off (1). Their place is one of the numbers that the
    // room itself sets, so with them a program without rights would get all rights at a place of the room's choice)
    u64 e = inside(0xc0000080); u64 w = e | 2048; if (second_full) w = w & 0xfffffffffffffffe;
    if (w != e) { order(DO_SET_INSIDE, 0xc0000080, w, 0); second_nx = e; }
    for (u64 i = 0; i < 3; i++) porter_was[i] = inside(0x174 + i);
    hatch_box = second_at + 5 * PAGE; second_bridge(); second_orders(); second_list(); return 1;
}

// ---- There and back
// small: where the small side's copy of this shared variable lies.   small_put: change it there.
u64 small(u64 x) { return second_copy + x - second_data; }
void small_put(u64 x, u64 v) { put64(small(x), v); }
// second_gets: what the small side is given: everything if it's new; else only what the big side changed since the last time. Its
// own changes it keeps. And never the firmware: all places of it are 0 there.
void second_gets()
{
    u64 *ours = (u64 *)second_data; u64 *was = (u64 *)second_was; u64 *its = (u64 *)second_copy;
    for (u64 i = 0; i < second_long / 8; i++) { u64 v = ours[i]; if (second_fresh || v != was[i]) { its[i] = v; was[i] = v; } }
    second_fresh = 0; small_put((u64)&small_side, 1); small_put((u64)&hatch_open, second_at + BRIDGE_OUT);
    small_put((u64)&orders, second_at + 4 * PAGE); small_put((u64)&boot, 0); small_put((u64)&runtime, 0);
    if (second_full) { small_put((u64)&hatch_open, second_at + 4 * PAGE + ASKS_HATCH); small_put((u64)&fresh_reads, 0); }
    small_put((u64)&system_table, 0); small_put((u64)&screen, 0); small_put((u64)&keys, 0); small_put((u64)&desk, 0);
}
// back_one: one variable comes back, if it isn't bigger than it may be.   back_row: so many numbers beside each other.
void back_one(u64 x, u64 most)
{
    u64 v = get64(small(x));
    if (v <= most) put64(x, v);
    put64(second_was + x - second_data, get64(x));
}
void back_row(u64 x, u64 n) { for (u64 i = 0; i < n; i++) back_one(x + i * 8, 0xffffffffffffffff); }
// second_back: what comes back, by name. None is a place in memory or a size, except said_size, which is measured.
void second_back()
{
    u64 all = 0xffffffffffffffff;
    back_one((u64)&ended, E_BROKEN); back_one((u64)&ended_why, all); back_one((u64)&rounds, all); back_one((u64)&ran, 1);
    back_one((u64)&room_key, 65535); back_one((u64)&resting_, 1); back_one((u64)&rest_ticks, all);
    back_one((u64)&said_size, SAID_ROOM - 1); back_one((u64)&in_picture, 1); back_row((u64)stops_for, 70);
    back_one((u64)&calls_nmi, all); back_one((u64)&waits_for_it, 1); back_one((u64)&holds_was, all);
    back_one((u64)&ports_refused, all); back_one((u64)&tried_orders, all); back_one((u64)&tried_numbers, all);
    back_one((u64)&tried_bios, all); back_one((u64)&tried_count, 16); back_row((u64)tried_doors, 16);
    back_one((u64)&pictures_shown, all); back_one((u64)&speaker_told, all); back_one((u64)&speaker_no, 1);
    back_one((u64)&esc_first, all); back_one((u64)&esc_last, all); back_one((u64)&esc_again, all); back_row((u64)esc_row, 5);
    back_one((u64)&key_was, all); back_one((u64)&key_five, 1); back_one((u64)&big_turn, all); back_one((u64)&play_up, all);
    picture_all = 1; letters_on = 0;
}
// second_entry: where Mantle's program begins in memory: the place of efi_main. (Our own compiler can't name the place of any
// other function.) So the small side begins there too, and efi_main asks first which side it's on.
u64 second_entry() { u64 base = get64(me + 64); return base + get32(base + get32(base + 60) + 40); }
// small_begins: the first thing that runs on the small side: its job. And then it says that it's done, for ever.
void small_begins()
{
    if (small_job == 1) rounds_go(small_most, small_from);
    if (small_job == 2) door_all_end((u8 *)"the room stands still, or ended");
    while (1) hatch(ASK_OVER, 0, 0, 0);
}
// second_fails: Mantle was caught, or the small room couldn't be made: the room is over.
void second_fails(u64 what, u64 at, u64 place_)
{
    second_fell = what; second_fell_at = at; second_fell_place = place_; ended = E_WALL; if (what != FELL_TREE) spoiled = 1;
}
// second_keys: the rounds are over, says the small side. Does that fit to the keys that it got? 0 = no.
u64 second_keys(u64 from)
{
    if (!with_screen) return 1;
    // (somebody wanted to go out, and it says "only the time is over")
    if (asked_out && (ended == E_NONE || ended == E_HUNG || ended == E_AGAIN)) return 0;
    if (ended == E_YOU && room_key != ESC && room_key != asked_key) return 0;
    return asked_last != from || ticks() - from < 2000 * ticks_ms;      // (it never asked for any key)
}
// second_goes: let the small side do its job; answer its questions until it's done, or a mishap ends it. "from": when the rounds
// began. (The NMIs that the bridge counted are added to the others.)
// THE LIMIT: the rounds may last as long as they should (most), and second_most more: that's for the last answer. While the big
// side waits for the pendrive or the Wi-Fi, that time doesn't count, up to ten minutes. In a room that you see, keys must be
// asked for all the time; and if you want to go out (F12, Esc held), it has two seconds.
void second_goes(u64 job, u64 most, u64 from)
{
    if (may_internet()) door_start_memory();               // (the small side can't take any)
    if (!second_tree()) { second_fails(FELL_TREE, 0, 0); return; }
    small_job = job; small_most = most; small_from = from; second_numbers(); second_places(0); second_gets();
    u64 n = second_at + PAGE; u64 pile = second_at + (BRIDGE_PAGES + PILE_PAGES) * PAGE - 328; u64 limit = 0xffffffffffffffff;
    u64 start_ = ticks(); if (job != 1) from = start_; if (most || job != 1) limit = from + (most + second_most) * ticks_ms;
    u64 more = 600000 * ticks_ms; u64 seen = job == 1 && with_screen; asked_key = 0; asked_out = 0; asked_last = start_;
    asked_esc = 0; fill((u8 *)pile, 0, 328); put64(pile + 64, 0x202);
    put64(pile + 72, second_entry()); put64(n + N_SMALL_PILE, pile);
    if (second_full) { put64(n + N_SMALL_PILE, pile + 80); put64(n + PN_RIP, second_entry()); }
    while (1) {
        u64 now = limit; if (seen && asked_last + second_most * ticks_ms < now) now = asked_last + second_most * ticks_ms;
        if (seen && asked_out && asked_out + 2000 * ticks_ms < now) now = asked_out + 2000 * ticks_ms;
        if (ticks() > now) { second_fails(FELL_LONG, 0, 0); break; }
        put64(n + N_WHY, 0); put64(n + N_LIMIT, now);
        firmware_function go = (firmware_function)second_at; go(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        // (the small side goes into the room, and could leave the switch of the big boxes as the room had it. Then the next order
        // of ours that puts them away would be a mistake, and here nobody catches those. Only asked
        // first: writing it is slow where this PC is a pretend one itself)
        if (kinds_big && order(DO_GET_X, 0, 0, 0) != kinds_big) order(DO_PUT_X, kinds_big, 0, 0);
        u64 t = ticks(); second_places(1); u64 why = get64(n + N_WHY);
        if (why) {
            second_fails(why - 256, get64(n + N_AT), get64(n + N_PLACE));
            // (a part of the PC is broken: that isn't Mantle's fault. But it was in the middle of an answer, so nothing is kept)
            if (second_fell == 18) broken();
            break;
        }
        u64 what = get64(hatch_box + BOX_WHAT);
        if (what == ASK_OVER) { second_back(); if (seen && !second_keys(start_)) second_fails(FELL_KEY, 0, 0); break; }
        hatch_does(); second_places(0);
        if (what != ASK_CHUNK && what != ASK_AWAY && what != ASK_ONLINE && what != ASK_LOG) continue;
        t = ticks() - t; if (t < ticks_ms) t = 0; if (t > more) t = more;
        more = more - t; asked_last = asked_last + t; if (limit + t > limit) limit = limit + t;
    }
    second_calls = get64(n + N_CALLS); calls_nmi = calls_nmi + get64(second_at + 3 * PAGE); put64(second_at + 3 * PAGE, 0);
    second_leaves();
}
// second_hangs: before the room stands still, ends or restarts: whoever talks to somebody on the internet says goodbye, on the
// small side, because only that one knows the connections; and each gets its line in the record. (How the room ended stays.)
void second_hangs()
{
    if (!second_at || spoiled || !second_top || !door_memory) return;
    u64 how = ended; u64 why = ended_why; second_goes(2, 0, 0); if (ended != E_WALL) { ended = how; ended_why = why; }
}
// second_says: in words: what happened at the second wall.
void second_says()
{
    if (second_fell == FELL_TREE) {
        show_line((u8 *)"The second wall couldn't be built, so the room was closed. There isn't enough memory.");
        return;
    }
    if (second_fell == FELL_PORTER) show((u8 *)"Mantle asked the porter for something that it may not.");
    else if (second_fell == FELL_KEY) show((u8 *)"Mantle didn't obey your keys any more.");
    else if (second_fell == FELL_LONG) show((u8 *)"Mantle went round in circles while it answered the room.");
    else show((u8 *)"Mantle reached where it may not.");
    show_line((u8 *)" The room was closed, and nothing of it was kept. Older saves are still there.");
    show((u8 *)"        (the second wall: mishap "); show_number(second_fell); show((u8 *)" at "); show_hex(second_fell_at, 12);
    if (second_fell == 14) { show((u8 *)", for the place "); show_hex(second_fell_place, 16); }
    show((u8 *)")\n");
}
