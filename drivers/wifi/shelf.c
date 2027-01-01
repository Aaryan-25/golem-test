// drivers/wifi/shelf.c: Wi-Fi the simple way: what Lantern's page WI-FI asks Golem to do (it stands on drivers/wifi/air.c)
//
// Golem and that page share a small piece of memory, the SHELF. Golem puts the networks on it; the page puts the name you chose
// there, and the password, and calls:
//   wifi state   what is joined and what is remembered (nothing is listened to, so it's there at once)
//   wifi look    listen for ten seconds, and put all networks there. If one was joined, it's joined again afterwards
//   wifi go      join the chosen one, and remember it          wifi drop   forget the chosen one
// THE PASSWORD: it lies on the shelf only until Golem has read it, which is the first thing "wifi go" does. Then its place is
// full of zeros. Names are never shown here, so no report can have them.
//
// The shelf: 0 how many networks (8 bytes)   8 how the last order went: 1 good, 2 the password is wrong, 3 something else (8)
// 16 the chosen name (40)   56 the password (70)   128 what went wrong, in words (120)
//   256 the networks, 48 bytes each: what it is (1), how loud (1; a smaller number is louder), its name (32, and a 0 behind it)
enum { SHELF_MOST = 40, SHELF_EACH = 48, SHELF_LIST = 256, SHELF_HOW = 8, SHELF_NAME = 16, SHELF_PASS = 56, SHELF_WHY = 128 };
// what it is: remembered; joined now; a lock that Golem doesn't know; remembered, but not heard
enum { AIR_KEPT = 1, AIR_JOINED = 2, AIR_CANT = 4, AIR_AWAY = 8 };
u8 *shelf;
// shelf_row: where line i of the shelf lies.
u8 *shelf_row(u64 i) { return shelf + SHELF_LIST + i * SHELF_EACH; }
// shelf_there: the shelf lies between Golem, which joins, and Lantern, which draws the page. Take it once.
u64 shelf_there()
{
    if (!shelf) {
        shelf = take(SHELF_LIST + SHELF_MOST * SHELF_EACH);
        if (shelf) fill(shelf, 0, SHELF_LIST + SHELF_MOST * SHELF_EACH);
    }
    return shelf != 0;
}
// shelf_says: how it's going, and why if it didn't work.
void shelf_says(u64 how, u8 *why)
{
    put64((u64)shelf + SHELF_HOW, how); u64 n = length(why);
    if (n > 110) n = 110;
    copy(shelf + SHELF_WHY, why, n); shelf[SHELF_WHY + n] = 0;
}

