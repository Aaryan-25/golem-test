// mantle/trials/nasty.c: nasty packets against the network cards
// (It belongs to mantle/trials/net.c, which says what all of it is about.)

// ---- Nasty packets
// The cable to the world is cut (door_cut), so nothing of this ever leaves the laptop. Then the card gets strange orders, and the
// door gets packets from both sides that are wrong in every way, or nearly right, which is worse. After each one: are all numbers
// of the door still where they may be, and is the memory beside its own untouched?
u8 nasty[1700];
// nasty_ip: an internet address for a nasty packet: often one of ours, sometimes any.
u64 nasty_ip()
{
    u64 k = roll(12);
    if (k < 5) return 0xcb007150 + roll(4);
    if (k == 5) return HOME_DOOR;
    if (k == 6) return 0xc0a80101;
    if (k == 7) return 0x7f000001;
    if (k == 8) return 0xffffffff;
    if (k == 9) return our_ip_;
    if (k == 10) return names_ip;
    return roll(0x100000000);
}
// nasty_make: a packet in "nasty". side 0: as from the room, 1: as from the world. The answer is its length.
u64 nasty_make(u64 side)
{
    for (u64 i = 0; i < 200; i++) nasty[i] = (u8)roll(256);
    nasty[0] = 2; nasty[6] = 2; u64 what = roll(10); u64 n = roll(100); if (roll(6) == 0) n = roll(1461);
    net_two_put(nasty + 12, 0x0800); u8 *p = nasty + 14; u64 from = HOME_ROOM; u64 to = nasty_ip();
    if (side) {
        from = nasty_ip(); to = our_ip_;
    }
    if (what == 0) {
        net_two_put(nasty + 12, 0x0806); net_two_put(p, 1); net_two_put(p + 2, 0x800); p[4] = 6;
        p[5] = 4; net_two_put(p + 6, 1 + roll(2)); net_four_put(p + 24, to);
        return 14 + roll(60);
    }
    u64 kind = 6;
    if (what == 1) kind = 1;
    if (what == 2 || what == 3 || what == 4) kind = 17;
    if (what == 5 && roll(4) == 0) kind = roll(256);
    u64 k = 20; u8 *u = p + 20; if (kind == 6 && n < 20) n = 20;
    if (kind == 17 && n < 8) n = 8;
    if (kind == 6) {
        u64 e = roll(ENDS / 2) * 2 + side; for (u64 i = 0; i < ENDS / 2 && !e_is[e]; i++) e = (e + 2) % ENDS;
        net_two_put(u, 1024 + roll(200)); net_two_put(u + 2, 80 + roll(3)); if (e_is[e] && roll(5)) {
            // one that's nearly right, for a connection that is there
            // A piece that belongs to an open connection, with numbers that are nearly right: those are the nastiest.
            net_two_put(u, e_port[e]); net_two_put(u + 2, e_as_port[e]); from = e_ip[e];
            to = e_as_ip[e];
            net_four_put(u + 4, e_heard[e] + roll(3) * roll(3000) - roll(3) * roll(100));
            net_four_put(u + 8, e_done[e] + roll(3) * roll(3000));
            if (roll(2)) net_four_put(u + 8, e_top[e]);
            if (e_is[e] < E_OPEN && roll(3)) net_four_put(u + 8, e_done[e] + 1);
        }
        // Its marks, sometimes impossible ones.
        u[12] = (u8)(80 + roll(3) * roll(11) * 16); if (roll(20) == 0) u[12] = (u8)roll(256);
        u[13] = 16; u64 f = roll(12);
        if (f == 0) u[13] = (u8)(roll(256) | 16);
        if (f == 0 && roll(8)) u[13] = u[13] & 0xf9;
        if (f == 1 && roll(4) == 0) u[13] = 17;
        if (f == 2 && roll(40) == 0) u[13] = 4;
        if (f > 9 || (e_is[e] == E_CALLS && f > 4)) u[13] = 18;
        if (!e_is[e] || f == 3) u[13] = 2;
    }
    // A piece without a connection: questions about names, about an address, and nonsense.
    if (kind == 17) {
        net_two_put(u, 1024 + roll(40)); u64 door_ = roll(5);
        if (door_ == 0) net_two_put(u + 2, 53);
        if (door_ == 1) net_two_put(u + 2, 67);
        if (door_ == 2) net_two_put(u + 2, 123);
        net_two_put(u + 4, n);
        if (roll(20) == 0) net_two_put(u + 4, roll(65536));
        if (door_ == 0 && !side) {
            fill(u + 8, 0, 12); u[8] = (u8)roll(256); u[13] = 1;
            copy(u + 20, (u8 *)" page example", 14); u[20] = 4; u[25] = 7;
            net_four_put(u + 33, 256); u[37] = 1; n = 38;
            if (roll(3) == 0) u[8 + roll(30)] = (u8)roll(256);
            net_two_put(u + 4, n);
        }
        if (door_ == 1) {
            fill(u + 8, 0, 240); u[8] = 1; u[9] = 1; u[10] = 6; net_four_put(u + 244, 0x63825363);
            u[248] = 53; u[249] = 1; u[250] = (u8)(1 + roll(8)); u[251] = (u8)roll(256);
            u[252] = (u8)roll(256); n = 245 + roll(200); net_two_put(u + 4, n);
            if (roll(2)) to = 0xffffffff;
        }
        // From outside: answers that nobody asked for, or with rubbish in them.
        if (side) {
            u64 i = roll(16);
            if (q_on[i]) {
                from = names_ip; net_two_put(u, 53); net_two_put(u + 2, q_our_port[i]);
                net_two_put(u + 8, q_our[i]); u[10] = 0x81; u[11] = (u8)(0x80 + roll(2) * 3);
                net_two_put(u + 12, 1); net_two_put(u + 14, roll(4) * roll(300));
                copy(u + 20, q_what + i * 300, q_long[i]); u64 at = 20 + q_long[i];
                for (u64 j = 0; j < 8; j++) {
                    copy(u + at, (u8 *)"\xc0\x0c\x00\x01\x00\x01\x00\x00\x00\x3c\x00\x04", 12);
                    net_four_put(u + at + 12, nasty_ip());
                    if (roll(8) == 0) u[at + roll(16)] = (u8)roll(256);
                    at = at + 16;
                }
                n = at - roll(20); net_two_put(u + 4, n);
            }
            else if (u_on[i]) { from = u_ip[i]; net_two_put(u, u_to[i]); net_two_put(u + 2, u_our[i]); }
        }
        net_two_put(u + 6, 0);
    }
    // The head, with small lies in it now and then, and checksums that are right, so that it isn't thrown away at once.
    fill(p, 0, 12); p[0] = 0x45; net_two_put(p + 2, k + n); p[8] = 64; p[9] = (u8)kind;
    net_four_put(p + 12, from); net_four_put(p + 16, to);
    if (roll(25) == 0) p[0] = (u8)roll(256);
    if (roll(25) == 0) net_two_put(p + 2, roll(65536));
    if (roll(25) == 0) net_two_put(p + 6, roll(65536));
    u64 head = (u64)(p[0] & 15) * 4; net_two_put(p + 10, 0); net_two_put(p + 10, door_sum_end(door_sum(p, head, 0)));
    if (kind == 6) { net_two_put(u + 16, 0); net_two_put(u + 16, inner_sum(6, from, to, u, n)); }
    if (roll(30) == 0) nasty[14 + roll(60)] = (u8)roll(256);
    u64 all = 14 + k + n; if (roll(20) == 0) all = roll(all + 1);
    if (all > 1514) all = 1514;
    return all;
}
// nasty_card: strange orders for the card: any of its doors, any number; and sometimes the right ones, so that it runs.
void nasty_card()
{
    u64 k = roll(8); if (k < 4) { net_out(CARD_PORT + roll(32), roll(0x100000000), 1 << roll(3)); return; }
    if (k < 6) { net_in(CARD_PORT + roll(32), 1 << roll(3)); return; }
    if (k == 6) {
        net_out(CARD_PORT, 0x21, 1); net_out(CARD_PORT + 1, 0x46, 1);
        net_out(CARD_PORT + 2, 0x80, 1); net_out(CARD_PORT + 3, 0x46, 1);
        net_out(CARD_PORT + 12, 0x1c, 1); net_out(CARD_PORT + 13, 0, 1);
        net_out(CARD_PORT + 14, 0x49, 1); net_out(CARD_PORT, 0x61, 1);
        net_out(CARD_PORT + 7, 0x47, 1); net_out(CARD_PORT, 0x22, 1);
        return;
    }
    // send a packet as a driver does
    u64 n = nasty_make(0); net_out(CARD_PORT, 0x22, 1); net_out(CARD_PORT + 10, n, 2);
    net_out(CARD_PORT + 8, 0x4000, 2); net_out(CARD_PORT, 0x12, 1);
    for (u64 i = 0; i < n; i = i + 2) net_out(CARD_PORT + 16, get16((u64)nasty + i), 2);
    net_out(CARD_PORT + 4, 0x40, 1); net_out(CARD_PORT + 5, n, 2); net_out(CARD_PORT, 0x26, 1);
}
// nasty_fine: are the door's numbers where they may be?
u64 nasty_fine()
{
    u64 many = 0; for (u64 i = 0; i < ENDS; i++) {
        if (e_have[i] > RING || e_first[i] >= RING || e_is[i] > E_OPEN || e_piece[i] > 1460) return 0;
        if (e_is[i]) { many++; if (net_behind(e_next[i], e_done[i]) > e_have[i] + 1) return 0; }
        if (e_is[i]) for (u64 k = i * HOLDS; k < i * HOLDS + HOLDS; k++) if (h_from[k] != h_to[k]
            && (net_behind(h_from[k], e_heard[i]) >= net_behind(h_to[k], e_heard[i])
            || net_behind(h_to[k], e_heard[i]) > RING - e_have[i ^ 1])) return 0;
    }
    u64 asks_ = 0; u64 talks_ = 0; for (u64 i = 0; i < 16; i++) { asks_ = asks_ + q_on[i]; talks_ = talks_ + u_on[i]; }
    return many == c_many * 2 && asks_ == q_many && talks_ == u_many && net_is(L_SIZE_) <= L_ROOM;
}
// nasty_full: the ring is full, and the driver has wiped the news away: does the card speak up again? (If not, both sides would
// wait for each other for ever. That happened once.)
u64 nasty_full()
{
    net_out(CARD_PORT, 0x21, 1); net_out(CARD_PORT + 1, 0x46, 1); net_out(CARD_PORT + 2, 0x80, 1);
    net_out(CARD_PORT + 3, 0x46, 1); net_out(CARD_PORT + 12, 0x1c, 1); net_out(CARD_PORT, 0x61, 1);
    net_out(CARD_PORT + 7, 0x47, 1); net_out(CARD_PORT, 0x22, 1);
    u64 n = 0; fill(nasty, 0, 1700); while (n < 100 && net_gives(nasty, 1000)) n++;
    net_out(CARD_PORT + 7, 0xff, 1); u64 quiet_ = net_in(CARD_PORT + 7, 1) & CAME;
    return n == 14 && !quiet_ && !net_gives(nasty, 1000) && net_in(CARD_PORT + 7, 1) & CAME;
}
// nasty_newer: the same for the newer card (mantle/web/e1000.c). It reaches into the room's memory by itself, so here a small
// room's memory is played too, with a fence before and behind it. The switches get any number, the rings lie anywhere, their
// lines say anything; and often enough everything is right, so that it runs. "which": 1 of 6 things to do.
enum { NASTY_ROOM = 262144 };
// nasty_place: a place in the room's memory, often a bad one: just outside, right at the edge, or nowhere.
u64 nasty_place()
{
    u64 k = roll(12);
    if (k == 0) return NASTY_ROOM - roll(3000);
    if (k == 1) return roll(0x100000000);
    if (k == 2) return 0 - roll(5000);
    if (k == 3) return roll(0x100000000) << 32 | roll(NASTY_ROOM);
    return 0x4000 + roll(NASTY_ROOM - 0x8000);
}
// nasty_ready: set the pretend card up as a driver would: two rings, 128 lines each.
void nasty_ready()  // as a driver sets it up: the sending ring at 1000, the receiving one at 2000, each 128 lines
{
    pci_out(0xcf8, 0x80001804, 4); pci_out(0xcfc, 7, 2); card_writes(G_CTRL, 0x40);
    card_writes(G_RING_OUT, 0x1000); card_writes(G_RING_OUT + 4, 0);
    card_writes(G_RING_OUT + G_LONG, 2048); card_writes(G_RING_OUT + G_FIRST, 0);
    card_writes(G_RING_OUT + G_TAIL, 0);
    card_writes(G_RING_IN, 0x2000); card_writes(G_RING_IN + 4, 0);
    card_writes(G_RING_IN + G_LONG, 2048); card_writes(G_RING_IN + G_FIRST, 0);
    card_writes(G_RING_IN + G_TAIL, 127); card_writes(G_IMS, 0xd7); card_writes(G_TCTL, 2);
    card_writes(G_RCTL, 0x801a | roll(4) << 16);
    for (u64 i = 0; i < 128; i++) { put64(room_at + 0x2000 + i * 16, 0x8000 + i * 1024); }
}
// nasty_line: put one line into the sending ring, and move its tail on.
void nasty_line(u64 at, u64 a, u64 b)  // one line into the sending ring, where the tail is; and the tail goes on
{
    u64 t = card_is(G_RING_OUT + G_TAIL) & 127; put64(room_at + 0x1000 + t * 16, at);
    put64(room_at + 0x1008 + t * 16, a | b << 32); card_put(G_RING_OUT + G_TAIL, (t + 1) & 127);
}
// nasty_newer: one nasty thing to do to the newer card.
void nasty_newer(u64 which)
{
    if (which == 0) {
        u64 r = roll(CARD_SIZE);
        if (roll(3)) r = roll(0x40) * 4;
        if (roll(4) == 0) r = 0x2800 + roll(2) * 0x1000 + roll(12) * 4;
        u64 v = roll(0x100000000);
        if (roll(2)) v = roll(300);
        if (r / 4 == 0 && roll(4)) v = 0x40;
        card_writes(r & 0x1fffc, v);
        return;
    }
    if (which == 1) {
        card_reads(roll(CARD_SIZE) & 0x1fffc);
        card_out(0xc100 + roll(64), roll(0x100000000), 1 << roll(3));
        card_in(0xc100 + roll(64), 1 << roll(3));
        return;
    }
    if (which == 2) { if (roll(8) == 0) card_writes(G_CTRL, 0x4000000); nasty_ready(); return; }
    if (which == 3) {                                      // a real packet, sent as a driver does, in one piece or two
        u64 n = nasty_make(0); u64 at = 0x4000 + roll(0x2000); copy((u8 *)room_at + at, nasty, n);
        u64 one = roll(n + 1); nasty_line(at, one | 0x22100000, 0);
        nasty_line(at + one, (n - one) | 0x2b100000, 0);
        card_writes(G_RING_OUT + G_TAIL, card_is(G_RING_OUT + G_TAIL));
        return;
    }
    if (which == 4) {  // a plan, and a big piece to be cut; the plan is nearly right, or nonsense
        u64 n = nasty_make(0); u64 at = 0x4000 + roll(0x2000); copy((u8 *)room_at + at, nasty, n);
        u64 many = 54 + roll(16000); u64 plan = 0x0021180e; u64 plan2 = 0x00003222;
        u64 each = 64 + roll(1450); u64 head = 54;
        if (roll(3) == 0) { plan = roll(0x100000000); plan2 = roll(0x100000000); }
        if (roll(4) == 0) { each = roll(65536); head = roll(256); }
        nasty_line(plan | plan2 << 32, (many - 54) | 0x27000000 | (u64)roll(16) << 24, head << 8 | each << 16);
        if (roll(6) == 0) at = nasty_place();
        nasty_line(at, many | 0x2f100000, 0x300);
        if (roll(5) == 0) nasty_line(nasty_place(), roll(0x100000000), roll(0x100000000));
        card_writes(G_RING_OUT + G_TAIL, card_is(G_RING_OUT + G_TAIL));
        return;
    }
    // the lines themselves become nonsense, and the receiving side goes on
    for (u64 i = 0; i < 4; i++) {
        u64 l = room_at + 0x1000 + roll(512) * 16; put64(l, nasty_place());
        if (roll(2)) put64(l + 8, roll(0x100000000) | roll(0x100000000) << 32);
    }
    card_writes(G_RING_IN + G_TAIL, roll(130)); card_beat();
}
// net_attack_newer: do that many times. What lies around the card's memory must stay as it was.
u64 net_attack_newer(u64 seed, u64 many)
{
    show((u8 *)"Mantle of Lies: the same for the newer card, "); show_number(many);
    show((u8 *)" times\n");
    if (!nettest_begin()) return 0;
    // A room without a processor: only memory, with a fence before and behind it. If a letter of the fence is changed, the card
    // wrote where it mustn't.
    u64 size_was = room_size; u64 at_was = room_at; u8 *fence = take(NASTY_ROOM + 131072);
    if (!fence) {
        nettest_end();
        return 0;
    }
    fill(fence, 0x5a, NASTY_ROOM + 131072); room_at = (u64)fence + 65536; room_size = NASTY_ROOM;
    // (its memory is one single piece. ram() asks these, and so does the card)
    u64 first_was = room_first; u64 many_was = ram_many; u64 piece_was = ram_at[0]; u64 from_was = ram_from[0];
    room_first = room_size; ram_many = 1; ram_at[0] = room_at; ram_from[0] = 0;
    fill((u8 *)room_at, 0, NASTY_ROOM);
    dice = seed * 0x9e3779b97f4a7c15 | 1; door_cut = 1; outer_on = 1; our_ip_ = 0xc0a80132;
    way_ip = 0xc0a80101; names_ip = way_ip; pci_start(); card_start(); nasty_ready();
    fill((u8 *)extra(X_CLOCK), 0x5a, 0x10000); fill((u8 *)extra(X_CARD) + 0x10000, 0x5a, 0x10000);
    u64 fine = card_on(); u64 sent = 0; u64 came = 0; u64 cut = 0; u64 i = 0;
    // Again and again: a nasty write, a nasty piece from outside, or just a moment of time.
    while (i < many && fine) {
        u64 k = roll(12); u64 was = card_is(0x40d4);
        if (k < 6) {
            nasty_newer(k);
            if (k == 0 && roll(3) == 0) nasty_ready();
            if (card_is(0x40d4) > was) {
                if (k == 4 && card_is(0x40d4) > was + 1) cut++;
                sent = sent + card_is(0x40d4) - was;
            }
        }
        else if (k < 9) {
            u64 n = nasty_make(1);
            if (roll(2)) outer_hears(nasty, n); else {
                if (roll(2)) copy(nasty, (u8 *)extra(K_CARD), 6);
                was = card_is(0x40d0); net_gives(nasty, n);
                if (card_is(0x40d0) > was) came++;
            }
        }
        else door_beat();
        // as after loading a save that was written by hand
        if (roll(500) == 0) for (u64 j = 0; j < 48; j++) if (roll(3) == 0) net_put(K_WIRES + j * 8,
            roll(0x100000000) << roll(33));
        outer_on = 1; if (roll(50) == 0) pace_many = roll(L_PACE + 1);
        if (roll(4000) == 0) door_all_end(0);
        fine = nasty_fine() && get64(room_at - 8) == 0x5a5a5a5a5a5a5a5a && get64(room_at + NASTY_ROOM) == 0x5a5a5a5a5a5a5a5a;
        if (i % 1000 == 0) alarm_clock(60);
        i++;
    }
    if (!fine) { show((u8 *)"        at step "); show_number(i); show((u8 *)"\n"); }
    u64 whole = 1;
    for (u64 j = 0; j < 65536; j++) {
        u8 *e = (u8 *)extra(X_CLOCK);
        if (fence[j] != 0x5a || fence[65536 + NASTY_ROOM + j] != 0x5a || e[j] != 0x5a || e[0x20000 + j] != 0x5a) whole = 0;
    }
    if (!whole) { fine = 0; bad((u8 *)"the memory beside the room's, or beside the card's, was touched"); }
    show((u8 *)"        "); show_number(sent); show((u8 *)" packets went out, "); show_number(cut);
    show((u8 *)" times a big one was cut, "); show_number(came); show_line((u8 *)" came in");
    if (!sent || !came || !cut) { fine = 0; bad((u8 *)"but then nothing was tried"); }
    nettest_end(); room_at = at_was; room_size = size_was; room_first = first_was; ram_many = many_was;
    ram_at[0] = piece_was; ram_from[0] = from_was; give(fence); door_cut = 0; outer_on = 0;
    if (fine) good((u8 *)"the newer card holds too"); else bad((u8 *)"THE NEWER CARD DIDN'T HOLD");
    return fine;
}
// net_attack: the same for the old card and the door: broken pieces, wrong lengths, addresses that are forbidden.
u64 net_attack(u64 seed, u64 many)
{
    show((u8 *)"Mantle of Lies: attacking the door, "); show_number(many);
    show((u8 *)" times, seed "); show_number(seed); show((u8 *)"\n");
    if (!nettest_begin()) return 0;
    dice = seed * 0x9e3779b97f4a7c15 | 1; door_cut = 1; outer_on = 1; our_ip_ = 0xc0a80132;
    way_ip = 0xc0a80101; names_ip = way_ip; fill((u8 *)extra(X_PICTURE_NOTES), 0x5a, 0x20000);
    fill((u8 *)extra(X_PCI), 0x5a, 0x10000);
    u64 before_ = all_marks((u8 *)extra(X_PICTURE_NOTES), 0x20000);
    u64 behind_ = all_marks((u8 *)extra(X_PCI), 0x10000); u64 fine = 1; u64 opened = 0;
    u64 most = 0; u64 was = 0; u64 t = door_ms(); u64 through_ = 0; u64 sum_was = 0;
    fine = nasty_full(); if (!fine) bad((u8 *)"a full card stays silent");
    for (u64 i = 0; i < many && fine; i++) {
        u64 k = roll(10);
        if (k < 2) nasty_card(); else if (k < 6) {
            u64 n = nasty_make(0); door_hears(nasty, n);
        } else if (k < 9) {
            u64 n = nasty_make(1); outer_hears(nasty, n);
        } else door_beat();
        if (!outer_on) outer_on = 1;
        // (or after 200 of them the door would stay shut, and that alone would be tried)
        if (roll(50) == 0) pace_many = roll(L_PACE + 1);
        if (!net_on()) { fine = 0; break; }
        if (roll(100) == 0) { u64 e = roll(ENDS); e_when[e] = 0; }      // as if a lot of time had gone by
        if (roll(4000) == 0) door_all_end(0);
        if (c_many > was) opened++;
        was = c_many; if (c_many > most) most = c_many;
        u64 sum_ = 0; for (u64 c = 0; c < DOOR_MOST; c++) sum_ = sum_ + c_out[c] + c_back[c];
        if (sum_ > sum_was) through_ = through_ + sum_ - sum_was;
        sum_was = sum_; fine = nasty_fine(); if (!fine) { show((u8 *)"        at step "); show_number(i); show((u8 *)"\n"); }
        if (i % 1000 == 0) alarm_clock(60);
    }
    if (before_ != all_marks((u8 *)extra(X_PICTURE_NOTES), 0x20000) || behind_ != all_marks((u8 *)extra(X_PCI), 0x10000)) {
        fine = 0; bad((u8 *)"the memory beside the card's was touched");
    }
    show((u8 *)"        "); show_number(opened); show((u8 *)" connections were begun, at most ");
    show_number(most); show((u8 *)" at once, "); show_number(through_);
    show((u8 *)" bytes went through, in "); show_number(door_ms() - t);
    show_line((u8 *)" thousandths of a second");
    nettest_end(); door_cut = 0; outer_on = 0;
    if (fine) good((u8 *)"the door holds, and nothing beside it was touched");
    else bad((u8 *)"THE DOOR DIDN'T HOLD");
    return net_attack_newer(seed, many) && fine;
}
u64 number_in(u8 *words, u64 *at);                         // further down: mantle/begin.c
// net_command: the words behind "mantle net".
void net_command(u8 *w)
{
    if (same(w, (u8 *)"show")) { door_show(); return; }
    if (!orders_start()) return;
    if (starts(w, (u8 *)"try")) { w = w + 3; while (*w == ' ') w++; net_try(w); return; }
    u64 i = 6; u64 seed = number_in(w, &i); u64 many = number_in(w, &i);
    if (!seed) seed = 1;
    if (!many) many = 100000;
    net_attack(seed, many);
}
