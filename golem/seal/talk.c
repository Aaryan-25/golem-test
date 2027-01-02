// golem/seal/talk.c: the first talk of a sealed connection, and then reading and writing
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// tls_talk: the whole start of a connection, as described at the top: hello, their hello, keys, their certificates, their proof,
// both say "done". 1 = sealed, and the other side is who we asked for.
u64 tls_talk(u8 *name)
{
    u8 mine[32]; u8 half[32]; u8 nine[32]; u8 shared[32]; u8 zero[32]; u8 empty[32]; u8 print[32]; u8 t[32]; u8 early[32];
    u8 hand[32]; u8 master[32]; u8 out_hand[32]; u8 in_hand[32];
    if (!random_start()) { trouble = (u8 *)"not enough memory"; return 0; }
    if (!strong) { trouble = (u8 *)"this PC has no source of random numbers, so a key would be guessable"; return 0; }
    fill(zero, 0, 32); sha256(empty, 0, 0); fill(nine, 0, 32); nine[0] = 9;
    secret_bytes(mine); x25519(half, mine, nine);

    // "Hello": what we can do, and our half-key.
    u8 *h = talk; h[0] = 1; h[1] = 0; u8 *b = h + 4; put_big16(b, 0x0303); secret_bytes(b + 2); b[34] = 32; secret_bytes(b + 35);
    b = b + 67;
    // ChaCha20 + Poly1305 + SHA-256, nothing else
    put_big16(b, 2); put_big16(b + 2, 0x1303); b[4] = 1; b[5] = 0; u8 *all = b + 6; b = b + 8;
    u64 n = length(name);
    // who we want
    put_big16(b, 0); put_big16(b + 2, n + 5); put_big16(b + 4, n + 3); b[6] = 0; put_big16(b + 7, n); copy(b + 9, name, n);
    b = b + 9 + n;
    // X25519
    put_big16(b, 10); put_big16(b + 2, 4); put_big16(b + 4, 2); put_big16(b + 6, 29); b = b + 8;
    // ECDSA signatures
    put_big16(b, 13); put_big16(b + 2, 6); put_big16(b + 4, 4); put_big16(b + 6, 0x0403); put_big16(b + 8, 0x0503); b = b + 10;
    // TLS 1.3 only
    put_big16(b, 43); put_big16(b + 2, 3); b[4] = 2; put_big16(b + 5, 0x0304); b = b + 7;
    put_big16(b, 51); put_big16(b + 2, 38); put_big16(b + 4, 36); put_big16(b + 6, 29); put_big16(b + 8, 32);
    copy(b + 10, half, 32); b = b + 42;
    put_big16(all, b - all - 2); put_big16(h + 2, b - h - 4); talk_size = b - h;
    sealed = 0; waiting_size = 0; count_in = 0; count_out = 0;
    if (!tls_send(22, talk, talk_size)) { trouble = (u8 *)"the connection stopped"; return 0; }

    // Their "hello", with their half-key.
    if (!tls_message()) return 0;
    trouble = (u8 *)"it didn't follow the rules";
    if (message_kind != 2 || message_size < 72 || message[34] != 32 || !same_bytes(message + 35, talk + 39, 32)
        || big16(message + 67) != 0x1303) return 0;
    u8 *p = message + 72; u8 *end = message + message_size; u64 have = 0; u64 version = 0;
    while (p + 4 <= end) {
        u64 kind = big16(p); u64 size = big16(p + 2); p = p + 4; if (size > (u64)(end - p)) return 0;
        if (kind == 51 && size == 36 && big16(p) == 29 && big16(p + 2) == 32) { x25519(shared, mine, p + 4); have = 1; }
        if (kind == 43 && size == 2 && big16(p) == 0x0304) version = 1;
        p = p + size;
    }
    if (!have || !version || waiting_size) return 0;
    u64 any = 0; for (u64 i = 0; i < 32; i++) any = any | shared[i];
    if (!any) return 0;
    fill(mine, 0, 32);

    // From the shared key: one key for each direction. The fingerprint of the talk so far is mixed in.
    hmac(early, zero, zero, 32); label(t, 32, early, (u8 *)"derived", empty, 32); hmac(hand, t, shared, 32); fill(shared, 0, 32);
    sha256(print, talk, talk_size);
    label(out_hand, 32, hand, (u8 *)"c hs traffic", print, 32); label(in_hand, 32, hand, (u8 *)"s hs traffic", print, 32);
    keys_from(out_hand, key_out, once_out); keys_from(in_hand, key_in, once_in); sealed = 1;
    label(t, 32, hand, (u8 *)"derived", empty, 32); hmac(master, t, zero, 32);

    // Their settings (nothing we need), their certificates, their signature under the talk, and "done".
    // A message with settings. There's nothing in it that we need, but it has to come here.
    if (!tls_message()) return 0;
    trouble = (u8 *)"it didn't follow the rules"; if (message_kind != 8) return 0;
    // Then the certificates, a whole row: its own, and the ones that vouch for it.
    if (!tls_message()) return 0;
    trouble = (u8 *)"it didn't follow the rules"; if (message_kind != 11 || message_size < 4 || message[0]) return 0;
    u64 list_size = (u64)message[1] << 16 | big16(message + 2); if (list_size + 4 != message_size) return 0;
    // Is it the same row as last time, for the same name, on the same day? Then it was checked already.
    u8 row[32]; sha256(row, message, message_size); u64 whose = 0;
    for (u64 i = 0; name[i]; i++) whose = whose * 257 + name[i];
    u64 day = today();
    if (!day || day != chain_day || whose != chain_name || !same_bytes(row, chain_seen, 32)) {
        chain_day = 0; u8 *wrong = chain_real(message + 4, message + message_size, name);
        if (wrong) {
            trouble = wrong;
            return 0;
        }
        copy(chain_seen, row, 32); chain_name = whose; chain_day = day;
    }
    // All that checking takes a moment: did you press a key meanwhile?
    if (way_out()) { trouble = (u8 *)"you pressed a key"; return 0; }
    // What the server had to sign: 64 spaces, a fixed sentence, a 0, and the fingerprint of all that was said so far. Only the
    // owner of the certificate's key can do that, so nobody can use somebody else's certificate.
    u8 signed_[130]; fill(signed_, 32, 64); copy(signed_ + 64, (u8 *)"TLS 1.3, server CertificateVerify", 34);
    sha256(signed_ + 98, talk, talk_size);
    if (!tls_message()) return 0;
    trouble = (u8 *)"it couldn't prove that the certificate is its own";
    if (message_kind != 15 || message_size < 8 || big16(message + 2) + 4 != message_size) return 0;
    u8 proof[48]; u64 r[12]; u64 s[12]; u64 bits = 0;
    // Two kinds of keys are known. Which one has to be used, the certificate says.
    if (big16(message) == 0x0403 && server_curve == 256) { bits = 256; sha256(proof, signed_, 130); }
    if (big16(message) == 0x0503 && server_curve == 384) { bits = 384; sha384(proof, signed_, 130); }
    if (!bits || !signature_numbers(message + 4, message + message_size, r, s)
        || !signature_real(bits, server_key, proof, bits / 8, r, s)) return 0;
    // The last word: a seal over everything that was said. If somebody had changed one letter on the way, it wouldn't fit.
    u8 check[32]; label(t, 32, in_hand, (u8 *)"finished", 0, 0); sha256(print, talk, talk_size); hmac(check, t, print, 32);
    if (!tls_message()) return 0;
    trouble = (u8 *)"its last word was wrong";
    if (message_kind != 20 || message_size != 32 || !same_bytes(message, check, 32) || waiting_size) return 0;

    // Our "done", then the keys for the real talk.
    u8 last[36]; sha256(print, talk, talk_size); label(t, 32, out_hand, (u8 *)"finished", 0, 0); last[0] = 20; last[1] = 0;
    put_big16(last + 2, 32); hmac(last + 4, t, print, 32);
    if (!tls_send(22, last, 36)) { trouble = (u8 *)"the connection stopped"; return 0; }
    label(t, 32, master, (u8 *)"c ap traffic", print, 32); keys_from(t, key_out, once_out); count_out = 0;
    label(secret_in, 32, master, (u8 *)"s ap traffic", print, 32); keys_from(secret_in, key_in, once_in); count_in = 0;
    trouble = 0; return 1;
}

