// drivers/sound/chip.c: the sound chip: waking it, and putting it to sleep
// (It goes on in drivers/sound/codec.c, drivers/sound/play.c, drivers/sound/sound.c.)
//
// Sound
//
// THE PARTS: the sound chip on the board only carries numbers. Behind it, on a thin wire, hangs a second chip, the CODEC, that
// turns them into sound (in the Dell it's a Realtek ALC3246), with the loudspeaker and the plug for headphones on it. We never
// talk to the codec directly: we put a letter for it into a row in memory, the sound chip fetches it, and puts the answer into a
// second row.
// All sound chips of this kind (0403, "HD Audio") work the same way, whoever made them, so this is one driver for every PC. Intel
// wrote it down openly.
//
// INSIDE THE CODEC are small stations with numbers, joined by wires. A PIN leads outside (loudspeaker, plug). A CONVERTER turns
// numbers into sound. Between them there may be switches and mixers. Which is joined to which differs from PC to PC, so we ask:
// starting at the pin we follow the wires backwards until we come to a converter.
// On the way back every station is switched on and its loudness set to "as it is".
//
// PLAYING: sound is a long row of numbers, 48000 for each second and each ear: how far the loudspeaker is pushed out at that
// moment. The row lies in memory, the sound chip is told where, and fetches it all by itself while we do something else.
//
// WHAT CAN GO WRONG: the chip reads and writes memory by itself. So all its rows lie in one piece that belongs to it, and before
// it is given back the chip is put to sleep.
// While we try, a note lies on the pendrive (golem\sound-trying). If the PC freezes, the next try sees the note, and leaves it
// alone.
//
// Typing it:   sound                how it is          sound parts     what hangs on the codec
//              sound tone [PITCH]   a tone, one second     sound FILE.wav  play a file      sound loud 40    how loud, 0 to 100

enum { SOUND_KIND = 0x0403 };
// The chip's places. In ( ) how many bytes each has.
// what it can do (2), its version (2), the main switch (4), who is on the wire (2), may it interrupt the processor (4)
enum { S_CAN = 0, S_VERSION = 2, S_MAIN = 8, S_WHO = 14, S_CALLS = 32 };
// the row of letters: where it is (4, 4), the last one we wrote (2), the last one it read (2), its switch (1), its size (1)
enum { L_LOW = 0x40, L_HIGH = 0x44, L_WRITTEN = 0x48, L_READ = 0x4a, L_SWITCH = 0x4c, L_SIZE = 0x4e };
// the row of answers, nearly the same; A_CALL (2) and A_STATE (1): it stops after so many answers, until we say "seen"
enum { A_LOW = 0x50, A_HIGH = 0x54, A_WRITTEN = 0x58, A_CALL = 0x5a, A_SWITCH = 0x5c, A_STATE = 0x5d, A_SIZE = 0x5e };
// a way out (there are several, 32 bytes each): switch (1), its name (1), state (1), how far it is (4), how long the sound is
// (4), the last piece (2), the kind of numbers (2), where the list of pieces is (4, 4)
enum { W_SWITCH = 0, W_NAME = 2, W_STATE = 3, W_AT = 4, W_LENGTH = 8, W_LAST = 12, W_KIND = 18, W_LOW = 24, W_HIGH = 28 };
// Our piece of memory: letters at 0 (1024), answers at 2048 (2048), the list of pieces at 4096, and from 8192 on the sound
// itself.
// numbers for each second and ear; at most so many seconds
enum { M_ANSWERS = 2048, M_PIECES = 4096, M_SOUND = 8192, SOUND_EACH = 48000, SOUND_MOST = 600 };

// the chip; our memory, and how many pages of 4096 it has; where the places of our way out begin
u64 sound_chip, sound_memory, sound_pages, sound_way;
u64 sound_codec;                                           // which codec on the wire (0 to 14)
u64 sound_answers;                                         // the number of the last answer we read
u64 sound_awake;                                           // had the firmware left it awake?
u64 sound_was;                                             // could the chip read and write memory by itself before we came?
u8 *sound_why;                                             // what went wrong, in words
// s_get: read one of the sound chip's switches.
u64 s_get(u64 at, u64 size) { return chip_get(sound_chip, 0, at, size); }
// s_put: write to the sound chip.
void s_put(u64 at, u64 size, u64 n) { chip_put(sound_chip, 0, at, size, n); }
// s_wait: until these bits of a place are what we want, but not longer than so many thousandths of a second. 1 = they are.
u64 s_wait(u64 at, u64 size, u64 bits, u64 want, u64 most)
{
    for (u64 i = 0; i <= most * 10; i++) {
        if ((s_get(at, size) & bits) == want && !chip_no) return 1; ask(boot, 248, 100, 0, 0, 0, 0, 0);
    }
    return 0;
}

