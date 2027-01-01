// drivers/wifi/join.c: joining a network, in five steps
// (It belongs to drivers/wifi/air.c, which says what all of it is about.)

// ---- The five steps

// turn_over: which share of the whole is one of n. (For even chances.)
u64 turn_over(u64 n) { if (!n) return 0; return 0xffffffff / n; }
// air_plan: the chip's note about this network. "again" 1 = change it, and "in_" 1 = we're a member now.
u64 air_plan(u64 again, u64 in_)
{
    u8 q[148]; fill(q, 0, 148); u64 a = (u64)q; put32(a + 4, 1 + again); put32(a + 8, 5); copy(q + 16, wf_address, 6);
    copy(q + 24, air_it, 6);
    put32(a + 32, 1); if (air_channel < 15) put32(a + 32, 15);
    put32(a + 36, 0x15); if (air_can & 0x20) put32(a + 44, 0x20);
    if (air_can & 0x400 || air_channel > 14) put32(a + 48, 0x10);
    for (u64 i = 0; i < 4; i++) {
        put16(a + 60 + i * 8, 15); put16(a + 62 + i * 8, 1023); q[64 + i * 8] = 2; q[65 + i * 8] = (u8)(1 << i);
    }
    put32(a + 52, 4);                                      // messages to everybody too
    if (!in_) put32(a + 52, 0x44);                         // and its calls, as long as we need its clock
    else {
        u64 wait = air_beat * air_rest * 1024; put32(a + 100, 1); put32(a + 104, air_stamp + wait);
        put64(a + 108, air_time + wait); put32(a + 116, air_rest); put32(a + 120, turn_over(air_rest));
        put32(a + 124, air_rest * air_turn); put32(a + 128, turn_over(air_rest * air_turn)); put32(a + 132, 10);
        put32(a + 136, air_number); put32(a + 140, air_stamp);
    }
    return wf_send(0x28, q, 148) != 0;
}
// air_member: the chip's note about its box.
u64 air_member(u64 again)
{
    u8 q[44]; fill(q, 0, 44); u64 a = (u64)q; q[0] = (u8)again; put16(a + 2, 0xffff);
    if (!again) copy(q + 8, air_it, 6); else q[17] = 0x82;
    put32(a + 24, 0x3c000000); put32(a + 40, 1 << AIR_ROW); u64 p = wf_send(0x18, q, 44); if (!p) return 0;
    if (wf_size < 4 || (get32(p + 8) & 255) != 1) { wf_why = (u8 *)"the chip doesn't take the network's box"; return 0; }
    return 1;
}
// air_prepare: step 1.
u64 air_prepare()
{
    u8 q[96]; u64 a = (u64)q; fill(q, 0, 96); put32(a + 4, 2); if (air_channel < 15) q[16] = 1;
    // the radio plan: this channel
    q[17] = (u8)air_channel; put32(a + 20, 3); put32(a + 24, 3 << 1 | 1 << 10 | 1 << 12); if (!wf_send(8, q, 36)) return 0;
    // The row for packets: empty, and told to the chip's planner.
    fill((u8 *)wf_block + WB_SENDS, 0, 32768); air_sent = 0; air_done = 0;
    wf_put(0x19d0 + AIR_ROW * 4, (wf_block + WB_SENDS) >> 8); wf_put(WF_LETTERS, AIR_ROW << 8);
    fill(q, 0, 96); q[3] = AIR_ROW; q[4] = 1; q[6] = 1; q[7] = 64; if (!wf_send(0x1d, q, 12)) return 0;
    if (!air_plan(0, 0)) return 0;
    // this plan and this network belong together
    fill(q, 0, 96); put32(a + 4, 1); put32(a + 12, 0xffffffff); put32(a + 16, 0xffffffff); u64 p = wf_send(0x2b, q, 24);
    if (!p) return 0;
    if (wf_size >= 4 && get32(p + 8)) { wf_why = (u8 *)"the chip can't join its plan and the network"; return 0; }
    if (!air_member(0)) return 0;
    // How fast: 16 tries for each packet, from 54 million bits a second down to 6.
    fill(q, 0, 96); q[6] = 1; q[7] = 3; put16(a + 12, 4000); q[14] = 3; q[15] = 63;
    u8 *paces = (u8 *)"\x03\x03\x01\x01\x0b\x0b\x09\x09\x07\x07\x05\x05\x0d\x0d\x0d\x0d";
    for (u64 i = 0; i < 16; i++) put32(a + 20 + i * 4, 0x4000 | paces[i]);
    if (!wf_send(0x4e, q, 88)) return 0;
    // stay on this channel for almost a second, whatever happens
    fill(q, 0, 96); put32(a + 4, 1); put32(a + 16, 50); put32(a + 24, 1); put32(a + 28, 900); q[32] = 1; put16(a + 34, 0x803);
    return wf_send(0x29, q, 36) != 0;
}
// air_settle: after step 3: we're a member. From now on the chip looks after the network's clock itself.
u64 air_settle()
{
    u8 q[96]; u64 a = (u64)q; if (!air_member(1) || !air_plan(1, 1)) return 0;
    fill(q, 0, 96); put32(a, 1); put32(a + 4, 4096); put32(a + 8, 4096);
    for (u64 i = 0; i < 10; i++) put32(a + 12 + i * 4, 1000000);
    // how long it may gather packets before it tells us
    for (u64 i = 0; i < 5; i++) { put32(a + 52 + i * 8, 2016); put32(a + 56 + i * 8, 320); } put32(a + 68, 10016);
    put32(a + 72, 2016); if (!wf_send(0xd1, q, 92)) return 0;
    // messages to everybody: all of them
    fill(q, 0, 96); q[0] = 1; q[3] = 1; copy(q + 4, air_it, 6); if (!wf_send(0xd0, q, 12)) return 0;
    fill(q, 0, 96); put16(a + 6, 25); if (!wf_send(0xa9, q, 40)) return 0;      // no naps; a sign of life every 25 seconds
    // all its time is for this network
    fill(q, 0, 96); put32(a + 4, 128); for (u64 i = 1; i < 4; i++) put32(a + i * 12, 0xffffffff);
    return wf_send(0x2c, q, 48) != 0;
}
// air_ask: "I'd like to join": what we can, the network's name, how fast we can talk, and our locks.
void air_ask()
{
    u8 h[24]; u8 b[200]; air_top(h, 0, air_it); put16((u64)b, 0x0431); if (air_channel > 14) put16((u64)b, 0x0011);
    put16((u64)b + 2, 10); u64 n = 4;
    b[n] = 0; b[n + 1] = (u8)length(air_name); copy(b + n + 2, air_name, length(air_name)); n = n + 2 + length(air_name);
    if (air_channel < 15) {
        copy(b + n, (u8 *)"\x01\x08\x82\x84\x8b\x96\x0c\x12\x18\x24\x32\x04\x30\x48\x60\x6c", 16); n = n + 16;
    }
    else { copy(b + n, (u8 *)"\x01\x08\x8c\x12\x98\x24\xb0\x48\x60\x6c", 10); n = n + 10; }
    n = n + our_locks(b + n); air_put(h, b, n, 0);
}
// locks_fit: can we do what it wants? It has to offer AES and a password.
u64 locks_fit()
{
    u8 *l = air_locks; u64 n = (u64)l[1] + 2; u64 k = 8; u64 ok = 0;
    if (l[0] != 0x30 || n < 22) { wf_why = (u8 *)"this network isn't locked with WPA2, and Golem only joins those"; return 0; }
    u64 many = get16((u64)l + k); k = k + 2;
    for (u64 i = 0; i < many && k + 4 <= n; i++) { if (same_bytes(l + k, (u8 *)"\x00\x0f\xac\x04", 4)) ok = ok | 1; k = k + 4; }
    many = 0; if (k + 2 <= n) many = get16((u64)l + k);
    k = k + 2;
    for (u64 i = 0; i < many && k + 4 <= n; i++) { if (same_bytes(l + k, (u8 *)"\x00\x0f\xac\x02", 4)) ok = ok | 2; k = k + 4; }
    if (k + 2 <= n && get16((u64)l + k) & 0x40) ok = 0;    // it insists on locked letters too
    if (ok == 3) return 1;
    wf_why = (u8 *)"this network wants another lock (WPA3, or a company's). Golem only knows WPA2 with a password"; return 0;
}
// air_join: all five steps, for the network in air_it, air_channel, air_locks, air_name, air_master. The chip's second program is
// running. 1 = we're in.
u64 air_join()
{
    if (!locks_fit()) return 0;
    if (!air_pile) air_pile = take(PILE_MOST * PILE_EACH);
    if (!air_keys) air_keys = take(5 * 176);
    if (!air_pile || !air_keys) { wf_why = (u8 *)"there isn't enough memory"; return 0; }
    air_has = 0; air_said = 0; pile_many = 0; pile_first = 0; hand_step = 0; hand_count = 0; packs_out = 0;
    fill((u8 *)packs_in, 0, 40); air_turn = 0; air_stamp = 0;
    if (!random_start()) { wf_why = (u8 *)"there are no good random numbers"; return 0; }
    secret_bytes(hand_ours); if (!air_prepare()) return 0;
    u8 h[24]; u64 ok = 0;
    // After a restart its box may still believe in the connection from before, and says "go away" to that one. So a "go away"
    // only counts for the try it came in, and there are more tries.
    for (u64 i = 0; i < 8 && !ok && !way_out(); i++) {
        u8 b[6]; if (air_said) { air_said = 0; pause(100); } air_top(h, 0xb0, air_it); put32((u64)b, 0x00010000);
        put16((u64)b + 4, 0); air_put(h, b, 6, 0); ok = air_wait(0xb0, 200); if (wf_get(WF_NEWS) & WF_BROKE) return 0;
    }
    if (!ok || air_mail_size < 30 || get16((u64)air_mail + 28)) {
        wf_why = (u8 *)"its box doesn't answer (too far away?)"; return 0;
    }
    ok = 0; air_said = 0;
    for (u64 i = 0; i < 6 && !ok && !way_out(); i++) {
        if (air_said) { air_said = 0; pause(100); } air_ask(); ok = air_wait(0x10, 200); if (wf_get(WF_NEWS) & WF_BROKE) return 0;
    }
    if (!ok || air_mail_size < 30 || get16((u64)air_mail + 26)) { wf_why = (u8 *)"its box doesn't let us in"; return 0; }
    air_number = get16((u64)air_mail + 28) & 0x3fff; air_said = 0; u64 p = 0;
    // we need one of its calls, for the clock
    for (u64 i = 0; !air_turn && i < 100; i++) { p = wf_message(10); if (p) wf_other(p); }
    if (!air_turn) { wf_why = (u8 *)"its box says yes, but doesn't call any more"; return 0; }
    if (!air_settle()) return 0;
    for (u64 i = 0; i < 1000 && hand_step != 3 && hand_step != 9 && !air_said && !way_out(); i++) {
        p = wf_message(5);
        if (p) wf_other(p); else if (wf_get(WF_NEWS) & WF_BROKE) { wf_why = (u8 *)"its program stopped with an error"; return 0; }
    }
    if (hand_step == 3) { air_on = 1; return 1; }
    if (hand_step == 9) return 0;
    if (way_out()) { wf_why = (u8 *)"it was stopped by a key"; return 0; }
    wf_why = (u8 *)"the box doesn't begin the handshake";
    if (hand_step == 1) wf_why = (u8 *)"THE PASSWORD IS WRONG (its box doesn't accept our seal)"; return 0;
}
// air_stop: leave the network properly, and stop the chip.
void air_stop()
{
    if (air_on && wf_block && !air_said) {                 // say goodbye, so its box doesn't wait for us
        u8 h[24]; u8 b[2]; air_top(h, 0xc0, air_it); b[0] = 3; b[1] = 0; air_put(h, b, 2, 0);
        for (u64 i = 0; i < 10; i++) { u64 p = wf_message(5); if (p) wf_other(p); }
    }
    if (air) { air = 0; online = 0; } air_on = 0; air_has = 0; if (wf_block) wf_end();
}

