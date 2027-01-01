// mantle/web/e1000.c: the newer network card of a room: its numbers, and sending
// (It goes on in mantle/web/e1000in.c.)
//
// A network card that the systems of today know by themselves
//
// The old card (mantle/web/net.c) is from 1988, and Windows has forgotten it. This one is Intel's 82540EM from 2002, sold as
// "PRO/1000 MT": Windows 10 and every Linux have its driver with them. It's written from how the chip works, not from anybody's
// script. What goes through its cable ends at the same door (mantle/web/log.c), and it's there only if the room may go to the
// internet.
//
// HOW THE REAL ONE WORKS. It has 128 KB of switches, which the PC sees as if they were memory; each is 4 bytes long, and has a
// fixed place (the numbers below). It fetches and brings the packets by itself, straight from and into the PC's memory. For that
// the system makes two RINGS there, one for sending and one for receiving: lists of lines of 16 bytes. A line says where a piece
// of a packet lies, how long it is, and what to do with it. HEAD is the line the card works on next, TAIL is the first one that
// the system hasn't got ready yet. From head to tail the lines belong to the card. If head is tail, there's nothing to do. Behind
// the last line it goes on at the first one.
//   SENDING: the system fills lines, and moves the tail. A packet may be made of several pieces; the last one says so. When a line is done, the card writes "done" into it.
//   IT HELPS: it can put in the check sums, and it can cut: the system gives it up to 64 KB in one piece, and the card makes packets of it, each with its own copy of the head in front. How, stands
//       in a line of its own before the packet, "the plan": where the heads of IP and TCP begin, where the sums belong, how long each piece shall be.
//   RECEIVING: the lines are empty places. The card fills them, writes down how long, and "done", and moves the head.
//   NEWS: a row of bits, one for each thing that happened (ICR); reading it wipes it. A second row (IMS) says for which news the line is held.
//   Its settings, and its number, lie in a small chip beside it (EEPROM), which is read through four wires, bit by bit. And the part that looks after the cable (PHY) has 32 switches of its own.
//
// NOTHING THE ROOM SAYS IS BELIEVED. Every place in the room's memory goes through ram_fits: all of it lies inside, or it isn't
// touched. Every ring is measured anew each time. A packet longer than a cable carries is thrown away. And at one go the card
// does at most 64 lines or 64 KB; the rest waits for the next beat. What lies in our own memory may come from a save written by
// hand: so that's looked at too.

// In our extra memory: the switches as they are, each at its own place (the first 32 KB; the ones behind that do nothing), then
// the rest.
enum { X_CARD = 0x480000, K_CARD = N_BOOK + 184, CARD_SIZE = 0x20000, CARD_KNOWN = 0x8000, K_PHY = X_CARD + 0x8000, K_WIRES = X_CARD + 0x8100, K_BITS = X_CARD + 0x8108, K_WORD = X_CARD + 0x8110, K_ASKED = X_CARD + 0x8118,
       K_HAS = X_CARD + 0x8200, K_BEGUN = X_CARD + 0x8208, K_BAD = X_CARD + 0x8210, K_CUTS = X_CARD + 0x8218,
           K_PARTS = X_CARD + 0x8220, K_SUMS = X_CARD + 0x8228, K_PLAN = X_CARD + 0x8240, K_HEAD = X_CARD + 0x8300,
           K_FRAME = X_CARD + 0x9000
       };
// The switches, by their names in Intel's handbook.
enum { G_CTRL = 0, G_STATUS = 8, G_EECD = 0x10, G_EERD = 0x14, G_EXT = 0x18, G_MDIC = 0x20, G_ICR = 0xc0, G_ICS = 0xc8, G_IMS = 0xd0, G_IMC = 0xd8, G_RCTL = 0x100, G_TCTL = 0x400, G_PBA = 0x1000,
       G_RING_IN = 0x2800, G_RING_OUT = 0x3800, G_LONG = 8, G_FIRST = 0x10, G_TAIL = 0x18, G_COUNTS = 0x4000, G_CROWD = 0x5200,
           G_NUMBERS = 0x5400
       };
// The news: a line was sent; all are sent; the cable; few places left; a packet came.
enum { NEWS_SENT = 1, NEWS_EMPTY = 2, NEWS_CABLE = 4, NEWS_FEW = 16, NEWS_CAME = 128, NEWS_PHY = 512, FRAME_MOST = 1514 };

