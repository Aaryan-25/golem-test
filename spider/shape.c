// spider/shape.c: where every joint is at this moment
//
// The body knows where the feet are and which way it looks. From that, this works out all other places: the knees, the jaws, the
// eyes.
// They are written into two rows, one with how far to the right and one with how far down, each place at its own number:

enum {
    P_WAIST = 0, P_CHEST = 1, P_HEAD = 2, P_BELLY = 3, P_MARK_FRONT = 4, P_MARK_BACK = 5,
    P_EYES = 6,                                            // 8 eyes
    P_FEELERS = 14,                                        // 2 feelers, 4 places each
    P_JAWS = 22,                                           // 2 jaws, 3 places each
    P_LEGS = 28,                                           // 8 legs, 5 places each: where it begins, hip, knee, ankle, claw
    P_COUNT = 68
};
u64 place_x[68]; u64 place_y[68];
u64 breath;                                                // the whole body goes up and down a little

// joint_at: this place is so far ahead of the body's middle, so far to the side, and so high above the ground (in dots, before
// its size).
void joint_at(u64 p, u64 ahead, u64 side_, u64 height)
{
    u64 big = it[BIG]; next_to(times(ahead, big), times(side_, big)); place_x[p] = near_x;
    place_y[p] = near_y - times(height, big) + breath;
}
// put_behind: the same for the back part, which hangs on the waist and has a direction of its own.
void put_behind(u64 p, u64 ahead, u64 height)
{
    u64 a = times(ahead, it[BIG]); place_x[p] = place_x[P_WAIST] + times(a, cos_(it[TAIL]));
    place_y[p] = place_y[P_WAIST] + times(a, sin_(it[TAIL])) - times(height, it[BIG]);
}

// leg_bend: THE KNEE. Known are where the leg begins, where the claw is, and how long the two parts are. That makes a triangle
// with three known sides, and a triangle with three known sides has only one shape. The angle at the hip comes from the rule of
// cosines:
//   cosine = (upper * upper + distance * distance - lower * lower) / (2 * upper * distance)
// Then the knee is lifted and pushed outwards, and the lower part gets an ankle, so it looks like a spider and not like a pair of
// compasses.
void leg_bend(u64 n)
{
    u64 *l = it + LEGS + n * LEG; u64 h = n / 2; u64 big = it[BIG]; u64 p = P_LEGS + n * 5;
    joint_at(p, hip_ahead[h] * ONE, on_side(n, hip_side[h] * ONE), num(3500));
    u64 x = place_x[p]; u64 y = place_y[p]; u64 to_x = l[FOOT_X]; u64 to_y = l[FOOT_Y] - l[LIFT];
    u64 upper = upper_long[h] * big; u64 lower = lower_long[h] * big;
    // Outwards, for this leg: to its side, the front ones a bit ahead, the back ones a bit behind.
    u64 lean = num(350); if (h == 1) lean = num(120);
    if (h == 2) lean = 0 - num(150);
    if (h == 3) lean = 0 - num(380);
    u64 long_ = far_(lean, ONE); u64 oa = over(lean, long_); u64 os = on_side(n, over(ONE, long_));
    u64 c = cos_(it[FACES]); u64 s = sin_(it[FACES]);
    u64 out_x = times(oa, c) - times(os, s); u64 out_y = times(oa, s) + times(os, c);
    u64 push = times(22 * ONE + it[ANGER] * 10 + times(l[LIFT], num(350)), big);
    u64 rise = times(18 * ONE - it[CROUCH] * 9 + times(l[LIFT], num(620)), big);

    u64 a = to_x - x; u64 b = to_y - y; u64 d = far_(a, b); u64 longest = upper + lower - num(1500);
    u64 reach = keep(d, size_(upper - lower) + 2 * ONE, longest);
    u64 cosine_ = keep(over(times(upper, upper) + times(reach, reach) - times(lower, lower), 2 * times(upper, reach)), 0 - ONE,
        ONE);
    // which side it bends to: the front legs one way, the back legs the other
    u64 opens = angle_of(root_(ONE * (u64)ONE - cosine_ * cosine_), cosine_); u64 way = angle_of(b, a);
    if ((n & 1) == (h < 2)) way = way + opens; else way = way - opens;
    u64 kx = x + times(cos_(way), upper) + times(times(out_x, push), num(480));
    u64 ky = y + times(sin_(way), upper) + times(times(out_y, push), num(480)) - rise;
    // too far: it can only stretch
    if (d > longest) { to_x = x + times(over(a, d), longest); to_y = y + times(over(b, d), longest); }
    // The ankle: a bit over half way down, bowed outwards.
    a = to_x - kx; b = to_y - ky; d = far_(a, b) + 1; u64 side_x = 0 - over(b, d); u64 side_y = over(a, d);
    if ((times(side_x, out_x) + times(side_y, out_y)) >> 63) { side_x = 0 - side_x; side_y = 0 - side_y; }
    u64 bow = least(14 * ONE, times(d, num(110)));
    place_x[p + 1] = toward(x, kx, num(200)); place_y[p + 1] = toward(y, ky, num(200)); place_x[p + 2] = kx; place_y[p + 2] = ky;
    place_x[p + 3] = toward(kx, to_x, num(560)) + times(side_x, bow);
    place_y[p + 3] = toward(ky, to_y, num(560)) + times(side_y, bow) - times(rise, num(220));
    place_x[p + 4] = to_x; place_y[p + 4] = to_y;
}

