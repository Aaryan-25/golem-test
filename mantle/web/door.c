// mantle/web/door.c: the door to the internet: what the room and the world say, beat by beat
// (It belongs to mantle/web/log.c, which says what all of it is about.)

// ---- What the room says
// door_start_memory: take the door's memory, once. 0 = there isn't enough.
u64 door_start_memory()
{
    if (door_memory) return 1;
    if (small_side) return 0;                              // (the big side took it before, or there isn't enough)
    door_memory = (u8 *)pages_for(DOOR_MEMORY);
    if (!door_memory) return 0;
    log_known_names = door_memory + ENDS * RING;
    return 1;
}
// door_hears: a packet came through the cable. Everything in it is looked at before it's believed; what isn't right is left out,
// as if it never came.
void door_hears(u8 *f, u64 size)
{
    if (size < 14 || size > 1514 || f[6] & 1 || !door_start_memory()) return;
    u64 what = net_two(f + 12); u8 *a = f + 14; copy(door_room, f + 6, 6);
    if (what == 0x0806) {
        if (size >= 42 && net_two(a) == 1 && net_two(a + 2) == 0x0800 && a[4] == 6 && a[5] == 4 && net_two(a + 6) == 1
            && net_four(a + 24) == HOME_DOOR && !(a[8] & 1)) arp_says(0, a, HOME_DOOR);
        return;
    }
    if (what != 0x0800 || !ip_good(f, size)) return;
    u64 near = in_from >> 8 == 0x0a0002 && in_from != HOME_DOOR && in_from != HOME_ALL; u64 ours = in_to == HOME_DOOR;
    if (in_kind == 17) {
        if (in_size < 8 || net_two(in_at + 4) < 8 || net_two(in_at + 4) > in_size) return;
        u64 n = net_two(in_at + 4) - 8; u64 from = net_two(in_at); u64 to = net_two(in_at + 2);
        if (net_two(in_at + 6) && inner_sum(17, in_from, in_to, in_at, n + 8)) return;
        if (to == 67 && (in_to == 0xffffffff || ours)) { address_asked(in_at + 8, n); return; }
        if (!near) return;
        if (to == 53 && (ours || !door_refuses(in_to))) { ask_heard(in_from, from, in_to, in_at + 8, n); return; }
        // (shouting to everybody in its little network: nobody is there. Every system does that all the time, so it isn't written
        // down)
        if (in_to == 0xffffffff || in_to == HOME_ALL || in_to >> 28 == 14 || ours) return;
        loose_from_room(in_from, from, in_to, to, in_at + 8, n); return;
    }
    if (!near) return;
    if (in_kind == 6) {
        if (in_size >= 20 && !inner_sum(6, in_from, in_to, in_at, in_size)) tcp_from_room(in_from, in_to, in_at, in_size);
        return;
    }
    if (in_kind == 1) {
        if (in_size < 8 || in_at[0] != 8 || in_size > 1480) return;
        if (!ours) { log_refused(in_to, 0, (u8 *)"ping", (u8 *)"the door only answers for itself"); return; }
        u8 *p = door_f + F_IN; copy(p, in_at, in_size); p[0] = 0; net_two_put(p + 2, 0);
        net_two_put(p + 2, door_sum_end(door_sum(p, in_size, 0)));
        ip_sends(0, 1, HOME_DOOR, in_from, in_size);
        return;
    }
    if (in_kind != 2) log_refused(in_to, in_kind, (u8 *)"kind ", (u8 *)"only connections, names and loose messages go through");
}