// card_is: one of the card's places. (This is the newer card, an Intel 82540.)
u64 card_is(u64 r) { return get32(extra(X_CARD + (r & 0x7ffc))); }
// card_put: write it.
void card_put(u64 r, u64 v) { put32(extra(X_CARD + (r & 0x7ffc)), v); }
// card_on: has this room got the newer card? (A save from before this card has the other one in its list.)
u64 card_on() { return net_on() && get32(pci_page(PCI_NET)) == 0x100e8086; }
// The card reaches into the room's memory by itself, so it asks the same tools as everybody else (ram, ram_in, ram_out in
// mantle/walls/memory.c). The room's memory may lie in several pieces, and between two pieces lies Golem's own: counting on from
// room_at, as was done here once, let a room read and overwrite it.
// card_fetches: may it reach into the memory by itself? The system says so in the list of parts
u64 card_fetches() { return pci_byte(PCI_NET, 4) >> 2 & 1; }
// card_line: should its plug be pulled?
void card_line() { pci_pulls(PCI_NET, (card_is(G_ICR) & card_is(G_IMS)) != 0 && !(pci_byte(PCI_NET, 5) >> 2 & 1)); }
// card_news: something happened: note it.
void card_news(u64 bits) { card_put(G_ICR, card_is(G_ICR) | (bits & 0x1ffff)); card_line(); }
// card_counts: one of its counters goes up.
void card_counts(u64 which, u64 n) { card_put(which, card_is(which) + n); }

// THE SMALL CHIP: 64 words of 16 bits: first the card's number, then who made it. The last one makes the sum of all of them baba.
// card_word: one of the 64 words of the small chip.
u64 card_word(u64 i)
{
    i = i & 63; if (i < 3) return get16(extra(K_CARD + i * 2));
    if (i == 10) return 0x4003; if (i == 11) return 0x1e; if (i == 12 || i == 14) return 0x8086; if (i == 13) return 0x100e;
    if (i == 63) { u64 s = 0; for (u64 k = 0; k < 63; k++) s = s + card_word(k); return (0xbaba - s) & 0xffff; }
    if (i > 3 && i < 10) return 0xffff;
    return 0;
}
// Its four wires: 1 the beat, 2 "I mean you", 4 a bit in, 8 a bit out. At each beat it takes one bit: 1, two for "read", six for
// which word. Then it gives a 0, and the word's bits, the highest one first; and then the next word.
// card_wires: the room moved one of these four wires.   card_wire_says: and what comes back on them.
void card_wires(u64 v)
{
    u64 was = net_is(K_WIRES); net_put(K_WIRES, v & 0x77); if (!(v & 2)) return;
    if (!(was & 2)) { net_put(K_BITS, 0); net_put(K_WORD, 0); return; }
    if (was & 1 || !(v & 1)) return;
    u64 n = net_is(K_BITS); if (n < 9) net_put(K_WORD, (net_is(K_WORD) << 1 | (v >> 2 & 1)) & 511);
    if (n < 1000000) net_put(K_BITS, n + 1);
}
// card_wire_says: the room reads one bit of the card's small memory. That goes bit by bit, over a wire.
u64 card_wire_says()
{
    u64 v = net_is(K_WIRES) | 0x100; if (v & 0x40) v = v | 0x80;  // (it's there; and whoever asks to have the wires, gets them)
    u64 n = net_is(K_BITS); u64 w = net_is(K_WORD); u64 bit = 1;
    if (n > 8 && w >> 6 == 6) {
        bit = 0;
        if (n > 9) bit = card_word((w & 63) + (n - 10) / 16) >> (15 - (n - 10) % 16) & 1;
    }
    return v | bit << 3;
}

// THE CABLE'S PART. It says: there's a cable, both sides agreed on the fastest way.
// phy_is: one of the numbers of the cable's part.
u64 phy_is(u64 i) { return net_is(K_PHY + (i & 31) * 8) & 0xffff; }
// phy_put: write one of the numbers of the cable's chip.
void phy_put(u64 i, u64 v) { net_put(K_PHY + (i & 31) * 8, v & 0xffff); }
// phy_start: its numbers after switching on: a cable is plugged in.
void phy_start()
{
    fill((u8 *)extra(K_PHY), 0, 256); phy_put(0, 0x1140); phy_put(1, 0x796d); phy_put(2, 0x141);
    phy_put(3, 0xc20); phy_put(4, 0xde1); phy_put(5, 0x45e1); phy_put(6, 1); phy_put(9, 0xe00);
    phy_put(10, 0x3c00);
    phy_put(15, 0x3000); phy_put(16, 0x360); phy_put(17, 0xac00); phy_put(20, 0xd60);
}
// card_asks_phy: the room asks that chip something through the card.
void card_asks_phy(u64 v)
{
    u64 i = v >> 16 & 31; u64 way = v >> 26 & 3; v = v & 0x2fffffff;
    if ((v >> 21 & 31) != 1) v = v | 0x40000000;           // (there's only one, and its number is 1)
    else if (way == 2) v = (v & 0xffff0000) | phy_is(i);
    else if (way == 1) {
        u64 n = v & 0xffff;
        if (i == 0) {
            if (n >> 15) phy_start();
            if (n & 0x8200) card_news(NEWS_CABLE);
            phy_put(0, n & 0x7dff);
        }
        if (i == 4 || i == 9 || i == 16 || i == 18 || i == 20 || i == 29 || i == 30) phy_put(i, n);
    }
    card_put(G_MDIC, v | 0x10000000); if (v >> 29 & 1) card_news(NEWS_PHY);
}

