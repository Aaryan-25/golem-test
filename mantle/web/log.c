// mantle/web/log.c: the door to the internet: its small tools, and what is written down
// (It goes on in mantle/web/outer.c, mantle/web/lines.c, mantle/web/names.c, mantle/web/loose.c, mantle/web/door.c.)
//
// The one door to the internet, and it writes down everything
//
// The cable of the room's network card (mantle/web/net.c) ends here. The room believes it's in a small network of its own, as at
// home: it is 10.0.2.20, and there's a box, 10.0.2.1, that gives it this address, knows names, and leads to the internet. That
// box is this script. There's nobody else in that network.
//
// THE ROOM NEVER TOUCHES THE REAL NETWORK. Not one of its packets goes out as it is. When it asks for a connection, the door
// looks at it, makes a connection of its own to that place, and carries only the bytes in it from one to the other. So there are
// always two connections: room to door, and door to the world. When it asks for a name, the door asks for it.
//
// WHAT IS REFUSED: every address that isn't out in the world: the home network, this laptop, the box at home that leads to the
// internet (door_may_go has the list). Only addresses of the internet as it always was (4 bytes; IPv6 isn't answered at all), and
// only connections (TCP), names, and loose messages (UDP). Nobody outside can open a connection to the room.
//
// WHAT IS WRITTEN DOWN: one line for each connection, name, loose talk and refusal: when, name, address, port, how many bytes
// there and back. The lines lie in the room's extra memory while it runs, and go to the pendrive when it stands still, ends, or
// when there are many: mantle\net\DATE.txt, one file for each room.
// NOTHING GOES THROUGH THAT CAN'T BE WRITTEN DOWN. If the pendrive is full, or the room has filled four lists of a million
// letters, or it wants more than 200 things in ten seconds, the door stays shut for anything new (door_too_much).
//
// THE OUTER SIDE. Golem owns the phone and the Wi-Fi. Mantle has no driver for them, and no copy of Golem's internet scripts: it
// asks Golem, which waits underneath, to carry a packet out, or to give it the next one that came (golem/open/mantle.c:
// carry_packets).
// So both ways work, there's never a second driver talking to the same chip, and nothing of Golem's own (the token, the
// Wi-Fi's key) comes along: It knows only four words: are we online, only look if we are, take this packet (it can say "not
// now"), is there a packet.
//
// WHEN THE ROOM STANDS STILL (Esc, a save), its connections end: the world doesn't wait. The room notices that as when somebody
// pulls the cable for a moment.
//
// Numbers on the internet have their biggest part first (golem/online/way.c explains that, and what ARP, IP, UDP, DHCP, DNS and
// TCP are).

// net_two: two bytes, big end first, as the internet writes them.
u64 net_two(u8 *p) { return (u64)p[0] << 8 | p[1]; }
// net_four: four bytes.
u64 net_four(u8 *p) { return net_two(p) << 16 | net_two(p + 2); }
// net_two_put: write two.
void net_two_put(u8 *p, u64 n) { p[0] = (u8)(n >> 8); p[1] = (u8)n; }
// net_four_put: write four.
void net_four_put(u8 *p, u64 n) { net_two_put(p, n >> 16); net_two_put(p + 2, n); }
// net_behind: how far is number a behind number b? The numbers of bytes begin again at 0 after 4 billion, so more than half of
// that means: it's before it.
u64 net_behind(u64 a, u64 b) { return (a - b) & 0xffffffff; }
enum { HALF_WAY = 0x7fffffff };
// door_sum: add up a piece for the internet's checksum.
u64 door_sum(u8 *p, u64 n, u64 s)
{
    u64 i = 0;
    while (i + 1 < n) {
        s = s + net_two(p + i); i = i + 2;
    }
    if (i < n) s = s + ((u64)p[i] << 8);
    return s;
}
// door_sum_end: fold the sum and turn it round.
u64 door_sum_end(u64 s) { while (s >> 16) s = (s & 0xffff) + (s >> 16); return s ^ 0xffff; }
// door_ms: the time, in thousandths of a second
u64 door_ms() { return ticks() / ticks_ms; }
u64 door_mix;
// door_random: a number by chance. Hard to guess is enough here; it locks nothing.
u64 door_random() { door_mix = (door_mix ^ ticks()) * 6364136223846793005 + 1442695040888963407; return door_mix >> 31; }

