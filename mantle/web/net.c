// mantle/web/net.c: a network card for the room
//
// Which card? An NE2000. It's from 1988, very simple, and nearly every system ever made has a driver for it: DOS, Windows, Linux.
// A room finds it at the ports 300 to 31f (hex), and it pulls line 10 of the interrupt chip.
//
// HOW THE REAL ONE WORKS. It has 16 KB of memory of its own, which the PC can't see: it lies at 4000 to 7fff in the card's own
// counting, cut into pages of 256 bytes.
//   SENDING: the system puts a packet into the card's memory, says at which page it begins and how long it is, and says "send".
//   RECEIVING: some of the pages are a ring. The card puts each packet that comes in behind the one before, with 4 bytes in front: how it went, at which page the next one
//       will begin, and the length. Behind the last page it goes on at the first one. The system reads the packets out, and tells the card up to where it has read.
//   GETTING AT THAT MEMORY: the system says from where and how many bytes, and then takes them out of one single port (310), one after the other. Or puts them in.
//   THE ROW OF NEWS (its handbook calls it ISR) has a bit for each thing that happened: 1 a packet came, 2 one was sent, 64 the bytes are all through, 128 I'm switched off.
//       The system wipes a bit away by writing a 1 to it. A second row says for which news it wants the line pulled.
// The card's number (6 bytes, every network card in the world has its own) stands at the beginning of its memory, each byte
// twice, and behind it 57 57: that's how a driver sees that it is one.
//
// THE SAME CARD ONCE MORE, NEWER. A system of today doesn't look for a card at the ports 300 any more: it goes through the list
// of parts (mantle/chips/pci.c). In 1995 a firm called Realtek built the NE2000 for that list (its name: RTL8029). It's the same
// card in every way, but it says by itself where its ports are, and it holds line 11 instead of pulling line 10. So the room
// finds one card, which it can reach in two ways, and the way it used last says which line is the right one.
//
// THE NEWER ONE. Windows 7 to 10 don't know this Realtek any more. With "newer network card yes" in the room's settings
// (mantle/walls/may.c) Intel's card (mantle/web/e1000.c) stands in the list of parts instead.
// Without that line it's this one, because our own Linuxes (the small one, and the browser's) only have a driver for it. The one
// at the ports 300 is always there.
//
// IS IT THERE AT ALL? Only if this room may go to the internet. Otherwise nothing answers at these ports, as in a PC without a
// card. The rule is: it may not, unless somebody said so (its settings, or the words "mantle net": mantle/walls/may.c, which is
// asked each time).
//
// What goes through its cable ends at the door (mantle/web/log.c), and only there. The card has no other way out.

// Where things lie in our 64 KB of extra memory (mantle/chips/extra.c): first the card's 16 KB, then its numbers, then what the
// door writes down.
enum { N_RAM = X_NET, N_BOOK = X_NET + 0x4000, N_ORDER = N_BOOK, N_FIRST = N_BOOK + 8, N_STOP = N_BOOK + 16, N_READ = N_BOOK + 24, N_NEXT = N_BOOK + 32, N_SEND = N_BOOK + 40, N_LONG = N_BOOK + 48,
       N_NEWS = N_BOOK + 56, N_WISH = N_BOOK + 64, N_FROM = N_BOOK + 72, N_LEFT = N_BOOK + 80, N_TAKES = N_BOOK + 88,
           N_WAY = N_BOOK + 96, N_WIDE = N_BOOK + 104, N_WENT = N_BOOK + 112, N_CAME = N_BOOK + 120,
       N_WIRE = N_BOOK + 128, N_MINE = N_BOOK + 136, N_CROWD = N_BOOK + 144, N_WIPED = 152, N_CARD = N_BOOK + 160,
           N_MAY = N_BOOK + 168, N_NEWER = N_BOOK + 176, N_LOG = X_NET + 0x4100
       };
enum { CARD_PORT = 0x300, CARD_LINE = 10, CARD_ROOM = 16384, CAME = 1, SENT_ = 2, THROUGH = 64, IS_OFF = 128 };