// ---- Waking it, and putting it to sleep

// sound_wake: "bytes" = how much room the sound needs. 1 = it's awake and we can talk.
u64 sound_wake(u64 bytes)
{
    sound_chip = chip_of_kind(SOUND_KIND);
    if (!sound_chip) { sound_why = (u8 *)"Golem doesn't find a sound chip that it knows"; return 0; }
    // (the lowest 4 GB: every chip can reach those)
    sound_pages = (M_SOUND + bytes + 4095) / 4096; sound_memory = 0xffffffff;
    if (ask(boot, 40, 1, 4, sound_pages, (u64)&sound_memory, 0, 0)) { sound_why = (u8 *)"there isn't enough memory"; return 0; }
    fill((u8 *)sound_memory, 0, sound_pages * 4096);
    // Allow it: its places may be used (2), and it may read and write memory by itself (4). The firmware does it when asked (120;
    // the 2 = switch on).
    sound_was = chip_card(sound_chip, CARD_SWITCHES) & 4;
    if (ask(sound_chip, 120, sound_chip, 2, 0x600, 0, 0, 0)) {
        ask(boot, 48, sound_memory, sound_pages, 0, 0, 0, 0); sound_memory = 0;
        sound_why = (u8 *)"the firmware doesn't let us use it"; return 0;
    }
    // The main switch off, and on again: so it starts from the beginning, whatever the firmware did with it.
    sound_awake = s_get(S_MAIN, 4) & 1; s_put(S_MAIN, 4, 0);
    if (!s_wait(S_MAIN, 4, 1, 0, 100)) { sound_why = (u8 *)"the chip doesn't go off"; return 0; }
    pause(1); s_put(S_MAIN, 4, 1); if (!s_wait(S_MAIN, 4, 1, 1, 100)) { sound_why = (u8 *)"the chip doesn't wake up"; return 0; }
    pause(5); s_put(S_CALLS, 4, 0);                        // it may never interrupt the processor: we look ourselves
    if (!(s_get(S_WHO, 2) & 0x7fff)) { sound_why = (u8 *)"nothing answers on the wire behind the chip"; return 0; }
    // The two rows. 2 = the size with room for 256.
    s_put(L_SWITCH, 1, 0); s_put(A_SWITCH, 1, 0); s_wait(L_SWITCH, 1, 2, 0, 50); s_wait(A_SWITCH, 1, 2, 0, 50);
    s_put(L_LOW, 4, sound_memory); s_put(L_HIGH, 4, sound_memory >> 32); s_put(L_SIZE, 1, 2); s_put(L_WRITTEN, 2, 0);
    // (back to the beginning: say it, and take it back. Some chips don't show it, so nothing hangs on the answer)
    s_put(L_READ, 2, 0x8000); s_wait(L_READ, 2, 0x8000, 0x8000, 5); s_put(L_READ, 2, 0); s_wait(L_READ, 2, 0x8000, 0, 5);
    s_put(A_LOW, 4, sound_memory + M_ANSWERS); s_put(A_HIGH, 4, sound_memory >> 32); s_put(A_SIZE, 1, 2);
    s_put(A_WRITTEN, 2, 0x8000); s_put(A_CALL, 2, 1); s_put(A_STATE, 1, 5);
    sound_answers = 0; s_put(A_SWITCH, 1, 3); s_put(L_SWITCH, 1, 2); return 1;
}
// sound_sleep: stop everything, and only then give the memory back.
void sound_sleep()
{
    if (!sound_memory || sound_memory == 0xffffffff) return;
    s_put(L_SWITCH, 1, 0); s_put(A_SWITCH, 1, 0); s_put(S_MAIN, 4, 0); u64 off = s_wait(S_MAIN, 4, 1, 0, 100);
    // as we found it. (It fetches nothing any more: going off made it forget our rows)
    if (sound_awake) s_put(S_MAIN, 4, 1);
    if (!sound_was) ask(sound_chip, 120, sound_chip, 3, 0x400, 0, 0, 0);      // (3 = switch off)
    // if it didn't stop, it may still write there: then that memory stays its own
    if (off) ask(boot, 48, sound_memory, sound_pages, 0, 0, 0, 0);
    sound_memory = 0;
}
