// mantle/web/names.c: the door to the internet: names (DNS)
// (It belongs to mantle/web/log.c, which says what all of it is about.)

// ---- Names (DNS)
// The room asks us, whoever it believes it asks. We ask the real one, and give back only addresses, and only such as the room may
// go to.
enum { ASKS = 16 };
u64 q_on[16]; u64 q_its[16]; u64 q_port[16]; u64 q_from[16]; u64 q_as[16]; u64 q_our[16];
u64 q_our_port[16]; u64 q_when[16]; u64 q_tries[16]; u64 q_long[16];
u8 q_what[4800];                                           // the questions, as they were asked, 300 bytes for each
u64 q_many; u8 ask_name_[256];
// ask_read: the question's name, from its pieces, as people write it. The answer: how long the question is (0 = it isn't a decent
// name). Letters, digits, - and _: nothing else is a name.
u64 ask_read(u8 *q, u64 size)
{
    u64 i = 0; u64 k = 0; while (i < size && q[i]) {
        u64 n = q[i]; if (n > 63 || i + n + 1 >= size || k + n + 1 > 253) return 0; if (k) { ask_name_[k] = '.'; k++; }
        for (u64 j = 1; j <= n; j++) {
            u64 l = lower(q[i + j]);
            if (!(l >= 'a' && l <= 'z') && !is_number(l) && l != '-' && l != '_') return 0;
            ask_name_[k] = (u8)l; k++;
        }
        i = i + n + 1;
    }
    ask_name_[k] = 0; if (!k || i + 5 > size) return 0; return i + 5;
}
// THE LAST ANSWERS ARE KEPT for a minute, or shorter if they say so themselves: a page of today asks for the same few names again
// and again. The room still gets each answer from here, and each one is still written down. All of it is forgotten when the room
// stands still, or the laptop goes online again.
// how long the question is (0 = nothing here), until when it's good, how many addresses, and which. (The questions: behind the
// names in door_memory)
u64 k_long[16]; u64 k_until[16]; u64 k_many[16]; u64 k_ips[128]; u64 k_next;
u64 ask_life = 60;                                         // how many seconds the room may keep the next answer
// names_forgotten: forget all answers that were kept.
void names_forgotten() { for (u64 i = 0; i < KEEPS; i++) k_long[i] = 0; }
// k_what: the question to a name that we still remember.
u8 *k_what(u64 i) { return log_known_names + KNOWN * NAME_MOST + i * 300; }
// name_keeps: remember an answer for at most a minute, so that the room needn't wait each time.
void name_keeps(u8 *q, u64 n, u64 *ips, u64 many, u64 life)
{
    if (life > 60) life = 60;
    if (!life || !many || n > 300) return;
    u64 i = k_next % KEEPS; k_next++; k_long[i] = n; k_until[i] = door_ms() + life * 1000;
    k_many[i] = many; copy(k_what(i), q, n);
    for (u64 k = 0; k < many; k++) k_ips[i * 8 + k] = ips[k];
}
// name_kept: which one is about this question, and still good? KEEPS = none. (What may not be told is looked at anew: the laptop
// may be in another network by now)
u64 name_kept(u8 *q, u64 n)
{
    u64 i = 0; while (i < KEEPS && !(k_long[i] == n && door_ms() < k_until[i] && same_bytes(k_what(i), q, n))) i++;
    if (i < KEEPS) for (u64 k = 0; k < k_many[i]; k++) if (door_refuses(k_ips[i * 8 + k])) { k_long[i] = 0; return KEEPS; }
    return i;
}
// ask_answers: the answer for the room: its question again, and these addresses. how: 0 fine, 1 "I don't understand", 2 "I can't
// now", 3 "there's no such name".
void ask_answers(u64 ip, u64 port, u64 as, u64 its, u8 *q, u64 n, u64 how, u64 *ips, u64 many)
{
    u8 *d = door_f + 42; fill(d, 0, 12); net_two_put(d, its); d[2] = 0x81; d[3] = (u8)(0x80 | how); if (n) d[5] = 1;
    d[7] = (u8)many; copy(d + 12, q, n); u64 k = 12 + n;
    for (u64 i = 0; i < many; i++) {
        net_two_put(d + k, 0xc00c); net_two_put(d + k + 2, 1); net_two_put(d + k + 4, 1);
        net_four_put(d + k + 6, ask_life); net_two_put(d + k + 10, 4);
        net_four_put(d + k + 12, ips[i]); k = k + 16;
    }
    udp_sends(0, as, 53, ip, port, k);
}
// outer_ask_name: send question i on to the one who knows names.
void outer_ask_name(u64 i)
{
    u8 *d = door_f + 42; fill(d, 0, 12); net_two_put(d, q_our[i]); d[2] = 1; d[5] = 1;
    copy(d + 12, q_what + i * 300, q_long[i]); q_when[i] = door_ms(); q_tries[i] = q_tries[i] + 1;
    udp_sends(1, our_ip_, q_our_port[i], names_ip, 53, 12 + q_long[i]);
    // (for Eye: once for each question, not for each time it's sent again)
    if (q_tries[i] == 1) { ask_read(q_what + i * 300, q_long[i]); heard_question(ask_name_); }
}
// ask_line: a line in the log about a name.
void ask_line(u8 *what)
{
    if (!log_begin()) return;
    log_add((u8 *)"name  "); log_add(ask_name_); log_add((u8 *)"  "); log_add(what); log_end();
}
// ask_heard: an answer about a name came in. Is it one that was really asked for?
void ask_heard(u64 from, u64 port, u64 as, u8 *d, u64 n)
{
    if (n < 17 || d[2] & 0x80) return;                     // (that's no question)
    u64 its = net_two(d); u64 long_ = 0; if (net_two(d + 4) == 1 && !(d[2] & 0x78)) long_ = ask_read(d + 12, n - 12);
    if (!long_) { ask_answers(from, port, as, its, d, 0, 1, 0, 0); return; }
    // (another kind of question than "which address?": "there's nothing about that")
    u64 kind = net_two(d + 12 + long_ - 4);
    if (kind != 1 || net_two(d + 12 + long_ - 2) != 1) {
        ask_answers(from, port, as, its, d + 12, long_, 0, 0, 0);
        return;
    }
    // it's asking again, and we're on it
    for (u64 i = 0; i < ASKS; i++) if (q_on[i] && q_its[i] == its && q_port[i] == port) return;
    u64 kept_ = name_kept(d + 12, long_); if (kept_ < KEEPS && outer_ready() && !door_too_much()) {
        kept_ = name_kept(d + 12, long_); if (kept_ < KEEPS) {      // (once more: outer_ready can forget them all)
            ask_life = (k_until[kept_] - door_ms()) / 1000 + 1;
            ask_answers(from, port, as, its, d + 12, long_, 0, k_ips + kept_ * 8, k_many[kept_]);
            ask_life = 60;
            log_must(); log_add((u8 *)"name  "); log_add(ask_name_); log_add((u8 *)"  is");
            for (u64 k = 0; k < k_many[kept_]; k++) {
                log_add((u8 *)" "); log_ip(k_ips[kept_ * 8 + k]);
                log_known_put(k_ips[kept_ * 8 + k], ask_name_);
            }
            log_add((u8 *)" (known already)"); log_end();
            return;
        }
    }
    u64 i = 0; while (i < ASKS && q_on[i]) i++;
    if (i == ASKS || !outer_ready() || door_too_much()) {
        ask_answers(from, port, as, its, d + 12, long_, 2, 0, 0);
        if (i < ASKS) ask_line((u8 *)"(not asked: we aren't online, or it's too much at once)");
        return;
    }
    q_on[i] = 1; q_many++; q_its[i] = its; q_port[i] = port; q_from[i] = from; q_as[i] = as;
    q_our[i] = door_random() & 0xffff; q_our_port[i] = 20000 + door_random() % 20000;
    q_tries[i] = 0; q_long[i] = long_; copy(q_what + i * 300, d + 12, long_); outer_ask_name(i);
}
// ask_came: the answer to question i. Its addresses are picked out; names in it are skipped (golem/online/way.c explains how they
// are written).
void ask_came(u64 i, u8 *d, u64 n)
{
    u64 ips[8]; u64 many = 0; u64 home = 0; u8 *q = q_what + i * 300; ask_read(q, q_long[i]);
    if (n < 12 + q_long[i] || !(d[2] & 0x80) || net_two(d + 4) != 1 || !same_bytes(d + 12, q, q_long[i])) return;
    u64 how = d[3] & 15; if (how && how != 3) how = 2;
    u64 left = net_two(d + 6); u64 k = 12 + q_long[i]; u64 life = 60;
    while (left && k + 11 < n && many < 8) {
        while (k < n && d[k] && d[k] < 192) k = k + d[k] + 1;
        if (k < n && d[k] >= 192) k = k + 2; else k++;
        if (k + 10 > n) break;
        u64 kind = net_two(d + k); u64 size = net_two(d + k + 8); if (net_four(d + k + 4) < life) life = net_four(d + k + 4);
        k = k + 10; if (k + size > n) break;
        if (kind == 1 && size == 4) {
            u64 ip = net_four(d + k);
            if (door_refuses(ip)) home = ip; else {
                ips[many] = ip; many++; log_known_put(ip, ask_name_);
            }
        }
        k = k + size; left--;
    }
    // Nothing to tell? Then always say "there's no such name". Otherwise the room could find out which things are in the home
    // network (the list still says what it really was)
    if (!many && !how) how = 3;
    if (!home && !how) name_keeps(q, q_long[i], ips, many, life);
    q_on[i] = 0; q_many--; ask_answers(q_from[i], q_port[i], q_as[i], q_its[i], q, q_long[i], how, ips, many); log_must();
    log_add((u8 *)"name  "); log_add(ask_name_); log_add((u8 *)"  is");
    for (k = 0; k < many; k++) {
        log_add((u8 *)" "); log_ip(ips[k]);
    }
    if (home) {
        log_add((u8 *)" (not told: "); log_ip(home);
        log_add((u8 *)", because it's in the home network)");
    } else if (!many) log_add((u8 *)" not known");
    log_end();
}
