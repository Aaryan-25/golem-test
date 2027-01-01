// mantle/walls/proof.c: proving that the safety holds: what a room leaves behind, and all of it together
// (It belongs to mantle/walls/broken.c, which says what all of it is about.)

// THROWING AWAY. Every byte that a virus room has gets a mark, the room is thrown away, and then the same memory is looked at
// again: is a mark still there?   And a save from before must still start, and go on where it was.
// marks_in: write such a mark into every place of this memory.
u64 marks_in(u64 at, u64 n)
{
    u64 k = 0; u64 *a = (u64 *)at;
    for (u64 i = 0; i < n / 8; i++) if (a[i] == 0x7777777777777777) k++;
    return k;
}
// attack_wipe: is really nothing left in memory after a room was wiped?
u64 attack_wipe()
{
    u64 went = 1; watch_start();
    // A room that will be kept: type something into it, and save it.
    if (!typing_start()) {
        bad((u8 *)"a room couldn't be made"); room_end();
        return 0;
    }
    room_run(300); type_in((u8 *)"before");
    if (!on_screen((u8 *)"before")) {
        bad((u8 *)"the room didn't get as far as typing"); show_screen(); how_it_ended(); went = 0;
    }
    room_pause();
    if (!save_room()) {
        bad((u8 *)"it couldn't be saved"); went = 0;
    }
    u8 keep_[60]; copy(keep_, save_name, 60); room_end_waiting();
    // Now a room to be thrown away, with the recipe of the virus room. Fill all its memory with marks, and try to save it: that
    // must be refused.
    may_default(); put64((u64)may_next + MA_VIRUS, 1); quiet = 1;
    u64 made = try_disk() && room_make(ROOM_16, tries, 0) && disk_put((u8 *)"attack.img");
    may_default();
    if (made) {
        u64 a = room_at; u64 b = disk_(D_AT); u64 c = extra(0); fill((u8 *)a, 0x77, room_size);
        fill((u8 *)b, 0x77, 65536); fill((u8 *)c, 0x77, X_MAY);
        fill((u8 *)c + X_MAY + 0x10000, 0x77, EXTRA_SIZE - X_MAY - 0x10000);
        u64 there = marks_in(a, ROOM_16) + marks_in(b, 65536) + marks_in(c, EXTRA_SIZE);
        u64 no = save_room(); room_end(); quiet = 0;
        if (may_report_name[0]) delete(may_report_name);
        // It's gone. Count the marks that are left in the memory where it was. There may be none.
        u64 left = marks_in(a, ROOM_16) + marks_in(b, 65536) + marks_in(c, EXTRA_SIZE); if (no || left || !there) went = 0;
        if (went) good((u8 *)"a room with the virus room's recipe: it couldn't be saved, and none of its memory, disk and parts is left");
        else {
            bad((u8 *)"something of the thrown away room is left, or it could be saved");
            show((u8 *)"        marks before "); show_number(there); show((u8 *)", after ");
            show_number(left); show((u8 *)"\n");
        }
    } else { quiet = 0; bad((u8 *)"the room to throw away couldn't be made"); room_end(); went = 0; }
    delete((u8 *)"mantle\\disks\\attack.img"); copy(save_name, keep_, 60);
    // And the first save has to start as if nothing had been there meanwhile.
    if (load_room() && room_wake()) {
        room_run(200); type_in((u8 *)" after");
        if (on_screen((u8 *)"before after")) good((u8 *)"the save from before still starts, and goes on where it was");
        else {
            bad((u8 *)"the save from before isn't as it was"); went = 0; show_screen();
            how_it_ended();
        }
    } else {
        bad((u8 *)"the save from before doesn't start any more"); went = 0;
    }
    delete(save_path(keep_)); room_end(); return went;
}

