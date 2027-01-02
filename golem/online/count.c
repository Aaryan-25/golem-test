// golem/online/count.c: counting what really leaves, and what really comes
// (It belongs to golem/online/way.c; the table itself is explained in golem/traffic.c.)
//
// The last spot before the driver calls count_packet: send_ethernet (golem/online/packets.c) for the phone, air_send
// (drivers/wifi/air.c) for the Wi-Fi, and next_packet for both ways in. A packet is counted only after the driver took it. Its
// size is that of the Ethernet packet, its top part included: as somebody at the cable would count it.
//
// WHAT COMES FROM OUTSIDE IS A STRANGER'S WORD. Every size in a packet is measured against how many bytes really came, before
// anything behind it is read. A name gets only letters that can't do anything.

// count_ticks: when was that? The processor's own clock; Eye reads the same one.
u64 orders_start(); // further down: golem/seal/dice.c: the processor's orders that C can't say
u64 ticks(); // further down: carapace/health/check.c
u64 count_ticks() { if (!orders_start()) return 0; return ticks(); }
u64 count_guest;                                           // 1 = this packet is a room's (golem/open/mantle.c)
// count_clean: a text for the table: what isn't an ordinary letter of a name becomes a ?.
void count_clean(u8 *t)
{
    for (u64 i = 0; t[i]; i++) if (t[i] <= ' ' || t[i] > 126 || t[i] == '|' || t[i] == '\\' || t[i] == '/') t[i] = '?';
}
// count_who: who sends just now: the command or task that works, or the room.
void count_who(u8 *to)
{
    fill(to, 0, TR_WHO_MOST + 1); if (!count_guest) { ear_text(to, ear_who, 15); return; }
    add(to, (u8 *)"room "); ear_text(to + 5, (u8 *)(ears + EAR_GUEST), TR_WHO_MOST - 5); count_clean(to + 5);
    if (!to[5]) add(to, (u8 *)"?");
}
// count_others: this shelf is full: the row that carried the least goes into "others". Its place is the answer.
u64 count_others(u64 t, u64 shelf)
{
    u64 first = shelf_first(shelf); u64 least = first + 1; u64 best = 0xffffffffffffffff;
    for (u64 i = first + 1; i < shelf_end(shelf); i++) {
        u64 r = traffic_row(t, i); if (!get64(r + TR_FLAGS)) return i;
        u64 size = get64(r + TR_OUT) + get64(r + TR_IN); if (size < best) { best = size; least = i; }
    }
    u64 to = traffic_row(t, first); u64 r = traffic_row(t, least); put64(to + TR_FLAGS, TF_USED | TF_OTHERS);
    put64(to + TR_OUT, get64(to + TR_OUT) + get64(r + TR_OUT)); put64(to + TR_IN, get64(to + TR_IN) + get64(r + TR_IN));
    put64(to + TR_CALLS, get64(to + TR_CALLS) + get64(r + TR_CALLS));
    if (get64(r + TR_LAST) > get64(to + TR_LAST)) put64(to + TR_LAST, get64(r + TR_LAST));
    fill((u8 *)r, 0, TR_SIZE); return least;
}
// count_named: the name that this address had last, for this shelf. 0 = nobody asked for one.
u64 count_named(u64 t, u64 shelf, u64 ip)
{
    u64 next = get64(t + T_NEXT_NAME);
    for (u64 k = 0; k < TN_MOST; k++) {                    // (the newest first)
        u64 n = t + T_NAMES + (next + TN_MOST - 1 - k) % TN_MOST * TN_SIZE;
        if (get64(n + TN_IP) == ip && get64(n + TN_SHELF) == shelf + 1) return n + TN_NAME;
    }
    return 0;
}
// count_new: a new row on this shelf.
u64 count_new(u64 t, u64 shelf, u64 kind, u64 ip, u64 port)
{
    u64 r = traffic_row(t, count_others(t, shelf)); put64(r + TR_FLAGS, TF_USED); put64(r + TR_KIND, kind); put64(r + TR_IP, ip);
    put64(r + TR_PORT, port); if (shelf != SHELF_UNASKED) count_who((u8 *)r + TR_WHO);
    u64 name = 0; if (kind < 256) name = count_named(t, shelf, ip);
    if (name) ear_text((u8 *)r + TR_NAME, (u8 *)name, TR_NAME_MOST);
    return r;
}
// count_name: this address belongs to this name. Rows that are there already get it too.
void count_name(u64 t, u64 shelf, u64 ip, u8 *name)
{
    u64 had = count_named(t, shelf, ip); if (!had || !same((u8 *)had, name)) {
        u64 next = get64(t + T_NEXT_NAME) % TN_MOST; u64 n = t + T_NAMES + next * TN_SIZE;
        put64(t + T_NEXT_NAME, (next + 1) % TN_MOST);
        fill((u8 *)n, 0, TN_SIZE); put64(n + TN_IP, ip); put64(n + TN_SHELF, shelf + 1);
        ear_text((u8 *)n + TN_NAME, name, TR_NAME_MOST);
    }
    for (u64 i = shelf_first(shelf) + 1; i < shelf_end(shelf); i++) {
        u64 r = traffic_row(t, i); if (!get64(r + TR_FLAGS) || get64(r + TR_IP) != ip || get64(r + TR_KIND) > 255) continue;
        u8 *is = (u8 *)r + TR_NAME; if (same(is, name)) continue;
        if (*is) put64(r + TR_FLAGS, get64(r + TR_FLAGS) | TF_NAMES);
        ear_text(is, name, TR_NAME_MOST);
    }
}
// count_answer: an answer about a name passes by (d, n bytes): which name was asked for, and which addresses does it have? The
// question stands in it again, so nothing has to be remembered. Anything that isn't just as it should be: it's left alone.
void count_answer(u64 t, u64 shelf, u8 *d, u64 n)
{
    if (n < 12 || !(d[2] & 128) || big16(d + 4) != 1) return;
    u8 name[260]; u64 k = 0; u64 i = 12;
    while (i < n && d[i]) {
        u64 l = d[i]; if (l > 63 || i + 1 + l >= n || k + l + 1 > 255) return;
        if (k) { name[k] = '.'; k++; }
        for (u64 j = 0; j < l; j++) { name[k] = lower(d[i + 1 + j]); if (!name[k]) name[k] = '?'; k++; }
        i = i + 1 + l;
    }
    name[k] = 0; i = i + 5; if (!k || i > n) return;
    // (too long for the table: the end says whose name it is)
    u8 *from = name; if (k > TR_NAME_MOST) { from = name + k - TR_NAME_MOST; from[0] = '.'; from[1] = '.'; }
    count_clean(from);
    for (u64 many = big16(d + 6); many > 0; many--) {
        while (i < n && d[i] && d[i] < 192) i = i + d[i] + 1;                              // whose answer: skipped
        if (i >= n) return;
        if (d[i] >= 192) i = i + 2; else i++;
        if (i + 10 > n) return;
        u64 kind = big16(d + i); u64 size = big16(d + i + 8); i = i + 10; if (i + size > n) return;
        if (kind == 1 && size == 4) count_name(t, shelf, big32(d + i), from);
        i = i + size;
    }
}
// count_find: the row this packet belongs to. "way": 0 = out, 1 = in. What comes in belongs to whoever asked there: the same
// place, and best also the same port of ours. It can still come when a room is over, and Golem listens again. A row that isn't
// there yet is made.
u64 count_last;                                            // the row of the packet before: mostly it's the same
u64 count_find(u64 t, u64 way, u64 kind, u64 ip, u64 port, u64 ours)
{
    u64 shelf = SHELF_GOLEM; if (count_guest) shelf = SHELF_ROOMS;
    u8 who[32]; if (!way) count_who(who);
    u64 best = 0; u64 good = 0;
    for (u64 k = 0; k < shelf_end(SHELF_ROOMS); k++) {
        u64 i = k; if (!k) i = count_last;                 // (the first look)
        if ((k && i == count_last) || i == shelf_first(shelf_of(i))) continue;
        u64 r = traffic_row(t, i); if (!get64(r + TR_FLAGS)) continue;
        if (get64(r + TR_IP) != ip || get64(r + TR_PORT) != port || get64(r + TR_KIND) != kind) continue;
        if (!way) { if (shelf_of(i) == shelf && same((u8 *)r + TR_WHO, who)) { count_last = i; return r; } continue; }
        u64 is = 1; if (shelf_of(i) == shelf) is = 2;
        if (get64(r + TR_OURS) == ours) is = is + 2;
        if (is == 4) { count_last = i; return r; }
        if (is > good) { good = is; best = i; }
    }
    if (good) return traffic_row(t, best);
    if (!way) return count_new(t, shelf, kind, ip, port);
    // Nobody asked for it. What counts then is the port at which it knocked.
    for (u64 i = shelf_first(SHELF_UNASKED) + 1; i < T_MOST; i++) {
        u64 r = traffic_row(t, i); if (get64(r + TR_FLAGS) && get64(r + TR_IP) == ip && get64(r + TR_PORT) == ours
            && get64(r + TR_KIND) == kind) return r;
    }
    return count_new(t, SHELF_UNASKED, kind, ip, ours);
}
// count_packet: this Ethernet packet left (way 0), or came in (way 1).
void count_packet(u8 *e, u64 size, u64 way)
{
    u64 t = traffic_table(); if (!t || size < 14) return;
    u64 kind = big16(e + 12); u64 ip = 0; u64 port = 0; u64 ours = 0; u64 flags = 0; u8 *p = e + 14; u64 body_ = 0;
    if (kind == 0x0800 && size >= 34 && p[0] >> 4 == 4) {
        u64 head = (u64)(p[0] & 15) * 4; kind = p[9]; ip = big32(p + 16); if (way) ip = big32(p + 12);
        u64 whole = !(big16(p + 6) & 0x1fff) && head >= 20;         // (a later piece of a big one has no ports in it)
        if (whole && (kind == 6 || kind == 17) && size >= 14 + head + 8) {
            port = big16(p + head + 2); ours = big16(p + head); if (way) { u64 x = port; port = ours; ours = x; }
            if (kind == 6 && size >= 14 + head + 20) flags = p[head + 13];
            if (kind == 17) body_ = 14 + head + 8;
        }
        // (our address comes from somebody else than the one we asked: everybody)
        if (kind == 17 && port == 67) ip = 0xffffffff;
    }
    else if (kind == 0x0800) kind = 0xffff;                // it says it's IP, and isn't
    u64 now = count_ticks(); u64 was = ears_hold();
    u64 r = count_find(t, way, kind, ip, port, ours); u64 at = T_OUT; if (way) at = T_IN;
    put64(t + at, get64(t + at) + size); put64(t + at + 16, get64(t + at + 16) + 1);
    put64(t + T_CHANGES, get64(t + T_CHANGES) + 1);
    u64 col = TR_OUT; if (way) col = TR_IN;
    put64(r + col, get64(r + col) + size); put64(r + TR_LAST, now);
    if (!way) put64(r + TR_OURS, ours);
    if (!way && (flags & 18) == 2) put64(r + TR_CALLS, get64(r + TR_CALLS) + 1);           // "may I begin?"
    if (way && flags & 4) put64(r + TR_FLAGS, get64(r + TR_FLAGS) | TF_REFUSED);           // "go away"
    u64 shelf = shelf_of((r - t - T_ROWS) / TR_SIZE);
    if (way && body_ && port == 53 && shelf != SHELF_UNASKED) count_answer(t, shelf, e + body_, size - body_);
    ears_free(was);
}
// count_unsent: the driver didn't take it. It isn't counted as gone, but it's said that there were such ones.
void count_unsent()
{
    u64 t = traffic_table(); if (t) put64(t + T_UNSENT, get64(t + T_UNSENT) + 1);
}
