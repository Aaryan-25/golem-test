// drivers/wifi/wpa.c: the locks of Wi-Fi (WPA2)
//
// Three old, public recipes that everybody's Wi-Fi uses, and that Golem's internet part doesn't need: SHA-1 (a fingerprint), AES
// (scrambling 16 bytes with a key of 16), and how WPA2 puts them together.
//
//   the password  -> 4096 rounds of fingerprints with the network's name -> the MASTER KEY. It never goes through the air.
//   both sides say a random number; master key + both numbers + both addresses -> the KEYS for this one connection
//   every packet: scrambled with AES, with a number that goes up by one each time, and a seal of 8 bytes that only fits if nobody changed anything (this recipe is called CCM)
//
// Tried against the examples in the official papers: test/drivers/wpa.py.

// ---- SHA-1
u64 sha1_now[5];
// sha1_block: one step of SHA-1: mix 64 more bytes in.
void sha1_block(u8 *p)
{
    u64 w[80]; for (u64 i = 0; i < 16; i++) w[i] = big32(p + i * 4);
    for (u64 i = 16; i < 80; i++) w[i] = left32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    u64 a = sha1_now[0]; u64 b = sha1_now[1]; u64 c = sha1_now[2]; u64 d = sha1_now[3]; u64 e = sha1_now[4];
    for (u64 i = 0; i < 80; i++) {
        u64 f = b ^ c ^ d; u64 k = 0x6ed9eba1;
        if (i < 20) { f = (b & c) | ((b ^ 0xffffffff) & d); k = 0x5a827999; }
        else if (i >= 60) k = 0xca62c1d6;
        else if (i >= 40) { f = (b & c) | (b & d) | (c & d); k = 0x8f1bbcdc; }
        u64 t = (left32(a, 5) + f + e + k + w[i]) & 0xffffffff; e = d; d = c; c = left32(b, 30); b = a; a = t;
    }
    sha1_now[0] = (sha1_now[0] + a) & 0xffffffff; sha1_now[1] = (sha1_now[1] + b) & 0xffffffff;
    sha1_now[2] = (sha1_now[2] + c) & 0xffffffff; sha1_now[3] = (sha1_now[3] + d) & 0xffffffff;
    sha1_now[4] = (sha1_now[4] + e) & 0xffffffff;
}
// sha1_new: SHA-1 begins with these five numbers.
void sha1_new()
{
    sha1_now[0] = 0x67452301; sha1_now[1] = 0xefcdab89; sha1_now[2] = 0x98badcfe; sha1_now[3] = 0x10325476;
    sha1_now[4] = 0xc3d2e1f0;
}
// sha1_rest: the last n bytes, when "before_" bytes went in already (always whole blocks of 64), and the answer: 20 bytes.
void sha1_rest(u8 *to, u8 *p, u64 n, u64 before_)
{
    u64 all = before_ + n; while (n >= 64) { sha1_block(p); p = p + 64; n = n - 64; }
    u8 last[128]; fill(last, 0, 128); copy(last, p, n); last[n] = 128; u64 end = 64; if (n > 55) end = 128;
    put_big32(last + end - 8, all >> 29); put_big32(last + end - 4, all << 3); sha1_block(last);
    if (end == 128) sha1_block(last + 64);
    for (u64 i = 0; i < 5; i++) put_big32(to + i * 4, sha1_now[i]);
}
// hmac1: a fingerprint that only somebody with the key can make. The key's own two blocks are worked out once (hmac1_key),
// because the password needs them 8192 times.
u64 half_in[5]; u64 half_out[5];
// hmac1_key: get ready to sign with this key of n bytes, at most 64. (HMAC with SHA-1)
void hmac1_key(u8 *k, u64 n)
{
    u8 b[64]; fill(b, 0, 64); copy(b, k, n); for (u64 i = 0; i < 64; i++) b[i] = b[i] ^ 0x36;
    sha1_new(); sha1_block(b); for (u64 i = 0; i < 5; i++) half_in[i] = sha1_now[i];
    for (u64 i = 0; i < 64; i++) b[i] = b[i] ^ 0x6a;       // (36 out, 5c in)
    sha1_new(); sha1_block(b); for (u64 i = 0; i < 5; i++) half_out[i] = sha1_now[i];
}
// hmac1: a seal made with a key. The key's half of the work is done once, before: a Wi-Fi password needs this 8192 times.
void hmac1(u8 *to, u8 *p, u64 n)
{
    u8 h[20]; for (u64 i = 0; i < 5; i++) sha1_now[i] = half_in[i];
    sha1_rest(h, p, n, 64); for (u64 i = 0; i < 5; i++) sha1_now[i] = half_out[i];
    sha1_rest(to, h, 20, 64);
}
// master_key: the password and the network's name -> 32 bytes. It takes long on purpose: so nobody can try millions of passwords.
void master_key(u8 *to, u8 *password, u8 *name, u64 name_size)
{
    hmac1_key(password, length(password));
    for (u64 part_ = 1; part_ < 3; part_++) {
        u8 b[40]; u8 h[20]; u8 all[20]; copy(b, name, name_size); put_big32(b + name_size, part_); hmac1(h, b, name_size + 4);
        copy(all, h, 20);
        for (u64 i = 1; i < 4096; i++) { hmac1(h, h, 20); for (u64 j = 0; j < 20; j++) all[j] = all[j] ^ h[j]; }
        u64 n = 20; if (part_ == 2) n = 12;
        copy(to + (part_ - 1) * 20, all, n);
    }
}

