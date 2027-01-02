// drivers/wifi/air.c: packets through the air, out and in
// (It goes on in drivers/wifi/hands.c, drivers/wifi/join.c, drivers/wifi/kept.c, drivers/wifi/pick.c.)
//
// Joining a Wi-Fi network, and packets over it (it stands on drivers/wifi/chip.c, networks.c and wpa.c)
//
// THE WAY IN, always the same five steps:
//   1. the chip is told: this channel, this network, this box ("it" from now on), and that we want to be left on its channel
//   2. "may I talk to you?"  - "yes"              (an old habit from the time before locks: it always says yes)
//   3. "I'd like to join, and I can do WPA2"  - "you're number 5"
//   4. THE HANDSHAKE, four messages: it says a random number; we say ours, sealed with a key that only comes out right with the right password; it checks the seal, and gives us the key for messages
//      to everybody, packed; we say "got it". The password itself never goes through the air, not even scrambled.
//   5. from then on every packet is locked, and looks to golem/online/way.c just like one from the phone
//
// WHAT IS KEPT on the pendrive, in golem\token-wifi.txt: the names of up to eight networks, each with its master key
// (drivers/wifi/wpa.c), never the password. The file begins with "token", so no task and no report may read it.
//
// Without a phone, Golem joins the loudest kept network by itself (golem/online/way.c asks wifi_again), and again when it was
// lost.
// Typing it:  wifi join    choose a network and type its password     wifi kept    which ones are kept     wifi on    join a kept
// one now     wifi off    leave, until wifi on or a restart     wifi forget [NAME]

// our row for packets, and 32 texts of 2048 bytes; what came in and wasn't read yet
enum { WB_SENDS = 0x160000, WB_SEND_TEXTS = 0x168000, AIR_ROW = 5, PILE_MOST = 256, PILE_EACH = 1600 };
u64 air_on;                                                // 1 = joined
u8 air_name[40]; u8 air_master[32];                        // the network, and its master key
u8 air_it[8];                                              // the address of its box
u64 air_channel, air_number, air_can;                      // its channel; which number we are there; what it says it can do
// how it says it's locked, exactly as it says it: it has to say the same again in the handshake
u8 air_locks[70];
u64 air_sent, air_done;                                    // packets given to the chip, and the ones it's finished with
u8 *air_pile; u64 pile_first, pile_many;                   // packets that came in: the size (2 bytes), then an Ethernet packet
// the last letter from its box that wasn't a packet: "yes", "you're number 5"
u8 air_mail[1100]; u64 air_mail_size;
u64 air_kind;                                              // which kind of letter we're waiting for
// from its last call: its clock, our chip's clock then; how often it calls, and every how many calls it tells what waits for
// everybody
u64 air_time, air_stamp, air_rest, air_beat, air_turn;
u8 key_seal[16]; u8 key_pack[16];                          // the keys for sealing the handshake and for unpacking
// rounds of the keys (176 bytes each): 0 = between us and it, 1 to 4 = for messages to everybody, number 0 to 3
u8 *air_keys;
u64 air_has;                                               // which of those are there (one bit each)
u64 packs_out; u64 packs_in[5];                                 // the numbers of our last packet, and of its last one
// the handshake: both random numbers, how far it is, its counter
u8 hand_ours[32]; u8 hand_its[32]; u64 hand_step, hand_count;
// how the last packet went (the lowest two digits: 01 or 02 = it arrived)
u64 air_last;
u64 air_said;                                              // it threw us out: its reason

// ---- Packets out