// 10.0.2.1, 10.0.2.20, and 10.0.2.255 = everybody in it. (ffffffff = everybody anywhere)
enum { HOME_DOOR = 0x0a000201, HOME_ROOM = 0x0a000214, HOME_ALL = 0x0a0002ff };
u8 door_card[6] = { 0x00, 0x1d, 0x0f, 0x3c, 0x51, 0x9a };      // the number of the box's own card, as the room sees it
u8 door_room[6];                                           // the room's: from the last packet it sent

u64 door_cut;  // 1 = the cable to the world is cut, and nothing is written: for mantle/trials/net.c

// ---- What is written down
// In the extra memory: how many letters there are, and how many of them are on the pendrive already; the name of the file; then
// the text.
enum { L_SIZE_ = N_LOG, L_KEPT = N_LOG + 8, L_LOST = N_LOG + 16, L_FILES = N_LOG + 24, L_NAME = N_LOG + 32, L_TEXT = N_LOG + 128,
    L_ROOM = 40000, L_PACE = 200, L_MOST = 4 };
u8 log_line[900]; u64 log_long;                                 // the line being made
u64 pace_from, pace_many, pace_left;  // not more than 200 lines in ten seconds, or a room could fill the pendrive with them
// log_add: add a text to the line that is being written.
void log_add(u8 *t) { while (*t && log_long < 880) { log_line[log_long] = *t; log_long++; t++; } log_line[log_long] = 0; }
// log_number: a number into the door's log.
void log_number(u64 n) { u8 t[30]; t[0] = 0; add_number(t, n, 0); log_add(t); }
// log_ip: an internet address into the log.
void log_ip(u64 ip) { for (u64 i = 0; i < 4; i++) { log_number(ip >> (24 - i * 8) & 255); if (i < 3) log_add((u8 *)"."); } }
// log_size: how long the list of the internet is. (It may come from a save, so it's looked at every time.)
u64 log_size() { u64 n = net_is(L_SIZE_); if (n > L_ROOM) n = 0; return n; }
// log_loaded: a room came back out of a file, and lines for the list came along. Only what the door itself saw may go into the
// list on the pendrive, and who knows what somebody wrote into that file? So everything that came along counts as written
// already.
// (A room that stands still has written its lines before it's saved, so usually nothing is lost. If some weren't written, the
// list says that there's something missing.)
void log_loaded()
{
    u64 n = log_size(); if (net_is(L_KEPT) < n) net_put(L_LOST, net_is(L_LOST) + 1);
    net_put(L_SIZE_, n); net_put(L_KEPT, n);
}
// log_writes: put what isn't on the pendrive yet behind what is there. If the pendrive is full, the lines stay here as long as
// there's room.
// log_name_good: may a log file have this name? Only a date and a time.
u64 log_name_good(u8 *n)
{
    u64 i = 0;
    while (i < 25 && (is_number(n[i]) || n[i] == '-' || n[i] == '_')) i++;
    return i > 9 && i < 25 && !n[i];
}
// log_places: which file it is, and how many were filled, is only for the big side of the second wall to say. 0 = remember it, 1
// = put it back (mantle/walls/second.c, second_places).
u8 log_kept[48];
void log_places(u64 back)
{
    u8 *p = (u8 *)extra(L_FILES); if (back) copy(p, log_kept, 48); else copy(log_kept, p, 48);
}
// log_writes: the log goes to its file. That file only ever gets longer.
void log_writes()
{
    if (small_side) { hatch(ASK_LOG, 0, 0, 0); return; }
    u64 n = log_size(); u64 kept = net_is(L_KEPT); if (kept > n) kept = n;
    if (door_cut) kept = n;
    if (kept == n) { net_put(L_KEPT, n); return; }
    u8 *name = (u8 *)extra(L_NAME); u8 t[80]; if (!log_name_good(name)) { fill(name, 0, 40); add_date(name); }
    t[0] = 0; add(t, (u8 *)"mantle\\net\\"); add(t, name); add(t, (u8 *)".txt");
    u8 *old = read_file(t); u64 m = file_size;
    if (!old) m = 0;
    // a full file, and it was the last one it may fill: from here on nothing more is written. (Everything that goes out is
    // refused by now, see door_too_much. Without this line, a room that only did refused things could fill the whole pendrive)
    if (m > 1000000 && net_is(L_FILES) >= L_MOST) { give(old); net_put(L_KEPT, n); return; }
    // a full file: begin another
    if (m > 1000000) {
        net_put(L_FILES, net_is(L_FILES) + 1); give(old); old = 0; m = 0; fill(name, 0, 40);
        add_date(name); t[0] = 0; add(t, (u8 *)"mantle\\net\\"); add(t, name); add(t, (u8 *)".txt");
    }
    u8 *all = take(m + n - kept + 100); if (!all) { give(old); return; }
    copy(all, old, m);
    if (net_is(L_LOST)) {
        copy(all + m, (u8 *)"(some lines are missing here: the pendrive was full, or they came out of a save)\r\n", 82);
        m = m + 82;
    }
    copy(all + m, (u8 *)extra(L_TEXT) + kept, n - kept); make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\net");
    if (write_file(t, all, m + n - kept)) { net_put(L_KEPT, n); net_put(L_LOST, 0); }
    give(all); give(old);
}
// log_begin: a new line, with the time in front. 0 = too many lines lately: this one is only counted.   log_must: the same, for
// things that were let through: those always get a line.   log_end: it's done: into the memory with it.
// log_new: begin a line, with the time in front.
void log_new() { log_long = 0; u8 t[60]; t[0] = 0; time_says(t); log_add(t); log_add((u8 *)"  "); }
// log_end: the line is finished. If the place in memory gets full, its older half is written away.
void log_end()
{
    log_add((u8 *)"\r\n"); u64 n = log_size(); u8 *t = (u8 *)extra(L_TEXT);
    if (n + log_long > L_ROOM) {
        // full: the older half goes. (It's on the pendrive now, or there was no room there)
        log_writes(); u64 half = n / 2; while (half < n && t[half - 1] != 10) half++;
        u64 kept = net_is(L_KEPT); if (kept > n) kept = n;
        if (kept < half) net_put(L_LOST, net_is(L_LOST) + 1);
        copy(t, t + half, n - half); n = n - half; if (kept > half) kept = kept - half; else kept = 0;
        net_put(L_KEPT, kept);
    }
    copy(t + n, log_line, log_long); net_put(L_SIZE_, n + log_long);
}
// pace_ends: ten seconds are over: say how many things were too many to write down.
void pace_ends()
{
    u64 n = pace_left; pace_left = 0; pace_many = 0; pace_from = door_ms();
    if (n) {
        heard_noise(); log_new(); log_add((u8 *)"and "); log_number(n);
        log_add((u8 *)" more things in ten seconds: too many to write each of them down");
        log_end();
    }
}
// log_begin: begin a line. 0 = there were too many already, it's only counted.
u64 log_begin()
{
    if (door_ms() - pace_from > 10000) pace_ends();
    if (pace_many >= L_PACE) {
        pace_left++;
        return 0;
    }
    pace_many++; log_new();
    return 1;
}
// log_must: begin a line that has to be written, however many there were.
void log_must() { log_new(); }
// door_too_much: may one more thing go through? The answer is why not, or 0. If it may, it's counted: it will get its line when
// it's over.
u8 *door_too_much()
{
    if (net_is(L_LOST)) return (u8 *)"the pendrive is full, so it couldn't be written down";
    if (net_is(L_FILES) >= L_MOST) return (u8 *)"this room has filled its lists";
    if (door_ms() - pace_from > 10000) pace_ends();
    if (pace_many >= L_PACE) return (u8 *)"too much in ten seconds";
    pace_many++; return 0;
}

