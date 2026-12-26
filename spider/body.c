// spider/body.c: what the spider is, and how it walks
//
// EVERYTHING ABOUT IT is in one row of numbers, "it", so it can be put aside in one go when the program closes for a moment, and
// taken up again.
// It walks by itself: nobody drew its steps. The body goes to where it wants to be. Each foot stays where it is, until the body
// has moved so far that the foot stands wrong. Then it steps, to where it will be needed in a moment. The legs are in two teams
// of four: while one team steps, the other stands. The knees are worked out afterwards, from where the hip and the foot are
// (spider/shape.c).

enum {
    THERE = 0,                                             // 0 = there is no spider yet
    AT_X = 1, AT_Y = 2, GO_X = 3, GO_Y = 4,                // where it is, and how fast it goes (dots in a second)
    FACES = 5, TAIL = 6, TAIL_TURNS = 7,  // which way it looks, which way its back part points, and how fast that swings
    BIG = 8, AGE = 9,                                      // its size (0.88), and how long it has been alive, in seconds
    CROUCH = 10, ANGER = 11, GRAB = 12, JAWS = 13,         // each from 0 to ONE
    POINT_X = 14, POINT_Y = 15, PULL_X = 16, PULL_Y = 17,  // the pointer: where it is, and where the keys send it
    // hijack, and pause (spider/hunt.c)
    HOLDS = 18, HELD = 19, TIRED = 20, DRAG_X = 21, DRAG_Y = 22, TUGS = 23, MAY_GRAB = 24, STILL = 25, WINDS = 26, LEAPS = 27,
        ALONE = 28, DARTS = 29,
    LEGS = 32,                                             // from here on the legs: 12 numbers each
    IT_SIZE = 128
};
enum { FOOT_X = 0, FOOT_Y = 1, FROM_X = 2, FROM_Y = 3, TO_X = 4, TO_Y = 5, STEPS = 6, STEP_AT = 7, STEP_LONG = 8, LIFT = 9,
    FLASH = 10, LEG = 12 };
u64 it[128];

// How it's built, for each pair of legs from front to back, in dots (before its size is counted in): where the leg begins on the
// body, where the foot likes to stand (ahead of the middle, and to the side), and how long the upper and the lower part are.
// "leg_thick" is in thousandths.
u64 hip_ahead[4] = { 22, 8, 0 - 8, 0 - 22 }; u64 hip_side[4] = { 14, 19, 18, 14 };
u64 rest_ahead[4] = { 178, 76, 0 - 46, 0 - 166 }; u64 rest_side[4] = { 106, 172, 162, 114 };
u64 upper_long[4] = { 116, 106, 96, 114 }; u64 lower_long[4] = { 146, 134, 122, 142 };
u64 leg_thick[4] = { 1080, 980, 900, 1050 };
// Legs 0, 2, 4, 6 are on the left, 1, 3, 5, 7 on the right.   on_side: this number, but below zero on the left.   team: which of
// the two teams.
u64 on_side(u64 n, u64 a) { if (n & 1) return a; return 0 - a; }
// team: the legs walk in two teams. While one team stands, the other one steps.
u64 team(u64 n) { return (n ^ (n >> 1)) & 1; }

// next_to: the place that is so far ahead of the body and so far to its side. The answer is in near_x and near_y.
u64 near_x, near_y;
void next_to(u64 ahead, u64 side_)
{
    u64 c = cos_(it[FACES]); u64 s = sin_(it[FACES]);
    near_x = it[AT_X] + times(ahead, c) - times(side_, s); near_y = it[AT_Y] + times(ahead, s) + times(side_, c);
}

// spider_new: a new spider, here, with all feet where they like to stand.
void spider_new(u64 x, u64 y)
{
    for (u64 i = 0; i < IT_SIZE; i++) it[i] = 0;
    it[THERE] = VERSION; it[AT_X] = x; it[AT_Y] = y; it[BIG] = num(880); it[FACES] = 0 - num(400); it[TAIL] = it[FACES];
    for (u64 n = 0; n < 8; n++) {
        u64 *l = it + LEGS + n * LEG; next_to(rest_ahead[n / 2] * it[BIG], on_side(n, rest_side[n / 2]) * it[BIG]);
        l[FOOT_X] = near_x; l[FOOT_Y] = near_y; l[STEP_LONG] = num(120);
    }
}

