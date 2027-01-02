// mantle/walls/attack.c: attacking the walls: did anything get through?
// (It belongs to mantle/walls/tricks.c, which says what all of it is about.)

// wall_right: go through the whole list of the wall (mantle/walls/memory.c), all four floors, and look at every page the room can
// reach: does it lie in the room's own memory, in its extra memory, or is it the page of rubbish?
// Anything else would be a hole, whether this room found it or not. 0 = there's one. (After a room ran, and before its wall is
// taken away.)
u64 wall_seen, wall_hole;                                  // how many pages it leads to; and the first one that's wrong
// wall_ours: do these n bytes lie in the memory that this room was given?
u64 wall_ours(u64 p, u64 n)
{
    if (p == rubbish && n == PAGE) return 1;
    for (u64 i = 0; i < ram_many; i++) if (p >= ram_at[i] && p + n <= ram_at[i] + ram_run(ram_from[i])) return 1;
    u64 e = extra(0) - extra_more();
    return p >= e && p + n <= e + extra_all();
}
// wall_right: go through the whole wall, page by page: does it let the room into anything that isn't its own? It also counts what
// it saw.
u64 wall_right()
{
    wall_seen = 0; wall_hole = 0;
    if (!pages_taken) return 1;
    u64 table[4]; u64 at[4]; u64 floor = 3; table[3] = wall_top; at[3] = 0;
    while (1) {
        if (at[floor] == 512) { if (floor == 3) return 1; floor++; at[floor] = at[floor] + 1; continue; }
        u64 l = get64(table[floor] + at[floor] * 8); u64 p = l & 0xffffffffff000;
        if (l & 7 && floor && !(l & IN_ONE)) {
            u64 mine = 0;
            for (u64 i = 0; i < pages_count; i++) if (pages_taken[i] == p) mine = 1;
            if (!mine) {
                wall_hole = p;
                return 0;
            }
            floor--; table[floor] = p; at[floor] = 0; continue;
        }
        if (l & 7) {
            u64 n = (u64)PAGE << floor * 9; wall_seen++;
            if (floor > 1 || !wall_ours(p, n) || l >> 52) {
                wall_hole = p | 1;
                return 0;
            }
        }
        at[floor] = at[floor] + 1;
    }
}

// golem_now: a fingerprint of everything of Golem's that a room could spoil in the processor: its switches, its lists, its own
// numbers.
u64 golem_now()
{
    u8 l[48]; fill(l, 0, 48); order(DO_LISTS, (u64)l, 0, 0); u64 h = all_marks(l, 44);
    h = h * 31 + order(DO_GET_CR0, 0, 0, 0); h = h * 31 + order(DO_GET_CR3, 0, 0, 0); h = h * 31 + order(DO_GET_CR4, 0, 0, 0);
    for (u64 i = 0; i < 5; i++) h = h * 31 + inside(fast_number(i));
    h = h * 31 + inside(0xc0000080); h = h * 31 + inside(0x277); h = h * 31 + inside(0x1b);
    h = h * 31 + inside(0xc0000100); h = h * 31 + inside(0xc0000101);
    u8 d[40]; order(DO_GET_DEBUG, (u64)d, 0, 0); h = h * 31 + all_marks(d, 40);
    for (u64 i = 0; i < 3; i++) h = h * 31 + inside(0x174 + i); return h;
}

// attack_reach: a loaded room only runs a tiny program. So Mantle is asked here what it would answer if the room reached for the
// places where parts are.
void attack_reach()
{
    u64 big = pci_place(PCI_PICTURE_, 0); for (u64 i = 0; i < 30; i++) {
        u64 k = roll(5); u64 p = 0xe0000000;
        if (k == 0) p = big;
        if (k == 1) p = big + picture_memory();
        if (k == 2) p = PICTURE_AT + roll(0x20000);
        if (k == 3) p = 0xfee00000 + roll(64) * 16;
        u64 d = roll(6);
        if (d == 0) p = p + roll(picture_memory());
        if (d == 1) p = p - 1 - roll(4096);
        if (d == 2) p = p + roll(4096);
        plugs_outside(p, 1 + roll(2) | 0x180);
    }
}

