// mantle/web/lines.c: the door to the internet: connections (TCP)
// (It belongs to mantle/web/log.c, which says what all of it is about.)

// ---- Connections (TCP)
// Up to 32 connections. Each has two ENDS: number 2c looks to the room, 2c+1 out into the world. Both work the same way, so it's
// written only once.
// Every end has a ring of 128 KB: the bytes it still has to send, or that were sent and aren't confirmed yet. What one end hears,
// goes into the ring of the other one. If that is full, the end says "I have no room now", and the other side waits. So nothing
// gets lost, and nobody can make Golem take more memory.
// WHY SO BIG? Whoever sends may only have as many bytes on the way as we have room for. If an answer takes a tenth of a second,
// 16 KB mean 160 KB a second, however fast the line is.
// "I have so much room" is a number of two bytes, so 64 KB at most. For more, both sides agree at the beginning to count in
// bigger steps: ours are of 4 bytes (WIDE = 2: shifted twice).
// ONE GOT LOST: what came behind it is kept already, at its right place in the ring (end_holds), and only the lost one has to
// come again, not all of them.
enum { DOOR_MOST = 32, ENDS = 64, RING = 131072, WIDE = 2, HOLDS = 4, KEEPS = 16,
    DOOR_MEMORY = 64 * 131072 + 64 * 256 + 16 * 300 };
// no connection; the room waits until we're through; we called; we said "yes, come"; open
enum { E_NOT = 0, E_WAITS = 1, E_CALLS = 2, E_SAYS_YES = 3, E_OPEN = 4 };
enum { T_FIN = 1, T_SYN = 2, T_RST = 4, T_PSH = 8, T_ACK = 16 };
u8 *door_memory;                                           // all the rings, then the names
u64 e_is[64]; u64 e_ip[64]; u64 e_port[64];                // how it stands; who is at the other side
u64 e_as_ip[64]; u64 e_as_port[64];                        // and as whom we talk to him
u64 e_first[64]; u64 e_have[64];                           // the ring: where it begins, how many bytes are in it
// numbers of bytes: everything before this is confirmed; the next to send; the furthest that was ever sent
u64 e_done[64]; u64 e_next[64]; u64 e_top[64];
u64 e_heard[64]; u64 e_told[64];                           // the next one we expect; and up to which number we said we have room
// in which steps the other side counts its room, plus 1 (0 = in single bytes, and we too); how many packets we haven't confirmed
// yet
u64 e_wide[64]; u64 e_owes[64];
// four for each end: from which number to which one something is there already, behind a gap. The same number twice = nothing
u64 h_from[256]; u64 h_to[256];
// how much room the other side has, its biggest piece, and how much we dare to have on the way
u64 e_room[64]; u64 e_piece[64]; u64 e_speed[64];
// it said goodbye; we have to say it once the ring is empty; ours was heard
u64 e_bye_in[64]; u64 e_bye_wish[64]; u64 e_bye_done[64];
// when we last sent something new, how long until we send it again, how often we did, when it last spoke, and how often it said
// the same
u64 e_when[64]; u64 e_wait[64]; u64 e_tries[64]; u64 e_alive[64]; u64 e_same[64];
u64 c_out[32]; u64 c_back[32]; u64 c_since[32]; u64 c_many;  // bytes there and back, since when, how many connections there are
u64 door_port;                                             // our last own port number

