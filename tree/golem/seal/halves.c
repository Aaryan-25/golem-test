// golem/seal/halves.c: X25519: two half-keys make one key
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// ---- X25519: two half-keys make one key (after TweetNaCl) ---------------------------------------------------------------------
// Numbers up to 2^255, as 16 pieces of 16 bits. A piece can be a little too big or below zero for a while; "carry" tidies.
// down16: a number divided by 65536, also when it's below zero.
u64 down16(u64 x) { u64 r = x >> 16; if (x >> 63) r = r | 0xffff000000000000; return r; }     // divide by 65536, below zero too
// carry: what is too big for a piece goes to the next one. What comes out at the top counts 38 at the bottom, because we count
// around 2^255 - 19, and 2 * 19 = 38.
void carry(u64 *o)
{
    for (u64 i = 0; i < 16; i++) {
        o[i] = o[i] + 65536; u64 c = down16(o[i]);
        if (i < 15) o[i + 1] = o[i + 1] + c - 1; else o[0] = o[0] + 38 * (c - 1);
        o[i] = o[i] - (c << 16);
    }
}

// swap_if: swap the two if b is 1. It does the same steps either way, so nobody can tell from the time which it was: b comes from
// our secret.
void swap_if(u64 *p, u64 *q, u64 b)
{
    u64 c = 0 - b; for (u64 i = 0; i < 16; i++) { u64 t = c & (p[i] ^ q[i]); p[i] = p[i] ^ t; q[i] = q[i] ^ t; }
}
// pack: the finished number as 32 bytes. Before that, take 2^255 - 19 away as often as it fits (twice is enough).
void pack(u8 *o, u64 *n)
{
    u64 m[16]; u64 t[16]; for (u64 i = 0; i < 16; i++) t[i] = n[i];
    carry(t); carry(t); carry(t);
    for (u64 j = 0; j < 2; j++) {
        m[0] = t[0] - 0xffed;
        for (u64 i = 1; i < 15; i++) { m[i] = t[i] - 0xffff - (down16(m[i - 1]) & 1); m[i - 1] = m[i - 1] & 0xffff; }
        m[15] = t[15] - 0x7fff - (down16(m[14]) & 1); u64 b = down16(m[15]) & 1; m[14] = m[14] & 0xffff;
        swap_if(t, m, 1 - b);
    }
    for (u64 i = 0; i < 16; i++) { o[2 * i] = (u8)t[i]; o[2 * i + 1] = (u8)(t[i] >> 8); }
}

// plus, minus, times: sums with such numbers, piece by piece. times does it the way you learned at school: every piece with every
// piece, each in its own column. The upper columns come back in at the bottom, times 38.
void plus(u64 *o, u64 *a, u64 *b) { for (u64 i = 0; i < 16; i++) o[i] = a[i] + b[i]; }
// minus: a - b, for the curve's numbers of 16 pieces. The pieces may be below 0 for a while; carry puts that right.
void minus(u64 *o, u64 *a, u64 *b) { for (u64 i = 0; i < 16; i++) o[i] = a[i] - b[i]; }
// times: a times b, for the curve. Every piece with every piece, as on paper. What runs over the end comes back in front 38
// times: that is the trick of this curve (2 to the 256 is the same as 38).
void times(u64 *o, u64 *a, u64 *b)
{
    u64 t[31]; for (u64 i = 0; i < 31; i++) t[i] = 0;
    for (u64 i = 0; i < 16; i++) for (u64 j = 0; j < 16; j++) t[i + j] = t[i + j] + a[i] * b[j];
    for (u64 i = 0; i < 15; i++) t[i] = t[i] + 38 * t[i + 16];
    for (u64 i = 0; i < 16; i++) o[i] = t[i];
    carry(o); carry(o);
}

// x25519: the heart of it. Think of a point on a curve that is added to itself "secret" times. Going that way is quick, because
// it can be done bit by bit: double, and add if the bit is 1. But nobody knows a quick way back from the end point to the
// secret. So the end point can be sent in the open. Both sides end up at the same place: my secret times (your secret times
// the start) is your secret times (my secret times the start).
void x25519(u8 *to, u8 *secret, u8 *half)
{
    u8 z[32]; u64 x[16]; u64 a[16]; u64 b[16]; u64 c[16]; u64 d[16]; u64 e[16]; u64 f[16]; u64 magic[16];
    copy(z, secret, 32); z[31] = (secret[31] & 127) | 64; z[0] = z[0] & 248;
    for (u64 i = 0; i < 16; i++) {
        x[i] = half[2 * i] | (u64)half[2 * i + 1] << 8; b[i] = x[i]; d[i] = 0; a[i] = 0; c[i] = 0; magic[i] = 0;
    }
    x[15] = x[15] & 0x7fff; b[15] = x[15]; a[0] = 1; d[0] = 1; magic[0] = 0xdb41; magic[1] = 1;
    for (u64 i = 255; i > 0;) {
        i--; u64 r = (z[i >> 3] >> (i & 7)) & 1;
        swap_if(a, b, r); swap_if(c, d, r);
        plus(e, a, c); minus(a, a, c); plus(c, b, d); minus(b, b, d);
        times(d, e, e); times(f, a, a); times(a, c, a); times(c, b, e);
        plus(e, a, c); minus(a, a, c); times(b, a, a); minus(c, d, f);
        times(a, c, magic); plus(a, a, d); times(c, c, a); times(a, d, f); times(d, b, x); times(b, e, e);
        swap_if(a, b, r); swap_if(c, d, r);
    }
    // a / c: dividing is multiplying by c to the power 2^255 - 21
    for (u64 i = 0; i < 16; i++) e[i] = c[i];
    for (u64 i = 254; i > 0;) { i--; times(e, e, e); if (i != 2 && i != 4) times(e, e, c); }
    times(a, a, e); pack(to, a);
}