// ---- What the world says
// outer_hears: a packet came from the world. Which of the door's parts is it for? What nobody asked for is dropped.
void outer_hears(u8 *f, u64 size)
{
    if (size < 14 || size > 1600 || !door_memory) return;
    u64 what = net_two(f + 12); u8 *a = f + 14;
    // (Golem can't answer for itself while we're here)
    if (what == 0x0806) { if (size >= 42 && net_two(a + 6) == 1 && net_four(a + 24) == our_ip_) arp_says(1, a, our_ip_); return; }
    if (what != 0x0800 || !ip_good(f, size) || in_to != our_ip_) return;
    if (in_kind == 6 && in_size >= 20) {
        u64 from = net_two(in_at); u64 to = net_two(in_at + 2); if (inner_sum(6, in_from, in_to, in_at, in_size)) return;
        for (u64 i = 1; i < ENDS; i = i + 2) if (e_is[i] && e_as_port[i] == to && e_port[i] == from && e_ip[i] == in_from) {
            end_hears(i, in_at, in_size);
            return;
        }
        return;
    }
    if (in_kind != 17 || in_size < 8 || net_two(in_at + 4) < 8 || net_two(in_at + 4) > in_size) return;
    u64 n = net_two(in_at + 4) - 8; u64 from = net_two(in_at); u64 to = net_two(in_at + 2);
    if (net_two(in_at + 6) && inner_sum(17, in_from, in_to, in_at, n + 8)) return;
    if (in_from == names_ip && from == 53) for (u64 i = 0; i < ASKS; i++) if (q_on[i] && q_our_port[i] == to && n >= 12
        && net_two(in_at + 8) == q_our[i]) {
        ask_came(i, in_at + 8, n);
        return;
    }
    for (u64 i = 0; i < TALKS; i++) if (u_on[i] && u_our[i] == to && u_ip[i] == in_from && u_to[i] == from && n <= 1472) {
        u_last[i] = door_ms(); u_back[i] = u_back[i] + n; copy(door_f + 42, in_at + 8, n);
        udp_sends(0, in_from, from, u_from[i], u_port[i], n);
        return;
    }
}