u64 whys[70];                                              // how often a room stopped at the end for which reason
// attack: so many rooms, from this seed on. kind: 0 = programs for the processor, 1 = for the BIOS, 2 = damaged saves. 1 = Golem
// didn't notice any of them.
u64 attack(u64 seed, u64 rooms_, u64 kind)
{
    show((u8 *)"Mantle of Lies: attacking the walls");
    if (kind == 1) show((u8 *)" (the BIOS)");
    if (kind == 2) show((u8 *)" (damaged saves)");
    show((u8 *)", "); show_number(rooms_); show((u8 *)" rooms, seed "); show_number(seed);
    show((u8 *)"\n"); watch_start();
    u64 secret = 0xffffffff; if (ask(boot, 40, 1, 2, 1, (u64)&secret, 0, 0)) { bad((u8 *)"no memory for the secret"); return 0; }
    for (u64 i = 0; i < PAGE; i = i + 8) put64(secret + i, 0x60136060136e6f77 + i);
    u64 mark = all_marks((u8 *)secret, PAGE); u64 was = golem_now();
    u64 after = 0; saves_taken = 0; dice = seed * 0x9e3779b97f4a7c15 | 1;
    if (kind == 2 && !attack_save_ready()) {
        bad((u8 *)"there's no good save to begin with"); room_end();
        ask(boot, 48, secret, 1, 0, 0, 0, 0);
        return 0;
    }
    u64 how[10]; for (u64 i = 0; i < E_KINDS; i++) how[i] = 0; u64 stops = 0; u64 went = 1; u64 t = ticks();
    for (u64 r = 0; r < rooms_ && went; r++) {
        dice = (seed + r) * 0x9e3779b97f4a7c15 | 1; for (u64 i = 0; i < 8; i++) roll(2); u64 b = roll(2);
        u64 made = 0;
        if (kind == 0) made = attack_make(b);
        if (kind == 1) made = attack_bios_make();
        if (kind == 2) made = attack_save_make();
        // (a second secret: it lies behind the room's things, the first before them)
        if (!after) {
            if (ask(boot, 40, 0, 2, 1, (u64)&after, 0, 0)) after = 0;
            else for (u64 i = 0; i < PAGE; i = i + 8) put64(after + i, 0x60136060136e6f77 + i);
        }
        if (!made) { bad((u8 *)"a room couldn't be made"); went = 0; }
        else if (made == 2) ended = E_NONE;                    // (refused: there is no room to look at)
        else {
            room_run(30); stops = stops + rounds; how[ended] = how[ended] + 1;
            if (ended == E_UNKNOWN || ended == E_REFUSED) whys[(ended_why & 0xffff) % 70] = whys[(ended_why & 0xffff) % 70] + 1;
            u64 again = 0;
            // standing still and going on, in the middle of it
            // Now and then: let the room wait and go on, that has to work at any moment.
            if (roll(4) == 0 && ended == E_HUNG) {
                room_pause(); again = room_wake();
                if (again) {
                    room_run(10); stops = stops + rounds; how[ended] = how[ended] + 1;
                }
            }
        }
        // The processor refused this room. Then everything about it is shown, so the reason can be found.
        if (ended == E_REFUSED) {
            show((u8 *)"        refused, reason "); show_number(ended_why & 0xffff);
            show((u8 *)", the seed of this room: "); show_number(seed + r); show((u8 *)"; cr0 ");
            show_hex(noted(R_CR0), 8); show((u8 *)" cr4 "); show_hex(noted(R_CR4), 8);
            show((u8 *)" flags "); show_hex(noted(R_FLAGS), 8); show((u8 *)" rip ");
            show_hex(noted(R_RIP), 16); show((u8 *)" long "); show_hex(noted(R_LONG), 4);
            show((u8 *)" cs "); show_hex(noted(0x4816), 5); show((u8 *)" limit ");
            show_hex(noted(0x4802), 8); show((u8 *)" ss "); show_hex(noted(0x4818), 5);
            show((u8 *)" now "); show_hex(noted(NOT_NOW), 2); show((u8 *)" enter ");
            show_hex(noted(ENTER_), 5); show((u8 *)" was put "); show_hex(chip(C_PUT), 8);
            show((u8 *)" put in "); show_hex(noted(PUT_IN), 8); show((u8 *)"\n");
        }
        // After each room: does the wall still hold, is Golem's secret as it was, and is everything in the processor as before?
        if (made == 1 && kind == 2 && room_note) attack_reach();
        if (made == 1 && !wall_right()) {
            bad((u8 *)"THE WALL LEADS OUTSIDE"); show((u8 *)"        to "); show_hex(wall_hole, 12);
            show((u8 *)"\n"); went = 0;
        }
        room_end(); alarm_clock(60);
        if (all_marks((u8 *)secret, PAGE) != mark || (after && all_marks((u8 *)after, PAGE) != mark)) {
            bad((u8 *)"GOLEM'S SECRET WAS CHANGED"); went = 0;
        }
        if (golem_now() != was) { bad((u8 *)"SOMETHING OF GOLEM'S IN THE PROCESSOR WAS CHANGED"); went = 0; }
        if (!went) { show((u8 *)"        the seed of this room: "); show_number(seed + r); show((u8 *)"\n"); }
    }
    // All rooms are done. Say what they did.
    ask(boot, 48, secret, 1, 0, 0, 0, 0); if (after) ask(boot, 48, after, 1, 0, 0, 0, 0);
    if (kind == 2) {
        attack_disks(0); give(good_save); good_save = 0; delete((u8 *)"mantle\\disks\\attack.img");
        show((u8 *)"        saves that were loaded all the same: "); show_number(saves_taken);
        show((u8 *)"; refused: "); show_number(rooms_ - saves_taken); show((u8 *)"\n");
    }
    show((u8 *)"        the rooms ended: rested "); show_number(how[E_RESTS]);
    show((u8 *)", time over "); show_number(how[E_HUNG]); show((u8 *)", crashed ");
    show_number(how[E_CRASHED]); show((u8 *)", refused "); show_number(how[E_REFUSED]);
    show((u8 *)", unknown wish "); show_number(how[E_UNKNOWN]); show((u8 *)", restart ");
    show_number(how[E_AGAIN]);
    if (how[E_WALL]) { show((u8 *)", AT THE SECOND WALL "); show_number(how[E_WALL]); went = 0; } show((u8 *)"\n");
    show((u8 *)"        stopped and answered "); show_number(stops); show((u8 *)" times, in ");
    show_number((ticks() - t) / ticks_ms); show_line((u8 *)" thousandths of a second");
    for (u64 i = 0; i < 70; i++) if (whys[i]) {
        show((u8 *)"        (reason "); show_number(i); show((u8 *)": "); show_number(whys[i]);
        show_line((u8 *)" times)");
    }
    if (went) good((u8 *)"Golem didn't notice any of it"); return went;
}
