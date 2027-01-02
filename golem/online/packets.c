// golem/online/packets.c: packets in and out, and who has which address (IP and ARP)
// (It belongs to golem/online/way.c, which says what all of it is about.)

// ---- Packets in and out ---------------------------------------------------------------------------------------------------
u8 out[2048];                // the packet being made: 44 bytes RNDIS, 14 Ethernet, 20 IP, then the rest
u8 pile[20000];              // what came in over USB: often several packets at once
u64 pile_size, pile_at;
u8 *packet; u64 packet_size; // the packet being looked at

u64 air;                     // 1 = the packets go over Wi-Fi, not to the phone (drivers/wifi/air.c)
u64 air_send(u8 *e, u64 size); // further down: drivers/wifi/air.c
u64 air_next();
u64 air_ready();
u64 only_look;               // 1 = next_packet doesn't wait for a packet that may still come (golem/open/mantle.c, carry_packets)
void air_stop();
u64 wifi_again();
// send_ethernet: send what lies ready in "out", over the Wi-Fi or the phone. size: from the Ethernet header on.
void send_ethernet(u64 size)
{
    if (air) { air_send(out + 44, size); return; }         // (that one counts it itself)
    u8 *h = out; u8 status[8]; u8 n[8]; u64 all = size + 44; if (!phone_there()) return;
    // a full last piece would look as if more is coming, so make it longer
    if (all % pipe_size == 0) { put32((u64)h + all, 0); all = all + 4; }
    fill(h, 0, 44); put32((u64)h, 1); put32((u64)h + 4, all); put32((u64)h + 8, 36); put32((u64)h + 12, size);
    put64((u64)n, all);
    if (ask(data, 8, data, pipe_out, (u64)out, (u64)n, 500, (u64)status) == 0) count_packet(out + 44, size, 0);
    else count_unsent();
}

// next_packet: 1 = there's a new one in "packet". Waits only a moment.
u64 next_packet()
{
    if (air) { if (!air_next()) return 0; count_packet(packet, packet_size, 1); return 1; }
    if (pile_at + 44 > pile_size) {
        u8 status[8]; u8 n[8]; pile_at = 0; pile_size = 0; if (!phone_there()) { pause(5); return 0; }
         put64((u64)n, 16384);
        if (ask(data, 8, data, pipe_in, (u64)pile, (u64)n, 5, (u64)status)) return 0;
        pile_size = get64((u64)n); if (pile_size < 44) return 0;
    }
    u8 *h = pile + pile_at; u64 all = get32((u64)h + 4); u64 from = get32((u64)h + 8) + 8; packet_size = get32((u64)h + 12);
    if (get32((u64)h) != 1 || all < 44 || pile_at + all > pile_size || from + packet_size > all) {
        pile_at = pile_size; return 0;
    }
    packet = h + from; pile_at = pile_at + all; if (packet_size < 14) return 0;
    count_packet(packet, packet_size, 1); return 1;
}

// ---- IP and ARP -------------------------------------------------------------------------------------------------------------
u64 our_ip, gateway, name_server;      // addresses, as numbers. The gateway is the phone: the way to everything else
u8 gateway_card[6]; u64 gateway_known;
u64 ip_count;

// The check sum of IP, UDP and TCP: add everything up in twos, carry the overflow back in, turn it over.
// sum starts it, sum_end finishes it. The other side adds up the same way: if it comes to something else, a byte went wrong.
// sum: add these bytes to a check sum. sum_end finishes it.
u64 sum(u8 *p, u64 n, u64 start)
{
    u64 s = start; u64 i = 0; while (i + 1 < n) { s = s + big16(p + i); i = i + 2; } if (i < n) s = s + ((u64)p[i] << 8);
    return s;
}
// sum_end: the end of the internet's checksum: fold what ran over 16 bits back in, and turn all bits round.
u64 sum_end(u64 s) { while (s >> 16) s = (s & 0xffff) + (s >> 16); return (s ^ 0xffff) & 0xffff; }

// arp_send: "who has this address?" goes to every card (that is card number 255:255:255:255:255:255). "I do" only to the asker.
void arp_send(u64 order, u8 *card, u64 ip)                 // order 1 = who has this address?  2 = I do
{
    u8 *e = out + 44; if (order == 1) fill(e, 255, 6); else copy(e, card, 6);
    copy(e + 6, our_card, 6); put_big16(e + 12, 0x0806);
    put_big16(e + 14, 1); put_big16(e + 16, 0x0800); e[18] = 6; e[19] = 4; put_big16(e + 20, order);
    copy(e + 22, our_card, 6); put_big32(e + 28, our_ip); if (order == 1) fill(e + 32, 0, 6); else copy(e + 32, card, 6);
    put_big32(e + 38, ip); send_ethernet(42);
}

// send_ip: the content is already in out + 78; this puts the IP and Ethernet headers in front and sends it.
// The header: 0x45 = IP version 4, 20 bytes long. 64 = give up after 64 stops on the way. "kind" = what is inside (17 UDP, 6
// TCP).
void send_ip(u64 kind, u64 from, u64 to, u64 size)
{
    u8 *e = out + 44; u8 *ip = e + 14;
    if (to == 0xffffffff) fill(e, 255, 6); else copy(e, gateway_card, 6);
    copy(e + 6, our_card, 6); put_big16(e + 12, 0x0800);
    fill(ip, 0, 20); ip[0] = 0x45; put_big16(ip + 2, size + 20); ip_count++; put_big16(ip + 4, ip_count); ip[8] = 64;
    ip[9] = (u8)kind;
    put_big32(ip + 12, from); put_big32(ip + 16, to); put_big16(ip + 10, sum_end(sum(ip, 20, 0)));
    send_ethernet(size + 34);
}

// next_ip: the next packet for us of this kind (17 = UDP, 6 = TCP). Leaves its content in "body". Questions about our
// card number are answered on the way.
u8 *body; u64 body_size, body_from;
// Before a packet is believed: is it long enough, is its check sum right, is it for us? If anything is off, it is left out as if
// it never came. Whoever sent it will send it again.
u64 next_ip(u64 kind)
{
    if (!next_packet()) return 0;
    u64 what = big16(packet + 12); u8 *p = packet + 14;
    if (what == 0x0806 && packet_size >= 42) {
        if (gateway && big32(p + 14) == gateway) { copy(gateway_card, p + 8, 6); gateway_known = 1; }
        if (big16(p + 6) == 1 && our_ip && big32(p + 24) == our_ip) {
            u8 card[6]; copy(card, p + 8, 6); arp_send(2, card, big32(p + 14));
        }
        return 0;
    }
    if (what != 0x0800 || packet_size < 34 || p[0] >> 4 != 4 || p[9] != kind) return 0;
    u64 head = (u64)(p[0] & 15) * 4; u64 all = big16(p + 2);
    if (head < 20 || all < head || all + 14 > packet_size || sum_end(sum(p, head, 0)) != 0) return 0;
    if (big16(p + 6) & 0x3fff) return 0;                   // cut into pieces: we never ask for such big ones
    if (our_ip && big32(p + 16) != our_ip) return 0;
    body_from = big32(p + 12); body = p + head; body_size = all - head;
    return 1;
}
