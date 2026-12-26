// mantle/trials/net.c: testing the network card of a room
// (It goes on in mantle/trials/nasty.c.)
//
// Trying the door (mantle/web/log.c): a page without a room, and nasty packets
//
// Both need no room maker, so they work on any PC: they make only a room's note and its extra memory, and play the room
// themselves.

// nettest_begin: a door without a room behind it: the test plays the room.
u64 nettest_begin()
{
    watch_start(); room_note = 0;
    if (!note_new() || !extra_take()) {
        show_line((u8 *)"net: not enough memory");
        return 0;
    }
    net_put(N_MAY, 1); put64(extra(X_MAY) + MA_INTERNET, 1); net_reset(); door_starts();
    return door_start_memory();
}
// nettest_end: wipe it all.
void nettest_end() { door_stops(); note_wipe(); }
// nettest_ip: show an address.
void nettest_ip(u64 ip) { for (u64 i = 0; i < 4; i++) { show_number(ip >> (24 - i * 8) & 255); if (i < 3) show((u8 *)"."); } }

// net_try: fetch the first page of this place, as a room would, and say how it went. Everything of it goes through the door, and
// is written down.
u64 net_try(u8 *what)
{
    if (!nettest_begin()) return 0;
    if (!*what) what = (u8 *)"example.com";
    u64 t = door_ms();
    if (!outer_ready()) {
        bad((u8 *)"Golem isn't online, or it's too old to carry packets for Mantle"); nettest_end();
        return 0;
    }
    show((u8 *)"  ok    the door is online, after "); show_number(door_ms() - t); show_line((u8 *)" thousandths of a second");
    // an address (four numbers), or a name?
    // Is it an address (only digits and points), or a name?
    u64 ip = 0; u64 i = 0; u64 is_name = 0; while (what[i]) { if (!is_number(what[i]) && what[i] != '.') is_name = 1; i++; }
    if (!is_name) {
        i = 0;
        for (u64 k = 0; k < 4; k++) {
            u64 n = 0;
            while (is_number(what[i])) {
                n = n * 10 + what[i] - '0'; i++;
            }
            ip = ip << 8 | (n & 255);
            if (what[i]) i++;
        }
    }
    // A name: ask for it the way a room would, and wait for the answer.
    else {
        u8 q[300]; fill(q, 0, 300); q[1] = 7; q[2] = 1; q[5] = 1; u64 n = 12; i = 0;
        if (length(what) > 200) {
            nettest_end();
            return 0;
        }
        while (what[i]) {
            u64 j = i;
            while (what[j] && what[j] != '.') j++;
            q[n] = (u8)(j - i); copy(q + n + 1, what + i, j - i); n = n + 1 + j - i; i = j;
            if (what[i]) i++;
        }
        q[n + 2] = 1; q[n + 4] = 1; ask_heard(HOME_ROOM, 1000, HOME_DOOR, q, n + 5); t = door_ms();
        while (q_many && door_ms() - t < 8000) {
            door_beat(); pause(1);
        }
        for (i = 0; i < KNOWN; i++) if (log_known_ip[i] && same(log_known_names + i * NAME_MOST, what)) ip = log_known_ip[i];
        if (!ip) { bad((u8 *)"this name wasn't found"); nettest_end(); return 0; }
        show((u8 *)"  ok    "); show(what); show((u8 *)" is "); nettest_ip(ip); show((u8 *)"\n");
    }
    // Would the door let a room go there?
    u8 *no = door_refuses(ip);
    if (no) {
        show((u8 *)"        refused, as it should be: that's "); show_line(no);
        log_refused(ip, 80, (u8 *)"port ", no); nettest_end();
        return 2;
    }
    // Open a connection, and wait until the other side opens too.
    u64 c = outer_connect(ip, 80, HOME_ROOM, 1001); if (!c) { nettest_end(); return 0; }
    c--; u64 a = c * 2; u64 b = a + 1; t = door_ms();
    while (e_is[b] == E_CALLS && door_ms() - t < 15000) {
        door_beat(); pause(1);
    }
    if (e_is[b] != E_OPEN) { bad((u8 *)"nobody opened there"); nettest_end(); return 0; }
    // we're the room: the question goes into the ring of the outer end, and what comes back is taken out of the inner one's
    e_is[a] = E_OPEN; u8 *r = door_memory + b * RING; r[0] = 0;
    add(r, (u8 *)"GET / HTTP/1.0\r\nHost: "); add(r, what);
    add(r, (u8 *)"\r\nConnection: close\r\n\r\n"); e_have[b] = length(r); c_out[c] = e_have[b];
    u64 all = 0; u64 first = 0; t = door_ms(); while (e_is[b] && door_ms() - t < 60000) {
        door_beat(); u64 n = e_have[a]; u8 *g = door_memory + a * RING + e_first[a];
        if (n > RING - e_first[a]) n = RING - e_first[a];
        if (n && !first) {
            while (first < n && first < 100 && g[first] != 13 && g[first] != 10) first++;
            show((u8 *)"  ok    it says: "); show_n(g, first); show((u8 *)"\n"); first = 1;
        }
        all = all + n; e_first[a] = (e_first[a] + n) % RING; e_have[a] = e_have[a] - n;
        e_next[a] = e_done[a]; e_alive[a] = door_ms(); e_tries[a] = 0;
        if (e_bye_in[b] && !e_have[a]) break;
        if (!n) pause(1);
    }
    show((u8 *)"  ok    "); show_number(all); show((u8 *)" bytes came in, in ");
    show_number(door_ms() - t); show_line((u8 *)" thousandths of a second");
    u64 went = all && e_bye_in[b];
    if (!went) bad((u8 *)"but it didn't come to its end");
    e_bye_wish[b] = 1; e_bye_in[a] = 1; e_bye_done[a] = 1; e_have[a] = 0; t = door_ms();
    while (e_is[b] && !e_bye_done[b] && door_ms() - t < 3000) {
        door_beat(); pause(1);
    }
    if (e_is[a]) door_ends(c, 0);
    nettest_end(); return went;
}