// ---- AES
// Ten rounds of: swap every byte for another one (the box), shift the rows, mix the columns, add the key. The box isn't written
// down here: it's worked out once, the way the paper defines it.
u8 box_[256]; u8 box_back[256]; u8 twice_[256]; u64 box_there;
// aes_times: multiply two bytes the way AES does it.
u64 aes_times(u64 a, u64 b)
{
    u64 r = 0; while (b) { if (b & 1) r = r ^ a; a = a << 1; if (a & 256) a = a ^ 0x11b; b = b >> 1; } return r;
}
// box_make: the table with which AES swaps bytes, worked out once.
void box_make()
{
    u64 p = 1; u64 q = 1; if (box_there) return;
    while (1) {                                            // p goes through all numbers, q is always 1 / p
        p = aes_times(p, 3); q = aes_times(q, 0xf6);
        u64 x = q ^ (q << 1) ^ (q << 2) ^ (q << 3) ^ (q << 4); x = (x ^ x >> 8) & 255; box_[p] = (u8)(x ^ 0x63);
        if (p == 1) break;
    }
    box_[0] = 0x63; for (u64 i = 0; i < 256; i++) { box_back[box_[i]] = (u8)i; twice_[i] = (u8)aes_times(i, 2); }
    box_there = 1;
}
// aes_key: 16 bytes of key -> the 11 keys for the rounds (176 bytes).
void aes_key(u8 *r, u8 *k)
{
    box_make(); copy(r, k, 16); u64 c = 1;
    for (u64 i = 16; i < 176; i = i + 4) {
        u8 t[4]; copy(t, r + i - 4, 4);
        if (i % 16 == 0) {
            u8 f = t[0]; t[0] = box_[t[1]] ^ (u8)c; t[1] = box_[t[2]]; t[2] = box_[t[3]]; t[3] = box_[f]; c = aes_times(c, 2);
        }
        for (u64 j = 0; j < 4; j++) r[i + j] = r[i + j - 16] ^ t[j];
    }
}
// aes: scramble the 16 bytes at b
void aes(u8 *b, u8 *r)
{
    u8 t[16]; for (u64 i = 0; i < 16; i++) b[i] = b[i] ^ r[i];
    for (u64 n = 1; n < 11; n++) {
        for (u64 i = 0; i < 16; i++) t[i] = box_[b[(i * 5) & 15]];      // (the box and the shifted rows in one)
        r = r + 16; if (n == 10) { for (u64 i = 0; i < 16; i++) b[i] = t[i] ^ r[i]; return; }
        for (u64 c = 0; c < 16; c = c + 4) {
            u8 a = t[c] ^ t[c + 1] ^ t[c + 2] ^ t[c + 3]; u8 f = t[c];
            b[c] = t[c] ^ a ^ twice_[t[c] ^ t[c + 1]] ^ r[c]; b[c + 1] = t[c + 1] ^ a ^ twice_[t[c + 1] ^ t[c + 2]] ^ r[c + 1];
            b[c + 2] = t[c + 2] ^ a ^ twice_[t[c + 2] ^ t[c + 3]] ^ r[c + 2];
            b[c + 3] = t[c + 3] ^ a ^ twice_[t[c + 3] ^ f] ^ r[c + 3];
        }
    }
}
// aes_back: unscramble the 16 bytes at b.
void aes_back(u8 *b, u8 *r)
{
    u8 t[16]; for (u64 i = 0; i < 16; i++) b[i] = b[i] ^ r[160 + i];
    for (u64 n = 10; n > 0; n--) {
        for (u64 i = 0; i < 16; i++) t[(i * 5) & 15] = box_back[b[i]];
        u8 *k = r + (n - 1) * 16; for (u64 i = 0; i < 16; i++) b[i] = t[i] ^ k[i];
        if (n > 1) for (u64 c = 0; c < 16; c = c + 4) {
            u64 v0 = b[c]; u64 v1 = b[c + 1]; u64 v2 = b[c + 2]; u64 v3 = b[c + 3];
            b[c] = (u8)(aes_times(v0, 14) ^ aes_times(v1, 11) ^ aes_times(v2, 13) ^ aes_times(v3, 9));
            b[c + 1] = (u8)(aes_times(v0, 9) ^ aes_times(v1, 14) ^ aes_times(v2, 11) ^ aes_times(v3, 13));
            b[c + 2] = (u8)(aes_times(v0, 13) ^ aes_times(v1, 9) ^ aes_times(v2, 14) ^ aes_times(v3, 11));
            b[c + 3] = (u8)(aes_times(v0, 11) ^ aes_times(v1, 13) ^ aes_times(v2, 9) ^ aes_times(v3, 14));
        }
    }
}
// unwrap: a key that was packed with another key (RFC 3394). n: the packed size. 1 = it was packed with this one; the 8 bytes at
// the front say so.
u64 unwrap(u8 *to, u8 *p, u64 n, u8 *with)
{
    u8 r[176]; u8 b[16]; aes_key(r, with); copy(b, p, 8); u64 many = n / 8 - 1; copy(to, p + 8, many * 8);
    for (u64 j = 6; j > 0; j--) for (u64 i = many; i > 0; i--) {
        u64 t = (j - 1) * many + i; b[7] = b[7] ^ (u8)t; b[6] = b[6] ^ (u8)(t >> 8);
        copy(b + 8, to + (i - 1) * 8, 8); aes_back(b, r); copy(to + (i - 1) * 8, b + 8, 8);
    }
    for (u64 i = 0; i < 8; i++) if (b[i] != 0xa6) return 0;
    return 1;
}