// ---- Beat by beat
// HOW OFTEN DO WE LOOK? With Wi-Fi, looking costs a few millionths of a second: the chip lays everything into memory by itself,
// and Golem only looks there. (Until 24 December it waited 5 thousandths each time, in case something would still come. The room
// stood still meanwhile, up to a third of its time.) With a phone it's still like that: there the firmware has to ask over the
// USB cable.
//   something went out or came in just now (300 thousandths)   each thousandth of a second
//   an answer may still come (up to two seconds)               each 4
//   a connection is open, but silent                           each 10. The first packet after a silence comes so much later at most
//   nobody talks to anybody                                    twice a second
// And whatever a visit cost, the room gets at least as much time before the next one, and while it's silent ten times as much;
// unless the room rests anyway, and something was just there.
u64 outer_last, outer_took, looks_last, log_last;          // when the last visit ended, and how long it took (both in ticks)
// door_nap: how many thousandths of a second may Mantle sleep at most, until the door has to look again? 0 = the door doesn't
// mind. (mantle/making/room.c)
u64 door_nap()
{
    if (!net_on() || (!c_many && !q_many && !u_many)) return 0;
    u64 quiet_ = door_ms() - outer_heard; if (quiet_ < 300) return 1;
    if (quiet_ < 2000) return 4;
    return 10;
}
// door_beat: do what is due: listen at both sides, send again what got lost, end what is too old.
void door_beat()
{
    u64 now = door_ms(); if (!door_memory) return;
    if (outer_on) {
        u64 nap = door_nap(); u64 every = nap * ticks_ms; u64 least = outer_took; if (!nap) every = 500 * ticks_ms;
        if (nap == 10) least = outer_took * 10;
        if (nap == 1 && chip(C_RESTS)) least = 0;
        if (every < least) every = least;
        u64 t = ticks(); if (t - outer_last >= every) {
            // everything that's there, but not longer than 4 thousandths of a second: the room wants to read it too
            for (u64 k = 0; k < 64 && ticks() - t < ticks_ms * 4; k++) {
                u64 n = outer_next();
                if (!n) break;
                outer_heard = door_ms(); outer_hears(outer_frame, n);
            }
            outer_last = ticks(); outer_took = outer_last - t;
        }
    }
    if (c_many) for (u64 i = 0; i < ENDS; i++) if (e_is[i]) end_looks(i);
    if (now - looks_last < 100) return;
    looks_last = now;
    if (q_many) for (u64 i = 0; i < ASKS; i++) if (q_on[i] && now - q_when[i] > 1500) {
        if (q_tries[i] < 4) { outer_ask_name(i); continue; }
        q_on[i] = 0; q_many--; u8 *q = q_what + i * 300; ask_read(q, q_long[i]);
        ask_answers(q_from[i], q_port[i], q_as[i], q_its[i], q, q_long[i], 2, 0, 0);
        ask_line((u8 *)"(nobody answered)");
    }
    if (u_many) for (u64 i = 0; i < TALKS; i++) if (u_on[i] && now - u_last[i] > 60000) talk_ends(i);
    if (u_many) for (u64 i = 0; i < TALKS; i++) if (u_on[i] && now - u_told_at[i] >= TELLS_EACH) talk_tells(i);
    if (pace_left && now - pace_from > 10000) pace_ends();
    if (log_size() > L_ROOM * 3 / 4 && now - log_last > 10000) { log_last = now; log_writes(); }
}
// door_all_end: every connection ends, and gets its line.
void door_all_end(u8 *why)
{
    for (u64 c = 0; c < DOOR_MOST; c++) if (e_is[c * 2]) door_ends(c, why);
    for (u64 i = 0; i < TALKS; i++) if (u_on[i]) talk_ends(i);
    for (u64 i = 0; i < ASKS; i++) q_on[i] = 0;
    q_many = 0; pace_ends();
}
// door_starts: the room begins, goes on, or was switched on again.   door_stops: it stands still, or ends (mantle/making/room.c):
// everything is said and written down, and the memory wiped.
void door_starts()
{
    if (door_memory) door_all_end((u8 *)"the room started again");
    names_forgotten(); outer_on = 0; outer_looked = 0;
}
// door_stops: the room waits or ends: end all connections, and wipe the door's memory.
void door_stops()
{
    if (!net_on()) return;
    if (door_memory) {
        door_all_end((u8 *)"the room stands still, or ended"); pages_give((u64)door_memory, DOOR_MEMORY);
        door_memory = 0;
        for (u64 i = 0; i < KNOWN; i++) log_known_ip[i] = 0;
        names_forgotten();
    }
    log_writes(); outer_on = 0;
}
enum { SHOW_MOST = 30000 };                                // so many letters of it at most: about 400 lines, to scroll through
// door_show: the last lines of the newest list on the pendrive.
void door_show()
{
    u8 best[80]; best[0] = 0; u64 folder = open((u8 *)"mantle\\net", 1, 0, 0);
    if (folder) {
        while (next_in(folder)) {
            u64 n = length(found);
            if (n > 40 || n < 5 || !same(found + n - 4, (u8 *)".txt")) continue;
            u64 i = 0;
            while (found[i] && found[i] == best[i]) i++;
            if (found[i] > best[i]) copy(best, found, n + 1);
        }
        close(folder);
    }
    if (!best[0]) { show_line((u8 *)"No room has been on the internet yet."); return; }
    u8 t[120]; t[0] = 0; add(t, (u8 *)"mantle\\net\\"); add(t, best); u8 *f = read_file(t);
    u64 n = file_size;
    if (!f) {
        show_line((u8 *)"The list can't be read.");
        return;
    }
    show((u8 *)"What went through the door, the last of it ("); show(t); show_line((u8 *)"):");
    u64 from = 0;
    if (n > SHOW_MOST) {
        from = n - SHOW_MOST;
        while (from < n && f[from - 1] != 10) from++;
    }
    // (only ordinary letters and the line ends. The door writes nothing else; but a file can be changed)
    for (u64 i = from; i < n; i++) if (f[i] != 13) {
        if (f[i] != 10 && (f[i] < 32 || f[i] > 126)) f[i] = '?';
        show_n(f + i, 1);
    }
    give(f);
}