// wf_tell: how far it came, for wf_failed.
void wf_tell(u8 *t)
{
    add(t, (u8 *)", packets "); add_number(t, air_sent, 0); add(t, (u8 *)" / "); add_number(t, air_done, 0);
    add(t, (u8 *)", last "); wf_word(t, (u8 *)"", air_last); add(t, (u8 *)", number "); add_number(t, air_number, 0);
    add(t, (u8 *)", handshake "); add_number(t, hand_step, 0); add(t, (u8 *)", thrown out "); add_number(t, air_said, 0);
    add(t, (u8 *)", channel "); add_number(t, air_channel, 0);
}
// air_ready: are we in, and still welcome? For golem/online/way.c, before it asks for an address.
u64 air_ready()
{
    if (!air_on) return 0;
    for (u64 i = 0; i < 600; i++) { u64 p = wf_message(0); if (!p) break; wf_other(p); }
    if (air_said || wf_get(WF_NEWS) & WF_BROKE || chip_no) { air_stop(); return 0; }
    pile_many = 0; copy(our_card, wf_address, 6); return 1;
}
// air_full: does the chip still have so much to send that air_put would have to wait? It may have finished some: what it says is
// read, as long as there's a place for the packets among it.
u64 air_full()
{
    while (air_sent - air_done > 24 && pile_many < PILE_MOST) { u64 p = wf_message(0); if (!p) break; wf_other(p); }
    return air_sent - air_done > 24;
}
// air_next: the next packet that came in, for golem/online/way.c. It waits a moment at most, and not at all with only_look.
u64 air_next()
{
    if (!air_on) { pause(5); return 0; }
    u64 most = 5; if (only_look) most = 0;
    for (u64 i = 0; !pile_many && i < 50; i++) { u64 p = wf_message(most); if (!p) return 0; wf_other(p); }
    if (!pile_many) return 0;
    // (it stays readable: its place is only used again after 255 more)
    packet = air_pile + pile_first * PILE_EACH + 2; packet_size = get16((u64)packet - 2);
    pile_first = (pile_first + 1) & (PILE_MOST - 1); pile_many--; return packet_size >= 14;
}
