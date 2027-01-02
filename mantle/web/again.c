// mantle/web/again.c: the door to the internet, looked at once more, from Golem's side
//
// While the second wall stands (mantle/walls/second.c), the door to the internet (mantle/web/log.c) sits in the small room with
// the rest of Mantle. It decides there which addresses a room may reach. But if somebody tricks that Mantle, the decision is
// worth nothing. So Golem's side looks at each packet again before it carries it, and here it goes only by what it knows itself.

u8 asked_card[6]; u8 asked_way_card[6];                    // our card's number, and the one of that box
u64 asked_ip, asked_way, asked_names;                      // who we are on the internet, the box that leads out, who knows names

// asked_packet: may this packet go out? THE SECOND LOOK. The door (mantle/web/) has decided that already, but on the small side.
// Out may go: "who has this address?" and "that's me" (ARP), and whole IP packets from our own address, of the kinds TCP and UDP,
// to a place out in the world. A question about a name may go to the one who knows names, and he may be at home.
u64 asked_packet(u8 *f, u64 n)
{
    if (n < 42 || n > 1514 || !may_internet()) return 0;
    u64 kind = net_two(f + 12); if (!same_bytes(f + 6, asked_card, 6)) return 0;
    // ("who has?" and "that's me" only about ourselves, and from our own card. Or a room could take the router's place at home)
    if (kind == 0x0806) return n <= 60 && net_two(f + 14) == 1 && net_two(f + 16) == 0x0800 && net_two(f + 18) == 0x0604
        && net_two(f + 20) - 1 < 2 && same_bytes(f + 22, asked_card, 6) && net_four(f + 28) == asked_ip;
    if (!same_bytes(f, asked_way_card, 6)) return 0;
    u8 *p = f + 14; u64 head = (u64)(p[0] & 15) * 4; u64 all = net_two(p + 2);
    if (kind != 0x0800 || p[0] >> 4 != 4 || head != 20 || all < 28 || all + 14 > n || net_two(p + 6) & 0x3fff) return 0;
    if (net_four(p + 12) != asked_ip || (p[9] != 6 && p[9] != 17)) return 0;
    u64 to = net_four(p + 16); if (to == asked_names && p[9] == 17 && net_two(p + 22) == 53) return 1;
    return !door_refuses(to);
}
// asked_online, asked_sends, asked_next: the three things with packets. Golem itself carries (golem/open/mantle.c).
u64 asked_online(u64 what)
{
    if ((what != 1 && what != 6) || !may_internet()) return 0;
    if (what == 1) alarm_clock(60);
    u64 r = carry_do(what); u64 n = (u64)carry_note; if (!r) return 0;
    asked_ip = get64(n + 24); asked_way = get64(n + 32); asked_names = get64(n + 40); 
    copy(asked_card, carry_note + 48, 6); copy(asked_way_card, carry_note + 54, 6);
    our_ip_ = asked_ip; way_ip = asked_way; outer_on = asked_ip != 0;
    copy(box_bytes(), carry_note + 24, 36); return r;
}
u8 asked_frame[1700];
u64 asked_sends(u64 n)
{
    if (n > 1514) return 0;
    copy(asked_frame, box_bytes(), n); if (!asked_packet(asked_frame, n)) { return 1; }
    put64((u64)carry_note + 8, (u64)asked_frame); put64((u64)carry_note + 16, n); return carry_do(2);
}
u64 asked_next()
{
    if (!may_internet()) return 0;
    put64((u64)carry_note + 8, (u64)asked_frame); put64((u64)carry_note + 16, 1600); if (!carry_do(3)) return 0;
    u64 n = get64((u64)carry_note + 16); if (n > 1600) return 0;
    copy(box_bytes(), asked_frame, n); return n;
}