// ---- A packet: scrambled and sealed
// ccm: "once" are 13 bytes that never come twice; "head" is read by everybody, but nobody may change it (at most 30 bytes); p: n
// bytes, scrambled in place. "way" 1 = scramble, 0 = unscramble.
// The seal (8 bytes) lands in "seal_".
void ccm(u8 *seal_, u8 *r, u8 *once, u8 *head, u64 head_size, u8 *p, u64 n, u64 way)
{
    u8 x[16]; u8 c[16]; u8 s[16]; x[0] = 0x59; copy(x + 1, once, 13); put_big16(x + 14, n); aes(x, r);
    u8 h[32]; fill(h, 0, 32); put_big16(h, head_size); copy(h + 2, head, head_size);
    for (u64 i = 0; i < 32; i++) { x[i & 15] = x[i & 15] ^ h[i]; if (i == 15 || (i == 31 && head_size > 14)) aes(x, r); }
    c[0] = 1; copy(c + 1, once, 13); u64 number = 1;
    for (u64 i = 0; i < n; i = i + 16) {
        u64 m = n - i; if (m > 16) m = 16;
        copy(s, c, 14); put_big16(s + 14, number); number++; aes(s, r);
        for (u64 j = 0; j < m; j++) {
            if (way) x[j] = x[j] ^ p[i + j]; p[i + j] = p[i + j] ^ s[j]; if (!way) x[j] = x[j] ^ p[i + j];
        }
        aes(x, r);
    }
    copy(s, c, 14); put_big16(s + 14, 0); aes(s, r); for (u64 i = 0; i < 8; i++) seal_[i] = x[i] ^ s[i];
}
// packet_lock: a Wi-Fi packet: h = its top part (24 bytes, 26 if it has a "quality" part), p = what is in it. "number_" goes up
// with every packet. way as above.
void packet_lock(u8 *seal_, u8 *r, u8 *h, u64 top, u64 number_, u8 *p, u64 n, u64 way)
{
    u8 once[13]; u8 a[30]; fill(a, 0, 30); once[0] = 0; if (top == 26) once[0] = h[24] & 15;
    copy(once + 1, h + 10, 6); for (u64 i = 0; i < 6; i++) once[7 + i] = (u8)(number_ >> (40 - i * 8));
    a[0] = h[0] & 0x8f; a[1] = (h[1] & 0xc7) | 0x40; if (top == 26) a[1] = a[1] & 0x7f;
    copy(a + 2, h + 4, 18); a[20] = h[22] & 15; u64 m = 22; if (top == 26) { a[22] = h[24] & 15; m = 24; }
    ccm(seal_, r, once, a, m, p, n, way);
}
