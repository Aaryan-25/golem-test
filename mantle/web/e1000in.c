// mantle/web/e1000in.c: the newer network card of a room: receiving, and its doors
// (It belongs to mantle/web/e1000.c, which says what all of it is about.)

// ---- Receiving
// card_listens: is the card switched on, and did the room allow it to receive?
u64 card_listens() { return card_on() && card_is(G_RCTL) >> 1 & 1; }
// card_wants: is this packet for us? For everybody (all ff), for a group (an odd first byte: a table of 4096 bits says which), or
// for one of the card's 16 numbers.
u64 card_wants(u8 *f)
{
    u64 r = card_is(G_RCTL); u64 all = 1; for (u64 i = 0; i < 6; i++) if (f[i] != 255) all = 0;
    if (f[0] & 1) {
        if (r >> 4 & 1 || (all && r >> 15 & 1)) return 1;
        u64 by = 4 - (r >> 12 & 3);
        if (by == 1) by = 0;
        u64 h = ((u64)f[5] << 8 | f[4]) >> by & 0xfff;
        if (card_is(G_CROWD + h / 32 * 4) >> (h & 31) & 1) return 1;
    } else if (r >> 3 & 1) return 1;
    for (u64 i = 0; i < 16; i++) if (card_is(G_NUMBERS + i * 8 + 4) >> 31
        && same_bytes(f, (u8 *)extra(X_CARD + G_NUMBERS + i * 8), 6)) return 1;
    return 0;
}
// card_gives: the door has a packet for the room. 1 = it's in the room's memory (or nobody wants it), 0 = no empty place: try
// again later.
u64 card_gives(u8 *f, u64 n)
{
    if (!card_listens() || n < 14 || n > FRAME_MOST || !card_wants(f)) return 1;
    u64 r = card_is(G_RCTL); u64 ring = card_ring(G_RING_IN); if (!ring) return 1;
    u64 size = 2048 >> (r >> 16 & 3); if (r >> 25 & 1) size = size * 16;
    u64 all = n; if (all < 60) all = 60;
    // (the cable's own check sum comes along, unless the system doesn't want it. Nobody looks at it: it's 0)
    if (!(r >> 26 & 1)) all = all + 4;
    u64 need = (all + size - 1) / size; u64 have = (ring_tail + ring_many - ring_head) % ring_many;
    if (need >= ring_many) return 1;
    if (have < need) return 0;
    u64 done = 0; while (done < all) {
        u64 l = ram(ring + ring_head * 16); u64 one = all - done; if (one > size) one = size;
        u64 real = 0; if (done < n) real = n - done; if (real > one) real = one;
        // (what is missing up to 60 letters is filled with zeros; if the place isn't in the room, nothing is written)
        u64 to = get64(l);
        if (ram_fits(to, one)) {
            ram_in(to, f + done, real);
            for (u64 i = real; i < one; i++) { u8 *z = (u8 *)ram(to + i); z[0] = 0; }
        }
        // (1 done, 2 the packet ends here, 4 "I didn't check the sums": the system does it)
        done = done + one; put32(l + 8, one); put32(l + 12, 5 | (u64)(done == all) << 1);
        ring_head++; if (ring_head == ring_many) ring_head = 0;
    }
    card_put(G_RING_IN + G_FIRST, ring_head); card_counts(0x4074, 1); card_counts(0x40d0, 1);
    card_counts(0x4088, all); card_counts(0x40c0, all);
    u64 news = NEWS_CAME; if (have - need <= ring_many >> (1 + (r >> 8 & 3))) news = news | NEWS_FEW;
    card_news(news); return 1;
}

