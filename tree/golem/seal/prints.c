// golem/seal/prints.c: fingerprints: SHA-256 and SHA-384
// (It goes on in golem/seal/dice.c, golem/seal/halves.c, golem/seal/scramble.c, golem/seal/password.c, golem/seal/numbers.c, golem/seal/signature.c, golem/seal/certificate.c, golem/seal/chain.c, golem/seal/line.c, golem/seal/talk.c.)
//
// The sealed connection
//
// What this gives: a sealed connection (TLS 1.3, what https uses). Nobody on the way can read it or change it, and the
// other side has proven that it is who we asked for.
//
// HOW A SEALED CONNECTION STARTS
//   1. Both sides send each other a half-key in the open. Each mixes the other's half with its own secret, and both get
//      the same key, though nobody who only saw the two halves can work it out (X25519).
//   2. From then on everything is sealed: ChaCha20 scrambles it, Poly1305 puts a tamper-proof seal on each piece.
//   3. The other side shows its certificates: "this key belongs to github.com, signed by A", "A is real, signed by B" ...
//      until one signed by a name we trust already (the list "trusted" below). Then it signs our conversation with its
//      key (ECDSA). If anything is off by one bit, we hang up before the token is sent.
//
// WHERE IT'S FROM: X25519 and Poly1305 follow TweetNaCl (public domain, by D. J. Bernstein and others), rewritten for
// this file's small C. The rest follows the public standards: SHA-2 (FIPS 180-4), ChaCha20 (RFC 8439), HMAC and HKDF
// (RFC 2104, 5869), ECDSA (FIPS 186-4), TLS 1.3 (RFC 8446). test/ checks each against known answers.

