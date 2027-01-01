// golem/seal/scramble.c: ChaCha20 and Poly1305: scramble and seal
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// ---- ChaCha20 and Poly1305: scramble and seal
//
// left32: turn a 32 bit number round to the
// left.   quarter: ChaCha20's one small step: add, mix, turn, four times. It is done on four of the sixteen numbers at a time,
// first by columns, then crosswise, 80 times in all.
u64 left32(u64 x, u64 n) { return ((x << n) | ((x & 0xffffffff) >> (32 - n))) & 0xffffffff; }
// quarter: one quarter turn of ChaCha20: four numbers are added, mixed and turned, until nobody can see what they were.
void quarter(u64 *s, u64 a, u64 b, u64 c, u64 d)
{
    s[a] = (s[a] + s[b]) & 0xffffffff; s[d] = left32(s[d] ^ s[a], 16); s[c] = (s[c] + s[d]) & 0xffffffff;
    s[b] = left32(s[b] ^ s[c], 12);
    s[a] = (s[a] + s[b]) & 0xffffffff; s[d] = left32(s[d] ^ s[a], 8); s[c] = (s[c] + s[d]) & 0xffffffff;
    s[b] = left32(s[b] ^ s[c], 7);
}

// chacha: 64 bytes that look random, made from the key, a number used once, and a count. Data is mixed with them.
void chacha(u8 *to, u8 *with, u64 count, u8 *once)
{
    u64 s[16]; u64 w[16]; s[0] = 0x61707865; s[1] = 0x3320646e; s[2] = 0x79622d32; s[3] = 0x6b206574;
    for (u64 i = 0; i < 8; i++) s[4 + i] = get32((u64)with + i * 4);
    s[12] = count; for (u64 i = 0; i < 3; i++) s[13 + i] = get32((u64)once + i * 4);
    for (u64 i = 0; i < 16; i++) w[i] = s[i];
    for (u64 i = 0; i < 10; i++) {
        quarter(w, 0, 4, 8, 12); quarter(w, 1, 5, 9, 13); quarter(w, 2, 6, 10, 14); quarter(w, 3, 7, 11, 15);
        quarter(w, 0, 5, 10, 15); quarter(w, 1, 6, 11, 12); quarter(w, 2, 7, 8, 13); quarter(w, 3, 4, 9, 14);
    }
    for (u64 i = 0; i < 16; i++) put32((u64)to + i * 4, w[i] + s[i]);
}

// scramble: mix each byte with one from chacha. Doing it twice gives the old text back. Number 0 is kept for the seal, so the
// count starts at 1.
void scramble(u8 *p, u64 n, u8 *with, u8 *once)            // the same step scrambles and unscrambles
{
    u8 b[64]; u64 count = 1;
    while (n > 0) {
        chacha(b, with, count, once); count++; u64 part = n; if (part > 64) part = 64;
        for (u64 i = 0; i < part; i++) p[i] = p[i] ^ b[i]; p = p + part; n = n - part;
    }
}

