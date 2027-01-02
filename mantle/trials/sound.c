// mantle/trials/sound.c: "mantle sound test": a room that plays a little tune
//
// Every other test asks Mantle whether all is right. This one you can hear. A small program in a room finds the sound card, and
// plays three notes that lie ready in its memory. Mantle makes a fingerprint of everything that leaves the room, and compares it
// with what was laid in: if they're the same, not one number was lost, doubled or changed. What the loudspeaker makes of it, only
// your ears can say.
// Then a second room, without the right: it may find nothing.
// (The program: mantle/tries/sound.asm. In a task nothing sounds, but everything else is tried.)

enum { TUNE_LONG = 72000, TUNE_AT = 0x100000, TUNE_LIST = 0x10000 };
u8 sound_program[266] = {
    0xbc, 0x00, 0x80, 0x00, 0x00, 0xbb, 0x00, 0x00, 0x00, 0x80, 0x89, 0xd8, 0xe8, 0x24, 0x00, 0x00, 0x00, 0x3d, 0x86, 0x80,
    0x15, 0x24, 0x74, 0x28, 0x81, 0xc3, 0x00, 0x08, 0x00, 0x00, 0x81, 0xfb, 0x00, 0x00, 0x01, 0x80, 0x72, 0xe4, 0xc7, 0x05,
    0x00, 0x06, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0xe9, 0xd1, 0x00, 0x00, 0x00, 0x66, 0xba, 0xf8, 0x0c, 0xef, 0x66, 0xba,
    0xfc, 0x0c, 0xed, 0xc3, 0xc7, 0x05, 0x00, 0x06, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x8d, 0x43, 0x04, 0xe8, 0xe3, 0xff,
    0xff, 0xff, 0x66, 0xb8, 0x05, 0x00, 0x66, 0xef, 0x8d, 0x43, 0x10, 0xe8, 0xd5, 0xff, 0xff, 0xff, 0x25, 0xfc, 0xff, 0x00,
    0x00, 0x89, 0xc6, 0x8d, 0x43, 0x14, 0xe8, 0xc6, 0xff, 0xff, 0xff, 0x25, 0xfc, 0xff, 0x00, 0x00, 0x89, 0xc7, 0x8d, 0x57,
    0x2c, 0xb8, 0x02, 0x00, 0x00, 0x00, 0xef, 0x8d, 0x56, 0x02, 0x31, 0xc0, 0x66, 0xef, 0x8d, 0x56, 0x18, 0x66, 0xb8, 0x08,
    0x08, 0x66, 0xef, 0x8d, 0x57, 0x10, 0xb8, 0x00, 0x00, 0x01, 0x00, 0xef, 0x8d, 0x57, 0x15, 0xb0, 0x05, 0xee, 0x0f, 0x31,
    0xa3, 0x08, 0x06, 0x00, 0x00, 0x89, 0x15, 0x0c, 0x06, 0x00, 0x00, 0x8d, 0x57, 0x1b, 0xb0, 0x01, 0xee, 0xc7, 0x05, 0x00,
    0x06, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0xb9, 0xd0, 0x07, 0x00, 0x00, 0xf3, 0x90, 0xe2, 0xfc, 0x8d, 0x57, 0x16, 0x66,
    0xed, 0xa8, 0x08, 0x74, 0x0e, 0xff, 0x05, 0x04, 0x06, 0x00, 0x00, 0x50, 0x66, 0xb8, 0x08, 0x00, 0x66, 0xef, 0x58, 0xa8,
    0x01, 0x74, 0xdc, 0x0f, 0x31, 0xa3, 0x10, 0x06, 0x00, 0x00, 0x89, 0x15, 0x14, 0x06, 0x00, 0x00, 0xc7, 0x05, 0x00, 0x06,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x0f, 0x31, 0x2b, 0x05, 0x10, 0x06, 0x00, 0x00, 0x3b, 0x05, 0x00, 0x05, 0x00, 0x00,
    0x72, 0xf0, 0xfa, 0xf4, 0xeb, 0xfc
};
// sound_lays: one note into the room's memory: so many moments, this pitch. Each half of a wave is a bow, like a thrown ball; the
// beginning and the end come softly, or it would click.
void sound_lays(u64 to, u64 many, u64 pitch)
{
    u64 step = (pitch << 32) / 48000; u64 p = 0;
    for (u64 i = 0; i < many; i++) {
        u64 x = p >> 16 & 32767; u64 v = x * (32768 - x) >> 14; u64 soft = 2400; if (i < 480) soft = i * 5;
        if (many - i < 2400) soft = many - i;
        v = v * soft / 2400; if (p >> 31 & 1) v = 0 - v;
        v = v & 0xffff; put32(ram(to + i * 4), v << 16 | v); p = p + step;
    }
}
// sound_room: a room with this program, and the tune in it. "may_": may it play? 1 = it was made, and ran to its end.
u64 sound_room(u64 may_)
{
    may_default(); put64((u64)may_next + MA_REAL, may_); u64 made = room_make(ROOM_16, sound_program, 266); may_default();
    if (!made) { bad((u8 *)"the room couldn't be made"); return 0; }
    sound_lays(TUNE_AT, TUNE_LONG / 3, 440); sound_lays(TUNE_AT + TUNE_LONG / 3 * 4, TUNE_LONG / 3, 554);
    sound_lays(TUNE_AT + TUNE_LONG / 3 * 8, TUNE_LONG / 3, 659);
    // (six pieces; the card shall call after each)
    for (u64 i = 0; i < 6; i++) put64(room_at + TUNE_LIST + i * 8, TUNE_AT + i * 48000 | (u64)(0x80000000 | 24000) << 32);
    put32(room_at + 0x500, ticks_ms * 120); tune_test = 1; tune_count = 0; tune_marks = marks_first();
    for (u64 i = 0; i < 80; i++) { room_run(100); if (ended != E_HUNG) break; alarm_clock(60); }
    tune_test = 0; return ended == E_RESTS;
}
// sound_test: both rooms, and what came of it.
u64 sound_test()
{
    show_line((u8 *)"Mantle of Lies: a room with a sound card. Three notes, if your PC can play");
    watch_start(); u64 went = 1; sound_sounds = 0;
    u64 ran_ = sound_room(1); u64 got = 0; if (room_note && room_at) got = get32(room_at + 0x600);
    if (!ran_ || got != 3) { bad((u8 *)"the program in the room didn't get to its end"); how_it_ended(); room_end(); return 0; }
    good((u8 *)"a program in a room found its sound card, and played");
    u64 h = marks_first(); for (u64 i = 0; i < TUNE_LONG; i = i + 512) {
        u64 n = TUNE_LONG - i; if (n > 512) n = 512;
        h = marks_on(h, (u8 *)ram(TUNE_AT + i * 4), n * 4);
    }
    if (tune_count == TUNE_LONG && h == tune_marks) good((u8 *)"72000 moments went in, and the same came out, to the last bit");
    else {
        bad((u8 *)"what came out isn't what went in"); show((u8 *)"        moments: "); show_number(tune_count); show((u8 *)"\n");
        went = 0;
    }
    u64 t = (get64(room_at + 0x610) - get64(room_at + 0x608)) / ticks_ms;
    if (t > 1430 && t < 1570) show((u8 *)"  ok    "); else { show((u8 *)"  NO    "); went = 0; }
    show((u8 *)"a second and a half of sound took "); show_number(t); show((u8 *)" thousandths of a second, and it called ");
    show_number(get32(room_at + 0x604)); show_line((u8 *)" times (6 pieces)");
    if (sound_sounds) show_line((u8 *)"        Golem gave it to your PC's sound chip. Did you hear three notes, each higher than the one before?");
    else show_line((u8 *)"        Nothing sounded: Golem can't play now (a task, no sound chip that it knows, or sound is off in SETTINGS).");
    room_end();
    ran_ = sound_room(0); if (room_note && room_at) got = get32(room_at + 0x600);
    if (ran_ && got == 9 && !tune_count) good((u8 *)"a room without the right finds no sound card");
    else { bad((u8 *)"a room without the right found a sound card"); went = 0; }
    room_end(); return went;
}