// line_wipe: the connection is over: nothing of it may stay from which a question could be read again. Each question to GitHub
// has your token in it. So the last piece that went out goes, and the keys of both directions, and what they were made from.
void line_wipe()
{
    fill(going, wipe_with, 16900); fill(key_out, wipe_with, 32); fill(key_in, wipe_with, 32); fill(once_out, wipe_with, 12);
    fill(once_in, wipe_with, 12); fill(secret_in, wipe_with, 32); sealed = 0; seal_wipe();
}
// tls_open: a sealed connection to a name. 0 = it didn't work, and "trouble" says why.
u64 tls_open(u8 *name)
{
    if (!talk) { talk = take(TALK_ROOM + 1000); waiting = take(TALK_ROOM + 1000); }
    if (!talk || !waiting) { trouble = (u8 *)"not enough memory"; return 0; }
    u64 ip = find(name); if (!ip) { trouble = (u8 *)"its name wasn't found"; return 0; }
    if (!connect(ip, 443)) { trouble = (u8 *)"no connection"; return 0; }
    if (tls_talk(name)) return 1;
    tcp_close(); line_wipe(); return 0;
}

// tls_write: send as much as you like, cut into pieces.
u64 tls_write(u8 *p, u64 n)
{
    while (n > 0) {
        u64 part = n; if (part > 16000) part = 16000; if (!tls_send(23, p, part)) return 0; p = p + part; n = n - part;
    }
    return 1;
}
// tls_read: the next piece of real data is in "piece". 0 = the end ("trouble" is "finished" if it ended properly).
u64 tls_read()
{
    while (tls_piece()) {
        if (piece_kind == 23) return 1;
        // Between the data: tickets for next time (we don't use them), or a change of keys.
        if (piece_kind == 22 && piece_size == 5 && piece[0] == 24) {
            u8 t[32]; label(t, 32, secret_in, (u8 *)"traffic upd", 0, 0); copy(secret_in, t, 32);
            keys_from(secret_in, key_in, once_in); count_in = 0;
        } else if (piece_kind != 22) { trouble = (u8 *)"it didn't follow the rules"; return 0; }
    }
    return 0;
}

// tls_close: say goodbye properly, so the other side knows that nothing was cut off. Then the keys go.
void tls_close() { u8 bye[2]; bye[0] = 1; bye[1] = 0; if (tcp_open) tls_send(21, bye, 2); tcp_close(); line_wipe(); }
