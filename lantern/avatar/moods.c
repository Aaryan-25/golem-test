// lantern/avatar/moods.c: how he feels, and what his body does then
// (Who he is, and which scripts make him, stands in lantern/avatar/matsya.c.)
//
// "want" says how he should stand, look and hold his hands for a feeling. "am" is how he does it right now. In every picture,
// "am" goes a part of the way to "want". So no feeling ever jumps into another one, and nobody has to paint what lies between
// them.
//
// TO MAKE A FEELING OF YOUR OWN: a number in the list below, its word in feel_name, how long it lasts in feel_long, and a few
// lines in feel_wants. Its word then belongs into the lists in lantern/sets/list.c too.

enum { FEEL_IDLE = 0, FEEL_GREETING = 1, FEEL_PLEA = 2, FEEL_HAPPY = 3, FEEL_GROWING = 4, FEEL_WARNING = 5, FEEL_DETERMINED = 6,
    FEEL_ANGRY = 7, FEEL_VICTORY = 8, FEEL_TEACHING = 9, FEEL_SAD = 10, FEEL_SLEEP = 11, FEEL_FAREWELL = 12, FEELINGS = 13 };
// What can move. LIDS: 256 = open. BROW: up. CROSS: the brows' inner ends down. SMILE: 256 = glad, below 0 = sad. MOUTH: open.
// LOOK: where the iris is. TILT: the head to the side. NOD: up, down or to the side. LEAN: all of him. RISE: up or down, in
// 16ths.
// SWAY: how far the tail swings. SWIM: how quickly. CURL: how much it's rolled up. FLARE: the fins. HAND_1, 2: the arms behind (x
// and y). HAND_3, 4: the ones in front. MACE: which way it points. TEACH: a finger up instead of the open hand. SPIN: the wheel.
// GLOW: his eyes.
enum { LIDS = 0, BROW = 1, CROSS = 2, SMILE = 3, MOUTH = 4, LOOK_X = 5, LOOK_Y = 6, TILT = 7, NOD = 8, LEAN = 9, RISE = 10, SWAY = 11,
    SWIM = 12, CURL = 13, FLARE = 14, HAND_1 = 15, HAND_2 = 17, HAND_3 = 19, HAND_4 = 21, MACE = 23, TEACH = 25, SPIN = 26,
        GLOW = 27, PARTS = 28
    };
u64 am[28]; u64 want[28];
u64 him_clock;                                             // his own clock, in thousandths of a second: breath, hair, bubbles
u64 swim_clock, spin_clock;  // the tail's and the wheel's: they run faster or slower with his feelings
u64 feeling, feel_clock;                                   // what he feels, and since when
u8 tail_curl[9] = { 0, 0, 40, 90, 130, 150, 150, 120, 60 };