// holds_none: forget what came too early: nothing is there behind a gap.
void holds_none(u64 i) { for (u64 k = i * HOLDS; k < i * HOLDS + HOLDS; k++) h_to[k] = h_from[k]; }
// end_says: one packet: these flags, from this number on, n bytes from the ring ("at" bytes behind its beginning).
// how much room we can say we have
// end_room: how many bytes we can still take, as the other side must be told.
u64 end_room(u64 i) { u64 n = RING - e_have[i ^ 1]; if (e_wide[i]) return n >> WIDE << WIDE; if (n > 65535) n = 65535; return n; }
// end_says: send something from one end of a connection. The door is a whole end of its own on both sides: nothing passes through
// as it came.
u64 end_says(u64 i, u64 flags, u64 number, u64 at, u64 n)
{
    u8 *t = door_f + F_IN; u64 head = 20; u64 room_ = end_room(i); if (flags & T_SYN && room_ > 65535) room_ = 65535;
    fill(t, 0, 28); net_two_put(t, e_as_port[i]); net_two_put(t + 2, e_port[i]);
    net_four_put(t + 4, number);
    if (flags & T_ACK) net_four_put(t + 8, e_heard[i]);
    // (the steps: we offer them, or the room did)
    if (flags & T_SYN) {
        t[20] = 2; t[21] = 4; net_two_put(t + 22, 1460 - (i & 1) * 100); head = 24;
        if (e_wide[i] || !(flags & T_ACK)) {
            t[24] = 1; t[25] = 3; t[26] = 3; t[27] = WIDE; head = 28;
        }
    }
    t[12] = (u8)(head * 4); t[13] = (u8)flags; net_two_put(t + 14, room_);
    if (e_wide[i] && !(flags & T_SYN)) net_two_put(t + 14, room_ >> WIDE);
    u8 *ring = door_memory + i * RING; at = (e_first[i] + at) % RING; u64 one = RING - at; if (one > n) one = n;
    copy(t + head, ring + at, one); copy(t + head + one, ring, n - one);
    net_two_put(t + 16, inner_sum(6, e_as_ip[i], e_ip[i], t, head + n));
    if (!ip_sends(i & 1, 6, e_as_ip[i], e_ip[i], head + n)) return 0;
    if (flags & T_ACK) { e_told[i] = (e_heard[i] + room_) & 0xffffffff; e_owes[i] = 0; }
    return 1;
}
// tcp_no: "there's no such connection", as an answer to this packet.
void tcp_no(u64 side, u64 from, u64 to, u8 *t, u64 size)
{
    if (t[13] & T_RST) return;
    u8 a[20]; fill(a, 0, 20); copy(a, t + 2, 2); copy(a + 2, t, 2); a[12] = 80;
    if (t[13] & T_ACK) {
        copy(a + 4, t + 8, 4); a[13] = T_RST;
    } else {
        net_four_put(a + 8, net_four(t + 4) + size + (t[13] >> 1 & 1) + (t[13] & 1));
        a[13] = T_RST | T_ACK;
    }
    net_two_put(a + 16, inner_sum(6, to, from, a, 20)); copy(door_f + F_IN, a, 20); ip_sends(side, 6, to, from, 20);
}
// end_new: an end begins.
void end_new(u64 i, u64 is, u64 ip, u64 port, u64 as_ip, u64 as_port)
{
    e_is[i] = is; e_ip[i] = ip; e_port[i] = port; e_as_ip[i] = as_ip; e_as_port[i] = as_port;
    e_first[i] = 0; e_have[i] = 0; u64 n = door_random() & 0xffffffff; e_done[i] = n; e_next[i] = n;
    e_top[i] = n; e_heard[i] = 0; e_told[i] = 0; e_wide[i] = 0; e_owes[i] = 0; holds_none(i);
    e_room[i] = 0; e_piece[i] = 536; e_speed[i] = 5360; e_bye_in[i] = 0; e_bye_wish[i] = 0;
    e_bye_done[i] = 0; e_when[i] = door_ms(); e_wait[i] = 300 + (i & 1) * 700; e_tries[i] = 0;
    e_alive[i] = e_when[i]; e_same[i] = 0;
}
// door_tells: for Eye: what went there and back since the last time it was told. Asked for every minute (end_looks), and at the
// end:
// so a connection that never ends can't stay unseen.
enum { TELLS_EACH = 60000 };
u64 c_told_out[32]; u64 c_told_back[32]; u64 c_told_at[32];
void door_tells(u64 c)
{
    u64 b = c * 2 + 1; u8 *name = log_place(e_ip[b]); u64 gave = c_out[c] - c_told_out[c]; u64 got = c_back[c] - c_told_back[c];
    if (gave) heard_place((u8 *)"gave to", name, e_port[b], gave);
    if (got) heard_place((u8 *)"got from", name, e_port[b], got);
    c_told_out[c] = c_out[c]; c_told_back[c] = c_back[c]; c_told_at[c] = door_ms();
}
// door_ends: this connection is over. "why" goes into the line; 0 = it ended as it should. Whoever still believes in it is told.
void door_ends(u64 c, u8 *why)
{
    u64 a = c * 2; u64 b = a + 1; if (!e_is[a]) return;
    if (!e_bye_done[a] || !e_bye_in[a]) { u64 n = e_next[a]; if (e_is[a] == E_WAITS) n = 0; end_says(a, T_RST | T_ACK, n, 0, 0); }
    if (e_is[b] == E_OPEN && (!e_bye_done[b] || !e_bye_in[b])) end_says(b, T_RST | T_ACK, e_next[b], 0, 0);
    e_is[a] = E_NOT; e_is[b] = E_NOT; c_many--; door_tells(c); log_must();
    log_who(e_ip[b]); log_ip(e_ip[b]); log_add((u8 *)"  port "); log_number(e_port[b]);
    log_add((u8 *)"  sent "); log_number(c_out[c]); log_add((u8 *)"  got "); log_number(c_back[c]);
    log_add((u8 *)"  in "); log_number((door_ms() - c_since[c] + 500) / 1000); log_add((u8 *)" s");
    if (why) {
        log_add((u8 *)"  ("); log_add(why); log_add((u8 *)")");
    }
    log_end();
}
// end_pump: send what can be sent: not more than the other side has room for, and not more than we dare. 1 = something went.
u64 end_pump(u64 i)
{
    u64 went = 0; if (e_is[i] != E_OPEN) return 0;
    for (u64 k = 0; k < 32; k++) {
        // (all of it is on its way, with the goodbye)
        u64 flying = net_behind(e_next[i], e_done[i]); if (flying > e_have[i]) break;
        u64 left = e_have[i] - flying; u64 may = e_room[i]; if (may > e_speed[i]) may = e_speed[i];
        if (may > flying) may = may - flying; else may = 0;
        u64 n = left; if (n > e_piece[i]) n = e_piece[i];
        if (n > may) n = may;
        u64 bye = e_bye_wish[i] && !e_bye_done[i] && n == left; if (!n && !bye) break;
        if (n < left && n < e_piece[i] && flying) break;   // only a crumb fits: wait until it's worth it
        u64 flags = T_ACK; if (n == left) flags = flags | T_PSH;
        if (bye) flags = flags | T_FIN;
        if (!end_says(i, flags, e_next[i], flying, n)) break;
        if (!flying) e_when[i] = door_ms();
        e_next[i] = (e_next[i] + n + bye) & 0xffffffff;
        if (net_behind(e_next[i], e_done[i]) > net_behind(e_top[i], e_done[i])) e_top[i] = e_next[i];
        went = 1; if (bye) break;
    }
    return went;
}
// end_learns: what the first packet of the other side says about it: its biggest piece, and in which steps it counts its room
void end_learns(u64 i, u8 *t, u64 head)
{
    u64 k = 20; e_piece[i] = 536; e_wide[i] = 0;
    while (k + 1 < head && t[k]) {
        if (t[k] == 1) {
            k++; continue;
        }
        u64 n = t[k + 1];
        if (n < 2 || k + n > head) break;
        if (t[k] == 2 && n == 4) e_piece[i] = net_two(t + k + 2);
        if (t[k] == 3 && n == 3) {
            e_wide[i] = t[k + 2] + 1;
            if (e_wide[i] > 15) e_wide[i] = 15;
        }
        k = k + n;
    }
    u64 most = 1460 - (i & 1) * 100; if (e_piece[i] > most) e_piece[i] = most;
    if (e_piece[i] < 100) e_piece[i] = 100;
    e_speed[i] = e_piece[i] * 10;
}
// end_holds: these bytes begin "gap" bytes behind the next one we expect. Into the ring with them, there where they'll belong,
// and it's noted from where to where they go. What touches becomes one.
void end_holds(u64 i, u8 *p, u64 n, u64 gap)
{
    u64 j = i ^ 1; u64 free_ = RING - e_have[j]; if (gap >= free_) return;
    if (n > free_ - gap) n = free_ - gap;
    u64 a = gap; u64 b = gap + n; u64 k = i * HOLDS; u64 end = k + HOLDS; u64 to = end;
    while (k < end) {
        u64 x = net_behind(h_from[k], e_heard[i]); u64 y = net_behind(h_to[k], e_heard[i]); if (x == y) { to = k; k++; continue; }
        if (a > y || b < x) { k++; continue; }
        if (x < a) a = x;
        if (y > b) b = y;
        h_to[k] = h_from[k]; k = i * HOLDS;
    }
    if (to == end) return;                                 // four gaps already: then this one has to come again
    h_from[to] = (e_heard[i] + a) & 0xffffffff; h_to[to] = (e_heard[i] + b) & 0xffffffff;
    u8 *ring = door_memory + j * RING; u64 at = (e_first[j] + e_have[j] + gap) % RING; u64 one = RING - at; if (one > n) one = n;
    copy(ring + at, p, one); copy(ring, p + one, n - one);
}
// end_takes: so many bytes arrived, and in order.
void end_takes(u64 i, u64 n)
{
    e_have[i ^ 1] = e_have[i ^ 1] + n; e_heard[i] = (e_heard[i] + n) & 0xffffffff;
    if (i & 1) c_back[i / 2] = c_back[i / 2] + n; else c_out[i / 2] = c_out[i / 2] + n;
}
// end_closes: did that close a gap? Then what was kept behind it counts now too.   The answer: 1 = there's still a gap.
u64 end_closes(u64 i)
{
    u64 k = i * HOLDS; u64 end = k + HOLDS; u64 left = 0; while (k < end) {
        u64 x = net_behind(h_from[k], e_heard[i]); u64 y = net_behind(h_to[k], e_heard[i]); if (x == y) { k++; continue; }
        if (x && x < HALF_WAY) { left = 1; k++; continue; }
        h_to[k] = h_from[k]; k++; if (y < HALF_WAY && y <= RING - e_have[i ^ 1]) { end_takes(i, y); k = i * HOLDS; left = 0; }
    }
    return left;
}
// end_hears: a packet for this end came: its flags, what it confirms, and the bytes in it.
void end_hears(u64 i, u8 *t, u64 size)
{
    u64 j = i ^ 1; u64 head = (u64)(t[12] >> 4) * 4; if (size < 20 || head < 20 || head > size) return;
    u64 flags = t[13]; u64 number = net_four(t + 4); u64 ack = net_four(t + 8); u8 *p = t + head;
    u64 n = size - head; u64 now = door_ms();
    if (e_is[i] == E_WAITS) { if (flags & T_RST) door_ends(i / 2, (u8 *)"the room gave up"); return; }
    if (e_is[i] == E_CALLS) {
        if (!(flags & T_ACK) || ack != ((e_done[i] + 1) & 0xffffffff)) return;
        if (flags & T_RST) { door_ends(i / 2, (u8 *)"refused there"); return; }
        if (!(flags & T_SYN)) return;
        e_heard[i] = (number + 1) & 0xffffffff; e_done[i] = ack; e_next[i] = ack; e_top[i] = ack;
        e_room[i] = net_two(t + 14); end_learns(i, t, head); e_is[i] = E_OPEN; e_tries[i] = 0;
        e_wait[i] = 1000; e_alive[i] = now; end_says(i, T_ACK, ack, 0, 0);
        // the world said yes: now the room gets its yes
        e_is[j] = E_SAYS_YES; e_when[j] = now; e_alive[j] = now; end_says(j, T_SYN | T_ACK, e_done[j], 0, 0); return;
    }
    if (flags & T_RST) { if (net_behind(number, e_heard[i]) <= RING) door_ends(i / 2, (u8 *)"cut off"); return; }
    if (flags & T_SYN) {
        if (e_is[i] == E_SAYS_YES) end_says(i, T_SYN | T_ACK, e_done[i], 0, 0);
        else end_says(i, T_ACK, e_next[i], 0, 0);
        return;
    }
    if (!(flags & T_ACK)) return;
    if (e_is[i] == E_SAYS_YES) {
        if (ack != ((e_done[i] + 1) & 0xffffffff)) return;
        e_done[i] = ack; e_next[i] = ack; e_top[i] = ack; e_is[i] = E_OPEN; e_tries[i] = 0;
        e_wait[i] = 300;
    }
    u64 its_room = net_two(t + 14); if (e_wide[i]) its_room = its_room << (e_wide[i] - 1);
    // what does it confirm?
    // (something we never sent)
    u64 d = net_behind(ack, e_done[i]); u64 most = net_behind(e_top[i], e_done[i]); if (d > most && d < HALF_WAY) return;
    e_alive[i] = now;
    if (!d && most && !n && !(flags & T_FIN) && its_room == e_room[i]) {
        // the same again, three times: then one got lost on the way, and those behind it arrived. Don't wait for the alarm: go
        // back at once
        e_same[i] = e_same[i] + 1;
        if (e_same[i] == 3) {
            e_next[i] = e_done[i]; e_speed[i] = e_speed[i] / 2;
            if (e_speed[i] < e_piece[i] * 2) e_speed[i] = e_piece[i] * 2;
            e_when[i] = now;
        }
    } else if (d) e_same[i] = 0;
    if (d && d <= most) {
        u64 bytes = d; if (bytes > e_have[i]) { bytes = e_have[i]; e_bye_done[i] = 1; }
        e_first[i] = (e_first[i] + bytes) % RING; e_have[i] = e_have[i] - bytes;
        if (net_behind(ack, e_next[i]) < HALF_WAY) e_next[i] = ack;
        e_done[i] = ack; e_tries[i] = 0; e_wait[i] = 300 + (i & 1) * 700; e_when[i] = now;
        if (e_speed[i] < RING) e_speed[i] = e_speed[i] + e_piece[i];
    }
    if (d <= most) e_room[i] = its_room;
    // what is new in it? Each second packet is confirmed at once, a single one at the next beat (end_looks). But if something is
    // missing, or came twice, the other side should know it now.
    u64 answer = 0; u64 at_once = 0;
    if (n || flags & T_FIN) {
        answer = 1; if (flags & T_FIN || number != e_heard[i]) at_once = 1;
        // (it says again what we know: only the rest counts)
        u64 old = net_behind(e_heard[i], number);
        if (old && old <= RING) {
            if (old >= n) {
                p = p + n; n = 0;
                if (old > n + (size - head)) flags = flags & 254;
            } else {
                p = p + old; n = n - old;
            }
            number = e_heard[i];
        }
        if (number == e_heard[i] && !e_bye_in[i]) {
            u64 free_ = RING - e_have[j]; u64 take_ = n; if (take_ > free_) take_ = free_;
            u8 *ring = door_memory + j * RING; u64 at = (e_first[j] + e_have[j]) % RING;
            u64 one = RING - at;
            if (one > take_) one = take_;
            copy(ring + at, p, one); copy(ring, p + one, take_ - one); end_takes(i, take_);
            if (take_ == n && flags & T_FIN) {
                e_heard[i] = (e_heard[i] + 1) & 0xffffffff; e_bye_in[i] = 1; e_bye_wish[j] = 1;
                holds_none(i);
            }
            else if (end_closes(i)) at_once = 1;
        } else if (n && !e_bye_in[i]) end_holds(i, p, n, net_behind(number, e_heard[i]));
    }
    end_pump(j);
    if (!end_pump(i) && answer) {
        e_owes[i] = e_owes[i] + 1;
        if (at_once || e_owes[i] > 1) end_says(i, T_ACK, e_next[i], 0, 0);
    }
    if (e_bye_in[i] && e_bye_done[i] && e_bye_in[j] && e_bye_done[j]) door_ends(i / 2, 0);
}
// end_looks: from time to time: does something have to be sent again, or is it over?
void end_looks(u64 i)
{
    u64 now = door_ms(); u64 c = i / 2; u64 late = now - e_when[i] > e_wait[i]; if (!e_is[i] || e_is[i] == E_WAITS) return;
    if (i & 1 && now - c_told_at[c] >= TELLS_EACH) door_tells(c);
    if (e_is[i] == E_CALLS || e_is[i] == E_SAYS_YES) {
        if (!late) return;
        e_tries[i] = e_tries[i] + 1; if (e_tries[i] > 4) { door_ends(c, (u8 *)"no answer"); return; }
        e_when[i] = now; e_wait[i] = e_wait[i] * 2; u64 flags = T_SYN; if (e_is[i] == E_SAYS_YES) flags = T_SYN | T_ACK;
        end_says(i, flags, e_done[i], 0, 0); return;
    }
    u64 flying = net_behind(e_next[i], e_done[i]);
    if (late && (flying || e_have[i])) {
        // it wasn't confirmed: go back, and more slowly. (If the other side has no room: only try with one byte, as long as it
        // still talks)
        if (e_room[i]) { e_tries[i] = e_tries[i] + 1; e_speed[i] = e_piece[i]; } else e_room[i] = 1;
        if (e_tries[i] > 8) { door_ends(c, (u8 *)"it stopped answering"); return; }
        e_next[i] = e_done[i]; e_when[i] = now; e_wait[i] = e_wait[i] * 2; if (e_wait[i] > 8000) e_wait[i] = 8000;
    }
    // something isn't confirmed yet; or there's a lot more room again than we said
    end_pump(i); u64 more = net_behind(e_heard[i] + end_room(i), e_told[i]);
    if (e_owes[i] || (more >= RING / 4 && more < HALF_WAY && !e_bye_in[i])) end_says(i, T_ACK, e_next[i], 0, 0);
    u64 quiet_ = now - e_alive[i];
    if (quiet_ > 1800000 || (quiet_ > 60000 && (e_bye_in[i] || e_bye_wish[i] || e_have[i]))) door_ends(c,
        (u8 *)"nobody spoke any more");
}
// log_refused: write down what wasn't let through, and why.
void log_refused(u64 ip, u64 port, u8 *how, u8 *why)
{
    if (!log_begin()) return;
    heard_place((u8 *)"was refused", log_place(ip), port, 0); log_add((u8 *)"REFUSED  ");
    log_who(ip); log_ip(ip); log_add((u8 *)"  "); log_add(how);
    if (port) log_number(port);
    log_add((u8 *)"  ("); log_add(why); log_add((u8 *)")"); log_end();
}

