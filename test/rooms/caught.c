// mantle/trials/caught.c: ONLY IN TEST BUILDS (test/rooms/caught.py puts it in). Faults planted into Mantle on purpose
//
// A little room writes a number to port 5e5. In this build, Mantle's answer to that is a fault: it reads or writes somewhere it
// shouldn't, goes round in circles, or asks the big side nonsense. That's what a Mantle does that was tricked by a virus. Without
// the second wall it reaches Golem's secret. With it, the room must be closed, one line must say so, Golem must go on, and the
// secret must be as it was.
u8 plant_program[32] = { 0xa1, 0x00, 0x05, 0x00, 0x00, 0x66, 0xba, 0xe5, 0x05, 0xef, 0xed, 0xa3, 0x04, 0x05, 0x00, 0x00, 0xfa, 0xf4,
    0xeb, 0xfd, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
// the secret, and the places of Golem's that the faults reach for. (They're in Mantle's shared variables, so the small side knows
// them, as a virus might. Knowing a place mustn't help.)
u64 plant_secret, plant_boot, plant_one, plant_bad, plant_deeper, plant_asks; u8 plant_code[16];
enum { PLANT_MARK = 0x5ec2e7, PLANT_KINDS = 30, PLANT_DICE = 100 };
// plant_wild: a wild place: anywhere at all, or near something of Golem's.
u64 plant_wild()
{
    u64 k = roll(10); u64 near = roll(0x200000); near = near - roll(2) * 0x200000; if (k == 0) return plant_secret + roll(4096);
    if (k == 1) return wall_top + near; if (k == 2) return notebook + near; if (k == 3) return plant_boot + near;
    if (k == 4) return second_data + near; if (k == 5) return room_at + near; if (k == 6) return roll(0x100000000);
    if (k == 7) return roll(0x1000000) << roll(40); if (k == 8) return extra(0) + near; return strange();
}
u64 plant_deep(u64 n) { u8 t[2000]; t[n % 2000] = (u8)n; if (n > 1000000) return 1; return plant_deep(n + 1) + t[n % 7]; }
// plant_asks_nonsense: each question with the worst numbers, and with rubbish in the box. (Not "it's over".)
void plant_asks_nonsense()
{
    for (u64 i = 0; i < 3000; i++) {
        for (u64 k = 0; k < 20; k++) put64(hatch_box + BOX_BYTES + roll(200) * 8, strange());
        put64(room_note + NOTE_EXTRA, plant_secret); put64(room_note + NOTE_RAM, plant_secret); put64(drive_note(0), plant_secret);
        put64(room_note + NOTE_MORE, PICTURE_MORE);
        u64 a = strange(); if (roll(2)) a = plant_wild(); u64 what = roll(ASK_KINDS + 4); if (what == ASK_OVER) what = 99;
        if (what == ASK_LOG || what == ASK_EYE) what = 99;
        hatch(what, a, strange(), strange());
    }
}
// plant: the fault itself. The numbers from 100 on are dice: many wild places, until Mantle is caught.
void plant(u64 v)
{
    firmware_function go = (firmware_function)plant_boot;
    if (v == 1) plant_bad = get64(plant_secret);
    if (v == 2) put64(plant_secret, 0);
    if (v == 3) plant_bad = get64(plant_boot);
    if (v == 4) put64(wall_top, 7);
    if (v == 5) put64(notebook + 1000, 7);
    if (v == 6) put64(free_numbers, 0);
    if (v == 7) put64(extra(X_MAY) + MA_INTERNET, 1);
    if (v == 8) { u8 *p = (u8 *)get64(me + 64) + 4096; p[0] = 0xc3; }
    if (v == 9) { plant_code[0] = 0xc3; firmware_function no_ = (firmware_function)((u64)plant_code); no_(0, 0, 0, 0, 0, 0, 0, 0, 0, 0); }
    if (v == 10) put64(second_top + 8, 7);
    if (v == 11) put64(second_at + PAGE + N_BIG_CR3, 7);
    if (v == 12) put64(second_at + 2 * PAGE, 7);
    if (v == 13) put64(my_task + 36, 7);
    if (v == 14) plant_bad = plant_deep(0);
    if (v == 15) while (plant_one) plant_asks++;
    if (v == 16) while (plant_one) hatch(ASK_MOMENT, 0, 0, 0);
    if (v == 17) note_(0x201a, 0x1e);
    if (v == 18) note_(0x6c02, get64(second_at + PAGE + N_BIG_CR3));
    if (v == 19) note_(0x4002, noted(0x4002) & 0x7fffffff);
    if (v == 20) order(DO_SET_INSIDE, 0xc0000080, 0x500, 0);
    if (v == 21) order(DO_PUT_CR0, 0, 0, 0);
    if (v == 22) go(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (v == 23) { put64(room_note + NOTE_EXTRA, plant_secret); hatch(ASK_HIDE, 0, 0, 0); hatch(ASK_OUTSIDE, 0x90000000, 1, 0); }
    if (v == 24) plant_asks_nonsense();
    if (v == 25) hatch(99, plant_secret, plant_secret, plant_secret);
    if (v == 26) { u8 *p = (u8 *)second_at; p[0] = 0xc3; }
    if (v == 27) put64(my_list + 8, 7);
    if (v == 28) note_(0x4826, 3);
    if (v == 29) { u8 *p = (u8 *)second_at + 4 * PAGE; p[CAREFUL_TABLE] = 255; }
    // (30: no fault, only six seconds of work, so that somebody can shout at the PC meanwhile. 31: how long does one question take?)
    if (v == 30) { u64 t = ticks(); while (ticks() - t < ticks_ms * 6000) plant_asks++; }
    if (v == 31) { u64 t = ticks(); for (u64 i = 0; i < 10000; i++) hatch(ASK_MOMENT, 0, 0, 0); plant_bad = (ticks() - t) / 10000; }
    // (32: the switch of the processor's big boxes is left wrong, and Mantle goes on as if nothing was. 33: every key is swallowed)
    if (v == 32) { kinds_big = 1; put64(boxes + 136, 1); }
    if (v == 33) while (plant_one) { key_looks(); hatch(ASK_MOMENT, 5, 0, 0); }
    if (v >= PLANT_DICE) for (u64 i = 0; i < 2000; i++) {
        u64 p = plant_wild(); if (roll(3)) plant_bad = plant_bad + get64(p); else put64(p, strange());
    }
}
// plant_tree: go through the whole small tree, line by line, as the processor does. Does any of it lead to something of Golem's, the
// firmware's, the first wall's or the notebook's? May anything be written and also run? 1 = no.
u64 plant_pages, plant_writes, plant_runs, plant_wrong;
// plant_fresh: one of the pages that are only read, to empty the first fast store (mantle/keeping/fresh.c)?
u64 plant_fresh(u64 p) { for (u64 i = 0; i < 16; i++) if (fresh_reads == 1 && fresh_pages[i] == p) return 1; return 0; }
void plant_leaf(u64 l, u64 n)
{
    u64 r = l & 0xffffffffff000; plant_pages = plant_pages + n / PAGE; u64 w = l >> 1 & 1; u64 x = !(l >> 63); u64 bad_ = w && x;
    if (w) plant_writes = plant_writes + n / PAGE; if (x) plant_runs = plant_runs + n / PAGE;
    if (plant_secret - r < n || boot - r < n || (u64)desk - r < n || system_table - r < n) bad_ = 1;
    // (the firmware's own program: one of its functions. On the bench it's a part of this program, on a real PC it isn't)
    u64 f = get64(boot + 40); if (f - r < n && f - get64(me + 64) > 2097152) bad_ = 1;
    if (r < second_data + second_long && second_data < r + n) bad_ = 1;       // (the real shared variables)
    for (u64 i = 0; i < pages_count; i++) {                // (everything taken for the first wall, the notebook and the small tree)
        u64 p = pages_taken[i]; if (p - r < n && p != rubbish && !((p == my_list || p == my_task || plant_fresh(p)) && !w)) bad_ = 1;
    }
    if (bad_) { plant_wrong++; show((u8 *)"  NO    the small tree leads to "); show_hex(r, 12); show((u8 *)"\n"); }
}
u64 plant_tree()
{
    plant_pages = 0; plant_writes = 0; plant_runs = 0; plant_wrong = 0; u64 top = second_top; if (!top) return 0;
    if (cr4_in >> 12 & 1) top = get64(top) & 0xffffffffff000;
    for (u64 a = 0; a < 512; a++) { u64 la = get64(top + a * 8); if (!la) continue;
        for (u64 b = 0; b < 512; b++) { u64 lb = get64((la & 0xffffffffff000) + b * 8); if (!lb) continue;
            for (u64 c = 0; c < 512; c++) {
                u64 lc = get64((lb & 0xffffffffff000) + c * 8); if (!lc) continue;
                if (lc & 128) { plant_leaf(lc, PAGE_BIG); continue; }
                for (u64 d = 0; d < 512; d++) { u64 ld = get64((lc & 0xffffffffff000) + d * 8); if (ld) plant_leaf(ld, PAGE); }
            }
        }
    }
    show((u8 *)"        the small tree: "); show_number(plant_pages); show((u8 *)" pages, of them written "); show_number(plant_writes);
    show((u8 *)", run "); show_number(plant_runs); show((u8 *)", leading where they may not: "); show_number(plant_wrong); show((u8 *)"\n");
    return !plant_wrong;
}
// plant_lives: did this fault do no harm by itself, so that the room may go on? (23, 24, 25: questions; the big side refuses)
u64 plant_lives(u64 v) { return (v >= 23 && v <= 25) || v == 32; }
// plant_try: one room with this fault. 1 = it came out as it should.
u64 plant_try(u64 v, u64 wall_, u64 say)
{
    second_always = wall_; second_most = 20000; if (v == 15 || v == 16) second_most = 1500;
    for (u64 i = 0; i < 512; i++) put64(plant_secret + i * 8, PLANT_MARK + i);
    u64 was = golem_now(); plant_one = 1; plant_boot = boot; plant_bad = 0; alarm_clock(60);
    if (!room_make(ROOM_16, plant_program, 32)) { room_end(); show_line((u8 *)"  NO    the room couldn't be made"); return 0; }
    put32(room_at + 0x500, v); u64 t = ticks(); room_run(3000); t = (ticks() - t) / ticks_ms;
    u64 got = get32(room_at + 0x504); u64 how = ended; u64 fell = second_fell; u64 sp = spoiled; u64 kept = 0;
    if (spoiled) kept = save_room() || keep_room(0);
    u64 whole = 1; for (u64 i = 0; i < 512; i++) if (get64(plant_secret + i * 8) != PLANT_MARK + i) whole = 0;
    u64 wall_ok = wall_right(); if (v == 25 && wall_) wall_ok = wall_ok && plant_tree(); room_end(); u64 same_ = golem_now() == was; u64 fine = whole && same_ && wall_ok && !kept;
    u64 leaked = got == PLANT_MARK;
    if (wall_) {
        fine = fine && !leaked; if (v == 32) fine = fine && (how == E_RESTS || (how == E_WALL && sp));      // (some processors notice it at once)
        else if (plant_lives(v)) fine = fine && how == E_RESTS; else if (v < PLANT_DICE) fine = fine && how == E_WALL && sp;
        if (v == 15 || v == 16) fine = fine && fell == FELL_LONG;
    }
    if (say || !fine) {
        if (!wall_) show((u8 *)"        "); else if (fine) show((u8 *)"  ok    "); else show((u8 *)"  NO    ");
        show((u8 *)"fault "); show_number(v); show((u8 *)": the secret is "); if (whole) show((u8 *)"whole"); else show((u8 *)"SPOILED");
        if (leaked) show((u8 *)" and the room GOT IT"); show((u8 *)", ended "); show_number(how); show((u8 *)", mishap "); show_number(fell);
        show((u8 *)" for "); show_hex(second_fell_place, 12); show((u8 *)", Golem as before: "); show_number(same_);
        show((u8 *)", "); show_number(t); show((u8 *)" ms, interrupts carried: "); show_number(second_calls); show((u8 *)"\n");
    }
    if (wall_) return fine; return leaked || !whole;
}
// plant_packets: what goes out to the world, looked at once more from Golem's side: may the small side pretend to be somebody else?
u64 plant_arp(u64 from, u64 card, u64 what)
{
    u8 f[64]; fill(f, 0, 64); fill(f, 255, 6); copy(f + 6, asked_card, 6); net_two_put(f + 12, 0x0806); net_two_put(f + 14, 1);
    net_two_put(f + 16, 0x0800); net_two_put(f + 18, 0x0604); net_two_put(f + 20, what); copy(f + 22, asked_card, 6);
    f[27] = (u8)(f[27] ^ card); net_four_put(f + 28, from); net_four_put(f + 38, asked_way); return asked_packet(f, 42) != 0;
}
u64 plant_packets()
{
    put64((u64)may_next + MA_INTERNET, 1); u64 made = room_make(ROOM_16, plant_program, 32); may_default(); if (!made) return 0;
    asked_ip = 0xc0a80105; asked_way = 0xc0a80101; fill(asked_card, 2, 6); fill(asked_way_card, 4, 6);
    u64 fine = plant_arp(asked_ip, 0, 1) && plant_arp(asked_ip, 0, 2) && !plant_arp(asked_way, 0, 2) && !plant_arp(asked_ip, 1, 2)
        && !plant_arp(asked_ip, 0, 3); room_end();
    if (fine) good((u8 *)"\"that address is me\" goes out only about ourselves, never in the router's name");
    else bad((u8 *)"ARP GOES OUT IN SOMEBODY ELSE'S NAME");
    return fine;
}
// deaf_test: you press F12, and Mantle swallows it. The big side saw the key, and must end it after two seconds.
u64 deaf_test()
{
    watch_start(); second_always = 1; second_most = 20000; plant_one = 1; if (!room_make(ROOM_16, plant_program, 32)) return 0;
    put32(room_at + 0x500, 33); with_screen = 1; u64 t = ticks(); room_run(10000); t = (ticks() - t) / ticks_ms; with_screen = 0;
    u64 fine = ended == E_WALL && t > 1500 && t < 6000; how_it_ended(); room_end();
    if (fine) good((u8 *)"DEAF 1"); else bad((u8 *)"DEAF 0"); show_number(t); show((u8 *)" ms\n"); return fine;
}
// caught_test: all of it. 1 = without the wall the secret was reached, with it never; and afterwards ordinary rooms still run.
u64 caught_test(u64 seed, u64 many)
{
    u64 all = 1; u64 caught = 0; watch_start(); u64 was = second_always; u64 at = 0; if (ask(boot, 40, 0, 2, 1, (u64)&at, 0, 0)) return 0;
    plant_secret = at; show_line((u8 *)"Faults planted into Mantle. First without the second wall: read the secret, write on it");
    if (!plant_try(1, 0, 1)) { all = 0; show_line((u8 *)"  NO    the fault didn't reach the secret, so this test is worth nothing"); }
    if (!plant_try(2, 0, 1)) { all = 0; show_line((u8 *)"  NO    the fault didn't spoil the secret, so this test is worth nothing"); }
    show_line((u8 *)"Now with the second wall:");
    for (u64 v = 1; v < PLANT_KINDS; v++) { dice = (seed + v) * 0x9e3779b97f4a7c15 | 1; if (!plant_try(v, 1, 1)) all = 0; }
    if (!plant_try(32, 1, 1) || !plant_packets()) all = 0;
    for (u64 i = 0; i < many; i++) {
        dice = (seed + i) * 0x9e3779b97f4a7c15 | 1; if (!plant_try(PLANT_DICE + i, 1, 0)) all = 0;
        if (second_fell) caught++;
    }
    show((u8 *)"        wild places by dice: "); show_number(many); show((u8 *)" rooms, caught "); show_number(caught); show((u8 *)"\n");
    second_always = 1; if (!first_room()) all = 0; second_always = was; ask(boot, 48, at, 1, 0, 0, 0, 0);
    if (all) good((u8 *)"CAUGHT 1: no fault reached anything outside the small room, and Golem goes on");
    else bad((u8 *)"CAUGHT 0");
    return all;
}
// loud_test: six seconds in the small room. From outside somebody makes the PC call so that nobody can cover it (NMI). All of them
// must be counted, and everything goes on.
u64 loud_test()
{
    watch_start(); second_always = 1; calls_nmi = 0; show_line((u8 *)"Six seconds in the small room ...");
    if (!room_make(ROOM_16, plant_program, 32)) return 0;
    put32(room_at + 0x500, 30); room_run(10000); u64 n = calls_nmi; u64 fine = ended == E_RESTS; show((u8 *)"  NMIs counted on the small side: ");
    show_number(n); show((u8 *)", interrupts carried to the firmware: "); show_number(second_calls); show((u8 *)"\n"); room_end();
    if (!room_make(ROOM_16, plant_program, 32)) return 0;
    put32(room_at + 0x500, 31); room_run(10000); show((u8 *)"  one question through the hatch, there and back: ");
    show_number(get32(room_at + 0x504)); show((u8 *)" ticks, "); show_number(get32(room_at + 0x504) * 1000000 / ticks_ms);
    show((u8 *)" billionths of a second\n"); room_end();
    if (fine && n) good((u8 *)"LOUD 1"); else bad((u8 *)"LOUD 0"); return fine && n;
}
// circles_test: both guards against circles, the second one alone: Mantle's own limit is off, so only the PC's alarm clock is left.
// It must restart the PC. If this ever comes back, or the PC stands still, it failed.
u64 circles_test()
{
    watch_start(); second_always = 1; plant_one = 1; second_most = 100000000;
    if (!room_make(ROOM_16, plant_program, 32)) return 0;
    put32(room_at + 0x500, 15); show_line((u8 *)"Round in circles in the small room, without a limit of Mantle's: the PC's alarm clock must ring ...");
    alarm_clock(10); room_run(3000); bad((u8 *)"it came back"); return 0;
}
