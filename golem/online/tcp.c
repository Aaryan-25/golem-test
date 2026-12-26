// golem/online/tcp.c: TCP: one connection, in which nothing gets lost
// (It belongs to golem/online/way.c, which says what all of it is about.)

// ---- TCP: one connection at a time -----------------------------------------------------------------------------------------
u64 tcp_ip, tcp_port, tcp_our_port;
u64 sent, heard;             // how far we are: the number of our next byte, and of the next one we expect
u64 tcp_open;                // 1 = open, 0 = closed
u8 got[65536]; u64 got_size; // what arrived and wasn't read yet

enum { FIN = 1, SYN = 2, RST = 4, PSH = 8, ACK = 16 };     // end, begin, "go away", "now", "I have everything up to here"
// tcp_send: one TCP packet. Each one says: from which door to which, the number of our first byte in it, the number of the byte
// we expect next (so "I have everything before that"), what it is for (flags), and how much room we still have.
void tcp_send(u64 flags, u8 *what, u64 size)
{
    u8 *t = out + 78; u64 head = 20; fill(t, 0, 24);
    put_big16(t, tcp_our_port); put_big16(t + 2, tcp_port); put_big32(t + 4, sent); put_big32(t + 8, heard);
    if (flags & SYN) { t[20] = 2; t[21] = 4; put_big16(t + 22, 1360); head = 24; }        // "send me at most 1360 bytes at once"
    t[12] = (u8)(head * 4); t[13] = (u8)flags; u64 room = 65536 - got_size; if (room > 32000) room = 32000;
    put_big16(t + 14, room);
    copy(t + head, what, size);
    // TCP's check sum also covers the two addresses.
    u64 s = (our_ip >> 16) + (our_ip & 0xffff) + (tcp_ip >> 16) + (tcp_ip & 0xffff) + 6 + head + size;
    put_big16(t + 16, sum_end(sum(t, head + size, s)));
    send_ip(6, our_ip, tcp_ip, head + size);
}

// tcp_listen: handle one packet, if there is one. Returns its flags. "reached" is how much of ours the other side has.
u64 reached;
// This is where the order is kept: every byte on a connection has a number. Only a packet that starts exactly at the number we
// expect ("heard") is taken. For anything else we just say again what we expect.
u64 tcp_listen()
{
    if (!next_ip(6) || body_size < 20 || body_from != tcp_ip || big16(body) != tcp_port
        || big16(body + 2) != tcp_our_port) return 0;
    u64 s = (our_ip >> 16) + (our_ip & 0xffff) + (tcp_ip >> 16) + (tcp_ip & 0xffff) + 6 + body_size;
    if (sum_end(sum(body, body_size, s)) != 0) return 0;
    u64 flags = body[13]; u64 number = big32(body + 4); u64 head = (u64)(body[12] >> 4) * 4; if (head > body_size) return 0;
    u64 size = body_size - head;
    if (flags & RST) { tcp_open = 0; return flags; }
    if (flags & ACK) reached = big32(body + 8);
    if (flags & SYN) { if (!tcp_open) heard = (number + 1) & 0xffffffff; return flags; }
    // Only take what comes next in order. Anything else is left out: the other side sends it again.
    if (size && number == heard && got_size + size <= 65536) {
        copy(got + got_size, body + head, size); got_size = got_size + size; heard = (heard + size) & 0xffffffff;
    }
    else if (size) flags = flags & 254;
    if (flags & FIN && ((number + size) & 0xffffffff) == heard) { heard = (heard + 1) & 0xffffffff; tcp_open = 0; }
    if (size || flags & FIN) tcp_send(ACK, 0, 0);
    return flags;
}

// connect: open a connection. Three steps: we say SYN with a number to start from, they say SYN and ACK with theirs, we say ACK.
// If nothing comes for 2 seconds, say it again; after five times, give up.
u64 connect(u64 ip, u64 port)
{
    tcp_ip = ip; tcp_port = port; tcp_our_port = 40000 + some_number() % 20000; sent = some_number() & 0xffffffff; heard = 0;
    got_size = 0; tcp_open = 0;
    u64 first = sent;
    for (u64 tries = 0; tries < 5; tries++) {
        tcp_send(SYN, 0, 0); alarm_set(2000);
        while (!waited()) {
            u64 f = tcp_listen(); if (f & RST) return 0;
            if ((f & SYN) && (f & ACK) && reached == ((first + 1) & 0xffffffff)) {
                sent = reached; tcp_open = 1; tcp_send(ACK, 0, 0);
                if (ip == last_ip) ear((u8 *)"connected to", last_name, 0); else ear((u8 *)"connected to", (u8 *)"a number", 0);
                return 1;
            }
        }
    }
    return 0;
}
// tcp_write: send so many bytes, piece by piece; each one is sent again until it's confirmed.
u64 tcp_write(u8 *what, u64 size)
{
    while (size > 0) {
        u64 part = size; if (part > 1360) part = 1360;
        u64 next = (sent + part) & 0xffffffff; u64 went = 0;
        for (u64 tries = 0; tries < 6 && !went; tries++) {
            tcp_send(ACK | PSH, what, part); alarm_set(1500);
            while (!went && !waited()) { u64 f = tcp_listen(); if (f & RST) return 0; if (reached == next) went = 1; }
        }
        if (!went) return 0;
        sent = next; what = what + part; size = size - part;
    }
    return 1;
}
// tcp_read: fetch some bytes, as many as there are, up to size. 0 = it ended.
u64 tcp_read(u8 *to, u64 size)
{
    alarm_set(15000);
    while (!got_size && tcp_open && !waited()) tcp_listen();
    if (size > got_size) size = got_size;
    copy(to, got, size); got_size = got_size - size; copy(got, got + size, got_size);
    return size;
}

// tcp_close: say goodbye, if the other side has not done it already.
void tcp_close() { if (tcp_open) tcp_send(FIN | ACK, 0, 0); tcp_open = 0; }