// hand: this hand should be there (in dots from the middle between his shoulders).
void hand(u64 which, u64 x, u64 y) { want[which] = x * 16; want[which + 1] = y * 16; }
// feel_wants: the whole body for a feeling. First as he is when nothing happens; then what is different.
void feel_wants(u64 f)
{
    for (u64 i = 0; i < PARTS; i++) want[i] = 0;
    want[LIDS] = 205; want[SMILE] = 120; want[SWAY] = 100; want[SWIM] = 200; want[CURL] = 512; want[FLARE] = 40; want[SPIN] = 60;
    hand(HAND_1, 0 - 124, 0 - 62); hand(HAND_2, 124, 0 - 62); hand(HAND_3, 0 - 104, 92); hand(HAND_4, 128, 30);
    want[MACE] = 0 - 30 * 16; want[MACE + 1] = 118 * 16;
    if (f == FEEL_GREETING) {
        want[SMILE] = 230; want[LIDS] = 235; want[TILT] = 50; want[BROW] = 34; want[FLARE] = 130; hand(HAND_4, 134, 0);
        want[HAND_4] = want[HAND_4] + down(sine(feel_clock * 3) * 130, 14);
    }
    if (f == FEEL_PLEA) {                                  // small, trembling, and looking up at you
        want[LIDS] = 256; want[SMILE] = 0 - 110; want[MOUTH] = 60; want[BROW] = 90;
        want[LOOK_Y] = 0 - 60; want[SWIM] = 700; want[FLARE] = 200;
        want[SWAY] = 60; hand(HAND_3, 0 - 14, 46); hand(HAND_4, 26, 46); want[TEACH] = 0; want[TILT] = 80;
    }
    if (f == FEEL_HAPPY) {
        want[LIDS] = 256; want[SMILE] = 256; want[MOUTH] = 110; want[BROW] = 70; want[SWIM] = 900;
        want[SWAY] = 190; want[FLARE] = 330; want[SPIN] = 300;
        hand(HAND_3, 0 - 130, 0 - 6); hand(HAND_4, 134, 0 - 14); hand(HAND_1, 0 - 100, 0 - 92); hand(HAND_2, 100, 0 - 92);
        want[TILT] = down(sine(feel_clock * 4) * 110, 14); want[MACE] = 0 - 60 * 16; want[MACE + 1] = 0 - 96 * 16;
    }
    if (f == FEEL_GROWING) {
        want[LIDS] = 256; want[MOUTH] = 80; want[SWIM] = 520; want[FLARE] = 260; want[SWAY] = 130;
        want[SMILE] = 160;
    }
    if (f == FEEL_WARNING) {                               // the shell goes to his mouth
        want[LIDS] = 226; want[BROW] = 60; want[SMILE] = 0 - 30; want[MOUTH] = 70; want[SWIM] = 420;
        want[FLARE] = 220; want[SPIN] = 260;
        hand(HAND_1, 0 - 68, 0 - 6); want[TILT] = 0 - 60; hand(HAND_4, 136, 14);
    }
    if (f == FEEL_DETERMINED) {
        want[LIDS] = 200; want[CROSS] = 60; want[SMILE] = 30; want[SWIM] = 640; want[SWAY] = 170;
        want[FLARE] = 160; want[LEAN] = 0 - 60;
        want[SPIN] = 200; want[MACE] = 0 - 96 * 16; want[MACE + 1] = 0 - 70 * 16; hand(HAND_3, 0 - 118, 50);
    }
    if (f == FEEL_ANGRY) {                                 // very still at first (matsya_scene), then this
        want[LIDS] = 226; want[CROSS] = 110; want[BROW] = 0 - 26; want[SMILE] = 0 - 200;
        want[GLOW] = 256; want[FLARE] = 520; want[SPIN] = 1500;
        want[SWAY] = 210; want[SWIM] = 760; hand(HAND_2, 124, 0 - 100); hand(HAND_1, 0 - 130, 0 - 84); hand(HAND_3, 0 - 132, 10);
        want[MACE] = 0 - 50 * 16; want[MACE + 1] = 0 - 104 * 16; hand(HAND_4, 138, 24);
    }
    if (f == FEEL_VICTORY) {                               // both hands in front lift the books over his head
        want[LIDS] = 240; want[SMILE] = 250; want[BROW] = 50; want[FLARE] = 300; want[SWAY] = 140;
        want[SPIN] = 420; want[NOD] = 0;
        hand(HAND_4, 128, 0 - 40); hand(HAND_2, 104, 122); want[SWIM] = 420; hand(HAND_3, 0 - 126, 60);
    }
    if (f == FEEL_TEACHING) {
        want[LIDS] = 190; want[SMILE] = 170; want[BROW] = 26; want[TEACH] = 256;
        hand(HAND_4, 124, 6); want[TILT] = 0 - 50; want[SWIM] = 150;
        want[MOUTH] = down(sine(feel_clock * 6) * 60, 14) + 40;
        want[HAND_4 + 1] = want[HAND_4 + 1] + down(sine(feel_clock * 2) * 90, 14);
    }
    if (f == FEEL_SAD) {
        want[LIDS] = 120; want[SMILE] = 0 - 230; want[CROSS] = 0 - 90; want[BROW] = 20;
        want[FLARE] = 0 - 90; want[SWIM] = 90; want[SWAY] = 50;
        want[LOOK_Y] = 34; want[TILT] = 110; want[NOD] = 90; want[RISE] = 620; want[SPIN] = 10; want[CURL] = 420;
        hand(HAND_1, 0 - 124, 40); hand(HAND_2, 124, 40); hand(HAND_4, 116, 116); hand(HAND_3, 0 - 92, 116);
    }
    if (f == FEEL_SLEEP) {
        want[LIDS] = 0; want[SMILE] = 90; want[SWIM] = 60; want[SWAY] = 40; want[FLARE] = 0;
        want[TILT] = 170; want[NOD] = 60; want[SPIN] = 8;
        hand(HAND_4, 60, 104); hand(HAND_3, 0 - 74, 108); hand(HAND_1, 0 - 118, 20); hand(HAND_2, 118, 20);
    }
    if (f == FEEL_FAREWELL) {
        want[SMILE] = 170; want[LIDS] = 190; want[SWIM] = 520; want[SWAY] = 210; want[FLARE] = 200; hand(HAND_4, 138, 0 - 10);
        want[HAND_4] = want[HAND_4] + down(sine(feel_clock * 4) * 170, 14);
    }
}
// feel_long: how long a feeling lasts, in thousandths of a second. 0 = until another one comes.
u64 feel_long(u64 f)
{
    if (f == FEEL_IDLE || f == FEEL_SLEEP) return 0;
    if (f == FEEL_GREETING || f == FEEL_ANGRY || f == FEEL_FAREWELL) return 5500;
    if (f == FEEL_HAPPY) return 5200;
    if (f == FEEL_GROWING || f == FEEL_TEACHING || f == FEEL_DETERMINED) return 9000;
    return 7000;
}
// feel_name: its word, as in SETTINGS.   feel_find: the feeling with this word; FEELINGS = there is none.
u8 *feel_name(u64 f)
{
    if (f == FEEL_GREETING) return (u8 *)"greeting";
    if (f == FEEL_PLEA) return (u8 *)"plea";
    if (f == FEEL_HAPPY) return (u8 *)"happy";
    if (f == FEEL_GROWING) return (u8 *)"growing";
    if (f == FEEL_WARNING) return (u8 *)"warning";
    if (f == FEEL_DETERMINED) return (u8 *)"determined";
    if (f == FEEL_ANGRY) return (u8 *)"angry";
    if (f == FEEL_VICTORY) return (u8 *)"victory";
    if (f == FEEL_TEACHING) return (u8 *)"teaching";
    if (f == FEEL_SAD) return (u8 *)"sad";
    if (f == FEEL_SLEEP) return (u8 *)"sleep";
    if (f == FEEL_FAREWELL) return (u8 *)"farewell";
    return (u8 *)"idle";
}
// feel_find: which feeling has this word?
u64 feel_find(u8 *word) { u64 f = 0; while (f < FEELINGS && !same(feel_name(f), word)) f++; return f; }
// feel_go: "am" goes a part of the way to "want": quickly at first, then slower and slower.
void feel_go(u64 ms)
{
    u64 some = ms * 256 / 220; if (some > 256) some = 256;
    for (u64 i = 0; i < PARTS; i++) {
        u64 way = want[i] - am[i]; u64 step_ = down(way * some, 8);
        if (!step_ && way) { step_ = 1; if (way >> 63) step_ = 0 - 1; }
        am[i] = am[i] + step_;
    }
}