// spider_live: it lives on for "time" seconds. It wants to be at to_x, to_y, at most this fast, and be so crouched, angry and
// grabbing.
void spider_live(u64 time, u64 to_x, u64 to_y, u64 fastest, u64 crouch, u64 anger, u64 grab)
{
    // 1. ITS MOOD goes slowly to what it should be. The jaws tremble.
    it[AGE] = it[AGE] + time; u64 big = it[BIG]; u64 age = it[AGE];
    it[CROUCH] = toward(it[CROUCH], crouch, least(ONE, time * 12));
    it[ANGER] = toward(it[ANGER], anger, least(ONE, time * 10));
    it[GRAB] = toward(it[GRAB], grab, least(ONE, time * 16));
    u64 angry = it[ANGER];
    it[JAWS] = keep(num(160) + times(angry, num(580)) + it[CROUCH] / 2 + times(num(160), sin_(age * 22)), 0, ONE);

    // 2. TURNING. It looks where it goes; when it's there, at the pointer.
    u64 a = to_x - it[AT_X]; u64 b = to_y - it[AT_Y]; u64 d = far_(a, b); u64 wish = 0;
    if (d > 5 * ONE) wish = angle_of(b, a); else wish = angle_of(it[POINT_Y] - it[AT_Y], it[POINT_X] - it[AT_X]);
    it[FACES] = turned(it[FACES] + times(turned(wish - it[FACES]), least(ONE, times(time, 7 * ONE + times(angry, num(9500))))));
    // The heavy back part hangs on a spring: it comes after, swings past, and settles. It never bends more than 0.42.
    u64 off = turned(it[FACES] - it[TAIL]);
    it[TAIL_TURNS] = it[TAIL_TURNS] + times(times(off, 72 * ONE + angry * 35) - times(it[TAIL_TURNS], num(11500)), time);
    it[TAIL] = it[TAIL] + times(it[TAIL_TURNS], time);
    it[TAIL] = turned(it[FACES] + keep(turned(it[TAIL] - it[FACES]), 0 - num(420), num(420)));

    // 3. GOING. Slower when crouched, and when it's nearly there.
    u64 fast = times(fastest, ONE - times(it[CROUCH], num(840))); u64 go_x = 0; u64 go_y = 0;
    if (d > 2 * ONE) { u64 v = least(fast, times(d, num(7200))); go_x = times(over(a, d), v); go_y = times(over(b, d), v); }
    u64 quick = least(ONE, times(time, 12 * ONE + angry * 10));
    it[GO_X] = toward(it[GO_X], go_x, quick); it[GO_Y] = toward(it[GO_Y], go_y, quick);
    it[AT_X] = it[AT_X] + times(it[GO_X], time); it[AT_Y] = it[AT_Y] + times(it[GO_Y], time);
    u64 speed = far_(it[GO_X], it[GO_Y]);

    // 4. THE FEET. First: how many of each team are in the air?
    u64 in_air[2]; in_air[0] = 0; in_air[1] = 0;
    for (u64 n = 0; n < 8; n++) {
        u64 *l = it + LEGS + n * LEG; l[FLASH] = most_(0, l[FLASH] - times(time, num(5200)));
        if (l[STEPS]) in_air[team(n)] = in_air[team(n)] + 1;
    }
    u64 too_far = times(48 * ONE - angry * 14, big);
    u64 step_long = most_(num(55), num(132) - times(speed / 820, num(72)));
    u64 ahead_ = num(130) + times(angry, num(55));
    for (u64 n = 0; n < 8; n++) {
        u64 *l = it + LEGS + n * LEG;
        if (n < 2 && it[GRAB] > num(80)) {                 // the two front legs hold the pointer, one on each side, and tremble
            u64 g = it[GRAB]; u64 c = cos_(it[FACES]); u64 s = sin_(it[FACES]);
            u64 side_ = on_side(n, times(18 * ONE - g * 5, big));
            u64 on = times(10 * ONE + sin_(age * 28 + n * ONE) * 4, big);
            u64 k = least(ONE, times(time, 18 * ONE + g * 22)); l[STEPS] = 0;
            l[FOOT_X] = toward(l[FOOT_X], it[POINT_X] - times(s, side_) + times(c, on), k);
            l[FOOT_Y] = toward(l[FOOT_Y], it[POINT_Y] + times(c, side_) + times(s, on), k);
            l[LIFT] = times(big * 9, ONE - times(g, num(550))); l[FLASH] = most_(l[FLASH], times(g, num(850))); continue;
        }
        // Where should this foot be now? Where it likes to stand, a bit wider when crouched, never quite still.
        u64 spread = ONE + times(it[CROUCH], num(140));
        u64 shake = times(times(times(sin_(times(age, num(3100)) + n * num(1700)), num(4500)), big), num(400) + angry);
        next_to(times(rest_ahead[n / 2] * big, spread) + down(shake, 1),
            times(on_side(n, rest_side[n / 2]) * big, spread) + shake);
        u64 best_x = near_x; u64 best_y = near_y;
        if (l[STEPS]) {                                    // in the air: on its way, in a bow
            l[STEP_AT] = l[STEP_AT] + over(time, l[STEP_LONG]);
            if (l[STEP_AT] >= ONE) {                       // down
                l[STEP_AT] = ONE; l[STEPS] = 0; l[FOOT_X] = l[TO_X]; l[FOOT_Y] = l[TO_Y]; l[LIFT] = 0; l[FLASH] = ONE;
                scratch(l[FOOT_X], l[FOOT_Y], keep(num(600) + speed / 620, num(600), ONE));
            } else {
                u64 u = soft(l[STEP_AT]); l[FOOT_X] = toward(l[FROM_X], l[TO_X], u); l[FOOT_Y] = toward(l[FROM_Y], l[TO_Y], u);
                l[LIFT] = times(times(sin_(times(l[STEP_AT], HALF_TURN)), 34 * ONE + angry * 16), big);
            }
        } else {                                           // on the ground: does it stand too wrong, and is it this team's turn?
            l[LIFT] = 0; u64 wrong_by = far_(best_x - l[FOOT_X], best_y - l[FOOT_Y]);
            if (wrong_by > too_far && (!in_air[1 - team(n)] || wrong_by > times(too_far, num(1550)))) {
                l[STEPS] = 1; l[STEP_AT] = 0;
                l[STEP_LONG] = times(step_long, num(880) + n * 37 % 10 * num(24));
                l[FROM_X] = l[FOOT_X]; l[FROM_Y] = l[FOOT_Y];
                l[TO_X] = best_x + times(it[GO_X], ahead_);
                l[TO_Y] = best_y + times(it[GO_Y], ahead_); in_air[team(n)] = in_air[team(n)] + 1;
            }
        }
    }
}