// air_put: one packet by radio. h = its top part (24 bytes), and n bytes that follow. "quick" 1 = as fast as the table says
// (packets), 0 = slowly, so that it surely arrives (letters).
u64 air_put(u8 *h, u8 *p, u64 n, u64 quick)
{
    for (u64 i = 0; air_sent - air_done > 24 && i < 100; i++) {
        u64 m = wf_message(20); if (m) wf_other(m); else if (wf_get(WF_NEWS) & WF_BROKE) return 0;
    }
    if (air_sent - air_done > 24) return 0;                // it doesn't finish any more: don't write over what it may still read
    u64 slot = air_sent & 255; u64 t = wf_block + WB_SEND_TEXTS + (slot & 31) * 2048; u8 *b = (u8 *)t; if (n > 1900) return 0;
    fill(b, 0, 60); b[0] = 0x1c; b[2] = (u8)slot; b[3] = AIR_ROW; put16(t + 4, 24 + n);
    // the chip counts the packets itself; it doesn't care about Bluetooth; and it waits for a "got it" if it's for one box only
    u64 how = 0x3000; if (!(h[4] & 1)) how = how | 8;
    // 6 million bits a second, or 1 in the slower band: every box understands that
    u64 pace = 0x400d; if (air_channel < 15) pace = 0x420a;
    if (quick) how = how | 16;
    put32(t + 8, how); put32(t + 16, pace); put32(t + 44, 0xffffffff); put32(t + 48, t + 12); b[52] = (u8)(t >> 32 & 15);
    b[53] = 3; b[54] = 7; if (!quick) { b[54] = 3; b[55] = 8; put16(t + 56, 2); if (!h[0]) put16(t + 56, 3); }
    copy(b + 60, h, 24); copy(b + 84, p, n);
    u64 card = wf_block + WB_SENDS + slot * 128; fill((u8 *)card, 0, 128); u8 *c = (u8 *)card; u64 high = t >> 32 & 15;
    c[3] = 3; put32(card + 4, t); put16(card + 8, 20 << 4 | high); put32(card + 10, t + 20); put16(card + 14, 64 << 4 | high);
    put32(card + 16, t + 84); put16(card + 20, n << 4 | high);
    // how long it is, for the chip's planner
    u64 count = wf_block + WB_COUNTS + AIR_ROW * 640 + slot * 2; put16(count, (24 + n + 8 + 3) / 4);
    if (slot < 64) put16(count + 512, (24 + n + 8 + 3) / 4);
    air_sent++; wf_put(WF_LETTERS, (air_sent & 255) | AIR_ROW << 8); return 1;
}
// air_top: the top part: what it is, to its box, from us, and for whom in the end.
void air_top(u8 *h, u64 what, u8 *for_)
{
    fill(h, 0, 24); put16((u64)h, what); copy(h + 4, air_it, 6); copy(h + 10, wf_address, 6); copy(h + 16, for_, 6);
}
// air_send: an Ethernet packet (14 bytes of head: to, from, kind), over the air. Once we have a key, it's locked.
u64 air_send(u8 *e, u64 size)
{
    u8 h[24]; u8 b[1600]; u64 n = 0; if (!wf_block || size < 14 || size > 1514) return 0;
    air_top(h, 0x0108, e); u64 locked = air_has & 1;
    if (locked) {
        h[1] = h[1] | 0x40; packs_out++; b[0] = (u8)packs_out; b[1] = (u8)(packs_out >> 8); b[2] = 0; b[3] = 0x20;
        for (u64 i = 0; i < 4; i++) b[4 + i] = (u8)(packs_out >> (16 + i * 8));
        n = 8;
    }
    // (the kind has six fixed bytes in front here)
    put32((u64)b + n, 0x0003aaaa); put16((u64)b + n + 4, 0); copy(b + n + 6, e + 12, size - 12); u64 m = size - 6;
    if (locked) { packet_lock(b + n + m, air_keys, h, 24, packs_out, b + n, m, 1); m = m + 16; }
    if (!air_put(h, b, m, 1)) { count_unsent(); return 0; }
    count_packet(e, size, 0); return 1;                    // (counted as it was before it was locked)
}

// ---- What comes in

