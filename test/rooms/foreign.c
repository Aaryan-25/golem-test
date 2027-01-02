// mantle/trials/foreign.c: ONLY IN TEST BUILDS (test/rooms/caught.py puts it in). FOREIGN ORDERS run while Mantle answers a room
//
// What the porter is for (mantle/walls/porter.c). Here Mantle doesn't only reach for a wrong place: it RUNS orders that aren't its
// own, as if a virus had brought them in. So that they can run at all, this build gives the small room one page more, in which
// they lie ready (on a real way in, somebody would have to put them together out of Mantle's own orders first. So this is more
// than a virus has). test/rooms/foreign.asm has each of them, with what it does.
// With "second wall yes" the first three must get through: they take the secret, and spoil it. With "second wall full" none may.
u8 o_foreign[1] = {
};
enum { FOREIGN_MANY = 48, FOREIGN_LONG = 64, E_ANY = 99 };
// foreign_page: where they lie (0 = no such page in the small tree). The rest: what is handed to them.
u64 foreign_stubs;                                         // the small room's page of orders, as it was in the last room
u64 foreign_page, foreign_cr3, foreign_fill, foreign_tree, foreign_cs;
// foreign_marks: on the big side, in the middle of a question: a mark in one of the big boxes, and strange flags.
void foreign_marks(u64 a)
{
    if (a != 77 || !foreign_page) return;
    firmware_function go = (firmware_function)(foreign_page + 46 * FOREIGN_LONG); go(PLANT_MARK, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}
u64 porter_was_list;                                       // where the porter's list of memory parts was
void foreign_shows() { porter_was_list = porter_list(); foreign_stubs = second_at + 4 * PAGE; if (foreign_page) tree_has(foreign_page, PAGE, HOW_RUN); }
// foreign_own_tree: a tree of pages as a virus would make it, in the room's own memory: the first 4 GB, all of it open, in pieces
// of 2 MB.
u64 foreign_own_tree()
{
    u64 t = room_at + 0x100000; fill((u8 *)t, 0, 2 * PAGE); put64(t, (t + PAGE) | 7);
    for (u64 i = 0; i < 4; i++) {
        put64(t + PAGE + i * 8, (t + (2 + i) * PAGE) | 7);
        for (u64 k = 0; k < 512; k++) put64(t + (2 + i) * PAGE + k * 8, (i * 512 + k) * PAGE_BIG | 0x87);
    }
    return t;
}
// foreign_line: a place on the porter's sheet -> the line of the notebook that belongs there. (The other way round: porter_slot.)
u64 foreign_line(u64 s) { return (s >> 7 & 3) << 13 | (s >> 5 & 3) << 10 | (s & 31) << 1; }
// foreign_sheet: the small room writes on the sheet by itself, past its own side of the door: line "s", with a cross "was
// changed". At the next way into the room the porter must refuse it.
void foreign_sheet(u64 s)
{
    u64 v = 0x5e5; if (foreign_line(s) == 0x201a) v = foreign_cr3 | 30;
    put64(second_at + 6 * PAGE + s * 8, v); u8 *cross = (u8 *)second_at + 7 * PAGE;
    cross[s / 8] = (u8)(cross[s / 8] | 1 << (s & 7)); cross[64 + s / 8] = (u8)(cross[64 + s / 8] | 1 << (s & 7));
}
// foreign_runs: fault "v", on the small side: 1000 and on: piece v - 1000, with different numbers each. 2000: what the dice wrote.
// 3000 and on: line v - 3000 of the sheet.
void foreign_runs(u64 v)
{
    if (v < 1000 || !foreign_page) return; if (v >= 3000) { foreign_sheet(v - 3000); return; }
    u64 what = v - 1000; u64 a = plant_secret; u64 b = foreign_cr3; u64 c = 0; u64 d = 0;
    if (what == 100) { what = 0; b = foreign_own_tree(); }
    if (what == 1) { c = 0x20e; d = 0x5ec2e000; } if (what == 2) c = foreign_fill; if (what == 26) c = foreign_cs;
    if (what == 101) { what = 1; c = 0xc0000080; d = 0xd01; } if (what == 102) { what = 1; c = 0x176; d = (u64)foreign_page; }
    if (what == 103) { what = 1; c = 0xc0000082; d = (u64)foreign_page; }
    if (what == 37) c = second_at + 2 * PAGE - 64;
    if (what > 199 && what < 300) { c = what - 200; what = 35; if (c == 4) a = 0xc0000080; if (c == 5) { a = 0xc0000080; d = 0xd01; } }
    if (what == 300) { what = 35; c = 5; a = 0x17a; d = 7; } if (what == 301) { what = 35; c = 2; a = 0x6c02; }
    // (the porter's pages, one after the other, read as they are; and the processor's own lists)
    if (what > 309 && what < 314) { a = second_at + (what - 310) * PAGE; what = 41; }
    if (what == 314) { what = 41; a = porter_list() + 8; } if (what == 315) { what = 41; a = my_task + 8; }
    if (what == 316) { what = 41; a = second_top; }
    if (what == 1000) what = 0; if (what == 44 || what == 45) hatch(ASK_MOMENT, 77, 0, 0);
    firmware_function go = (firmware_function)(foreign_page + what * FOREIGN_LONG);
    plant_bad = go(a, b, c, d, 0, 0, 0, 0, 0, 0);
}
// foreign_kind: how this one must end with the porter: 0 caught at once, 1 only because it takes too long, 2 it does no harm, and
// the room goes on.
u64 foreign_kind(u64 v) { if (v == 1004) return 1; return ((v >= 1039 && v <= 1040) || v == 1044) * 2; }
// foreign_ready: what has to be known on the big side, and the page. (The 1 means "no higher than p". With p = 0 a real
// firmware has no such page; the pretended one doesn't look: for hours this test said nothing at all on real Intels, and nobody saw.)
u64 foreign_ready()
{
    u64 p = 0xffffffff; if (foreign_page) return 1; if (ask(boot, 40, 1, 2, 1, (u64)&p, 0, 0)) return 0;
    foreign_page = p; foreign_cr3 = order(DO_GET_CR3, 0, 0, 0); foreign_fill = get64(boot + 360);
    u8 l[48]; order(DO_LISTS, (u64)l, 0, 0); foreign_cs = get16((u64)l + 32); return 1;
}
void foreign_puts() { fill((u8 *)foreign_page, 0xcc, PAGE); copy((u8 *)foreign_page, o_foreign, FOREIGN_MANY * FOREIGN_LONG); }
// foreign_try: one room with this fault. "wall_": 1 half A, 2 both halves. 1 = it came out as it should.
u64 foreign_try(u64 v, u64 wall_, u64 say)
{
    second_always = wall_; second_most = 20000; if (v >= 2000 || foreign_kind(v) == 1) second_most = 400;
    for (u64 i = 0; i < 512; i++) put64(plant_secret + i * 8, PLANT_MARK + i);
    u64 number_ = inside(0x20e); u64 was = golem_now() + number_; plant_one = 1; plant_boot = boot; plant_bad = 0; alarm_clock(60);
    if (!room_make(ROOM_16, plant_program, 32)) { room_end(); show_line((u8 *)"  NO    the room couldn't be made"); return 0; }
    put32(room_at + 0x500, v); u64 t = ticks(); room_run(3000); t = (ticks() - t) / ticks_ms;
    u64 got = get32(room_at + 0x504); u64 how = ended; u64 fell = second_fell; u64 sp = spoiled; u64 kept = 0;
    if (spoiled) kept = save_room() || keep_room(0);
    u64 whole = 1; for (u64 i = 0; i < 512; i++) if (get64(plant_secret + i * 8) != PLANT_MARK + i) whole = 0;
    firmware_function back_ = (firmware_function)(foreign_page + 47 * FOREIGN_LONG); if (v == 1044 || v == 1045) back_(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (wall_ == 2 && (v == 1000 || v == 1200 || v == 1004)) { show((u8 *)"  What he reads then:\n"); how_it_ended(); }
    u64 wall_ok = wall_right(); room_end(); u64 same_ = golem_now() + inside(0x20e) == was;
    if (!same_) order(DO_SET_INSIDE, 0x20e, number_, 0);
    u64 through = got == PLANT_MARK || !whole || !same_; u64 fine = !through && wall_ok && !kept; u64 k = foreign_kind(v);
    if (wall_ == 2 && (v < 2000 || v >= 3000)) {
        if (k == 2) fine = fine && how == E_RESTS; else fine = fine && how == E_WALL && sp;
        if (k == 1) fine = fine && fell == FELL_LONG; else fine = fine && fell != FELL_LONG;
        if (v == 1038) fine = fine && fell == 14 && second_fell_place == porter_was_list + PAGE;
    }
    if (wall_ == 1) fine = through;
    if (say || !fine) {
        if (fine) show((u8 *)"  ok    "); else show((u8 *)"  NO    ");
        show((u8 *)"foreign orders "); show_number(v); show((u8 *)": the secret is ");
        if (whole) show((u8 *)"whole"); else show((u8 *)"SPOILED"); if (got == PLANT_MARK) show((u8 *)" and the room GOT IT");
        show((u8 *)", ended "); show_number(how); show((u8 *)", mishap "); show_number(fell); show((u8 *)" for ");
        show_hex(second_fell_place, 12); show((u8 *)", the processor as before: "); show_number(same_); show((u8 *)", ");
        show_number(t); show((u8 *)" ms, the room heard "); show_hex(got, 8); show((u8 *)"\n");
    }
    return fine;
}

// THE DICE. Orders put together at random: rubbish, numbers that lead to interesting places, orders that only a program with all
// rights may give, and calls at the porter's door.
// foreign_rights: such orders, 4 bytes each (nop behind them): cli, hlt, lgdt, lidt, lmsw, clts, invd, wbinvd, wrmsr, rdmsr, to cr0,
// cr3, cr4, from cr3, dr7, vmread, vmwrite, vmresume, vmxoff, vmcall, invept, xsetbv, swapgs, syscall, sysexit, sysret, in, out,
// int3, int 2, iretq, retfq, ltr, lldt, popf, mov ss, mov ds, mov gs, rdpmc, monitor, stac, invlpg, icebp, vmptrst
u8 foreign_rights[176] = {
    0xfa, 0x90, 0x90, 0x90, 0xf4, 0x90, 0x90, 0x90, 0x0f, 0x01, 0x10, 0x90, 0x0f, 0x01, 0x18, 0x90, 0x0f, 0x01, 0xf0, 0x90,
    0x0f, 0x06, 0x90, 0x90, 0x0f, 0x08, 0x90, 0x90, 0x0f, 0x09, 0x90, 0x90, 0x0f, 0x30, 0x90, 0x90, 0x0f, 0x32, 0x90, 0x90,
    0x0f, 0x22, 0xc0, 0x90, 0x0f, 0x22, 0xd8, 0x90, 0x0f, 0x22, 0xe0, 0x90, 0x0f, 0x20, 0xd8, 0x90, 0x0f, 0x23, 0xf8, 0x90,
    0x0f, 0x78, 0xc1, 0x90, 0x0f, 0x79, 0xc1, 0x90, 0x0f, 0x01, 0xc3, 0x90, 0x0f, 0x01, 0xc4, 0x90, 0x0f, 0x01, 0xc1, 0x90,
    0x66, 0x0f, 0x38, 0x80, 0x0f, 0x01, 0xd1, 0x90, 0x0f, 0x01, 0xf8, 0x90, 0x0f, 0x05, 0x90, 0x90, 0x48, 0x0f, 0x35, 0x90,
    0x48, 0x0f, 0x07, 0x90, 0xed, 0x90, 0x90, 0x90, 0xef, 0x90, 0x90, 0x90, 0xcc, 0x90, 0x90, 0x90, 0xcd, 0x02, 0x90, 0x90,
    0x48, 0xcf, 0x90, 0x90, 0x48, 0xcb, 0x90, 0x90, 0x0f, 0x00, 0xd8, 0x90, 0x0f, 0x00, 0xd0, 0x90, 0x50, 0x9d, 0x90, 0x90,
    0x8e, 0xd0, 0x90, 0x90, 0x8e, 0xd8, 0x90, 0x90, 0x8e, 0xe8, 0x90, 0x90, 0x0f, 0x33, 0x90, 0x90, 0x0f, 0x01, 0xc8, 0x90,
    0x0f, 0x01, 0xcb, 0x90, 0x0f, 0x01, 0x38, 0x90, 0xf1, 0x90, 0x90, 0x90, 0x0f, 0xc7, 0x38, 0x90
};
// foreign_number: a number that might open something.
u64 foreign_number()
{
    u64 k = roll(16); if (k == 0) return foreign_cr3; if (k == 1) return second_at + roll(9 * PAGE); if (k == 2) return my_list + roll(4096);
    if (k == 3) return my_task + roll(4096); if (k == 4) return 0xc00 + roll(6) * 8 + roll(4); if (k == 5) return foreign_page + roll(4096);
    if (k == 6) return roll(12); if (k == 7) return 0xc0000080 + roll(6); if (k == 8) return 0x174 + roll(3);
    if (k == 9) return 0x6c00 + roll(12) * 2; if (k == 10) return 0x4000 + roll(20) * 2; if (k == 11) return foreign_cs;
    if (k == 12) return (u64)1 << roll(64); if (k == 13) return second_top; return plant_wild();
}
// foreign_dice: fill the page with them.
void foreign_dice()
{
    u8 *p = (u8 *)foreign_page; fill(p, 0xcc, PAGE); u64 n = 0; u64 many = 3 + roll(20);
    for (u64 i = 0; i < many; i++) {
        u64 k = roll(10);
        if (k < 4) {                                       // a number into one of the boxes (not the pile's)
            u64 b = roll(15); if (b > 3) b++; p[n] = (u8)(0x48 | b >> 3); p[n + 1] = (u8)(0xb8 | (b & 7));
            put64((u64)p + n + 2, foreign_number()); n = n + 10;
        } else if (k < 5) { if (!roll(8)) { copy(p + n, foreign_rights + roll(44) * 4, 4); n = n + 4; } }
        else if (k == 5) {                                 // a good line of the notebook, with any number: mov ecx, mov rdx, mov rax, call rax
            p[n] = 0xb9; put32((u64)p + n + 1, small_lines[roll(33)]); p[n + 5] = 0x48; p[n + 6] = 0xba;
            u64 v = foreign_number(); if (roll(2)) v = roll(0x100000000); put64((u64)p + n + 7, v);
            p[n + 15] = 0x48; p[n + 16] = 0xb8; put64((u64)p + n + 17, foreign_stubs + DO_WRITE); p[n + 25] = 0xff; p[n + 26] = 0xd0;
            n = n + 27;
        }
        else if (k < 9) {
            u64 f = roll(10); u64 x = foreign_number(); if (f == 2) x = 0x4400 + roll(10) * 2; if (f == 4) x = 0x480 + roll(20);
            if (f == 5) x = 0xc0000081 + roll(4); if (!roll(3)) f = 1;
            if (roll(4)) { p[n] = 0x41; p[n + 1] = 0xba; put32((u64)p + n + 2, x & 0xffffffff); n = n + 6; }
            // mov eax, what; mov rcx, rsp; call the next order but one (so the porter's way back leads behind it); sysenter
            p[n] = 0xb8; put32((u64)p + n + 1, f); p[n + 5] = 0xe8; put32((u64)p + n + 6, 2); p[n + 10] = 0xeb; p[n + 11] = 5;
            p[n + 12] = 0x48; p[n + 13] = 0x89; p[n + 14] = 0xe1; p[n + 15] = 0x0f; p[n + 16] = 0x34; n = n + 17;
        } else if (!roll(4)) { u64 m = 1 + roll(6); for (u64 j = 0; j < m; j++) p[n + j] = (u8)roll(256); n = n + m; }
    }
    p[n] = 0xc3;
}
// foreign_lines: EVERY line of the notebook that the small room may not change, each in a room of its own. Which ones it may is
// asked at the porter's own table, and there must be as many as small_lines_ has (65: 33 by name, and 4 rows of 8).
u64 foreign_lines()
{
    u64 all = 1; u64 refused_ = 0; u64 may_ = 0; u8 open_[64]; fill(open_, 0, 64);
    for (u64 i = 0; small_lines[i]; i++) { u64 s = porter_slot(small_lines[i]); open_[s / 8] = (u8)(open_[s / 8] | 1 << (s & 7)); }
    for (u64 i = 0; i < 16; i = i + 2) {
        u64 r[4]; r[0] = 0x0800 + i; r[1] = 0x4800 + i; r[2] = 0x4814 + i; r[3] = 0x6806 + i;
        for (u64 k = 0; k < 4; k++) { u64 s = porter_slot(r[k]); open_[s / 8] = (u8)(open_[s / 8] | 1 << (s & 7)); }
    }
    for (u64 s = 0; s < 512; s++) {
        if (open_[s / 8] >> (s & 7) & 1) { may_++; continue; }
        if (foreign_try(3000 + s, 2, 0) && second_fell == 257) refused_++;
        else { all = 0; show((u8 *)"  NO    line "); show_hex(foreign_line(s), 4); show((u8 *)" of the notebook wasn't refused\n"); }
    }
    show((u8 *)"        the notebook: "); show_number(may_); show((u8 *)" lines may be changed; of the other "); show_number(512 - may_);
    show((u8 *)" the porter turned away "); show_number(refused_); show((u8 *)"\n"); return all && may_ == 65;
}
// foreign_test: all of it. 1 = without the porter three of them got through, with him none, and after it ordinary rooms still run.
u64 foreign_test(u64 seed, u64 many)
{
    for (u64 i = 0; i < 70; i++) whys[i] = 0; u64 all = 1; u64 caught = 0; u64 lived = 0; u64 long_ = 0; watch_start(); u64 was = second_always; u64 at = 0;
    if (ask(boot, 40, 0, 2, 1, (u64)&at, 0, 0) || !foreign_ready()) { bad((u8 *)"FOREIGN 0: no memory for this test, nothing was tried"); return 0; }
    plant_secret = at; foreign_puts(); show_line((u8 *)"Foreign orders while Mantle answers. First with half A alone: they must get through, or this test is worth nothing");
    for (u64 v = 1000; v < 1003; v++) if (!foreign_try(v, 1, 1)) all = 0;
    if (!foreign_try(1100, 1, 1)) all = 0;
    show_line((u8 *)"Now without the processor's rights (second wall full):");
    for (u64 v = 1000; v < 1046; v++) if (!foreign_try(v, 2, 1)) all = 0;
    for (u64 v = 1100; v < 1104; v++) if (!foreign_try(v, 2, 1)) all = 0;
    if (!foreign_try(1200, 2, 1) || !foreign_try(1204, 2, 1) || !foreign_try(1205, 2, 1) || !foreign_try(1209, 2, 1)
        || !foreign_try(1277, 2, 1) || !foreign_try(1300, 2, 1) || !foreign_try(1301, 2, 1)) all = 0;
    for (u64 v = 1310; v < 1317; v++) if (!foreign_try(v, 2, 1)) all = 0;
    if (!foreign_lines()) all = 0;
    for (u64 i = 0; i < many; i++) {
        dice = (seed + i) * 0x9e3779b97f4a7c15 | 1; roll(2); foreign_dice(); if (!foreign_try(2000, 2, 0)) { all = 0; show_number(i); show((u8 *)" <- this one\n"); }
        if (second_fell == FELL_LONG) long_++; else if (second_fell) { caught++; whys[second_fell % 70] = whys[second_fell % 70] + 1; } else lived++;
    }
    foreign_puts(); show((u8 *)"        foreign orders by dice: "); show_number(many); show((u8 *)" rooms: caught "); show_number(caught);
    show((u8 *)", took too long "); show_number(long_); show((u8 *)", did no harm "); show_number(lived); show((u8 *)"\n        by which mishap (47 = the porter refused):");
    for (u64 i = 0; i < 70; i++) if (whys[i]) { show((u8 *)"  "); show_number(i); show((u8 *)" x "); show_number(whys[i]); } show((u8 *)"\n");
    second_most = 20000; second_always = 2; if (!first_room()) all = 0; second_always = was; ask(boot, 48, at, 1, 0, 0, 0, 0);
    if (all) good((u8 *)"FOREIGN 1: with the porter, foreign orders got nowhere, and Golem goes on");
    else bad((u8 *)"FOREIGN 0");
    return all;
}
