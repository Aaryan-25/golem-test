// mantle/trials/measure.c: how much slower is a room than the PC itself?
//
// The command is mantle measure. It needs no keys, so it works in a task. It gives the same work to the processor twice: once
// outside, once inside a room, and says both times.
//   a sum          nothing but the processor. A room should lose nothing here: its orders run straight on the processor
//   a copy         8 MB from one place in the memory to another
//   a jumble       one number from each of 8192 pages, in a wild order. Here a room must lose a little: for each page the processor follows two trees, the room's own and the wall's
//   a stop         the room wants something, Mantle answers, the room goes on. Three kinds: a question to the processor (cpuid), an empty port, and the newer interrupt chip
//   a rest         a Linux that waits for a key has nothing to do. Then the PC's processor should rest too (cooler, quieter, and the battery lasts longer). How much of the time does it?
//
// The work is written as the processor reads it, in bytes, because it must be exactly the same outside (64 bits) and inside (32
// bits). Each piece looks at the count of ticks, works, looks again, and leaves both at the place in rbx (the stops: rsi, because
// cpuid needs rbx). Outside it's wrapped, so that it can be called as a function.
// outside: keep three boxes; rbx = where the answers go, rsi = from, rdi = to
u8 m_begin[14] = { 0x53, 0x56, 0x57, 0x48, 0x89, 0xcb, 0x48, 0x89, 0xd6, 0x4c, 0x89, 0xc7, 0xfc, 0x90 };
u8 m_end[4] = { 0x5f, 0x5e, 0x5b, 0xc3 };
u8 m_from[7] = { 0x0f, 0x31, 0x89, 0x03, 0x89, 0x53, 0x04 };      // the ticks before
u8 m_to[8] = { 0x0f, 0x31, 0x89, 0x43, 0x08, 0x89, 0x53, 0x0c };      // the ticks after
// two million times: times 1664525, plus the count
u8 m_sum[26] = { 0xb9, 0x80, 0x84, 0x1e, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0x69, 0xc0, 0x0d, 0x66, 0x19, 0x00, 0x01, 0xc8, 0x83,
    0xe9, 0x01, 0x75, 0xf3, 0x89, 0x43, 0x10 };
u8 m_copy[7] = { 0xb9, 0x00, 0x00, 0x20, 0x00, 0xf3, 0xa5 };      // 8 MB, four bytes at a time (rep movsd)
// a million times: each number says where the next one lies
u8 m_jumble[18] = { 0xb9, 0x40, 0x42, 0x0f, 0x00, 0x31, 0xc0, 0x8b, 0x04, 0x06, 0x83, 0xe9, 0x01, 0x75, 0xf8, 0x89, 0x43, 0x10 };
// The stops: 20000 of each. (Only inside.)
u8 m_stop_a[14] = { 0x0f, 0x31, 0x89, 0x06, 0x89, 0x56, 0x04, 0xbd, 0x20, 0x4e, 0x00, 0x00, 0x90, 0x90 };
// (back to the first of the seven bytes between them)
u8 m_stop_z[14] = { 0x83, 0xed, 0x01, 0x75, 0xf4, 0x0f, 0x31, 0x89, 0x46, 0x08, 0x89, 0x56, 0x0c, 0xf4 };
u8 m_what[7] = { 0x31, 0xc0, 0x0f, 0xa2, 0x90, 0x90, 0x90 };      // cpuid
u8 m_port[7] = { 0xe4, 0xf1, 0x90, 0x90, 0x90, 0x90, 0x90 };      // a port with nothing behind it
u8 m_chip[7] = { 0x31, 0xc0, 0xa3, 0xb0, 0x00, 0xe0, 0xfe };      // "done" to the newer interrupt chip
enum { M_ROOM = 67108864, M_ANSWERS = 0x3000, M_A = 0x1000000, M_B = 0x3000000, M_STOPS = 20000, M_PAGES = 8192 };