// ---- The switches
// card_reads: the room reads one of the card's switches.
u64 card_reads(u64 r)
{
    if (r >= CARD_KNOWN || r == G_ICS || r == G_IMC) return 0;
    if (r == G_EECD) return card_wire_says();
    u64 v = card_is(r); if (r == G_ICR) { card_put(r, 0); card_line(); }
    if (r >= G_COUNTS && r < G_COUNTS + 256) card_put(r, 0);      // (the counters begin again when they've been read)
    return v;
}
// card_writes: the room writes to a place of the card.
void card_writes(u64 r, u64 v)
{
    if (r >= CARD_KNOWN || r == G_STATUS || (r >= G_COUNTS && r < G_COUNTS + 256)) return;
    if (r == G_CTRL) {
        if (v >> 26 & 1) { card_reset(); return; }
        u64 was = card_is(r); if (v >> 31) phy_start();
        card_put(r, v & 0x7bffffff); if (v >> 6 & 1 && !(was >> 6 & 1)) card_news(NEWS_CABLE); return;  // ("switch the cable on")
    }
    if (r == G_EECD) { card_wires(v); return; }
    if (r == G_EERD) { if (v & 1) v = (v & 0xff00) | 16 | card_word(v >> 8) << 16; card_put(r, v); return; }
    if (r == G_EXT) v = v & 0xffffdfff;
    if (r == G_MDIC) { card_asks_phy(v); return; }
    if (r == G_ICR) { card_put(r, card_is(r) & (v ^ 0xffffffff)); card_line(); return; }
    if (r == G_ICS) { card_news(v); return; }
    if (r == G_IMS) { card_put(r, card_is(r) | v); card_line(); return; }
    if (r == G_IMC) { card_put(G_IMS, card_is(G_IMS) & (v ^ 0xffffffff)); card_line(); return; }
    card_put(r, v); if (r == G_RING_OUT + G_TAIL) card_works();
}

// ---- The sockets that mantle/chips/plugs.c and mantle/web/net.c call
// card_outside: the room reached for a place outside its memory: is it this card's, and what did it want?
u64 card_outside(u64 place_, u64 how)
{
    if (how & 4 || !card_on()) return 0;
    u64 p = pci_place(PCI_NET, 0); if (!p || place_ < p || place_ >= p + CARD_SIZE || !decode(p, p + CARD_SIZE)) return 0;
    for (u64 i = 0; i < 1024; i++) {  // (one order can touch many places; the rest is done when the room comes back to it)
        if (decode_reads) {
            u64 r = decode_from - p; u64 v = card_reads(r & 0x1fffc) >> (r & 3) * 8;
            if (decode_size == 8 && !(r & 3)) v = v | card_reads((r + 4) & 0x1fffc) << 32;
            decode_got(v);
        }
        if (decode_writes && !(decode_to & 3) && decode_to >= p && decode_to < p + CARD_SIZE && decode_size > 3) {
            u64 r = decode_to - p; u64 v = decode_value; card_writes(r, v & 0xffffffff);
            if (decode_size == 8) card_writes((r + 4) & 0x1fffc, v >> 32);
        }
        if (!decode_next() || !card_on()) break;
    }
    return 1;
}
// card_has: is this one of the card's two ports? They're a second way to the same switches: at the first one, which switch; at
// the second one, its value. (Linux restarts the card that way.)
u64 card_has(u64 port)
{
    if (port < 0x1000 || !card_on()) return 0;
    u64 p = pci_place(PCI_NET, 2);
    return p && port >= p && port < p + 64;
}
// card_in: the room reads through a door instead of a place in memory.
u64 card_in(u64 port, u64 bytes)
{
    u64 at = port & 63;
    if (bytes != 4) return 0xffffffff;
    if (at == 0) return net_is(K_ASKED);
    if (at == 4) return card_reads(net_is(K_ASKED) & 0x1fffc);
    return 0;
}
// card_out: and writes through one.
void card_out(u64 port, u64 v, u64 bytes)
{
    u64 at = port & 63;
    if (bytes != 4) return;
    if (at == 0) net_put(K_ASKED, v & 0x1fffc);
    if (at == 4) card_writes(net_is(K_ASKED) & 0x1fffc, v & 0xffffffff);
}
// card_beat: from time to time: do what was too much for one go; and look at the line, because the system may have said in the
// list of parts that it wants none.
void card_beat() { if (card_on()) { card_works(); card_line(); } }
// card_start: it goes into the list of parts: made by Intel (8086), a network card; 128 KB of switches, and 64 ports. Its number:
// 00 1b 21 is one of Intel's; the rest is the same as the old card's, made from the clock.
void card_start()
{
    pci_part(PCI_NET, 0x100e8086, 0x020000); u8 *p = (u8 *)pci_page(PCI_NET); p[8] = 2;
    put32((u64)p + 0x2c, 0x001e8086); pci_wants(PCI_NET, 0, CARD_SIZE, 0, 0xf1000000);
    pci_wants(PCI_NET, 2, 64, 1, 0xc100);
    u8 *n = (u8 *)extra(K_CARD); copy(n, (u8 *)extra(N_CARD), 6); n[0] = 0; n[1] = 0x1b; n[2] = 0x21; card_reset();
}
