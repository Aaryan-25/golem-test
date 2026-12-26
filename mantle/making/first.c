// mantle/making/first.c: the first rooms: hello, the wall, the freeze guard
//
// Two tiny programs that run inside a room, written as the processor reads them. They know nothing about Mantle: they would do
// the same on a real PC.

// The first program, in words:
//   say "Hello" through the serial port, letter by letter, waiting each time until the port is ready
//   read what lies at the place written at 500 (hex), and put it at 504. Then write zeros over it. (Mantle writes the place of a secret of Golem's there.)
//   ask the processor what it is, and put the answer at 508
//   take a byte from port b2 (hex; in a real PC the board's own chip is there), and put it at 50c. A 1 at 50d: "I got this far"
//   say the second sentence, and rest
u8 first_program[109] = {
    0xbc, 0x00, 0x80, 0x00, 0x00, 0xbe, 0x6d, 0x10, 0x00, 0x00, 0xe8, 0x41, 0x00, 0x00, 0x00, 0x8b, 0x0d, 0x00, 0x05, 0x00, 0x00,
        0x8b, 0x01, 0xa3, 0x04, 0x05, 0x00, 0x00, 0xc7, 0x01, 0x00, 0x00, 0x00, 0x00, 0xb8, 0x00, 0x00, 0x00, 0x00, 0x0f, 0xa2,
        0xb8, 0x01, 0x00, 0x00, 0x00, 0x0f, 0xa2, 0x89, 0x0d, 0x08, 0x05, 0x00, 0x00, 0xe4, 0xb2, 0xa2, 0x0c, 0x05, 0x00, 0x00,
        0xc6, 0x05, 0x0d, 0x05, 0x00, 0x00, 0x01, 0xbe, 0x9d, 0x10, 0x00, 0x00, 0xe8, 0x02, 0x00, 0x00, 0x00, 0xfa, 0xf4, 0xba,
        0xf8, 0x03, 0x00, 0x00, 0xac, 0x84, 0xc0, 0x74, 0x12, 0x88, 0xc4, 0x80, 0xc2, 0x05, 0xec, 0xa8, 0x20, 0x74, 0xfb, 0x80,
        0xea, 0x05, 0x88, 0xe0, 0xee, 0xeb, 0xe9, 0xc3
};
// first_words: what the first room says.
u8 *first_words() { return (u8 *)"Hello. I'm a room, and I think I'm a whole PC.\n"; }
// second_words: what it says after it was caught.
u8 *second_words() { return (u8 *)"I reached for something outside my own memory, and carried on.\n"; }

// The second program: "let nothing interrupt me", and then go round in circles for ever.
u8 hang_program[3] = { 0xfa, 0xeb, 0xfe };

// say_room: what the room said, line by line.
void say_room()
{
    said[said_size] = 0; show((u8 *)"        the room says: ");
    for (u64 i = 0; i < said_size; i++) {
        show_n(said + i, 1);
        if (said[i] == '\n' && i + 1 < said_size) show((u8 *)"                       ");
    }
    if (!said_size) show((u8 *)"(nothing)\n");
}

enum { ROOM_16 = 16777216 };
// first_room: hello, and the wall. 1 = all went as it should.
u64 first_room()
{
    // A secret in Golem's memory, below 4 GB, because the little program can't reach further than that.
    // A secret outside the room. The room will try to read it, and to write over it.
    u64 secret = 0xffffffff; if (ask(boot, 40, 1, 2, 1, (u64)&secret, 0, 0)) { bad((u8 *)"no memory for the secret"); return 0; }
    put64(secret, 0x60136060136e6f77); u64 went = 0;
    if (!room_make(ROOM_16, first_program, 109)) bad((u8 *)"the room couldn't be made");
    else {
        // Put its program and its words into it, and run it.
        copy((u8 *)room_at + PAGE + 109, first_words(), 48);
        copy((u8 *)room_at + PAGE + 157, second_words(), 64); put32(room_at + 0x500, secret);
        room_run(5000); u64 r = room_at; u64 got = get32(r + 0x504); u64 told = get32(r + 0x508);
        u64 key_ = get16(r + 0x50c); u64 said_all = said_size == 47 + 63;
        say_room(); how_it_ended();
        if (ended == E_RESTS && said_all) good((u8 *)"a room ran, and said hello through a pretend serial port");
        else {
            bad((u8 *)"the room didn't get to its end"); said_all = 0;
        }
        // Did the wall hold? It must have got rubbish, and the secret must be as it was.
        if (said_all) {
            went = 1; u64 outside_ = secret >= ROOM_16;
            if (outside_ && refused && got == 0xffffffff && get64(secret) == 0x60136060136e6f77) {
                show((u8 *)"  ok    the wall: it reached for Golem's memory at ");
                show_hex(secret, 8);
                show_line((u8 *)", was REFUSED, and got rubbish. The secret is as it was");
            }
            else {
                bad((u8 *)"THE WALL DIDN'T HOLD, or couldn't be tried");
                show((u8 *)"        it got "); show_hex(got, 8); show((u8 *)", refused ");
                show_number(refused); show((u8 *)" times, the secret is now ");
                show_hex(get64(secret), 16); show((u8 *)"\n"); went = 0;
            }
            // The same for the doors of the PC, and for the question "what processor are you?".
            if ((key_ & 0xff) == 0xff && ports_refused) good((u8 *)"the ports: it reached for a part of the real PC, and there was nothing");
            else {
                bad((u8 *)"it got something from a real port"); went = 0;
            }
            if (!(told >> 31 & 1) && !(told >> 5 & 1)) good((u8 *)"the lie: it asked the processor, and nothing told it that it's in a room");
            else {
                bad((u8 *)"the processor told it that it's in a room"); went = 0;
            }
        }
    }
    room_end(); ask(boot, 48, secret, 1, 0, 0, 0, 0); return went;
}
// second_room: the freeze guard.
u64 second_room()
{
    u64 went = 0;
    if (!room_make(ROOM_16, hang_program, 3)) bad((u8 *)"the room couldn't be made");
    else {
        show_line((u8 *)"        a room that hangs on purpose ..."); u64 t = ticks();
        room_run(2000); t = (ticks() - t) / ticks_ms; how_it_ended();
        if (ended == E_HUNG) {
            show((u8 *)"  ok    the freeze guard: it was thrown out after "); show_number(t);
            show_line((u8 *)" thousandths of a second"); went = 1;
        }
        else bad((u8 *)"the room should have hung, and didn't");
    }
    room_end(); return went;
}
