// spider/maths.c: numbers with a piece behind the point, angles, luck
//
// Golem's C only has whole numbers. So everything here is counted in 65536ths: 65536 means 1, 32768 means a half. That is written
// ONE.
// Below zero: a number a little under 0 is a very big one, because counting down from 0 goes round to the top. Adding and taking
// away just work then. Only "times", "divided by" and "which is smaller" have to look at the sign first, and that's what the
// functions here are for.
// Angles are the ones of the original: a whole turn is 6.283 (two times pi).

enum { ONE = 65536, HALF_TURN = 205887, TURN = 411775 };

// num: a number written in thousandths: num(620) is 0.62.   times, over: a times b, a divided by b (b above 0).
u64 num(u64 thousandths) { return part(thousandths * ONE, 1000); }
// times: multiply two numbers that have 16 bits behind the point.
u64 times(u64 a, u64 b) { return down(a * b, 16); }
// over: divide two of them.
u64 over(u64 a, u64 b) { if (!b) return 0; return part(a << 16, b); }
// below: is a smaller than b, also below zero? Turning the topmost bit round puts the numbers under 0 before the others.
u64 below(u64 a, u64 b) { return (a ^ 0x8000000000000000) < (b ^ 0x8000000000000000); }
// least: the smaller one, also when one is below 0.
u64 least(u64 a, u64 b) { if (below(a, b)) return a; return b; }
// most_: the bigger one.
u64 most_(u64 a, u64 b) { if (below(a, b)) return b; return a; }
// keep: the number, but not below "from" and not above "to".
u64 keep(u64 a, u64 from, u64 to) { return least(most_(a, from), to); }          // not under "from", not above "to"
// toward: the way from a to b: t = 0 is a, ONE is b.
u64 toward(u64 a, u64 b, u64 t) { return a + times(b - a, t); }
// soft: the same way as a line would go, but it starts and stops gently.
u64 soft(u64 t) { t = keep(t, 0, ONE); return times(times(t, t), 3 * ONE - 2 * t); }
// dot_of: which dot of the screen is that? The piece behind the point falls away.
u64 dot_of(u64 a) { return down(a, 16); }

// root_: the square root, bit by bit from the top: if the answer with this bit, times itself, still fits, the bit stays.
u64 root_(u64 n)
{
    u64 r = 0; u64 bit = 1; bit = bit << 62; while (bit > n) bit = bit >> 2;
    while (bit) { if (n >= r + bit) { n = n - r - bit; r = (r >> 1) + bit; } else r = r >> 1; bit = bit >> 2; }
    return r;
}
// far_: how far is it, a to the side and b down? (Pythagoras.)
u64 far_(u64 a, u64 b) { return root_(a * a + b * b); }

// sin_, cos_: the height and the width on a circle at this angle. The table "quarter" (eye/draw.c) has 256 steps for a quarter of
// a turn; what lies between two steps is worked out.
u64 sin_(u64 a)
{
    u64 t = down(a * 2670177, 24) & 65535;                 // the angle, with 65536 for a whole turn
    u64 r = t & 16383; if (t >> 14 & 1) r = 16384 - r;
    u64 i = r >> 6; u64 v = quarter[256] * 4; if (i < 256) v = quarter[i] * 4 + ((quarter[i + 1] - quarter[i]) * (r & 63) >> 4);
    if (t >> 15) return 0 - v;
    return v;
}
// cos_: the cosine: a sine, a quarter turn later.
u64 cos_(u64 a) { return sin_(a + 102944); }

// angle_of: which way is it to a place that lies "x" to the right and "y" down? It turns the arrow in smaller and smaller known
// steps until it points to the right, and adds up how far it was turned.
u64 steps_[16] = { 51472, 30386, 16055, 8150, 4091, 2047, 1024, 512, 256, 128, 64, 32, 16, 8, 4, 2 };
u64 angle_of(u64 y, u64 x)
{
    u64 a = 0; if (!x && !y) return 0;
    if (x >> 63) { x = 0 - x; y = 0 - y; a = HALF_TURN; if (!(y >> 63)) a = 0 - a; }
    x = x << 8; y = y << 8;                                // (finer, so nothing gets lost in the small steps)
    for (u64 i = 0; i < 16; i++) {
        u64 u = down(x, i); u64 v = down(y, i);
        if (y >> 63) { x = x - v; y = y + u; a = a - steps_[i]; } else { x = x + v; y = y - u; a = a + steps_[i]; }
    }
    return a;
}
// turned: the same angle, between minus half a turn and half a turn: so the way round is always the short one.
u64 turned(u64 a) { while (below(HALF_TURN, a)) a = a - TURN; while (below(a, 0 - HALF_TURN)) a = a + TURN; return a; }

// luck: a number nobody can guess, from 0 up to (not including) ONE.   between_: one from a to b.
u64 dice;
u64 luck() { dice = dice ^ (dice << 13); dice = dice ^ (dice >> 7); dice = dice ^ (dice << 17); return dice >> 48; }
// between_: somewhere by chance between a and b.
u64 between_(u64 a, u64 b) { return a + times(b - a, luck()); }
