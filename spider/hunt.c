// spider/hunt.c: what it wants: stalk, crouch, pounce, grab
//
// Far from the pointer it runs, the nearer the angrier. Coming close and slow, it crouches. At the pointer it stops just behind
// it and takes hold with its front legs. HIJACK (key h, off at first): then it also drags the pointer away, for at most 1.8
// seconds, and lets go for 5. Pull twice, and the pointer escapes.
//
// WILDER THAN THE ORIGINAL (his wish, 23 Dec): it's 1.6 times as fast (the original can do that too: --speed), hijack is on at
// first, and it POUNCES: near enough, it ducks for a third of a second, and then it leaps. And the pointer is PREY: if you don't
// move it, it runs by itself, so there's always a hunt.
enum { WILD = 104858 };                                    // 1.6

u8 message[100]; u64 message_time;                         // a line at the top, and how long it still stays
// spider_tell: show these words for so long.
void spider_tell(u8 *t, u64 long_) { message[0] = 0; add(message, t); message_time = long_; }

enum { PULL = 48 };                                        // so many dots the pointer goes for each press of a key
// pointer_pull: a key sends the pointer this way (in dots).
void pointer_pull(u64 a, u64 b)
{
    it[ALONE] = 0;
    if (it[HOLDS]) { it[TUGS] = it[TUGS] + PULL; return; }
    it[PULL_X] = keep(it[PULL_X] + a * ONE, 8 * ONE, (wide_ - 8) * ONE);
    it[PULL_Y] = keep(it[PULL_Y] + b * ONE, 8 * ONE, (high - 8) * ONE);
}

// chance_of: does it happen just now? About four times a second.
u64 chance_of(u64 time) { return luck() < time * 4; }
// prey: nobody moves the pointer? Then after a second it darts about by itself: away from the spider, a bit to the side, sooner
// when the spider is close.
void prey(u64 time, u64 d)
{
    it[ALONE] = it[ALONE] + time; if (it[ALONE] < num(1200) || it[HOLDS]) return;
    u64 faster = time; if (d < it[BIG] * 200) faster = time * 3;
    if (it[DARTS] > faster) { it[DARTS] = it[DARTS] - faster; return; }
    it[DARTS] = between_(num(500), num(1500));
    u64 way = angle_of(it[POINT_Y] - it[AT_Y], it[POINT_X] - it[AT_X]) + between_(0 - num(1100), num(1100));
    u64 far = between_(220 * ONE, 520 * ONE);
    u64 x = it[POINT_X] + times(cos_(way), far); u64 y = it[POINT_Y] + times(sin_(way), far);
    u64 w = ground_wide * ONE; u64 h = ground_high * ONE;
    // In a corner it can't get away: then it runs right past the spider, to the other side.
    if (below(x, 40 * ONE) || below(w - 40 * ONE, x)) x = w - it[POINT_X];
    if (below(y, 40 * ONE) || below(h - 40 * ONE, y)) y = h - it[POINT_Y];
    it[PULL_X] = keep(x, 40 * ONE, w - 40 * ONE); it[PULL_Y] = keep(y, 40 * ONE, h - 40 * ONE);
}

// hunt: "time" passes. It decides, and lives on.
void hunt(u64 time)
{
    if (message_time > time) message_time = message_time - time; else message_time = 0;
    if (it[STILL]) return;
    u64 big = it[BIG]; if (it[TIRED] > time) it[TIRED] = it[TIRED] - time; else it[TIRED] = 0;
    // the pointer glides
    if (!it[HOLDS]) {
        u64 k = least(ONE, time * 14); it[POINT_X] = toward(it[POINT_X], it[PULL_X], k);
        it[POINT_Y] = toward(it[POINT_Y], it[PULL_Y], k);
    }
    u64 a = it[POINT_X] - it[AT_X]; u64 b = it[POINT_Y] - it[AT_Y]; u64 d = far_(a, b);
    u64 anger = keep(ONE - over(d, big * 900), num(400), ONE); prey(time, d);
    u64 grab = 0; u64 crouch = 0; u64 to_x = it[AT_X]; u64 to_y = it[AT_Y]; u64 fastest = times(250 * ONE + anger * 460, WILD);

    if (it[HOLDS] && it[TUGS] > 95) {
        it[HOLDS] = 0; it[TIRED] = num(4500); spider_tell((u8 *)"THE POINTER ESCAPED!", num(1200));
    }
    else if (it[HOLDS]) {                                  // dragging it away
        it[HELD] = it[HELD] + time; grab = ONE; fastest = times(360 * ONE, WILD); it[LEAPS] = 0; it[WINDS] = 0;
        to_x = keep(it[AT_X] + it[DRAG_X] * 180, 80 * ONE, (wide_ - 80) * ONE);
        to_y = keep(it[AT_Y] + it[DRAG_Y] * 180, 80 * ONE, (high - 80) * ONE);
        if (it[HELD] >= num(1800)) { it[HOLDS] = 0; it[TIRED] = 5 * ONE; }
    } else {
        u64 behind = big * 68;
        if (d > behind) {
            u64 stop_at = times(behind, num(720)); to_x = it[POINT_X] - times(over(a, d), stop_at);
            to_y = it[POINT_Y] - times(over(b, d), stop_at);
        }
        if (d < big * 115) {
            grab = keep(ONE - over(d, big * 115), 0, ONE);
            if (it[MAY_GRAB] && !it[TIRED] && d < big * 85) {
                it[HOLDS] = 1; it[HELD] = 0; it[TUGS] = 0; u64 way = between_(0, TURN);
                it[DRAG_X] = cos_(way); it[DRAG_Y] = sin_(way);
            }
        }
        // The pounce: ducked and trembling, then all of it at once.
        if (it[LEAPS] > time) {
            it[LEAPS] = it[LEAPS] - time; fastest = 1700 * ONE; anger = ONE; to_x = it[POINT_X];
            to_y = it[POINT_Y];
        }
        else if (it[WINDS]) {
            it[LEAPS] = 0; crouch = ONE; anger = ONE; fastest = 60 * ONE;
            if (it[WINDS] > time) it[WINDS] = it[WINDS] - time; else {
                it[WINDS] = 0; it[LEAPS] = num(420); it[CROUCH] = 0;
            }
        }
        else { it[LEAPS] = 0; if (d > big * 150 && d < big * 330 && chance_of(time)) it[WINDS] = num(330); }
    }
    // in two small steps: smoother
    spider_live(time / 2, to_x, to_y, fastest, crouch, anger, grab);
    spider_live(time - time / 2, to_x, to_y, fastest, crouch, anger, grab);
    if (it[HOLDS]) {                                       // the pointer hangs in front of its jaws
        it[POINT_X] = keep(it[AT_X] + times(cos_(it[FACES]), big * 68), 16 * ONE, (wide_ - 16) * ONE);
        it[POINT_Y] = keep(it[AT_Y] + times(sin_(it[FACES]), big * 68), 16 * ONE, (high - 16) * ONE);
        it[PULL_X] = it[POINT_X]; it[PULL_Y] = it[POINT_Y];
    }
    scars_fade(time);
}