// proof_line: one line of the list. how: 0 NO, 1 OK, 2 "--": can't be tried, or not proven.
u64 proof_no;
void proof_line(u64 how, u8 *what)
{
    if (how == 1) show((u8 *)"  OK    ");
    if (!how) {
        show((u8 *)"  NO    "); proof_no++;
    }
    if (how == 2) show((u8 *)"  --    ");
    show_line(what);
}
// proof_part: did this part of "mantle attack tries" go well?
u64 proof_part(u64 i) { return tries_part > i + 1 && tries_was[i + 1] == tries_was[i]; }
// proof_all: the whole list that has to be right before the first real virus. Nothing in it may say NO.
u64 proof_all(u64 prints)
{
    u64 t = ticks(); watch_start(); proof_no = 0; u64 seed = t % 100000 + 1;
    show((u8 *)"Mantle of Lies: the whole list \"Before the first virus\", seed ");
    show_number(seed); show((u8 *)"\n");
    // (first, because the tests after it read and write much themselves)
    // Every test, one after the other. The token comes first, while its traces are fresh.
    u64 t0 = ticks(); seek_push(1); u64 token_ = seek_test(prints, 0); u64 left = seek_left; u64 known = seek_known;
    u64 tries_ = tries_test(); u64 memory_ = proof_part(0); u64 ports_ = proof_part(1);
    u64 never = proof_part(2); u64 marks_ = proof_part(3); u64 edges = proof_part(4);
    u64 rooms_ = attack(seed, 400, 0); u64 bios_ = attack(seed, 100, 1); attack_big_ = 0;
    u64 saves_ = attack(seed, 60, 2); attack_big_ = 1; saves_ = attack(seed + 60, 60, 2) && saves_;
    attack_big_ = 0;
    u64 rights_ = attack_settings(seed, 300); u64 big_ = attack_big(seed, 400);
    u64 broken_ = attack_broken(); u64 wipe_ = attack_wipe(); u64 lie_ = lie_test(); fresh_show();
    // Then the list: one line for each promise, with yes, NO, or "can't be seen here".
    show((u8 *)"THE LIST (all of it on this PC, in "); show_number((ticks() - t0) / ticks_ms / 1000); show((u8 *)" seconds)\n");
    proof_line(memory_ && rooms_, (u8 *)"a room can't reach Golem's memory, and its wall leads nowhere else");
    proof_line(ports_, (u8 *)"it can't reach a real part of the PC through the ports");
    proof_line(never && edges && rooms_, (u8 *)"it can't touch the processor's settings, or stop the PC");
    if (broken_) broken_ = 2;
    proof_line(broken_, (u8 *)"a broken part of the PC during a room: what Mantle does then can only be pretended");
    proof_line(marks_, (u8 *)"nothing goes from one room to the next, in the boxes or in the memory");
    u64 f = 2;
    if (fresh_can & 24 && fresh_can & 1) f = 1;
    proof_line(f, (u8 *)"the leftovers inside the processor are emptied by its own orders for that (not provable: that nothing else is left)");
    proof_line(ports_ && big_, (u8 *)"it can't write on a disk: not on a small one, nor on a big one that's read piece by piece");
    proof_line(ports_ && rights_, (u8 *)"no internet, no shared folder without the right, whatever a file or a save says");
    proof_line(bios_ && saves_, (u8 *)"the BIOS and saves can't be used against Golem");
    if (!known) token_ = 2;
    proof_line(token_, (u8 *)"the token isn't in Golem's memory, nor in the room's");
    if (known) {
        if (left) f = 0; else f = 1;
        proof_line(f, (u8 *)"nor in the firmware's (after pushing it out)");
    }
    proof_line(wipe_, (u8 *)"throwing away wipes it, and the save from before still starts");
    proof_line(lie_, (u8 *)"the usual questions don't tell a program that it's in a room");
    if (!tries_ && memory_ && ports_ && never && marks_
        && edges) show_line((u8 *)"        (Beside the list: the clock or the keys of a room aren't as they should be, see above. On a slow pretend PC that's known. It's no danger.)");
    if (proof_no) {
        show((u8 *)"        lines with NO: "); show_number(proof_no); show((u8 *)"\n");
    } else show_line((u8 *)"        No line says NO. The virus room stays locked: only he may open it.");
    return !proof_no;
}
