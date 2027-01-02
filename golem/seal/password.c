// golem/seal/password.c: locking a small secret with a password
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// ---- A secret that lies on the pendrive, and that only your password opens
// How it works:
//   1. The password is made into a key, slowly on purpose: a fingerprint of a fingerprint of a fingerprint ... LOCK_ROUNDS times (PBKDF2 with HMAC-SHA256, RFC 8018). You wait for it once. Somebody who tries millions of passwords waits millions of times.
//   2. Random bytes are mixed in, others for each file ("salt"), so nobody can work out a list of keys beforehand.
//   3. The key scrambles the secret and seals it (golem/seal/scramble.c, as on the internet). With a wrong password the seal doesn't fit, and nothing comes out.
// What it can't do: a short password can be guessed by trying, by somebody who has the pendrive and strong computers. Three or
// four words that don't belong together are better than one hard word.
// The file: LOCK_MARK, the rounds (8 bytes), the salt (32), the seal (16), and the scrambled secret.
enum { LOCK_ROUNDS = 400000, LOCK_SALT = 16, LOCK_SEAL = 48, LOCK_TEXT = 64, LOCK_MOST = 1000 };
// lock_mark: how such a file begins.
u8 *lock_mark() { return (u8 *)"GOLEMLK1"; }
// lock_state: begin a fingerprint with 64 bytes made from the key, and keep how far it came. (Both halves of an HMAC begin the
// same way in every round, so that part is only done once.)
void lock_state(u64 *to, u8 *with, u64 mixed)
{
    u8 b[64]; fill(b, mixed, 64); for (u64 i = 0; i < 32; i++) b[i] = b[i] ^ with[i];
    for (u64 i = 0; i < 8; i++) hash_state[i] = start256[i];
    sha256_block(b); for (u64 i = 0; i < 8; i++) to[i] = hash_state[i];
    fill(b, 0, 64);
}
// lock_half: go on from there with 32 bytes ("b": they lie at its beginning, and behind them the end mark, already filled in).
void lock_half(u64 *from, u8 *b)
{
    for (u64 i = 0; i < 8; i++) hash_state[i] = from[i];
    sha256_block(b); for (u64 i = 0; i < 8; i++) put_big32(b + i * 4, hash_state[i]);
}
// lock_key: the password into a key of 32 bytes.
void lock_key(u8 *to, u8 *word, u8 *salt, u64 rounds)
{
    u8 with[32]; u64 inner[8]; u64 outer[8]; u8 b[64]; u8 first[36]; sha256(with, word, length(word));
    lock_state(inner, with, 0x36); lock_state(outer, with, 0x5c);
    // round 1. (The number 1, big end first)
    copy(first, salt, 32); put32((u64)first + 32, 0x1000000); hmac(to, with, first, 36);
    fill(b, 0, 64); copy(b, to, 32); b[32] = 128; put_big32(b + 60, 768);                     // (768 bits: 64 bytes and these 32)
    for (u64 r = 1; r < rounds; r++) {
        lock_half(inner, b); lock_half(outer, b); for (u64 i = 0; i < 32; i++) to[i] = to[i] ^ b[i];
    }
    fill(with, 0, 32); fill(b, 0, 64); for (u64 i = 0; i < 8; i++) { inner[i] = 0; outer[i] = 0; hash_state[i] = 0; }
}
// lock: put a secret (n bytes) into "to", locked. The answer: how long that is. 0 = there are no good random numbers here, so it
// isn't done.
u64 lock(u8 *to, u8 *secret, u64 n, u8 *word)
{
    if (n > LOCK_MOST || !random_start() || !strong) return 0;
    u8 with[32]; copy(to, lock_mark(), 8); put64((u64)to + 8, LOCK_ROUNDS); secret_bytes(to + LOCK_SALT);
    lock_key(with, word, to + LOCK_SALT, LOCK_ROUNDS); copy(to + LOCK_TEXT, secret, n);
    scramble(to + LOCK_TEXT, n, with, to + LOCK_SALT); seal(to + LOCK_SEAL, with, to + LOCK_SALT, lock_mark(), to + LOCK_TEXT, n);
    fill(with, 0, 32); seal_wipe(); return LOCK_TEXT + n;
}
// lock_whole: is this such a file, and is it as long as it has to be? If not, it's damaged, and no password opens it. (A changed
// letter further in can't be told from a wrong password: the seal only says "these two don't belong together".)
u64 lock_whole(u8 *p, u64 n)
{
    if (!p || n <= LOCK_TEXT || n > LOCK_TEXT + LOCK_MOST || !same_bytes(p, lock_mark(), 8)) return 0;
    u64 rounds = get64((u64)p + 8); return rounds && rounds <= 100000000;
}
// unlock: the other way round. "p" is the file, n bytes; the secret goes into "to", with a 0 behind it. The answer: how long it
// is.
// 0 = the password is wrong, or it isn't such a file.
u64 unlock(u8 *to, u8 *p, u64 n, u8 *word)
{
    if (!lock_whole(p, n)) return 0;
    u64 rounds = get64((u64)p + 8); u8 with[32]; u8 is[16]; lock_key(with, word, p + LOCK_SALT, rounds); n = n - LOCK_TEXT;
    seal(is, with, p + LOCK_SALT, lock_mark(), p + LOCK_TEXT, n); u64 other = 0;
    for (u64 i = 0; i < 16; i++) other = other | (is[i] ^ p[LOCK_SEAL + i]);
    if (!other) { copy(to, p + LOCK_TEXT, n); scramble(to, n, with, p + LOCK_SALT); to[n] = 0; }
    fill(with, 0, 32); seal_wipe(); if (other) return 0;
    return n;
}