// h = the packet's top part; p = what is in it, beginning with those six fixed bytes
// pile_put: put a packet that came onto the pile, until Golem asks for the next one.
void pile_put(u8 *h, u8 *p, u64 n)
{
    if (n < 8 || n > 1550 || get32((u64)p) != 0x0003aaaa || pile_many == PILE_MOST) return;
    u8 *to = air_pile + ((pile_first + pile_many) & (PILE_MOST - 1)) * PILE_EACH; put16((u64)to, n + 6);
    copy(to + 2, h + 4, 6); copy(to + 8, h + 16, 6); copy(to + 14, p + 6, n - 6); pile_many++;
}
void hand_heard(u8 *p, u64 n);                             // further down: the handshake
// air_packet: one packet from its box: unlock it, and look whether it's a message of the handshake or something for
// golem/online/way.c.
void air_packet(u8 *h, u64 n)
{
    u64 top = 24; if (h[0] & 0x80) top = 26;
    if ((h[0] & 0x4c) != 8 || (h[1] & 3) != 2 || n < top + 8 || n > 2000) return;      // (0x40 = "nothing in it")
    if (same_bytes(h + 16, wf_address, 6)) return;         // our own, called out again for everybody
    u8 *p = h + top; n = n - top;
    if (h[1] & 0x40) {
        if (n < 24) return;
        u64 which = 0; if (h[4] & 1) which = 1 + (p[3] >> 6);
        if (!(air_has >> which & 1)) return;
        // an old one again
        u64 number_ = p[0] | (u64)p[1] << 8 | (u64)p[4] << 16 | (u64)p[5] << 24 | (u64)p[6] << 32 | (u64)p[7] << 40;
        if (number_ <= packs_in[which]) return;
        u8 seal_[8]; n = n - 16; packet_lock(seal_, air_keys + which * 176, h, top, number_, p + 8, n, 0);
        if (!same_bytes(seal_, p + 8 + n, 8)) return;
        packs_in[which] = number_;
        p = p + 8;
    } else if (air_has & 1) return;                        // once there are keys, nothing unlocked is believed
    if (n >= 12 && get32((u64)p) == 0x0003aaaa && big16(p + 6) == 0x888e) { hand_heard(p + 8, n - 8); return; }
    if (air_has & 1) pile_put(h, p, n);
}
// air_call: its box calls (a beacon): keep its clock, and how often it calls.
void air_call(u8 *b, u64 n)
{
    air_time = get64((u64)b + 24); air_rest = get16((u64)b + 32); u64 k = 36;
    while (k + 2 <= n) {
        u64 m = b[k + 1]; if (k + 2 + m > n) return;
        if (b[k] == 5 && m >= 4) { air_beat = b[k + 2]; air_turn = b[k + 3]; return; } k = k + 2 + m;
    }
}
// wf_other: everything the chip says that isn't the answer to a letter (drivers/wifi/chip.c calls it too).
u64 heard_stamp;
void wf_other(u64 p)
{
    u64 kind = wf_kind(p); wf_keep(p);
    if (kind == 0x1c && (get16(p + 6) >> 8 & 31) == AIR_ROW) {
        air_done++; if (wf_size >= 40) air_last = get32(p + 8 + 36); return;
    }
    if (kind == 0xc0 && wf_size >= 36) { network_loud(p); heard_stamp = get32(p + 12); return; }
    if (kind != 0xc1 || wf_size < 32 || !air_pile) return;
    u64 n = get16(p + 8); if (n + 8 > wf_size || n < 24) return;
    if ((get32(p + 12 + n) & 3) != 3) return;              // something was lost on the way
    u8 *h = (u8 *)p + 12; if (!same_bytes(h + 10, air_it, 6)) return;
    if (h[0] == 0x80) { air_stamp = heard_stamp; air_call(h, n); return; }
    if (!(h[4] & 1) && !same_bytes(h + 4, wf_address, 6)) return;
    if ((h[0] & 12) == 8) { air_packet(h, n); return; }
    // "go away"
    if (h[0] == 0xc0 || h[0] == 0xa0) { if (n >= 26) { air_said = get16((u64)h + 24); if (!air_said) air_said = 1; } return; }
    if (h[0] == air_kind && n <= 1000) { copy(air_mail, h, n); air_mail_size = n; }
}
// air_wait: until such a letter came. 1 = it's in air_mail.
u64 air_wait(u64 kind, u64 most)
{
    air_kind = kind; air_mail_size = 0;
    for (u64 i = 0; i < most / 10; i++) {
        u64 p = wf_message(10);
        if (p) { wf_other(p); if (air_mail_size || air_said) break; }
        else if (wf_get(WF_NEWS) & WF_BROKE) { wf_why = (u8 *)"its program stopped with an error"; return 0; }
    }
    return air_mail_size > 0;
}
