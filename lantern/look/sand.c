// lantern/look/sand.c: the sand: what a grain is, and where all of them are kept
// (It goes on in lantern/look/drift.c, lantern/look/fly.c.)
//
// The sand, moving the way it does in Gather (gather.be-of-dao.com; its ideas, in our own code)
//
// Nothing falls, and nothing piles up. Every grain has a HOME: a place in a word, or in the picture. Three things can happen to
// it:
//   THE STIR    at home it is never quite still: the air moves it by about a dot.
//   THE DRIFT   a line crosses the picture. On one side of it the grains stay. Past it each grain lives a short life of 3.5 to 9 seconds,
//               at its own time: it forms at home, waits, lets go, thins out on the wind, and forms at home again. The further past the
//               line, the sooner it goes and the further it flies. The line wavers slowly, and each grain feels it a bit early or late,
//               so there's no seam.
//   THE FLIGHT  another screen: a hit throws all sand outwards, it hangs there and slows down, and then each grain is drawn in to its
//               new home, each at its own moment.
// A grain is one dot, and it is white or it isn't there: nothing is grey. Every grain has a number of its own, its "limit". It
// shows only while its light is above that. So a word with less light has fewer grains, and what blows away thins out.
//
// THE NUMBERS. Our C has only whole numbers that are never below 0, so:
//   - a place is counted in 16ths of a dot
//   - a part of something is "so many of 256" (or of 1024, or 4096)
//   - below 0 still works for adding, taking away and multiplying (it goes round, like a clock, and comes out right). Only dividing
//     doesn't, so for that there is "less" here below.

enum { GRAINS = 72000 };                                   // the most there can be
u64 grains;                                                // how many there are (a setting)
u64 *from_x, *from_y, *home_x, *home_y;                    // where its flight started, and its home
u64 *kick_x, *kick_y;                                      // how far the hit throws it, and which way
u64 *grain_x, *grain_y;                                    // where it is now
// which word it belongs to; its light, now and before the flight (0 = a spare grain)
u8 *grain_word; u8 *grain_tone; u8 *from_tone;
u8 *grain_limit;                                           // its limit: it shows while its light is above this
u8 *grain_deep; u8 *grain_far;                             // how near it is to you (128 = in the middle); how long its flight is
u64 room;  // the memory that stays while Lantern is closed for a moment. At its start a few numbers:
enum { ROOM_MARK = 0, ROOM_MENU = 8, ROOM_ON = 16, ROOM_STILL = 24, ROOM_NOW = 32, ROOM_SEED = 40, ROOM_LEFT = 48, ROOM_WIDE = 56,
    ROOM_HIGH = 64, ROOM_IDLE = 72, ROOM_GRAINS = 80, ROOM_TIME = 104 };
enum { SAND_MARK = 0x342d444e4153 };                       // "SAND-4"
u64 now_;                                                  // pictures drawn so far
u64 time_;  // the sand's own clock, in thousandths of a second. It stands still when the sand rests
enum { IN_PICTURE = 201, DIAMOND = 200 };                  // "words" that aren't words: the picture at the right, and the diamond

// even: a limit for a place, chosen so that neighbours have very different ones. Then sand with half its light is a fine, even
// pattern, and not a noisy one. (A known trick for pictures: "interleaved gradient noise".)
u64 even(u64 x, u64 y) { return ((((x * 4396 + y * 383) & 65535) * 3472287 >> 24) & 255) * 254 / 255; }

// THE RING: a circle of light that runs outwards from the lamp when you choose something, or when there is news. (In cells of 2
// by 2 dots.)
u64 ring, ring_x, ring_y;                                  // how far it is (0 = there is none), and where it began
// ring_start: a new ring sets off from this cell.
void ring_start(u64 x, u64 y) { ring = 1; ring_x = x; ring_y = y; }
// in_ring: does the circle touch this cell now?
u64 in_ring(u64 x, u64 y)
{
    u64 a = x - ring_x; u64 b = y - ring_y; u64 d = a * a + b * b; u64 in = 0; if (ring > 5) in = ring - 5;
    return d < (ring + 5) * (ring + 5) && d >= in * in;
}

// ---- The start
// The two flights: 0 is for all sand, 1 is for the diamond, which moves by itself when you go to another word.
// when, how long (0 = nobody is flying), and a number that makes each flight different
u64 fly_began[2]; u64 fly_long[2]; u64 fly_seed[2];
u64 flight_time;
// 1 = the words fly with the diamond now, and the picture stays                                           // how long a flight
// takes, in thousandths of a second. 0 = when you want it still
u64 words_fly;
u64 drift_on, drift_far;                                   // does the drift blow, and how far (553 = as in Gather)

// sand_start: hand out the room to the lists above. 1 = the sand from last time is still there, 0 = it's new.
u64 sand_start(u64 memory)
{
    sums_start(); room = memory; u64 at_ = room + 512; u64 n = GRAINS * 8;
    from_x = (u64 *)at_; from_y = (u64 *)(at_ + n); home_x = (u64 *)(at_ + n * 2);
    home_y = (u64 *)(at_ + n * 3); kick_x = (u64 *)(at_ + n * 4); kick_y = (u64 *)(at_ + n * 5);
    grain_x = (u64 *)(at_ + n * 6); grain_y = (u64 *)(at_ + n * 7);
    grain_word = (u8 *)(at_ + n * 8); grain_tone = grain_word + GRAINS;
    from_tone = grain_tone + GRAINS; grain_deep = from_tone + GRAINS;
    grain_far = grain_deep + GRAINS; grain_limit = grain_far + GRAINS;
    fly_long[0] = 0; fly_long[1] = 0;
    if (get64(room + ROOM_MARK) == SAND_MARK && get64(room + ROOM_GRAINS) == grains && get64(room + ROOM_WIDE) == wide_
        && get64(room + ROOM_HIGH) == high) {
        now_ = get64(room + ROOM_NOW); time_ = get64(room + ROOM_TIME); seed = get64(room + ROOM_SEED); return 1;
    }
    // New: thin dust, everywhere. The first screen gathers out of it.
    fill((u8 *)room, 0, 512); u8 t[16]; ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0);
    seed = get64((u64)t) ^ 88172645463325252; now_ = 0; time_ = 100000;
    for (u64 i = 0; i < grains; i++) {
        grain_x[i] = chance(fine_wide * 16); grain_y[i] = chance(fine_high * 16);
        home_x[i] = grain_x[i]; home_y[i] = grain_y[i]; grain_word[i] = IN_PICTURE;
        grain_tone[i] = 26; grain_deep[i] = 128; grain_limit[i] = (u8)chance(256);
    }
    put64(room + ROOM_WIDE, wide_); put64(room + ROOM_HIGH, high);
    put64(room + ROOM_GRAINS, grains); put64(room + ROOM_MARK, SAND_MARK);
    return 0;
}
// sand_keep: before Lantern closes: remember where the sand is.
void sand_keep() { put64(room + ROOM_NOW, now_); put64(room + ROOM_TIME, time_); put64(room + ROOM_SEED, seed); }