u8 m_text[200]; u64 m_size;
// m_add: add orders to the little program that is measured.
void m_add(u8 *b, u64 n) { copy(m_text + m_size, b, n); m_size = m_size + n; }
// m_work: three kinds of work: adding, copying, jumping around in memory.
u8 *m_work(u64 which) { if (which == 0) return m_sum; if (which == 1) return m_copy; return m_jumble; }
// m_work_size: how long each of them is.
u64 m_work_size(u64 which) { if (which == 0) return 26; if (which == 1) return 7; return 18; }
// m_ring: the jumble: a number in each page, which leads to the next one, and after 8192 steps back to the first. (Each time 1229
// times the page before and 4321 more, always within 8192: that rule comes past every page once.)
void m_ring()
{
    for (u64 i = 0; i < M_PAGES; i++) {
        u64 next = (i * 1229 + 4321) % M_PAGES;
        put32(room_at + M_A + i * PAGE + i * 64 % PAGE, next * PAGE + next * 64 % PAGE);
    }
}
// m_ticks: how long it took.
u64 m_ticks(u64 at) { u64 a = get64(at); u64 b = get64(at + 8); if (b <= a) return 0; return b - a; }
// m_inside: this program into the room, and let it run to its end. The answer: how many ticks. 0 = it didn't get to its end.
u64 m_inside()
{
    copy((u8 *)room_at + PAGE, m_text, m_size); fill((u8 *)room_at + M_ANSWERS, 0, 64);
    fill((u8 *)boxes, 0, 128); put64(boxes + 24, M_ANSWERS); put64(boxes + 48, M_A);
    put64(boxes + 56, M_B); note_(R_RIP, PAGE); note_(R_FLAGS, 2);
    alarm_clock(60); room_run(20000); if (ended != E_RESTS) return 0; return m_ticks(room_at + M_ANSWERS);
}
// m_least: three times, and the shortest one counts: the others were disturbed by something.
u64 m_least(u64 a, u64 b) { if (!a || b < a) return b; return a; }
// m_time: show it.
void m_time(u64 t) { show_number(t * 1000 / ticks_ms); show((u8 *)" millionths of a second"); }
// m_compare: the same work outside and in a room, and how much slower that is.
void m_compare(u8 *what, u64 out_, u64 in_)
{
    show((u8 *)"  "); show(what); show((u8 *)" outside "); m_time(out_); show((u8 *)", in a room ");
    m_time(in_);
    if (!out_ || !in_) {
        show_line((u8 *)" (it didn't work)");
        return;
    }
    show((u8 *)": ");
    if (in_ >= out_) {
        show_number((in_ - out_) * 1000 / out_ / 10); show((u8 *)".");
        show_number((in_ - out_) * 1000 / out_ % 10); show_line((u8 *)"% slower");
    } else show_line((u8 *)"not slower");
}
// m_stop: how long does one stop take: out of the room, and in again? The best of three.
u64 m_stop(u8 *what, u8 *middle)
{
    u64 t = 0;
    for (u64 i = 0; i < 3; i++) {
        m_size = 0; m_add(m_stop_a, 14); m_add(middle, 7); m_add(m_stop_z, 14);
        copy((u8 *)room_at + PAGE, m_text, m_size); fill((u8 *)boxes, 0, 128);
        fill((u8 *)room_at + M_ANSWERS, 0, 64); put64(boxes + 48, M_ANSWERS); note_(R_RIP, PAGE);
        note_(R_FLAGS, 2); alarm_clock(60); room_run(20000);
        if (ended != E_RESTS) {
            bad(what);
            return 0;
        }
        t = m_least(t, m_ticks(room_at + M_ANSWERS));
    }
    show((u8 *)"  "); show(what); show((u8 *)" "); show_number(t / M_STOPS); show((u8 *)" ticks, ");
    show_number(t * 1000 / (ticks_ms * (M_STOPS / 1000)));
    show_line((u8 *)" billionths of a second");
    return 1;
}
// m_faults: the jumble and one stop once more, in a room that's protected against two faults of other processors, or not
// (fresh_as in mantle/keeping/fresh.c). The difference is what that costs.
u64 m_faults(u64 as, u8 *what)
{
    fresh_as = as; u64 t = 0; u64 went = 1; show((u8 *)"  "); show_line(what);
    if (!room_make(M_ROOM, m_sum, 0)) { fresh_as = 0; return 0; }
    m_ring();
    for (u64 i = 0; i < 3; i++) {
        m_size = 0; m_add(m_from, 7); m_add(m_jumble, 18); m_add(m_to, 8); m_add((u8 *)"\xf4", 1);
        u64 one = m_inside(); if (!one) went = 0; else t = m_least(t, one);
    }
    show((u8 *)"    the jumble: "); m_time(t); show((u8 *)"\n");
    if (!m_stop((u8 *)"  one stop, a question:", m_what)) went = 0;
    room_end(); fresh_as = 0; return went;
}
// measure_work: the sums, copies and stops.
u64 measure_work()
{
    // (memory that may be run, as in mantle/chips/orders.c)
    u64 code = 0; if (ask(boot, 64, 1, 256, (u64)&code, 0, 0, 0)) return 0;
    if (!room_make(M_ROOM, m_sum, 0)) {
        show_line((u8 *)"The room can't be made."); ask(boot, 72, code, 0, 0, 0, 0, 0);
        return 0;
    }
    m_ring(); u64 went = 1; u8 a[64];
    for (u64 k = 0; k < 3; k++) {
        u64 out_ = 0; u64 in_ = 0;
        for (u64 i = 0; i < 3; i++) {
            m_size = 0; m_add(m_begin, 14); m_add(m_from, 7); m_add(m_work(k), m_work_size(k));
            m_add(m_to, 8); m_add(m_end, 4); copy((u8 *)code, m_text, m_size);
            firmware_function go = (firmware_function)code;
            go((u64)a, room_at + M_A, room_at + M_B, 0, 0, 0, 0, 0, 0, 0);
            out_ = m_least(out_, m_ticks((u64)a));
            m_size = 0; m_add(m_from, 7); m_add(m_work(k), m_work_size(k)); m_add(m_to, 8);
            m_add((u8 *)"\xf4", 1); u64 one = m_inside();
            if (!one) went = 0; else in_ = m_least(in_, one);
            if (k != 1 && get32((u64)a + 16) != get32(room_at + M_ANSWERS + 16)) {
                bad((u8 *)"the room came to another result than Golem"); went = 0;
            }
        }
        if (k == 0) m_compare((u8 *)"a sum:   ", out_, in_);
        if (k == 1) m_compare((u8 *)"a copy:  ", out_, in_);
        if (k == 2) m_compare((u8 *)"a jumble:", out_, in_);
    }
    if (!m_stop((u8 *)"one stop, a question to the processor:  ", m_what)) went = 0;
    if (!m_stop((u8 *)"one stop, an empty port:                ", m_port)) went = 0;
    // the same once more without emptying the processor's scratch places (mantle/keeping/fresh.c): the difference is what that
    // costs. And what it costs when a room begins or ends
    fresh_off = 1; if (!m_stop((u8 *)"the first one, leaving them as they are: ", m_what)) went = 0; fresh_off = 0;
    u64 t = ticks(); fresh_edge(); t = ticks() - t;
    show((u8 *)"  emptying everything between two rooms:    "); m_time(t); show((u8 *)"\n");
    fresh_show();
    put64(room_note + NOTE_KIND, KIND_PC); plugs_start();
    if (!m_stop((u8 *)"one stop, the newer interrupt chip:     ", m_chip)) went = 0;
    room_end(); ask(boot, 72, code, 0, 0, 0, 0, 0);
    if (!m_faults(2, (u8 *)"without the cures for the two faults that older Core processors have:")) went = 0;
    if (!m_faults(1, (u8 *)"with both (small pieces; the first fast store emptied at each way in):")) went = 0;
    if (!m_faults(5, (u8 *)"the same, emptied by reading something else:")) went = 0;
    return went;
}
// measure_rest: start this disk, wait until Linux is up (or so many seconds), and let it wait for a key for two seconds.
// (mantle/making/room.c counts: rest_ticks, the ticks while the processor rested.)
u64 measure_rest(u8 *name, u64 seconds)
{
    u64 t = ticks(); rest_ticks = 0;
    if (!disk_start(name)) {
        room_end();
        return 0;
    }
    u64 up = 0;
    for (u64 i = 0; i < seconds * 10 && !up; i++) {
        room_run(100);
        if (ended != E_HUNG) break;
        alarm_clock(60); up = linux_said((u8 *)"LINUX IS UP");
    }
    show((u8 *)"  the disk "); show(name);
    if (up) show((u8 *)": Linux was up after ");
    else show((u8 *)": nobody said that Linux is up, after ");
    show_number((ticks() - t) / ticks_ms); show_line((u8 *)" thousandths of a second");
    how_it_ended();
    if (ended != E_HUNG) {
        room_end();
        return 0;
    }
    room_run(1000);
    for (u64 i = 0; i < 70; i++) stops_for[i] = 0;
    rest_ticks = 0; t = ticks(); room_run(2000); t = ticks() - t; u64 woke = 0;
    for (u64 i = 0; i < 69; i++) woke = woke + stops_for[i];
    show((u8 *)"  while it waits for a key, the processor rests ");
    show_number(rest_ticks * 100 / t); show((u8 *)"% of the time, and is woken ");
    show_number((stops_for[69] + woke) * ticks_ms * 1000 / t); show_line((u8 *)" times a second");
    if (second_at) {
        u64 asked_ = 0; for (u64 i = 0; i < ASK_KINDS; i++) asked_ = asked_ + hatch_asked[i];
        show((u8 *)"  the second wall stood all the time: "); show_number(asked_);
        show((u8 *)" questions through its hatch, and ");
        show_number(second_calls); show_line((u8 *)" times the PC itself wanted something");
    }
    how_it_ended(); room_end();
    return up;
}
u64 number_in(u8 *words, u64 *at);                         // further down: mantle/begin.c
// measure_command: the words behind "measure": nothing, or the name of a disk and how many seconds it may need.
u64 measure_command(u8 *words)
{
    show_line((u8 *)"Mantle of Lies: how much slower is a room?"); watch_start();
    show((u8 *)"  this processor counts "); show_number(ticks_ms);
    show_line((u8 *)" ticks in a thousandth of a second");
    while (*words == ' ') words++;
    if (!*words) { if (!measure_work()) return 0; return measure_rest((u8 *)"linux", 60); }
    u64 i = 0;
    while (words[i] && words[i] != ' ') i++;
    u64 k = i; u64 seconds = number_in(words, &k); words[i] = 0;
    if (!seconds) seconds = 60;
    return measure_rest(words, seconds);
}