// card_reset: as after switching on. (Its number, and whether it's there, stay.)
void card_reset()
{
    fill((u8 *)extra(X_CARD), 0, 0x10000); phy_start(); card_put(G_STATUS, 0x283);
    card_put(G_PBA, 0x100030); card_put(G_CTRL, 0x201);
    card_put(G_NUMBERS, card_word(0) | card_word(1) << 16); card_put(G_NUMBERS + 4, card_word(2) | 0x80000000); card_line();
}

// ---- Sending
// card_sum: put a check sum in: over the bytes from "from" to "end" (0 = to the end of the packet), into the two bytes at "at".
void card_sum(u8 *f, u64 n, u64 from, u64 at, u64 end)
{
    // (a save written by hand can say any length: more than a packet holds is never counted, or we'd read Golem's own memory)
    if (at + 2 > n || n > FRAME_MOST) return;
    if (end && end < n) n = end + 1;
    if (from < n) net_two_put(f + at, door_sum_end(door_sum(f + from, n - from, 0)));
}
u64 card_gives(u8 *f, u64 n);
u64 card_cuts;                                             // how often a big piece was cut, for the tests
// card_sends: the packet (or one of the pieces it's cut into) is whole: finish it, and out with it.
void card_sends()
{
    u8 *f = (u8 *)extra(K_FRAME); u8 *plan = (u8 *)extra(K_PLAN); u64 n = net_is(K_HAS);
    u64 sums = net_is(K_SUMS);
    if (n < 14 || n > FRAME_MOST) return;
    u64 ip = plan[0]; u64 tcp = plan[4]; u64 at = plan[5];
    if (net_is(K_CUTS)) {  // one piece of many: its length, its number, and up to where the others came
        u64 k = net_is(K_PARTS); u64 each = get16((u64)plan + 14); u64 all = get32((u64)plan + 8) & 0xfffff; u64 kind = plan[11];
        if (kind & 2) {
            if (ip + 20 <= n) {
                net_two_put(f + ip + 2, n - ip); net_two_put(f + ip + 4, net_two(f + ip + 4) + k);
            }
        } else if (ip + 40 <= n) net_two_put(f + ip + 4, n - ip - 40);
        // ("that's all" and "goodbye" only in the last one)
        if (kind & 1) {
            if (tcp + 20 <= n) {
                net_four_put(f + tcp + 4, net_four(f + tcp + 4) + k * each);
                if ((k + 1) * each < all) f[tcp + 13] = f[tcp + 13] & 0xf6;
            }
        }
        else if (tcp + 8 <= n) net_two_put(f + tcp + 4, n - tcp);
        // (the system couldn't count the length into this sum: it's different for each piece)
        if (sums & 2 && at + 2 <= n && tcp < n) net_two_put(f + at, door_sum_end(net_two(f + at) + n - tcp) ^ 0xffff);
    }
    if (sums & 2) card_sum(f, n, tcp, at, get16((u64)plan + 6));
    if (sums & 1) card_sum(f, n, ip, plan[1], get16((u64)plan + 2));
    card_counts(0x4080, 1); card_counts(0x40d4, 1); card_counts(0x4090, n); card_counts(0x40c8, n);
    // (it only tests itself: the packet comes back, and nothing goes out)
    if (card_is(G_RCTL) >> 6 & 3) { card_gives(f, n); return; }
    door_hears(f, n);
}
// card_adds: this piece of the room's memory belongs to the packet. When it's to be cut, each time a piece is full it goes out,
// and the next one begins with the same head.
void card_adds(u64 from, u64 n)
{
    u8 *f = (u8 *)extra(K_FRAME); u8 *plan = (u8 *)extra(K_PLAN); u64 cuts = net_is(K_CUTS);
    u64 most = FRAME_MOST; u64 head = plan[13]; u64 each = get16((u64)plan + 14);
    u64 has = net_is(K_HAS);
    if (cuts) most = head + each;
    if (net_is(K_BAD) || has > FRAME_MOST || most > FRAME_MOST || (cuts && (head < 14 || each < 64))) {
        net_put(K_BAD, 1);
        return;
    }
    while (n) {
        if (has >= most) {
            if (!cuts) { net_put(K_BAD, 1); return; }      // (longer than a cable carries)
            net_put(K_HAS, most); card_sends(); card_cuts++; net_put(K_PARTS, net_is(K_PARTS) + 1);
            copy(f, (u8 *)extra(K_HEAD), head); has = head;
        }
        u64 one = most - has; if (one > n) one = n; copy(f + has, (u8 *)from, one);
        if (cuts && has < head && has + one >= head) copy((u8 *)extra(K_HEAD), f, head);
        has = has + one; from = from + one; n = n - one;
    }
    net_put(K_HAS, has);
}
// card_ring: where is this ring? The answer is its place in the ROOM's memory, and ring_many says how many lines it has. 0 =
// there's none, or it's nonsense. Each line is asked for with ram() on its own. (A line can't lie across two pieces: it has 16
// bytes, its place can be divided by 16, and a piece begins where it can be divided by 2 MB.)
u64 ring_many, ring_head, ring_tail;
u64 card_ring(u64 r)
{
    ring_many = (card_is(r + G_LONG) & 0xfff80) / 16; ring_head = card_is(r + G_FIRST) & 0xffff;
    ring_tail = card_is(r + G_TAIL) & 0xffff;
    if (!ring_many || ring_head >= ring_many || ring_tail >= ring_many || !card_fetches()) return 0;
    u64 at = (card_is(r) & 0xfffffff0) | card_is(r + 4) << 32;
    if (!ram_fits(at, ring_many * 16)) return 0;
    return at;
}
// card_works: send what the room has put on its list, at most so much at once.
void card_works()
{
    if (!(card_is(G_TCTL) >> 1 & 1) || card_is(G_RING_OUT + G_FIRST) == card_is(G_RING_OUT + G_TAIL)) return;
    u64 ring = card_ring(G_RING_OUT); if (!ring) return;
    // (our own copies: a packet that comes in meanwhile measures its ring too)
    u64 many = ring_many; u64 head = ring_head; u64 tail = ring_tail; u64 news = 0; u64 bytes = 0;
    for (u64 i = 0; i < 64 && head != tail && bytes < 65536; i++) {
        u64 l = ram(ring + head * 16); u64 at = get64(l); u64 a = get32(l + 8); u64 b = get32(l + 12);
        u64 how = a >> 24; u64 newer = how >> 5 & 1; u64 kind = a >> 20 & 15;
        // this line is the plan for what comes next
        if (newer && !kind) { put64(extra(K_PLAN), at); put32(extra(K_PLAN) + 8, a); put32(extra(K_PLAN) + 12, b); }
        else {
            u64 n = a & 0xffff; if (newer) n = a & 0xfffff;
            if (!net_is(K_BEGUN)) {
                net_put(K_BEGUN, 1);
                if (newer) {
                    net_put(K_CUTS, how >> 2 & 1); net_put(K_SUMS, b >> 8 & 3);
                }
            }
            if (n > 16384 || !ram_fits(at, n)) net_put(K_BAD, 1); else {
                bytes = bytes + n;                         // (it may lie across two pieces of the room's memory)
                while (n) { u64 k = ram_run(at); if (k > n) k = n; card_adds(ram(at), k); at = at + k; n = n - k; }
            }
            if (how & 1) {                                 // the packet's last piece
                if (!newer && how >> 2 & 1 && !net_is(K_BAD)) card_sum((u8 *)extra(K_FRAME), net_is(K_HAS), b >> 8 & 255,
                    a >> 16 & 255, 0);
                if (!net_is(K_BAD)) card_sends();
                fill((u8 *)extra(K_HAS), 0, 48);
            }
        }
        if (how & 8) { put32(l + 12, b | 1); news = news | NEWS_SENT; }      // ("tell me when it's done")
        head++; if (head == many) head = 0;
    }
    card_put(G_RING_OUT + G_FIRST, head); if (head == tail) news = news | NEWS_EMPTY;
    card_news(news);
}
