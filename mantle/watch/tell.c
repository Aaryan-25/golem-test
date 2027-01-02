// mantle/watch/tell.c: the command "mantle watch", and the look at the end of a room
// (It belongs to mantle/watch/pieces.c, which says what all of it is about.)

// trace_look: look at the disk of the room that is there now. "over": the room ends, and this is the last moment to look.
void trace_look(u64 over)
{
    u64 t = 0; if (!ears) return;
    t = get64(ears + EAR_WATCH); if (!t || get64(t + W_MARK) != W_MARK_IS) t = (u64)take(W_SIZE);
    if (!t) { show_line((u8 *)"mantle watch: not enough memory"); return; }
    fill((u8 *)t, 0, W_SIZE); put64(t + W_MARK, W_MARK_IS); put64(t + W_STATE, WS_BUSY);
    put64(t + W_WHEN, ear_now()); put64(t + W_TOLD, over);
    put64(ears + EAR_WATCH, t); trace_at = t; heard_name((u8 *)t + W_ROOM, 30);
    trace_text((u8 *)t + W_DISK, drive_name(DRIVE_DISK), 50);
    heard_room((u8 *)"looked into");                       // (every look stands in the record)
    if (trace_open(DRIVE_DISK)) trace_all();
    u64 how = WS_DONE; if (trace_bad) how = trace_bad;
    // (it was stopped in the middle: what nobody was asked about yet counts as "no file", so that the sum still fits)
    if (trace_bad) {
        u64 n = 0;
        for (u64 i = 0; i < 3; i++) n = n + get64(t + W_SUMS + i * 8);
        put64(t + W_SUMS + 24, get64(t + W_ALL_) - n);
    }
    trace_close(); put64(t + W_STATE, how);
}
// watch_ends: a room stops for good: what it wrote goes into its disk now, or away with it. So look once more, if the setting is
// on. (mantle/drives/back.c calls it. Not for Mantle's own trials.)
void watch_ends()
{
    if (!room_note || !get64(room_note + NOTE_EXTRA) || heard_trial() || !drive_(DRIVE_DISK, D_AT) || !watch_wish()) return;
    u8 *n = drive_name(DRIVE_DISK); if (same(n, (u8 *)"linux") || same(n, (u8 *)"golem")) return;
    trace_look(1);
}
// trace_say: one row as text.
void trace_say(u64 r)
{
    u64 f = get64(r + WR_FLAGS); u8 *did = watch_did(r); show((u8 *)"  "); show(did);
    for (u64 i = length(did); i < 11; i++) show((u8 *)" ");
    show((u8 *)r + WR_PATH);
    if (get64(r + WR_KIND) == WK_START) {
        show((u8 *)": "); show_number(get64(r + WR_WROTE)); show((u8 *)" pieces");
    }
    if (*(u8 *)(r + WR_OLD)) { show((u8 *)"   before: "); show((u8 *)r + WR_OLD); }
    if (f & WF_FOLDER) show((u8 *)"   (a folder)");
    else if (get64(r + WR_KIND) != WK_RAN && get64(r + WR_KIND) != WK_START) {
        show((u8 *)"   "); if (get64(r + WR_WAS) != get64(r + WR_NOW)) { show_number(get64(r + WR_WAS)); show((u8 *)" to "); }
        show_number(get64(r + WR_NOW)); show((u8 *)" bytes");
    }
    if (f & WF_MASKED) show((u8 *)"   A PROGRAM THAT CALLS ITSELF SOMETHING ELSE");
    if (f & WF_HIDDEN) show((u8 *)"   something hangs on it that no folder shows");
    show((u8 *)"\n");
}
// watch_command: "mantle watch": what did the room that waits change on its disk? "names": 0 = only how much. A
// task asks that way (golem/open/mantle.c): the names come from a stranger's disk, and don't belong into a report.
void watch_command(u64 waits, u64 names)
{
    if (!watch_wish()) { show_line((u8 *)"mantle watch: it's off. Switch it on: SETTINGS, ROOMS, \"Watch the rooms\"."); return; }
    if (!note_find(waits)) {
        show_line((u8 *)"No room waits. Go into one, let your program do its work, press F12, and then: mantle watch");
        return;
    }
    trace_look(0); u64 t = trace_at; if (!t) return;
    u8 *why = watch_how(t); if (why) show_line(why);
    for (u64 s = 0; s < W_SHELVES; s++) {
        u64 n = watch_many(t, s); u64 lost = get64(t + W_LOST + s * 8); if (!n && !lost) continue;
        if (!s) show((u8 *)"AT THE START OF THE PC: ");
        if (s == 1) show((u8 *)"PROGRAMS: ");
        if (s == 2) show((u8 *)"OTHER FILES: ");
        show_number(n + lost); show((u8 *)"\n");
        for (u64 i = 0; i < n && names; i++) trace_say(watch_row(t, s, i));
        if (lost) { show((u8 *)"  and "); show_number(lost); show_line((u8 *)" more, for which there was no room in the list"); }
    }
    u64 q = t + W_SUMS; show((u8 *)"Different on the disk: "); show_number(get64(t + W_ALL_));
    show((u8 *)" pieces of 512 bytes. In files: "); show_number(get64(q));
    show((u8 *)", in the lists of the file system: "); show_number(get64(q + 8));
    show((u8 *)", at the start: "); show_number(get64(q + 16));
    show((u8 *)", in no file: "); show_number(get64(q + 24)); show((u8 *)".\n");
    if (get64(t + W_ODD)) {
        show_number(get64(t + W_ODD));
        show_line((u8 *)" places on this disk make no sense: damaged, or made that way.");
    }
    if (get64(t + W_KIND) & 4) show_line((u8 *)"A part of this disk has a file system that Golem can't read. What was written there only stands in the sum.");
    if (get64(t + W_KIND) & 16) show_line((u8 *)"This Linux hasn't finished writing its lists: the newest names may still stand only in its journal.");
    if (!watch_fits(t)) show_line((u8 *)"THE SUMS DON'T FIT: something is wrong with this list.");
    show_line((u8 *)"Only what the room has really written out. What its system still holds in memory isn't on the disk yet: switch it off from inside, or wait a minute.");
}
