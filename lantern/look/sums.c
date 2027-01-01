// lantern/look/sums.c: the small sums behind the sand and the light
// Needle has them too: its menu lies in the same light (needle/menu/lamp.c).

// less: divide by 2, n times, also when it's below 0. (Add a very big number first, and take its share away again at the end.)
u64 less(u64 a, u64 n) { return ((a + 0x10000000000) >> n) - (0x10000000000 >> n); }
// wave: up and down, from -256 to 256, like a swing. 1024 steps are once there and back. One second of Gather's "sin" is 163
// steps.
u64 waves[1024];                                           // (kept 256 too high, so it's never below 0)
u64 wave(u64 a) { return waves[a & 1023] - 256; }
// ease: slow at first, fast in the middle, slow at the end. From 0 to 4096, in 1024 steps.
u64 eases[1025];
// smooth: 0 up to "a", 256 from "b" on, and softly from the one to the other in between.
u64 smooth(u64 a, u64 b, u64 v)
{
    if (v <= a) return 0;
    if (v >= b) return 256;
    u64 s = (v - a) * 256 / (b - a);
    return (s * s * (768 - 2 * s)) >> 16;
}
// sums_start: work out the wave and the soft start and end of a movement once, at the beginning. After that they're only looked
// up.
void sums_start()
{
    for (u64 i = 0; i < 512; i++) {
        u64 p = i * (512 - i); u64 w = 256 * 16 * p / (5 * 262144 - 4 * p); waves[i] = 256 + w;
        waves[i + 512] = 256 - w;
    }
    for (u64 s = 0; s < 1025; s++) {
        u64 c = (s * s * s) >> 10;
        eases[s] = (c * ((s * 6 * s + 10 * 1048576 - 15 * 1024 * s) >> 10)) >> 18;
    }
}
// chance: a number below n that nobody can foresee (good enough for sand).   mix_up: turn a number into 8 times 8 bits that look
// like chance, always the same ones for the same number. So a grain's own character needs no memory.
u64 seed;
u64 chance(u64 n) { seed = seed * 6364136223846793005 + 1442695040888963407; return (seed >> 33) % n; }
// mix_up: a number that looks like chance, but is always the same for the same n. So each grain keeps its own ways.
u64 mix_up(u64 n)
{
    n = (n + 1) * 0x9e3779b97f4a7c15; n = (n ^ (n >> 30)) * 0xbf58476d1ce4e5b9;
    n = (n ^ (n >> 27)) * 0x94d049bb133111eb;
    return n ^ (n >> 31);
}
// root: the whole number whose square is just not bigger than n.
// root_of: the root of a number, without what's behind the point.
u64 root_of(u64 n)
{
    u64 r = 0; u64 bit = 1 << 15;
    while (bit) {
        if ((r + bit) * (r + bit) <= n) r = r + bit;
        bit = bit >> 1;
    }
    return r;
}

// down: divide by 2 to the power n, also below zero.   part: a / b, where a may be below zero.   size_: how big, without the
// minus.
u64 down(u64 a, u64 n) { if (a >> 63) return 0 - ((0 - a) >> n); return a >> n; }
// part: a : b, also when a is below 0.
u64 part(u64 a, u64 b) { if (a >> 63) return 0 - (0 - a) / b; return a / b; }
// size_: how big a number is, whether below 0 or not.
u64 size_(u64 a) { if (a >> 63) return 0 - a; return a; }
