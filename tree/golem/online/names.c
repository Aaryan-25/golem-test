// golem/online/names.c: an address for ourselves (DHCP), and the addresses of others (DNS)
// (It belongs to golem/online/way.c, which says what all of it is about.)

// ---- UDP: the address (DHCP) and names (DNS) ---------------------------------------------------------------------------------
// send_udp: put the small UDP header in front (from which door, to which door, how long), and send it. Doors are called ports.
void send_udp(u64 from_port, u64 to, u64 to_port, u64 size)          // the content is in out + 86
{
    u8 *u = out + 78; put_big16(u, from_port); put_big16(u + 2, to_port); put_big16(u + 4, size + 8); put_big16(u + 6, 0);
    send_ip(17, our_ip, to, size + 8);
}

// One step of asking for an address. 1 = "is there one for me?", 3 = "I'll take that one".
u64 offered, giver;
// It shouts to everybody ("255.255.255.255"), because we have no address yet. The answer has a list of settings behind each
// other, each with its number and its size in front: 53 = what kind of answer, 3 = the way out, 6 = who knows names, 54 = who
// gave it. If nothing comes within 2 seconds, it asks again, four times.
// dhcp_step: one question to whoever gives out addresses, and its answer. 1 = the answer came.
u64 dhcp_step(u64 step)
{
    for (u64 tries = 0; tries < 4; tries++) {
        // The question: "I'm new here. Who gives me an address?" (step 1), and "I'd like the one that you offered" (step 3).
        u8 *d = out + 86; fill(d, 0, 300); d[0] = 1; d[1] = 1; d[2] = 6; put_big32(d + 4, 0x601e6000 + step);
        put_big16(d + 10, 0x8000);
        copy(d + 28, our_card, 6); put_big32(d + 236, 0x63825363); u8 *o = d + 240;
        o[0] = 53; o[1] = 1; o[2] = (u8)step; o = o + 3;
        if (step == 3) {
            o[0] = 50; o[1] = 4; put_big32(o + 2, offered); o[6] = 54; o[7] = 4; put_big32(o + 8, giver); o = o + 12;
        }
        // What else we want to know: how big the network is, who leads out of it, and who knows the names.
        o[0] = 55; o[1] = 3; o[2] = 1; o[3] = 3; o[4] = 6; o[5] = 255;
        // Everybody in the network hears it. Then wait two seconds for an answer.
        send_udp(68, 0xffffffff, 67, 300);
        alarm_set(2000);
        while (!waited()) {
            if (!next_ip(17) || body_size < 252 || big16(body + 2) != 68) continue;
            u8 *a = body + 8; u64 end = body_size - 8; if (a[0] != 2 || big32(a + 4) != 0x601e6000 + step) continue;
            u64 kind = 0; u64 i = 240;
            // The answer is a list: what, how long, and then the value.
            while (i + 1 < end && a[i] != 255) {
                if (a[i] == 0) { i++; continue; }
                u64 n = a[i + 1]; if (i + 2 + n > end) break;
                if (a[i] == 53) kind = a[i + 2];
                if (n >= 4) {
                    u64 v = big32(a + i + 2); if (a[i] == 3) gateway = v; if (a[i] == 6) name_server = v;
                    if (a[i] == 54) giver = v;
                }
                i = i + 2 + n;
            }
            if (kind == step * 2 - 1 + (step == 1)) { offered = big32(a + 16); return 1; }       // 2 = an offer, 5 = agreed
        }
    }
    return 0;
}

u64 random_state;                                          // good enough for port numbers; NOT for encryption
// some_number: a number that looks random, made from the clock and the one before it.
u64 some_number()
{
    u8 t[16]; ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0);
    random_state = (random_state ^ get64((u64)t) ^ get64((u64)t + 8)) * 6364136223846793005 + 1442695040888963407;
    return random_state >> 33;
}

// find: a name (example.com) to an address. 0 = not found.
// The question has the name cut at its dots, each piece with its length in front: 7 example 3 com 0. In the answer, a length
// of 192 or more means "this name was written further up", so those are skipped in one step. Kind 1 = an address of 4 bytes.
// the last name that was looked up, so the ears can say it instead of the number
u8 last_name[64]; u64 last_ip;
u64 find(u8 *name)
{
    for (u64 tries = 0; tries < 4; tries++) {
        u8 *d = out + 86; u64 id = some_number() & 0xffff; u64 port = 50000 + some_number() % 10000; u64 n = 12; u64 i = 0;
        if (length(name) > 200) return 0;
        fill(d, 0, 12); put_big16(d, id); d[2] = 1; d[5] = 1;
        while (name[i]) {
            u64 j = i; while (name[j] && name[j] != '.') j++; d[n] = (u8)(j - i); copy(d + n + 1, name + i, j - i);
            n = n + 1 + j - i; i = j; if (name[i]) i++;
        }
        d[n] = 0; put_big16(d + n + 1, 1); put_big16(d + n + 3, 1); n = n + 5;
        send_udp(port, name_server, 53, n); alarm_set(2000);
        while (!waited()) {
            if (!next_ip(17) || body_size < 20 || big16(body + 2) != port || body_from != name_server) continue;
            u8 *a = body + 8; u64 end = body_size - 8; if (big16(a) != id) continue;
            u64 answers = big16(a + 6); i = n;             // the answers come after a copy of our question
            while (answers > 0 && i + 12 <= end) {
                while (i < end && a[i] && a[i] < 192) i = i + a[i] + 1;       // its name: skipped
                if (i < end && a[i] >= 192) i = i + 2; else i++;
                if (i + 10 > end) break;
                u64 kind = big16(a + i); u64 size = big16(a + i + 8); i = i + 10;
                if (kind == 1 && size == 4 && i + 4 <= end) {
                    last_ip = big32(a + i); ear_text(last_name, name, 63); ear((u8 *)"looked up", name, 0); return last_ip;
                }
                i = i + size; answers--;
            }
            return 0;
        }
    }
    return 0;
}