// poly1305: the seal. The text is cut into pieces of 16 bytes, each seen as one big number. For each: add it to h, multiply by a
// secret number r, and keep only what is left when dividing by 2^130 - 5. At the end a second secret number is added. Whoever
// does not know the two secrets cannot make a seal that fits. The numbers are kept as 17 pieces of 8 bits.
void poly1305(u8 *to, u8 *p, u64 n, u8 *with)
{
    u64 x[17]; u64 r[17]; u64 h[17]; u64 c[17]; u64 g[17]; u64 u;
    for (u64 j = 0; j < 17; j++) { r[j] = 0; h[j] = 0; }
    for (u64 j = 0; j < 16; j++) r[j] = with[j];
    r[3] = r[3] & 15; r[4] = r[4] & 252; r[7] = r[7] & 15; r[8] = r[8] & 252; r[11] = r[11] & 15; r[12] = r[12] & 252;
    r[15] = r[15] & 15;
    while (n > 0) {
        for (u64 j = 0; j < 17; j++) c[j] = 0;
        u64 part = n; if (part > 16) part = 16;
        for (u64 j = 0; j < part; j++) c[j] = p[j];
        c[part] = 1; p = p + part; n = n - part;
        u = 0; for (u64 j = 0; j < 17; j++) { u = u + h[j] + c[j]; h[j] = u & 255; u = u >> 8; }
        for (u64 i = 0; i < 17; i++) {
            x[i] = 0;
            for (u64 j = 0; j < 17; j++) {
                if (j <= i) x[i] = x[i] + h[j] * r[i - j]; else x[i] = x[i] + h[j] * 320 * r[i + 17 - j];
            }
        }
        for (u64 i = 0; i < 17; i++) h[i] = x[i];
        u = 0; for (u64 j = 0; j < 16; j++) { u = u + h[j]; h[j] = u & 255; u = u >> 8; }
        u = u + h[16]; h[16] = u & 3; u = 5 * (u >> 2);
        for (u64 j = 0; j < 16; j++) { u = u + h[j]; h[j] = u & 255; u = u >> 8; }
        h[16] = h[16] + u;
    }
    // If h is 2^130 - 5 or more, take that away (without telling, through timing, whether it was).
    for (u64 j = 0; j < 17; j++) g[j] = h[j];
    u = 5; for (u64 j = 0; j < 17; j++) { u = u + h[j]; h[j] = u & 255; u = u >> 8; }
    h[16] = h[16] - 4; u64 s = 0 - ((h[16] >> 7) & 1);
    for (u64 j = 0; j < 17; j++) h[j] = h[j] ^ (s & (g[j] ^ h[j]));
    u = 0; for (u64 j = 0; j < 16; j++) { u = u + h[j] + with[16 + j]; to[j] = (u8)u; u = u >> 8; }
}

// seal: the tamper-proof seal over a scrambled piece "p" and its open header "head" (always 5 bytes here).
u8 seal_text[17000];
void seal(u8 *to, u8 *with, u8 *once, u8 *head, u8 *p, u64 n)
{
    u8 one[64]; chacha(one, with, 0, once);
    fill(seal_text, 0, 16); copy(seal_text, head, 5); copy(seal_text + 16, p, n); u64 m = 16 + n;
    while (m & 15) { seal_text[m] = 0; m++; }
    fill(seal_text + m, 0, 16); seal_text[m] = 5; put32((u64)seal_text + m + 8, n);
    poly1305(to, seal_text, m + 16, one);
}

// ---- Nothing of a key stays behind
// While something is scrambled, its key lies in more places than one: in the row of 64 bytes made from it, in the boxes of the
// fingerprints, and on the pile, where every step keeps its own numbers. A step that ends only moves the edge of the pile: what
// it wrote stays there until somebody else writes over it. Whoever got out of a room could look there. (K1, 1 January 2027: a
// token that was wiped could be put together again from the last question to GitHub and its key.)
//
// wipe_with: always 0. It's a number in memory and not a plain 0, and pile_wipe reads back what it wrote, so that no compiler
// thinks "nobody needs these zeros" and leaves the wiping out.
u64 wipe_with; u64 wipe_left;
enum { WIPE_STEP = 2048, WIPE_DEEP = 7 };
// pile_wipe: write zeros over the pile below us, WIPE_STEP bytes at a time: it calls itself, so each time it lies further down.
// The seal's own steps are at most 4 KB deep; this goes down 16 KB, as the PC's timer may have put things on the pile too.
u64 pile_wipe(u64 deep)
{
    u8 b[WIPE_STEP]; fill(b, wipe_with, WIPE_STEP); u64 any = 0; if (deep) any = pile_wipe(deep - 1);
    for (u64 i = 0; i < WIPE_STEP; i = i + 8) any = any | get64((u64)b + i);
    return any;
}
// pile_again: the same once more, a little further down. Between two of the boxes of pile_wipe a few bytes stay as they were;
// now these lie in the middle of a box.
u64 pile_again()
{
    u8 b[200]; fill(b, wipe_with, 200); u64 any = pile_wipe(WIPE_DEEP);
    for (u64 i = 0; i < 200; i = i + 8) any = any | get64((u64)b + i);
    return any;
}
// seal_wipe: after every use of a key: the sealed text, the last fingerprint, and the pile.
void seal_wipe()
{
    fill(seal_text, wipe_with, 17000); fill((u8 *)hash_state, wipe_with, 64);
    wipe_left = pile_wipe(WIPE_DEEP) | pile_again();
}