// outer_connect: begin a connection to this place. The answer is its number plus 1, 0 = all 32 are used. "room_ip", "room_port":
// who in the room wants it.
u64 outer_connect(u64 ip, u64 port, u64 room_ip, u64 room_port)
{
    u64 c = 0; while (c < DOOR_MOST && e_is[c * 2]) c++;
    if (c == DOOR_MOST) return 0;
    if (!door_port) door_port = door_random() % 20000;
    // (20000 different ones, and only 32 at once: never the same twice)
    door_port = (door_port + 1) % 20000; c_many++; c_out[c] = 0; c_back[c] = 0; c_since[c] = door_ms();
    end_new(c * 2, E_WAITS, room_ip, room_port, ip, port);
    end_new(c * 2 + 1, E_CALLS, ip, port, our_ip_, 40000 + door_port);
    end_says(c * 2 + 1, T_SYN, e_done[c * 2 + 1], 0, 0);
    c_told_out[c] = 0; c_told_back[c] = 0; c_told_at[c] = door_ms(); heard_place((u8 *)"called", log_place(ip), port, 0);
    return c + 1;
}
// tcp_from_room: a TCP packet of the room's, whole and right.
void tcp_from_room(u64 from, u64 to, u8 *t, u64 size)
{
    u64 port = net_two(t); u64 to_port = net_two(t + 2); u64 head = (u64)(t[12] >> 4) * 4; if (head < 20 || head > size) return;
    for (u64 i = 0; i < ENDS; i = i + 2) if (e_is[i] && e_port[i] == port && e_as_port[i] == to_port && e_as_ip[i] == to
        && e_ip[i] == from) {
        end_hears(i, t, size);
        return;
    }
    if ((t[13] & 23) != T_SYN) { tcp_no(0, from, to, t, size - head); return; }
    if (to == HOME_DOOR) {
        tcp_no(0, from, to, t, size - head);
        log_refused(to, to_port, (u8 *)"port ", (u8 *)"the door itself has nothing there");
        return;
    }
    outer_ready(); u8 *no = door_refuses(to);
    if (!no && !outer_on) no = (u8 *)"we aren't online";
    if (!no && !to_port) no = (u8 *)"there's no port 0";
    if (!no) no = door_too_much();
    u64 c = 0; if (!no) { c = outer_connect(to, to_port, from, port); if (!c) no = (u8 *)"32 connections are open already"; }
    if (no) { tcp_no(0, from, to, t, size - head); log_refused(to, to_port, (u8 *)"port ", no); return; }
    c = (c - 1) * 2; e_heard[c] = (net_four(t + 4) + 1) & 0xffffffff; e_room[c] = net_two(t + 14); end_learns(c, t, head);
}