// The eyes, in pairs: how far ahead, to the side, how high, and how big, all in thousandths.
u64 eye_ahead[4] = { 43000, 47000, 38000, 32000 }; u64 eye_side[4] = { 8500, 3200, 15200, 11800 };
u64 eye_high_[4] = { 5500, 5500, 5000, 5000 }; u64 eye_big[4] = { 4800, 3300, 2900, 2300 };

// shape_all: all places, for this moment.
void shape_all()
{
    u64 age = it[AGE]; u64 angry = it[ANGER];
    breath = times(times(sin_(times(age, num(4800) + angry * 6)), num(2500)) + it[CROUCH] * 9, it[BIG]);
    joint_at(P_WAIST, 0 - 24 * ONE, 0, 4 * ONE); joint_at(P_CHEST, 2 * ONE, 0, 5 * ONE); joint_at(P_HEAD, 32 * ONE, 0, num(4500));
    put_behind(P_BELLY, 0 - 38 * ONE, num(1500)); put_behind(P_MARK_FRONT, 0 - 23 * ONE, num(2500));
    put_behind(P_MARK_BACK, 0 - 54 * ONE, num(2500));
    for (u64 n = 0; n < 8; n++) joint_at(P_EYES + n, num(eye_ahead[n / 2]), on_side(n, num(eye_side[n / 2])),
        num(eye_high_[n / 2]));

    u64 wide_out = ONE + times(it[CROUCH], num(350)) + angry / 4 - times(it[GRAB], num(350));
    u64 opened = num(10500) + times(it[JAWS], num(16500));
    for (u64 n = 0; n < 2; n++) {
        u64 twitch = sin_(times(age, 14 * ONE + angry * 16)) * 5; if (n) twitch = cos_(times(age, 13 * ONE + angry * 16)) * 5;
        u64 p = P_FEELERS + n * 4; joint_at(p, 34 * ONE, on_side(n, 14 * ONE), num(3500));
        joint_at(p + 1, 54 * ONE, on_side(n, wide_out * 26) + times(twitch, num(400)), num(2500));
        joint_at(p + 2, 76 * ONE, on_side(n, wide_out * 18) + twitch, num(1500));
        joint_at(p + 3, 88 * ONE, on_side(n, wide_out * 9) + times(twitch, num(600)), num(500));
        p = P_JAWS + n * 3; joint_at(p, 39 * ONE, on_side(n, num(9500)), num(3500));
        joint_at(p + 1, 57 * ONE, on_side(n, opened + num(4500)), 2 * ONE);
        joint_at(p + 2, 71 * ONE, on_side(n, times(opened, num(360))), ONE);
    }
    for (u64 n = 0; n < 8; n++) leg_bend(n);
}
