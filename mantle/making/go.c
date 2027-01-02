// mantle/making/go.c: into a room by its name: go on where it was, or start it
//
// MANTLE OF LIES in Lantern's menu, and danger mode, only know rooms by their names. What happens then:
//   the room waits in memory             go on, at once
//   it has a last moment                 bring it back from the pendrive (mantle/keeping/last.c), and go on
//   neither                              switch it on: it starts from its disk
//   another room waits                   only one can. So first it must be said what happens with that one: "save" (its last moment stays on
//                                        the pendrive) or "throw" (it's as if somebody pulled its plug)
// The words:  mantle room go             the room that waits, or the one you were in last
//             mantle room go NAME        mantle room go save NAME, go throw NAME: and that happens with the other one
//             mantle room keep           write the last moment of the room that waits
//             mantle room throw NAME     away with its last moment: the next time it starts from its disk
//             mantle room name OLD NEW   another name for a room (mantle/making/name.c)
//             mantle room give FILE      a file for the room that waits, on its CD (mantle/drives/given.c)

// go_newest: the room with the newest last moment. 0 = there's none.
u64 go_newest(u8 *to)
{
    u8 best[24]; best[0] = 0; to[0] = 0; u8 *h = take(PAGE); if (!h) return 0; u64 many = may_list();
    for (u64 i = 0; i < many; i++) {
        last_mend(may_row(i)); if (!last_head(may_row(i), h, PAGE)) continue;
        u8 *d = h + L_DATE; d[23] = 0; u64 k = 0; while (d[k] && d[k] == best[k]) k++;
        if (!to[0] || d[k] > best[k]) { copy(best, d, 24); copy(to, may_row(i), length(may_row(i)) + 1); }
    }
    give(h); return to[0] != 0;
}
// go_away: the room that waits makes room for another one. how: 1 = saved, 2 = thrown away. The answer is what waits then: 0 =
// nothing.
u64 go_away(u64 waiting, u64 how)
{
    if (!note_find(waiting)) return 0;
    if (how == 2) return room_session(waiting, (u8 *)"throw", 0);
    // (it's on the pendrive already? Then this takes no time)
    if (!get64(room_note + NOTE_KEPT)) {
        show_line((u8 *)"Saving the room that waits ..."); may_again();
        if (keep_room(0) != 1) {
            show_line((u8 *)"It couldn't be saved (no name of its own, a room to use once, or a full pendrive), so it still waits.");
            return room_note;
        }
    }
    memory_wipe(); note_wipe(); return 0;
}
// go_disk: its own disk isn't there yet, and its settings say how big it shall be: make it. The first name that ends in .img is
// the one.
void go_disk()
{
    u8 n[60]; u64 i = 0; u8 *d = may_disk(); while (d[i] && d[i] != ' ' && i < 50) { n[i] = d[i]; i++; } n[i] = 0;
    if (!get64((u64)may_next + MA_GB) || !ends_with(n, (u8 *)".img") || i < 5) return;
    u8 size[130]; size[0] = 0; add(size, big_disk_name(n, 0)); u64 there = exists(size); add(size, (u8 *)".size");
    if (there || exists(size)) return;
    n[i - 4] = 0; u8 w[80]; w[0] = 0; add(w, n); add(w, (u8 *)" "); add_number(w, get64((u64)may_next + MA_GB), 0); disk_new(w);
}
// go_start: switch this room on. The answer: the room that waits afterwards.
u64 go_start(u8 *name)
{
    if (!may_read(name)) {
        show_line((u8 *)"There's no such room, or its settings can't be read. mantle may: which ones are there?");
        return 0;
    }
    if (may_virus() && !VIRUS_ROOM_OPEN) { virus_points(); return 0; }
    if (!*may_disk()) {
        show_line((u8 *)"Its settings don't say from which disk it starts (a line like: disk linux).");
        return 0;
    }
    u8 of[64]; copy(of, may_disk(), length(may_disk()) + 1); go_disk(); u64 kind = 2; if (same(of, (u8 *)"golem")) kind = 3;
    // (a room with a UEFI. Our small Linux is made for a BIOS, so for it the line doesn't count)
    if (next_is(MA_UEFI) == 1 && !same(of, (u8 *)"linux")) kind = 3;
    if (kind == 3 && may_memory()) room_wants = may_memory() * 1048576;
    return room_session(0, of, kind);
}
// go_room: into a room. w: the words behind "go".
u64 go_room(u64 waiting, u8 *w)
{
    u64 how = 0; while (*w == ' ') w++;
    if (starts(w, (u8 *)"save ")) { how = 1; w = w + 5; }
    if (starts(w, (u8 *)"throw ")) { how = 2; w = w + 6; }
    u8 name[60]; u64 l = length(w); if (l > 48) l = 48; copy(name, w, l); name[l] = 0;
    u64 there = note_find(waiting);
    if (!name[0]) {
        if (there) return room_session(waiting, (u8 *)"", 0);
        if (!go_newest(name)) { show_line((u8 *)"No room waits, and none was saved."); return 0; }
    }
    if (there && same(may_name(), name)) return room_session(waiting, (u8 *)"", 0);
    if (there && !how) {
        show((u8 *)"Another room waits: "); if (*may_name()) show_line(may_name()); else show_line((u8 *)"one without a name");
        show((u8 *)"mantle room go save "); show(name); show_line((u8 *)"    save that one, and go into this one");
        show((u8 *)"mantle room go throw "); show(name); show_line((u8 *)"   throw that one away"); return waiting;
    }
    if (there) { waiting = go_away(waiting, how); if (waiting) return waiting; }
    if (!last_there(name)) return go_start(name);
    u8 l_[70]; l_[0] = 0; add(l_, (u8 *)"last "); add(l_, name); return room_session(0, l_, 0);
}
// go_throw: throw away the last moment of a room, whether it waits or not. What it wrote onto a disk that stays goes into the
// disk, as if somebody had pulled the plug: so it must be brought back for that.
u64 go_throw(u64 waiting, u8 *name)
{
    if (note_find(waiting)) {
        if (same(may_name(), name)) return room_session(waiting, (u8 *)"throw", 0);
        // (only one can be in memory: the disk of the other one stays as it was the last time it was switched off)
        if (!may_read(name) || next_is(MA_STAYS) != 1) {
            last_delete(name); may_default(); show_line((u8 *)"Its last moment is gone.");
            return waiting;
        }
        may_default();
        show_line((u8 *)"Another room waits. What this one wrote must still go into its disk, and that needs its place: go into it first.");
        return waiting;
    }
    if (!last_there(name)) { show_line((u8 *)"It has no last moment."); return 0; }
    u64 stays = may_read(name) && next_is(MA_STAYS) == 1; may_default();
    if (stays && load_last(name)) { last_goes = 1; room_end_waiting(); last_goes = 0; if (back_lost) return 0; }
    last_delete(name); show_line((u8 *)"Its last moment is gone. The next time it starts from its disk."); return 0;
}
// go_words: is it one of these words? Then do it. The answer: 1 = yes, and "to" is the room that waits then.
u64 go_words(u64 waiting, u8 *w, u64 *to)
{
    if (same(w, (u8 *)"go") || starts(w, (u8 *)"go ")) { *to = go_room(waiting, w + 2); return 1; }
    if (starts(w, (u8 *)"throw ")) { *to = go_throw(waiting, w + 6); return 1; }
    if (starts(w, (u8 *)"name ")) { name_room(waiting, w + 5); *to = waiting; return 1; }
    if (same(w, (u8 *)"keep") || starts(w, (u8 *)"give ")) {
        *to = waiting; if (!note_find(waiting)) { show_line((u8 *)"No room waits."); *to = 0; return 1; }
        if (w[0] == 'g') { if (room_give(w + 5)) put64(room_note + NOTE_KEPT, 0); return 1; }
        if (get64(room_note + NOTE_KEPT) || keep_room(0) == 1) show_line((u8 *)"Its last moment is saved.");
        else show_line((u8 *)"NOT SAVED: it has no name of its own, or it's one to use once, or the pendrive is full.");
        return 1;
    }
    return 0;
}