// net_is: one of the network's numbers.
u64 net_is(u64 at) { return get64(extra(at)); }
// net_put: write it.
void net_put(u64 at, u64 v) { put64(extra(at), v); }
// net_on: has this room got a card?
u64 net_on() { return room_note && get64(room_note + NOTE_EXTRA) && net_is(N_MAY) == 1 && may_internet(); }

// further down: mantle/web/door.c, the other end of the cable
void door_hears(u8 *frame, u64 size); void door_beat(); void door_starts(); u64 outer_ready();

// net_line: is there news that the system wants to hear of? Then pull the line. (Only when that begins: it's an old card, and the
// interrupt chip only sees the moment of pulling.)
// Does the system talk to the newer card (see below)? That one holds its line, 11, as long as there's news.
void pci_pulls(u64 which, u64 on);                         // further down: mantle/chips/pci.c
void net_line()
{
    u64 up = (net_is(N_NEWS) & net_is(N_WISH) & 127) != 0; if (net_is(N_NEWER)) { pci_pulls(5, up); net_put(N_WIRE, up); return; }
    if (up && !net_is(N_WIRE)) pull(CARD_LINE);
    net_put(N_WIRE, up);
}
// net_news: something happened: note it, and pull the plug if the room wants to know.
void net_news(u64 bit) { net_put(N_NEWS, net_is(N_NEWS) | bit); net_line(); }

// net_byte: one byte of the card's own memory, for reading. The first 32 are its number, and the mark of an NE2000. Where there's
// no memory: ff.
u64 net_byte(u64 at)
{
    if (at < 32) { if (at >= 28) return 0x57; if (at < 12) { u8 *n = (u8 *)extra(N_CARD); return n[at / 2]; } return 0; }
    if (at < CARD_ROOM || at >= CARD_ROOM * 2) return 255;
    u8 *m = (u8 *)extra(N_RAM); return m[at - CARD_ROOM];
}
// net_step: one byte is through: the next place, and one less to go. Behind the last page of the ring it goes on at the first
// one.
void net_step()
{
    u64 at = (net_is(N_FROM) + 1) & 0xffff; if (at == (net_is(N_STOP) & 255) * 256) at = (net_is(N_FIRST) & 255) * 256;
    u64 left = net_is(N_LEFT) & 0xffff; net_put(N_FROM, at);
    if (left) {
        left--; net_put(N_LEFT, left);
        if (!left) net_news(THROUGH);
    }
}
// net_takes_out: the room reads from the card's memory, byte by byte.
u64 net_takes_out(u64 bytes)
{
    u64 v = 0; for (u64 i = 0; i < bytes; i++) { v = v | net_byte(net_is(N_FROM) & 0xffff) << i * 8; net_step(); }
    // (it was told to work with two bytes at a time: then two go, even if only one is looked at)
    if (bytes == 1 && net_is(N_WIDE) & 1) net_step();
    return v;
}
// net_puts_in: the room writes into it.
void net_puts_in(u64 v, u64 bytes)
{
    for (u64 i = 0; i < bytes; i++) {
        u64 at = net_is(N_FROM) & 0xffff;
        if (at >= CARD_ROOM && at < CARD_ROOM * 2) {
            u8 *m = (u8 *)extra(N_RAM); m[at - CARD_ROOM] = (u8)(v >> i * 8);
        }
        net_step();
    }
    if (bytes == 1 && net_is(N_WIDE) & 1) net_step();
}

// net_sends: "send": from this page, so many bytes. It's copied first, so nobody can change it while the door reads it. Something
// that doesn't fit is thrown away, as a cable would.
u8 net_frame[1600];
void net_sends()
{
    // (inside_: it only tests itself, and nothing goes out)
    u64 at = (net_is(N_SEND) & 255) * 256; u64 n = net_is(N_LONG) & 0xffff; u64 inside_ = net_is(N_WAY) & 6;
    if (n >= 14 && n <= 1514 && at >= CARD_ROOM && at + n <= CARD_ROOM * 2 && !inside_) {
        copy(net_frame, (u8 *)extra(N_RAM) + at - CARD_ROOM, n); door_hears(net_frame, n);
    }
    net_put(N_WENT, 1); net_news(SENT_);
}