// shelf_rank: the joined one stands first, then the remembered ones that are here, then the others, the loudest first; last what
// can't be joined now.
u64 shelf_rank(u8 *e)
{
    u64 r = e[1]; u64 is = e[0]; if (is & AIR_JOINED) return r;
    if (is & AIR_AWAY) return r + 4000;
    if (is & AIR_CANT) return r + 3000;
    if (is & AIR_KEPT) return r + 1000;
    return r + 2000;
}
// shelf_put: one network. The same name again (a box with two bands, or several boxes) is one line: the better one counts.
void shelf_put(u8 *name, u64 n, u64 loud, u64 is)
{
    if (!n || n > 32 || !name[0]) return;
    u8 e[48]; fill(e, 0, 48); e[0] = (u8)is; e[1] = (u8)loud; copy(e + 2, name, n); u64 many = get64((u64)shelf);
    for (u64 i = 0; i < many; i++) if (same(shelf_row(i) + 2, e + 2)) {
        if (shelf_rank(shelf_row(i)) <= shelf_rank(e)) return;
        copy(shelf_row(i), shelf_row(i + 1), (many - i - 1) * SHELF_EACH); many--;
    }
    if (many == SHELF_MOST) { if (shelf_rank(shelf_row(many - 1)) <= shelf_rank(e)) return; many--; }
    u64 at = many;
    while (at && shelf_rank(shelf_row(at - 1)) > shelf_rank(e)) {
        copy(shelf_row(at), shelf_row(at - 1), SHELF_EACH); at--;
    }
    copy(shelf_row(at), e, SHELF_EACH); put64((u64)shelf, many + 1);
}
// shelf_fill: everything Golem knows now. "heard": take the list of the networks around too.
void shelf_fill(u64 heard)
{
    u8 joined[40]; fill(joined, 0, 40); u64 is_in = air_ready(); if (is_in) copy(joined, air_name, 32);
    fill(shelf + SHELF_LIST, 0, SHELF_MOST * SHELF_EACH); put64((u64)shelf, 0);
    if (is_in) { u64 loud = 0; shelf_put(joined, length(joined), loud, AIR_JOINED | AIR_KEPT); }
    if (heard) for (u64 i = 0; i < networks_many; i++) {
        u8 *e = networks + i * N_EACH; u64 is = 0; if (kept_find(e + 10, e[9]) < KEPT_MOST) is = AIR_KEPT;
        // (locks_fit looks there, and a joined network needs its own again)
        u8 was[70]; copy(was, air_locks, 70); fill(air_locks, 0, 70); copy(air_locks, e + 48, 66);
        if (!locks_fit()) is = is | AIR_CANT;
        copy(air_locks, was, 70);
        shelf_put(e + 10, e[9], e[7], is);
    }
    for (u64 i = 0; i < kept_there; i++) shelf_put(kept + i * KEPT_EACH + 1, kept[i * KEPT_EACH], 0, AIR_KEPT | AIR_AWAY);
}
// shelf_best: the loudest box with this name that Golem can join. networks_many = there's none.
u64 shelf_best(u8 *name)
{
    u64 best = networks_many;
    for (u64 i = 0; i < networks_many; i++) {
        u8 *e = networks + i * N_EACH; if (e[9] != length(name) || !same_bytes(e + 10, name, e[9]) || e[48] != 0x30) continue;
        if (best == networks_many || e[7] < networks[best * N_EACH + 7]) best = i;
    }
    return best;
}
// shelf_look: listen. The radio can't listen everywhere and stay joined, so a network that was joined is left for a moment, and
// joined again from the fresh list.
void shelf_look()
{
    u8 was[40]; fill(was, 0, 40); if (air_ready()) copy(was, air_name, 32);
    wf_why = (u8 *)""; u64 heard_ = air_listen();
    if (!heard_ && gave_way) {
        shelf_fill(1); shelf_says(3, (u8 *)"stopped. These were heard so far");
        return;
    }
    if (!heard_) { shelf_fill(0); if (!wf_why[0]) wf_why = (u8 *)"the Wi-Fi chip doesn't answer"; shelf_says(3, wf_why); return; }
    u64 back = networks_many; if (was[0]) back = shelf_best(was); u64 k = kept_find(was, length(was)); shelf_says(1, (u8 *)"");
    if (back < networks_many && k < KEPT_MOST) {
        air_choose(back); copy(air_master, kept + k * KEPT_EACH + 33, 32);
        if (!air_join()) {
            wf_failed(); air_stop();
            shelf_says(3, (u8 *)"the network from before didn't take us back. Enter on it: try again");
        }
    }
    else wf_end();
    shelf_fill(1);
}
// shelf_go: join the chosen one. With a password on the shelf that one counts, else the remembered one.
void shelf_go()
{
    // Take name and password from the shelf, and wipe the password there at once.
    u8 name[40]; u8 p[70]; copy(name, shelf + SHELF_NAME, 40); name[32] = 0;
    copy(p, shelf + SHELF_PASS, 70); fill(shelf + SHELF_PASS, 0, 70); p[64] = 0; u64 m = length(p);
    u64 k = kept_find(name, length(name));
    if (!name[0]) { shelf_says(3, (u8 *)"no network was chosen"); return; }
    if ((m && (m < 8 || m > 63)) || (!m && k == KEPT_MOST)) {
        fill(p, 0, 70); shelf_says(2, (u8 *)"a password has 8 to 63 letters");
        return;
    }
    // Listen: is the network here? A key ends it.
    wf_why = (u8 *)""; u64 heard_ = air_listen();
    if (!heard_ && gave_way) {
        fill(p, 0, 70); shelf_fill(1); shelf_says(3, (u8 *)"stopped");
        return;
    }
    if (!heard_) { fill(p, 0, 70); shelf_fill(0); shelf_says(3, (u8 *)"the Wi-Fi chip doesn't answer. Try once more"); return; }
    // Take the loudest one with this name.
    u64 best = shelf_best(name);
    if (best == networks_many) {
        fill(p, 0, 70); wf_end(); shelf_fill(1);
        shelf_says(3, (u8 *)"it isn't there any more, or too far away");
        return;
    }
    // The key: worked out from the password, or the one we kept.
    air_choose(best);
    if (m) master_key(air_master, p, air_name, length(air_name));
    else copy(air_master, kept + k * KEPT_EACH + 33, 32);
    fill(p, 0, 70);
    // Join. If it worked, it's remembered.
    if (air_join()) {
        u8 master[32]; copy(master, air_master, 32); wifi_left = 0; wf_safe();
        kept_first(air_name, length(air_name), master); fill(master, 0, 32);
        shelf_says(1, (u8 *)"");
        if (!kept_write()) shelf_says(1, (u8 *)"Joined. But it couldn't be kept on the pendrive");
        shelf_fill(1); return;
    }
    // If not: was it the password, or something else?
    u64 wrong = hand_step == 1 && !gave_way; u8 *why = wf_why; wf_failed(); air_stop();
    shelf_fill(1);
    if (wrong) shelf_says(2, (u8 *)"that password isn't right"); else shelf_says(3, why);
}
// shelf_does: one of the four orders. 0 = it's none of them.
u64 shelf_does(u8 *what)
{
    u64 state = same(what, (u8 *)"state"); u64 look = same(what, (u8 *)"look");
    u64 go = same(what, (u8 *)"go"); u64 drop = same(what, (u8 *)"drop");
    if (!state && !look && !go && !drop) return 0;
    if (!shelf_there()) { show_line((u8 *)"wifi: there isn't enough memory"); return 1; }
    alarm_clock(120); if (state) { shelf_says(1, (u8 *)""); shelf_fill(0); }
    way_begin();                                           // any key ends it, and that key still counts
    if (look) shelf_look();
    if (go) shelf_go();
    gives_way = 0; gave_way = 0;
    if (drop) {
        u8 *name = shelf + SHELF_NAME; u64 k = kept_find(name, length(name));
        if (air_on && same(air_name, name)) air_stop();
        shelf_says(1, (u8 *)"");
        if (k < KEPT_MOST) {
            kept_drop(k); kept_write();
        }
        shelf_fill(0);
    }
    alarm_clock(0);
    if (record) {
        show((u8 *)"wifi: networks on the shelf: "); show_number(get64((u64)shelf));
        show((u8 *)", how it went: "); show_number(get64((u64)shelf + SHELF_HOW));
        if (air_ready()) show((u8 *)", joined");
        show((u8 *)"\n");
    }
    return 1;
}