// THE NAMES the room asked for, so that a line can say more than a number: the last 64, each with the address it got.
enum { KNOWN = 64, NAME_MOST = 256 };
u64 log_known_ip[64]; u64 log_known_next; u8 *log_known_names;         // (in door_memory)
// log_known_put: remember which address belongs to this name.
void log_known_put(u64 ip, u8 *name)
{
    u64 i = 0; while (i < KNOWN && log_known_ip[i] != ip) i++;
    if (i == KNOWN) { i = log_known_next % KNOWN; log_known_next++; }
    log_known_ip[i] = ip; copy(log_known_names + i * NAME_MOST, name, NAME_MOST);
}
// log_place: the name of this address, or the address itself, for Eye (mantle/keeping/heard.c).
u8 log_place_[64];
u8 *log_place(u64 ip)
{
    log_place_[0] = 0; for (u64 i = 0; i < KNOWN; i++) if (log_known_ip[i] == ip) {
        ear_text(log_place_, log_known_names + i * NAME_MOST, 50); return log_place_;
    }
    for (u64 i = 0; i < 4; i++) { add_number(log_place_, ip >> (24 - i * 8) & 255, 0); if (i < 3) add(log_place_, (u8 *)"."); }
    return log_place_;
}
// log_who: which name belongs to this address? The room asked for it before.
void log_who(u64 ip)
{
    for (u64 i = 0; i < KNOWN; i++) if (log_known_ip[i] == ip) {
        log_add(log_known_names + i * NAME_MOST); log_add((u8 *)"  ");
        return;
    }
    log_add((u8 *)"(no name)  ");
}