// net_wants: is this packet for us? Each one begins with the number of the card it's for. All ff: for everybody. An odd first
// byte: for a group.
u64 net_wants(u8 *f)
{
    u64 takes = net_is(N_TAKES); if (takes & 16) return 1; u64 all = 1; for (u64 i = 0; i < 6; i++) if (f[i] != 255) all = 0;
    if (all) return takes >> 2 & 1; if (f[0] & 1) return takes >> 3 & 1; return same_bytes(f, (u8 *)extra(N_MINE), 6);
}
// net_gives: the door has a packet for the room: into the ring with it. 1 = done (or nobody wants it), 0 = the ring is full: try
// again later.
u64 card_listens(); u64 card_gives(u8 *f, u64 n); void card_start();      // further down: mantle/web/e1000in.c, the newer card
u64 net_gives(u8 *f, u64 n)
{
    if (card_listens()) return card_gives(f, n);
    if (!net_on() || n < 14 || n > 1514 || (net_is(N_ORDER) & 3) != 2 || net_is(N_TAKES) & 32 || !net_wants(f)) return 1;
    u64 first = net_is(N_FIRST) & 255; u64 stop = net_is(N_STOP) & 255;
    u64 next = net_is(N_NEXT) & 255; u64 read = net_is(N_READ) & 255;
    // (the ring isn't set up, or it's nonsense)
    if (first < 64 || stop > 128 || first >= stop || next < first || next >= stop) return 1;
    if (read < first || read >= stop) read = first;
    u64 long_ = n; if (long_ < 60) long_ = 60;
    long_ = long_ + 4; u64 pages_ = (long_ + 255) / 256; u64 free_ = stop - first;
    if (next < read) free_ = read - next; else free_ = free_ - (next - read);
    if (pages_ >= stop - first) return 1;                  // (a ring that's too small for it for ever: then it's thrown away)
    // Full: say "a packet came" once more. A driver wipes that news away after its last look, and if a packet came just in
    // between, it doesn't know of it. With a full ring nothing new could come and tell it, and both sides would wait for each
    // other for ever.
    if (pages_ >= free_) { net_news(CAME); return 0; }
    u8 *m = (u8 *)extra(N_RAM); u64 at = (next - 64) * 256; u64 end = (stop - 64) * 256;
    u64 after = next + pages_;
    if (after >= stop) after = after - stop + first;
    m[at] = 1; if (f[0] & 1) m[at] = 33;
    m[at + 1] = (u8)after; m[at + 2] = (u8)long_; m[at + 3] = (u8)(long_ >> 8); at = at + 4;
    for (u64 i = 0; i < long_ - 4; i++) { if (at == end) at = (first - 64) * 256; if (i < n) m[at] = f[i]; else m[at] = 0; at++; }
    net_put(N_CAME, m[(next - 64) * 256]); net_put(N_NEXT, after); net_news(CAME); return 1;
}