// ---- Fingerprints: SHA-256 and SHA-384 ---------------------------------------------------------------------------------------
// Any amount of data in, 32 (or 48) bytes out. Change one bit of the data and everything in the answer changes.
u64 k256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};
u64 k512[80] = {
    0x428a2f98d728ae22, 0x7137449123ef65cd, 0xb5c0fbcfec4d3b2f, 0xe9b5dba58189dbbc,
    0x3956c25bf348b538, 0x59f111f1b605d019, 0x923f82a4af194f9b, 0xab1c5ed5da6d8118,
    0xd807aa98a3030242, 0x12835b0145706fbe, 0x243185be4ee4b28c, 0x550c7dc3d5ffb4e2,
    0x72be5d74f27b896f, 0x80deb1fe3b1696b1, 0x9bdc06a725c71235, 0xc19bf174cf692694,
    0xe49b69c19ef14ad2, 0xefbe4786384f25e3, 0x0fc19dc68b8cd5b5, 0x240ca1cc77ac9c65,
    0x2de92c6f592b0275, 0x4a7484aa6ea6e483, 0x5cb0a9dcbd41fbd4, 0x76f988da831153b5,
    0x983e5152ee66dfab, 0xa831c66d2db43210, 0xb00327c898fb213f, 0xbf597fc7beef0ee4,
    0xc6e00bf33da88fc2, 0xd5a79147930aa725, 0x06ca6351e003826f, 0x142929670a0e6e70,
    0x27b70a8546d22ffc, 0x2e1b21385c26c926, 0x4d2c6dfc5ac42aed, 0x53380d139d95b3df,
    0x650a73548baf63de, 0x766a0abb3c77b2a8, 0x81c2c92e47edaee6, 0x92722c851482353b,
    0xa2bfe8a14cf10364, 0xa81a664bbc423001, 0xc24b8b70d0f89791, 0xc76c51a30654be30,
    0xd192e819d6ef5218, 0xd69906245565a910, 0xf40e35855771202a, 0x106aa07032bbd1b8,
    0x19a4c116b8d2d0c8, 0x1e376c085141ab53, 0x2748774cdf8eeb99, 0x34b0bcb5e19b48a8,
    0x391c0cb3c5c95a63, 0x4ed8aa4ae3418acb, 0x5b9cca4f7763e373, 0x682e6ff3d6b2b8a3,
    0x748f82ee5defb2fc, 0x78a5636f43172f60, 0x84c87814a1f0ab72, 0x8cc702081a6439ec,
    0x90befffa23631e28, 0xa4506cebde82bde9, 0xbef9a3f7b2c67915, 0xc67178f2e372532b,
    0xca273eceea26619c, 0xd186b8c721c0c207, 0xeada7dd6cde0eb1e, 0xf57d4f7fee6ed178,
    0x06f067aa72176fba, 0x0a637dc5a2c898a6, 0x113f9804bef90dae, 0x1b710b35131c471b,
    0x28db77f523047d84, 0x32caab7b40c72493, 0x3c9ebe0a15c9bebc, 0x431d67c49c100d4c,
    0x4cc5d4becb3e42b6, 0x597f299cfc657e2a, 0x5fcb6fab3ad6faec, 0x6c44198c4a475817
};
u64 start256[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
u64 start384[8] = { 0xcbbb9d5dc1059ed8, 0x629a292a367cd507, 0x9159015a3070dd17, 0x152fecd8f70e5939, 0x67332667ffc00b31,
    0x8eb44a8768581511, 0xdb0c2e0d64f98fa7, 0x47b5481dbefa4fa4 };

// turn32, turn64: turn a number round to the right: what falls off at the right comes back in at the left.
u64 turn32(u64 x, u64 n) { return ((x >> n) | (x << (32 - n))) & 0xffffffff; }
// turn64: turn the 64 bits of a number to the right: what falls out on one side comes in at the other. SHA-512 is made of this.
u64 turn64(u64 x, u64 n) { return (x >> n) | (x << (64 - n)); }
u64 hash_state[8];
// sha256_block: mix 64 bytes into hash_state. First the 16 numbers in the block are stretched to 64, each new one made from four
// older ones. Then 64 rounds: the eight numbers of the state are turned, mixed and moved up one place, with one of the
// stretched numbers and one of the fixed ones (k256) each time. At the end the result is added to the old state.
void sha256_block(u8 *p)
{
    u64 w[64]; u64 v[8];
    for (u64 i = 0; i < 16; i++) w[i] = big32(p + i * 4);
    for (u64 i = 16; i < 64; i++) {
        u64 a = w[i - 15]; u64 b = w[i - 2];
        w[i] = (w[i - 16] + w[i - 7] + (turn32(a, 7) ^ turn32(a, 18) ^ (a >> 3)) + (turn32(b, 17) ^ turn32(b,
            19) ^ (b >> 10))) & 0xffffffff;
    }
    for (u64 i = 0; i < 8; i++) v[i] = hash_state[i];
    for (u64 i = 0; i < 64; i++) {
        u64 a = v[0]; u64 e = v[4];
        u64 x = v[7] + (turn32(e, 6) ^ turn32(e, 11) ^ turn32(e, 25)) + ((e & v[5]) ^ ((e ^ 0xffffffff) & v[6])) + k256[i] + w[i];
        u64 y = (turn32(a, 2) ^ turn32(a, 13) ^ turn32(a, 22)) + ((a & v[1]) ^ (a & v[2]) ^ (v[1] & v[2]));
        for (u64 j = 7; j > 0; j--) v[j] = v[j - 1];
        v[4] = (v[4] + x) & 0xffffffff; v[0] = (x + y) & 0xffffffff;
    }
    for (u64 i = 0; i < 8; i++) hash_state[i] = (hash_state[i] + v[i]) & 0xffffffff;
}

// sha512_block: the same for 128 bytes, with bigger numbers, 80 rounds, and other steps to turn by. SHA-384 is made with it.
void sha512_block(u8 *p)
{
    u64 w[80]; u64 v[8];
    for (u64 i = 0; i < 16; i++) w[i] = big32(p + i * 8) << 32 | big32(p + i * 8 + 4);
    for (u64 i = 16; i < 80; i++) {
        u64 a = w[i - 15]; u64 b = w[i - 2];
        w[i] = w[i - 16] + w[i - 7] + (turn64(a, 1) ^ turn64(a, 8) ^ (a >> 7)) + (turn64(b, 19) ^ turn64(b, 61) ^ (b >> 6));
    }
    for (u64 i = 0; i < 8; i++) v[i] = hash_state[i];
    for (u64 i = 0; i < 80; i++) {
        u64 a = v[0]; u64 e = v[4];
        u64 x = v[7] + (turn64(e, 14) ^ turn64(e, 18) ^ turn64(e,
            41)) + ((e & v[5]) ^ ((e ^ 0xffffffffffffffff) & v[6])) + k512[i] + w[i];
        u64 y = (turn64(a, 28) ^ turn64(a, 34) ^ turn64(a, 39)) + ((a & v[1]) ^ (a & v[2]) ^ (v[1] & v[2]));
        for (u64 j = 7; j > 0; j--) v[j] = v[j - 1];
        v[4] = v[4] + x; v[0] = x + y;
    }
    for (u64 i = 0; i < 8; i++) hash_state[i] = hash_state[i] + v[i];
}

// The last piece is filled up: a 1 bit, zeros, and the length in bits.
// sha256: a whole text: block after block, then the filled-up last one (or two, if the length does not fit in any more).
void sha256(u8 *to, u8 *p, u64 n)
{
    u8 last[128]; u64 all = n;
    for (u64 i = 0; i < 8; i++) hash_state[i] = start256[i];
    while (n >= 64) { sha256_block(p); p = p + 64; n = n - 64; }
    fill(last, 0, 128); copy(last, p, n); last[n] = 128; u64 end = 64; if (n >= 56) end = 128;
    put_big32(last + end - 8, all >> 29); put_big32(last + end - 4, all << 3);
    sha256_block(last); if (end == 128) sha256_block(last + 64);
    for (u64 i = 0; i < 8; i++) put_big32(to + i * 4, hash_state[i]);
}

// sha384: the same with the bigger blocks. Only six of the eight numbers are given out.
void sha384(u8 *to, u8 *p, u64 n)
{
    u8 last[256]; u64 all = n;
    for (u64 i = 0; i < 8; i++) hash_state[i] = start384[i];
    while (n >= 128) { sha512_block(p); p = p + 128; n = n - 128; }
    fill(last, 0, 256); copy(last, p, n); last[n] = 128; u64 end = 128; if (n >= 112) end = 256;
    put_big32(last + end - 8, all >> 29); put_big32(last + end - 4, all << 3);
    sha512_block(last); if (end == 256) sha512_block(last + 128);
    for (u64 i = 0; i < 6; i++) { put_big32(to + i * 8, hash_state[i] >> 32); put_big32(to + i * 8 + 4, hash_state[i]); }
}

// hmac: a fingerprint only someone with the key can make. (Keys here are always 32 bytes, texts at most 300.)
void hmac(u8 *to, u8 *with, u8 *p, u64 n)
{
    u8 b[400]; u8 inner[32]; fill(b, 0x36, 64); for (u64 i = 0; i < 32; i++) b[i] = b[i] ^ with[i];
    copy(b + 64, p, n); sha256(inner, b, 64 + n);
    fill(b, 0x5c, 64); for (u64 i = 0; i < 32; i++) b[i] = b[i] ^ with[i];
    copy(b + 64, inner, 32); sha256(to, b, 96);
}
