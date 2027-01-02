// mantle/web/outer.c: the door to the internet: the outer side, and packets on both
// (It belongs to mantle/web/log.c, which says what all of it is about.)

// ---- The outer side: Golem carries
enum { CARRY = 0x43415252 };                               // the same number is in golem/open/program.c
u64 door_golem;                                            // where Golem can be called (0 = an older Golem, which can't carry)
u64 outer_on, outer_asked;                                 // are we online; and when did we ask last
// who we are out there, the box that leads to the internet, and who knows names
u64 our_ip_, way_ip, names_ip; u8 our_card_[6]; u8 way_card[6];
// what we say to Golem, and what it answers: 0 which word   8 a place   16 a size   24 the three addresses   48 the two card
// numbers
u8 carry_note[64];
// carry_asks: the same from the small room, through the hatch in the second wall. The packet goes along in the box. Golem's side
// looks at it again (mantle/web/again.c).
u64 carry_asks(u64 what)
{
    u64 n = (u64)carry_note; u8 *p = (u8 *)get64(n + 8); u64 size = get64(n + 16);
    if (what == 1 || what == 6) { u64 r = hatch(ASK_ONLINE, what, 0, 0); copy(carry_note + 24, box_bytes(), 36); return r; }
    if (what == 2) { if (size > 1514) return 1; copy(box_bytes(), p, size); return hatch(ASK_SEND, size, 0, 0); }
    if (what != 3) return 0;
    u64 came = hatch(ASK_NEXT, 0, 0, 0); if (!came || came > size) return 0;
    copy(p, box_bytes(), came); put64(n + 16, came); return 1;
}
// carry_do: ask Golem for one of these things, through the note that both know.
u64 carry_do(u64 what)
{
    if (small_side) return carry_asks(what);
    if (!door_golem) return 0;
    put64((u64)carry_note, what); firmware_function go = (firmware_function)door_golem;
    return go(CARRY, (u64)carry_note, 0, 0, 0, 0, 0, 0, 0, 0);
}
// outer_ready: are we online? First Golem only looks (6): that costs nothing. If it isn't, it tries (1); that can take many
// seconds, and the room stands still meanwhile. So it doesn't try often: the next time after two minutes, then after four, eight,
// and then every sixteen. And the first try is made before a new room begins (net_start in mantle/web/net.c), not in the middle.
u64 outer_looked, outer_wait;                              // when Golem looked last; how long to wait before it tries again
u64 outer_heard;                                           // when something went out or came in last
void names_forgotten();                                    // further down: the answers about names that are kept for a minute
u64 outer_ready()
{
    if (outer_on) return 1; u64 now = door_ms(); if (outer_looked && now - outer_looked < 1000) return 0;
    outer_looked = now | 1;
    if (!carry_do(6)) {
        if (outer_asked && now - outer_asked < outer_wait) return 0;
        if (!small_side) alarm_clock(60);
        if (!carry_do(1)) {
            outer_asked = door_ms() | 1;
            if (!outer_wait) outer_wait = 120000;
            else if (outer_wait < 960000) outer_wait = outer_wait * 2;
            return 0;
        }
    }
    outer_wait = 0; outer_asked = 0; names_forgotten();
    our_ip_ = get64((u64)carry_note + 24); way_ip = get64((u64)carry_note + 32);
    names_ip = get64((u64)carry_note + 40); copy(our_card_, carry_note + 48, 6);
    copy(way_card, carry_note + 54, 6);
    outer_on = our_ip_ != 0; outer_heard = door_ms(); return outer_on;
}
// outer_sends: 0 = "not now": the Wi-Fi chip still has a lot to send. Then whoever wanted it tries again at the next beat, so
// nothing is lost.
u64 outer_sends(u8 *f, u64 n)
{
    if (!outer_on || door_cut) return 1;
    outer_heard = door_ms(); put64((u64)carry_note + 8, (u64)f); put64((u64)carry_note + 16, n);
    u64 r = carry_do(2);
    if (!r) outer_on = 0;
    return r != 2;
}
u8 outer_frame[1700];
// outer_next: the next piece that came in from the real internet. 0 = nothing.
u64 outer_next()
{
    put64((u64)carry_note + 8, (u64)outer_frame); put64((u64)carry_note + 16, 1600);
    if (!outer_on || door_cut || !carry_do(3)) return 0;
    u64 n = get64((u64)carry_note + 16); if (n > 1600) n = 0;
    return n;
}

