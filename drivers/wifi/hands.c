// drivers/wifi/hands.c: the handshake: proving that we know the password
// (It belongs to drivers/wifi/air.c, which says what all of it is about.)

// ---- The handshake

// our_locks: "I'd like: for everybody what you use, for us AES, and a password".
u64 our_locks(u8 *t)
{
    copy(t, (u8 *)"\x30\x14\x01\x00\x00\x0f\xac\x04\x01\x00\x00\x0f\xac\x04\x01\x00\x00\x0f\xac\x02\x00\x00", 22);
    copy(t + 4, air_locks + 4, 4); return 22;
}

// hand_say: one of our messages of the handshake. "what" = its flags, "more" = the rest behind it. The seal goes over all of it.
void hand_say(u64 what, u64 with_number, u8 *more, u64 more_size)
{
    u8 e[300]; fill(e, 0, 300); copy(e, air_it, 6); copy(e + 6, wf_address, 6); put_big16(e + 12, 0x888e); u8 *m = e + 14;
    u8 *k = m + 4;
    m[0] = 1; m[1] = 3; put_big16(m + 2, 95 + more_size); k[0] = 2; put_big16(k + 1, what); put_big32(k + 5, hand_count >> 32);
    put_big32(k + 9, hand_count);
    if (with_number) copy(k + 13, hand_ours, 32);
    put_big16(k + 93, more_size); copy(k + 95, more, more_size);
    u8 s[20]; hmac1_key(key_seal, 16); hmac1(s, m, 99 + more_size); copy(k + 77, s, 16); air_send(e, 113 + more_size);
}
// hand_keys: both random numbers and both addresses -> 48 bytes of keys: 16 for seals, 16 for unpacking, 16 for packets.
void hand_keys(u8 *to)
{
    // (the smaller one always comes first)
    u8 b[100]; copy(b, (u8 *)"Pairwise key expansion", 23); u8 *a1 = air_it; u8 *a2 = wf_address; u8 *r1 = hand_its;
    u8 *r2 = hand_ours;
    for (u64 i = 0; i < 6; i++) if (a1[i] != a2[i]) { if (a1[i] > a2[i]) { a1 = wf_address; a2 = air_it; } break; }
    for (u64 i = 0; i < 32; i++) if (r1[i] != r2[i]) { if (r1[i] > r2[i]) { r1 = hand_ours; r2 = hand_its; } break; }
    copy(b + 23, a1, 6); copy(b + 29, a2, 6); copy(b + 35, r1, 32); copy(b + 67, r2, 32); hmac1_key(air_master, 32);
    u8 all[60]; for (u64 i = 0; i < 3; i++) { b[99] = (u8)i; hmac1(all + i * 20, b, 100); }
    copy(to, all, 48);
}
// hand_gifts: what it packed for us: the key for messages to everybody. 1 = fine. In the third message it also has to say again
// how it's locked, or somebody in between lied to us.
u64 hand_gifts(u8 *p, u64 n, u64 first)
{
    u64 k = 0; u64 group = 0; u64 said = 0;
    while (k + 2 <= n && p[k] != 0 ) {
        u64 m = p[k + 1]; if (k + 2 + m > n) break;
        if (p[k] == 0xdd && m == 0) break;                 // from here on it's only filling
        if (p[k] == 0x30 && m == air_locks[1] && same_bytes(p + k, air_locks, m + 2)) said = 1;
        // (never set back for the same key)
        if (p[k] == 0xdd && m == 22 && same_bytes(p + k + 2, (u8 *)"\x00\x0f\xac\x01", 4)) {
            u64 which = p[k + 6] & 3;
            if (!(air_has >> (1 + which) & 1)
                || !same_bytes(air_keys + (1 + which) * 176, p + k + 8, 16)) packs_in[1 + which] = 0;
            aes_key(air_keys + (1 + which) * 176, p + k + 8); air_has = air_has | 2 << which; group = 1; }
        k = k + 2 + m;
    }
    if (first && !said) {
        wf_why = (u8 *)"it says something else about its locks than before, so somebody may be in between"; return 0;
    }
    // (an old network that uses another lock for messages to everybody: those we can't read)
    return group || air_locks[7] != 4;
}
// hand_heard: the router's side of the handshake. Both prove that they know the password, without ever saying it, and agree on
// keys that are only good for this time.
void hand_heard(u8 *m, u64 n)
{
    u8 *k = m + 4; if (n < 99 || m[1] != 3 || k[0] != 2 || (u64)big16(m + 2) + 4 > n) return;
    u64 what = big16(k + 1); u64 more = big16(k + 93); u64 count = big32(k + 5) << 32 | big32(k + 9); n = big16(m + 2) + 4;
    if (more + 99 > n || !(what & 0x80)) return;
    if ((what & 7) != 2) { wf_why = (u8 *)"it uses a kind of seal that Golem doesn't know"; hand_step = 9; return; }
    if (!(what & 0x100)) {                                 // the first message: its random number. (It may come twice)
        if (!(what & 8) || air_has & 1) return;
        u8 keys_[48]; copy(hand_its, k + 13, 32); hand_count = count; hand_keys(keys_); copy(key_seal, keys_, 16);
        copy(key_pack, keys_ + 16, 16); aes_key(air_keys, keys_ + 32); fill(keys_, 0, 48);
        u8 l[24]; our_locks(l); hand_say(0x010a, 1, l, 22); hand_step = 1; return;
    }
    if (hand_step < 1 || (count <= hand_count && hand_step > 1)) return;
    // not from somebody who knows the password
    u8 seal_[16]; u8 s[20]; copy(seal_, k + 77, 16); fill(k + 77, 0, 16); hmac1_key(key_seal, 16); hmac1(s, m, n);
    if (!same_bytes(s, seal_, 16)) return;
    hand_count = count; u8 gifts[600]; fill(gifts, 0, 600);
    if (what & 0x1000 && more >= 24 && more <= 560 && more % 8 == 0) {
        if (!unwrap(gifts, k + 95, more, key_pack)) return; more = more - 8;
    }
    else if (more > 560) return;
    else copy(gifts, k + 95, more);
    if (what & 8) {                                        // the third message
        if (!hand_gifts(gifts, more, 1)) { hand_step = 9; return; }
        // (a second third message must not set the numbers back: that was the hole "KRACK")
        hand_say(0x030a, 0, 0, 0); if (!(air_has & 1)) { packs_out = 0; packs_in[0] = 0; air_has = air_has | 1; }
        hand_step = 3;
    // from time to time: a new key for messages to everybody
    } else if (hand_step == 3) { if (hand_gifts(gifts, more, 0)) hand_say(0x0302, 0, 0, 0); }
}
