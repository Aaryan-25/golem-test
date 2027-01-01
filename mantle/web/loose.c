// mantle/web/loose.c: the door to the internet: loose messages (UDP), and "who am I?" (DHCP)
// (It belongs to mantle/web/log.c, which says what all of it is about.)

// ---- Loose messages (UDP)
// The clock's exact time, games, calls. The door remembers who talked to whom, 16 pairs at most, so that answers find their way
// back. After a minute without a word it's forgotten.
enum { TALKS = 16 };
u64 u_on[16]; u64 u_port[16]; u64 u_from[16]; u64 u_ip[16]; u64 u_to[16]; u64 u_our[16];
u64 u_last[16]; u64 u_out[16]; u64 u_back[16]; u64 u_many;
// talk_tells: for Eye: what went there and back since the last time. (As door_tells, mantle/web/lines.c)
u64 u_told_out[16]; u64 u_told_back[16]; u64 u_told_at[16];
void talk_tells(u64 i)
{
    u8 *name = log_place(u_ip[i]); u64 gave = u_out[i] - u_told_out[i]; u64 got = u_back[i] - u_told_back[i];
    if (gave) heard_place((u8 *)"gave to", name, u_to[i], gave);
    if (got) heard_place((u8 *)"got from", name, u_to[i], got);
    u_told_out[i] = u_out[i]; u_told_back[i] = u_back[i]; u_told_at[i] = door_ms();
}
// talk_ends: this pair is over: forget it.
void talk_ends(u64 i)
{
    u_on[i] = 0; u_many--; talk_tells(i); log_must();
    log_who(u_ip[i]); log_ip(u_ip[i]); log_add((u8 *)"  loose, port "); log_number(u_to[i]);
    log_add((u8 *)"  sent "); log_number(u_out[i]); log_add((u8 *)"  got "); log_number(u_back[i]);
    log_end();
}
// loose_from_room: a single piece of the room without a connection (UDP): let it out, or say why not.
void loose_from_room(u64 from, u64 port, u64 to, u64 to_port, u8 *p, u64 n)
{
    if (n > 1400) return;
    outer_ready(); u8 *no = door_refuses(to);
    if (!no && !outer_on) no = (u8 *)"we aren't online";
    if (!no && !to_port) no = (u8 *)"there's no port 0";
    u64 i = 0;
    while (i < TALKS && !(u_on[i] && u_port[i] == port && u_ip[i] == to && u_to[i] == to_port && u_from[i] == from)) i++;
    if (i == TALKS && !no) no = door_too_much();
    if (i == TALKS && !no) {
        i = 0; while (i < TALKS && u_on[i]) i++;
        // (the last digit is i: so no two are the same)
        if (i == TALKS) no = (u8 *)"16 loose talks are open already"; else {
            u_on[i] = 1; u_many++; u_port[i] = port; u_from[i] = from; u_ip[i] = to;
            u_to[i] = to_port; u_our[i] = 60000 + (door_random() % 300) * 16 + i; u_out[i] = 0;
            u_back[i] = 0; u_told_out[i] = 0; u_told_back[i] = 0; u_told_at[i] = door_ms();
            heard_place((u8 *)"called", log_place(to), to_port, 0);
        }
    }
    if (no) { log_refused(to, to_port, (u8 *)"loose, port ", no); return; }
    u_last[i] = door_ms(); u_out[i] = u_out[i] + n; copy(door_f + 42, p, n); udp_sends(1, our_ip_, u_our[i], to, to_port, n);
}

// ---- "Who am I?" (DHCP)
// The room shouts: is there an address for me? The door says: you're 10.0.2.20, I'm the way out, and I know names. And when the
// room says "I'll take it": agreed.
// address_asked: answer that shout.
void address_asked(u8 *d, u64 n)
{
    if (n < 244 || d[0] != 1 || d[1] != 1 || d[2] != 6 || net_four(d + 236) != 0x63825363) return;
    u64 kind = 0; u64 want = net_four(d + 12); u64 k = 240;
    while (k + 1 < n && d[k] != 255) {
        if (!d[k]) {
            k++; continue;
        }
        u64 m = d[k + 1];
        if (k + 2 + m > n) break;
        if (d[k] == 53 && m) kind = d[k + 2];
        if (d[k] == 50 && m == 4) want = net_four(d + k + 2);
        k = k + 2 + m;
    }
    if (kind != 1 && kind != 3 && kind != 8) return;
    // 2 = an offer, 5 = agreed, 6 = no, not that one
    u64 say_ = 5; if (kind == 1) say_ = 2; if (kind == 3 && want && want != HOME_ROOM) say_ = 6;
    u8 a[300]; fill(a, 0, 300); a[0] = 2; a[1] = 1; a[2] = 6; copy(a + 4, d + 4, 4);
    copy(a + 10, d + 10, 2); copy(a + 12, d + 12, 4); copy(a + 28, d + 28, 16);
    net_four_put(a + 236, 0x63825363);
    if (say_ != 6) {
        if (kind != 8) net_four_put(a + 16, HOME_ROOM);
        net_four_put(a + 20, HOME_DOOR);
    }
    u8 *o = a + 240; o[0] = 53; o[1] = 1; o[2] = (u8)say_; o[3] = 54; o[4] = 4; net_four_put(o + 5, HOME_DOOR); o = o + 9;
    if (say_ != 6) {
        // which addresses are near: 10.0.2.*; the way out; who knows names
        o[0] = 1; o[1] = 4; net_four_put(o + 2, 0xffffff00); o[6] = 3; o[7] = 4;
        net_four_put(o + 8, HOME_DOOR); o[12] = 6; o[13] = 4; net_four_put(o + 14, HOME_DOOR);
        o = o + 18;
        if (kind != 8) { o[0] = 51; o[1] = 4; net_four_put(o + 2, 86400); o = o + 6; }      // for a day
    }
    o[0] = 255; copy(door_f + 42, a, 300); udp_sends(0, HOME_DOOR, 67, 0xffffffff, 68, 300);
}