// door_refuses: why the room may not go to this address. 0 = it may. The names in the list: what these addresses are for, by the
// rules of the internet.
u8 *door_refuses(u64 ip)
{
    u64 a = ip >> 24; u64 b = ip >> 16 & 255;
    if (a == 10 || (a == 172 && b >= 16 && b < 32) || (a == 192 && b == 168)) return (u8 *)"a home network";
    if (a == 127) return (u8 *)"this laptop itself";
    if (a == 169 && b == 254) return (u8 *)"the same cable";
    if (a == 100 && b >= 64 && b < 128) return (u8 *)"the phone company's inner network";
    if (a >= 224) return (u8 *)"everybody, or a group";
    if (!a || (a == 192 && !(ip >> 8 & 0xffff)) || (a == 198 && (b == 18 || b == 19))) return (u8 *)"no place in the world";
    if (outer_on && (ip == our_ip_ || ip == way_ip || ip >> 8 == our_ip_ >> 8
        || ip >> 8 == way_ip >> 8)) return (u8 *)"the laptop's own network";
    return 0;
}

// ---- Packets, on both sides
// The packet being made: 14 bytes Ethernet, 20 IP, then the rest. "side": 0 = to the room, 1 = out into the world.
u8 door_f[1700];
enum { F_IP = 14, F_IN = 34 };
u64 door_ip_count;
// side_sends: send the packet that lies ready to this side.
u64 side_sends(u64 side, u64 n) { if (side) return outer_sends(door_f, n); return net_gives(door_f, n); }
// side_top: the first 14 bytes of a piece: to whom and from whom, on either side of the door.
void side_top(u64 side, u64 kind)
{
    if (side) {
        copy(door_f, way_card, 6); copy(door_f + 6, our_card_, 6);
    } else {
        copy(door_f, door_room, 6); copy(door_f + 6, door_card, 6);
    }
    net_two_put(door_f + 12, kind);
}
// ip_sends: what is in door_f from 34 on (n bytes), as a packet of this kind (1 ping, 6 TCP, 17 UDP). 0 = the room's card is
// full.
u64 ip_sends(u64 side, u64 kind, u64 from, u64 to, u64 n)
{
    u8 *p = door_f + F_IP; side_top(side, 0x0800); if (to == 0xffffffff) fill(door_f, 255, 6);
    fill(p, 0, 20); p[0] = 0x45; net_two_put(p + 2, n + 20); door_ip_count++;
    net_two_put(p + 4, door_ip_count); p[8] = 64; p[9] = (u8)kind; net_four_put(p + 12, from);
    net_four_put(p + 16, to); net_two_put(p + 10, door_sum_end(door_sum(p, 20, 0)));
    return side_sends(side, n + F_IN);
}
// inner_sum: the check sum of TCP and UDP. It covers the addresses too.
u64 inner_sum(u64 kind, u64 from, u64 to, u8 *p, u64 n)
{
    return door_sum_end(door_sum(p, n, (from >> 16) + (from & 0xffff) + (to >> 16) + (to & 0xffff) + kind + n));
}
// udp_sends: send a small message (UDP) from here to there. Its n bytes are in door_f already.
u64 udp_sends(u64 side, u64 from, u64 from_port, u64 to, u64 to_port, u64 n)      // the message is in door_f from 42 on
{
    u8 *u = door_f + F_IN; net_two_put(u, from_port); net_two_put(u + 2, to_port);
    net_two_put(u + 4, n + 8); net_two_put(u + 6, 0); u64 s = inner_sum(17, from, to, u, n + 8);
    if (!s) s = 0xffff;
    net_two_put(u + 6, s); return ip_sends(side, 17, from, to, n + 8);
}
// arp_says: "that address is me".
void arp_says(u64 side, u8 *asked, u64 ip)
{
    u8 card[6]; copy(card, asked + 8, 6); u64 who = net_four(asked + 14); side_top(side, 0x0806);
    copy(door_f, card, 6); u8 *a = door_f + F_IP;
    net_two_put(a, 1); net_two_put(a + 2, 0x0800); a[4] = 6; a[5] = 4; net_two_put(a + 6, 2);
    copy(a + 8, door_f + 6, 6); net_four_put(a + 14, ip); copy(a + 18, card, 6);
    net_four_put(a + 24, who); side_sends(side, 42);
}
// ip_good: is this a whole IP packet, with a right check sum, and not a piece of a bigger one? Then in_kind, in_from, in_to,
// in_at and in_size say what is in it.
u64 in_kind, in_from, in_to, in_size; u8 *in_at;
u64 ip_good(u8 *f, u64 n)
{
    u8 *p = f + 14; if (n < 34 || p[0] >> 4 != 4) return 0;
    u64 head = (u64)(p[0] & 15) * 4; u64 all = net_two(p + 2);
    if (head < 20 || all < head || all + 14 > n || door_sum_end(door_sum(p, head, 0)) || net_two(p + 6) & 0x3fff) return 0;
    in_kind = p[9]; in_from = net_four(p + 12); in_to = net_four(p + 16); in_at = p + head; in_size = all - head; return 1;
}
