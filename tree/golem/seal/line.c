// golem/seal/line.c: TLS 1.3: the sealed connection: its keys, and its pieces
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// ---- TLS 1.3: the sealed connection
u8 *talk; u64 talk_size;                                   // everything both sides said at the start (it gets fingerprinted)
enum { TALK_ROOM = 65536 };
u8 key_out[32], key_in[32], once_out[12], once_in[12];     // the keys of the two directions
u64 count_out, count_in;                                   // each sealed piece has a number, so none can be swapped or repeated
u8 secret_in[32];
u8 piece[16900]; u64 piece_size, piece_kind;               // the piece that just came in, unsealed
u64 sealed;                                                // are we sealed already?
u8 *trouble;                                               // what went wrong, in words

// label: make one key out of another, for one purpose (HKDF-Expand-Label in the standard).
void label(u8 *to, u64 size, u8 *from, u8 *purpose, u8 *more, u64 more_size)
{
    u8 b[200]; u8 t[32]; u64 n = length(purpose); put_big16(b, size); b[2] = (u8)(n + 6); copy(b + 3, (u8 *)"tls13 ", 6);
    copy(b + 9, purpose, n);
    b[9 + n] = (u8)more_size; copy(b + 10 + n, more, more_size); b[10 + n + more_size] = 1; hmac(t, from, b, 11 + n + more_size);
    copy(to, t, size);
}

// keys_from: the two things a direction needs, made from its secret: the key, and the number for "used once".
// once_for: that number is different for every piece: the piece's own number is mixed into it.
void keys_from(u8 *secret, u8 *k, u8 *once)
{
    label(k, 32, secret, (u8 *)"key", 0, 0); label(once, 12, secret, (u8 *)"iv", 0, 0);
}
// once_for: the number that must never be used twice with one key: the connection's own start, mixed with how many pieces went
// before.
void once_for(u8 *to, u8 *once, u64 count)
{
    copy(to, once, 12); for (u64 i = 0; i < 8; i++) to[11 - i] = to[11 - i] ^ (u8)(count >> (i * 8));
}

// tcp_exactly: wait until exactly n bytes have come.
u64 tcp_exactly(u8 *to, u64 n) { while (n > 0) { u64 k = tcp_read(to, n); if (!k) return 0; to = to + k; n = n - k; } return 1; }
u8 going[16900];
// tls_send: send one piece. Before the keys are there: a small header and the text. After: the text with its real kind behind it,
// scrambled, and the seal at the end. From outside every sealed piece looks the same (kind 23).
u64 tls_send(u64 kind, u8 *p, u64 n)                       // at most 16000 bytes
{
    u8 *b = going; b[1] = 3; b[2] = 3;
    if (!sealed) { b[0] = (u8)kind; b[2] = 1; put_big16(b + 3, n); copy(b + 5, p, n); return tcp_write(b, n + 5); }
    u8 once[12]; once_for(once, once_out, count_out); count_out++;
    b[0] = 23; put_big16(b + 3, n + 17); copy(b + 5, p, n); b[5 + n] = (u8)kind;
    scramble(b + 5, n + 1, key_out, once); seal(b + 6 + n, key_out, once, b, b + 5, n + 1);
    return tcp_write(b, n + 22);
}

// tls_piece: the next piece from the other side. 1 = it's in "piece". The seal is checked before anything is looked at.
u64 tls_piece()
{
    while (1) {
        u8 head[5]; if (!tcp_exactly(head, 5)) { trouble = (u8 *)"the connection stopped"; return 0; }
        piece_kind = head[0]; piece_size = big16(head + 3);
        if (piece_size > 16640 || !tcp_exactly(piece, piece_size)) { trouble = (u8 *)"the connection stopped"; return 0; }
        if (piece_kind == 20 && piece_size == 1) continue;                // a leftover from older versions: means nothing
        if (sealed) {
            if (piece_kind != 23 || piece_size < 17) { trouble = (u8 *)"something unsealed came in"; return 0; }
            u8 once[12]; u8 s[16]; once_for(once, once_in, count_in); count_in++; piece_size = piece_size - 16;
            seal(s, key_in, once, head, piece, piece_size); u64 off = 0;
            for (u64 i = 0; i < 16; i++) off = off | (s[i] ^ piece[piece_size + i]);
            if (off) { trouble = (u8 *)"a seal was broken"; return 0; }
            scramble(piece, piece_size, key_in, once);
            while (piece_size > 0 && !piece[piece_size - 1]) piece_size--;       // zeros behind it are only filling
            if (!piece_size) { trouble = (u8 *)"an empty piece"; return 0; }
            piece_size--; piece_kind = piece[piece_size];
        }
        if (piece_kind == 21) {
            if (piece_size == 2 && piece[1] == 0) trouble = (u8 *)"finished"; else trouble = (u8 *)"the other side refused";
            return 0;
        }
        return 1;
    }
}

// tls_message: the next whole message of the start talk (a piece can hold several, or half a one). It's added to "talk".
u64 talk_seen;                                             // how much of what came in was handled
u8 *message; u64 message_kind, message_size;
u8 *waiting; u64 waiting_size;                             // came in, not handled yet
// Each message has its kind and its size in front, so we know when it is whole.
u64 tls_message()
{
    while (waiting_size < 4 || waiting_size < 4 + ((u64)waiting[1] << 16 | big16(waiting + 2))) {
        if (!tls_piece()) return 0;
        if (piece_kind != 22 || waiting_size + piece_size > TALK_ROOM) { trouble = (u8 *)"it didn't follow the rules"; return 0; }
        copy(waiting + waiting_size, piece, piece_size); waiting_size = waiting_size + piece_size;
    }
    message_kind = waiting[0]; message_size = (u64)waiting[1] << 16 | big16(waiting + 2); u64 all = message_size + 4;
    if (talk_size + all > TALK_ROOM) { trouble = (u8 *)"it talks too much"; return 0; }
    message = talk + talk_size + 4; copy(talk + talk_size, waiting, all); talk_size = talk_size + all;
    waiting_size = waiting_size - all; copy(waiting, waiting + all, waiting_size);
    return 1;
}