// net_told: the system writes to one of the first 16 doors. They have three sheets, one over the other; bits 64 and 128 of the
// first door say which one is on top.
void net_told(u64 door, u64 v)
{
    u64 sheet = net_is(N_ORDER) >> 6 & 3; v = v & 255;
    if (!door) {
        net_put(N_ORDER, v & 0xfb); if (v & 1) { net_news(IS_OFF); return; }      // (stand still)
        if (v & 2) net_put(N_NEWS, net_is(N_NEWS) & 127);
        // ("the next packet, please": it finds out itself where and how long)
        // Door 0: the switch. It also says whether memory is read or written through the card.
        u64 way = v >> 3 & 7;
        if (way == 3) {
            u64 p = (net_is(N_READ) & 255) * 256; net_put(N_FROM, p);
            net_put(N_LEFT, net_byte(p + 2) | net_byte(p + 3) << 8);
        }
        if (way && way < 4 && !(net_is(N_LEFT) & 0xffff)) net_news(THROUGH);
        if (v & 4 && v & 2) net_sends();
        return;
    }
    // The doors have several sheets of meanings. On sheet 1 stand the card's own number, and which others it listens to.
    if (sheet == 1) {
        if (door < 7) {
            u8 *n = (u8 *)extra(N_MINE); n[door - 1] = (u8)v;
        } else if (door == 7) net_put(N_NEXT, v); else {
            u8 *c = (u8 *)extra(N_CROWD); c[door - 8] = (u8)v;
        }
        return;
    }
    if (sheet) return;
    // Sheet 0: where pieces are kept, how long they are, and what the room wants to know.
    if (door == 1) net_put(N_FIRST, v);
    if (door == 2) net_put(N_STOP, v);
    if (door == 3) net_put(N_READ, v);
    if (door == 4) net_put(N_SEND, v);
    if (door == 5) net_put(N_LONG, (net_is(N_LONG) & 0xff00) | v);
    if (door == 6) net_put(N_LONG, (net_is(N_LONG) & 0xff) | v << 8);
    if (door == 7) { net_put(N_NEWS, net_is(N_NEWS) & ((v & 127) ^ 255)); net_line(); }
    if (door == 8) net_put(N_FROM, (net_is(N_FROM) & 0xff00) | v);
    if (door == 9) net_put(N_FROM, (net_is(N_FROM) & 0xff) | v << 8);
    if (door == 10) net_put(N_LEFT, (net_is(N_LEFT) & 0xff00) | v);
    if (door == 11) net_put(N_LEFT, (net_is(N_LEFT) & 0xff) | v << 8);
    if (door == 12) net_put(N_TAKES, v);
    if (door == 13) net_put(N_WAY, v);
    if (door == 14) net_put(N_WIDE, v);
    if (door == 15) { net_put(N_WISH, v & 127); net_line(); }
}
// net_says: the same for reading. What a door says isn't always what was written to it.
u64 net_says(u64 door)
{
    u64 sheet = net_is(N_ORDER) >> 6 & 3; if (!door) return net_is(N_ORDER) & 255;
    if (sheet == 1) {
        if (door < 7) {
            u8 *n = (u8 *)extra(N_MINE);
            return n[door - 1];
        }
        if (door == 7) return net_is(N_NEXT) & 255;
        u8 *c = (u8 *)extra(N_CROWD);
        return c[door - 8];
    }
    if (sheet == 2) {
        u64 at = 0;
        if (door == 1) at = N_FIRST;
        if (door == 2) at = N_STOP;
        if (door == 4) at = N_SEND;
        if (door == 12) at = N_TAKES;
        if (door == 13) at = N_WAY;
        if (door == 14) at = N_WIDE;
        if (door == 15) at = N_WISH;
        if (at) return net_is(at) & 255;
        return 255;
    }
    if (sheet == 3) return 255;
    if (door == 3) return net_is(N_READ) & 255;
    if (door == 4) return net_is(N_WENT) & 255;
    // (how many tries it took, and the counters of what went wrong: nothing ever does)
    if (door == 5 || door == 6 || door > 12) return 0;
    if (door == 7) return net_is(N_NEWS) & 255;
    if (door == 8) return net_is(N_FROM) & 255;
    if (door == 9) return net_is(N_FROM) >> 8 & 255;
    if (door == 12) return net_is(N_CAME) & 255;
    return 255;
}
// net_reset: as after switching on: it stands still, and knows nothing. (Its memory, its number, and whether it's there at all,
// stay.)
void net_reset()
{
    fill((u8 *)extra(N_BOOK), 0, N_WIPED); net_put(N_ORDER, 0x21); net_put(N_NEWS, IS_OFF);
    if (net_is(N_NEWER)) net_line();
}

// ---- The sockets that mantle/chips/plugs.c calls ----
// net_has: is this door one of mine? At 300 the old card, and the newer one wherever the list of parts says.
u64 pci_place(u64 which, u64 n); void pci_part(u64 which, u64 who, u64 kind);
void pci_wants(u64 which, u64 n, u64 size, u64 kind, u64 at);
u64 net_has(u64 port)
{
    if (port >= CARD_PORT && port < CARD_PORT + 32) { if (!net_on()) return 0; net_put(N_NEWER, 0); return 1; }
    if (port < 0x1000 || !net_on()) return 0;              // (the newer parts are all behind 1000)
    u64 p = pci_place(5, 0); if (!p || port < p || port >= p + 32) return 0;
    net_put(N_NEWER, 1); return 1;
}
// net_in: the room reads one of the card's doors. (This is the old card, an NE2000.)
u64 net_in(u64 port, u64 bytes)
{
    u64 door = port & 31; if (door >= 24) { net_reset(); return 0; } if (door >= 16) return net_takes_out(bytes);
    u64 v = 0;
    for (u64 i = 0; i < bytes; i++) {
        if (door + i < 16) v = v | net_says(door + i) << i * 8; else v = v | (u64)255 << i * 8;
    }
    return v;
}
// net_out: the room writes to one.
void net_out(u64 port, u64 value, u64 bytes)
{
    u64 door = port & 31; if (door >= 24) return; if (door >= 16) { net_puts_in(value, bytes); return; }
    for (u64 i = 0; i < bytes; i++) if (door + i < 16) net_told(door + i, value >> i * 8 & 255);
}
// net_many: "take all of these bytes to the card" (or fetch them) with one order: a whole packet, up to the end of a page of the
// room's memory. Without this, the room would stop 750 times for one packet. 0 = nothing for me (then mantle/making/room.c does
// it one by one). The same as ide_many in mantle/drives/carry.c, which explains it.
u64 net_many(u64 port, u64 bytes, u64 more)
{
    if ((port & 31) < 16 || (port & 31) > 23 || !(more >> 5 & 1) || noted(R_FLAGS) >> 10 & 1 || !net_has(port)) return 0;
    u64 in_ = more >> 3 & 1; u64 mask = 0xffffffffffffffff; u64 kind = noted(0x440e) >> 7 & 7;
    if (kind == 0) mask = 0xffff;
    if (kind == 1) mask = 0xffffffff;
    u64 many = get64(boxes + 8) & mask; u64 p = room_place(noted(0x640a)); if (!many || p >= room_size) return 0;
    u64 n = (PAGE - p % PAGE) / bytes; if (n > many) n = many;
    if (!n || p + n * bytes > room_size) return 0;
    for (u64 i = 0; i < n; i++) {
        u8 *m = (u8 *)ram(p) + i * bytes; u64 v = 0;
        if (in_) {
            v = net_takes_out(bytes);
            for (u64 k = 0; k < bytes; k++) m[k] = (u8)(v >> k * 8);
        }
        else { for (u64 k = 0; k < bytes; k++) v = v | (u64)m[k] << k * 8; net_puts_in(v, bytes); }
    }
    u64 box = boxes + 48 + in_ * 8; u64 is = get64(box);
    put64(box, (is & (mask ^ 0xffffffffffffffff)) | ((is + n * bytes) & mask));
    many = many - n; put64(boxes + 8, (get64(boxes + 8) & (mask ^ 0xffffffffffffffff)) | many); if (!many) step_over();
    return 1;
}
// net_outside: the room reached for a place outside its memory. (The card has nothing there: only ports.)
u64 net_outside(u64 place_, u64 how) { (void)place_; (void)how; return 0; }
// net_start: a new room, or it's switched on again. A new one: may it at all? Then the card gets a number, made from the clock.
// (00 e0 4c: a maker of millions of cheap cards.)
void net_start()
{
    // (only a room that's just being made: one that restarts keeps what it had)
    u64 fresh = !get64(room_note + NOTE_KIND); if (may_internet() && fresh) net_put(N_MAY, 1);
    if (!net_on()) return;
    u8 *n = (u8 *)extra(N_CARD);
    if (!n[2]) {
        u64 t = ticks() * 0x9e3779b97f4a7c15; n[0] = 0; n[1] = 0xe0; n[2] = 0x4c;
        n[3] = (u8)(t >> 40); n[4] = (u8)(t >> 48); n[5] = (u8)(t >> 56);
    }
    net_put(N_NEWER, 0); net_reset(); door_starts();
    if (may_new_card()) card_start();
    // (made by Realtek, 10ec; a network card; 32 ports, at c100 to begin with)
    else { pci_part(5, 0x802910ec, 0x020000); pci_wants(5, 0, 32, 1, 0xc100); }
    if (fresh) outer_ready();  // (is the laptop itself online? If not, it tries now, before the room begins)
}
// net_wake: a room goes on (after waiting or loading)
void net_wake() { if (net_on()) door_starts(); }
// net_beat: about a thousand times a second, and before the room rests: has the door something to say?
void net_beat() { if (net_on()) door_beat(); }
