// mantle/keeping/pipe.c: saves: a pipe onto the pendrive, and sweeping up
// (It belongs to mantle/keeping/note.c, which says what all of it is about.)

// THE PIPE. A room can be big, and so can its save. So a save never lies in memory as a whole: it goes to the pendrive (and comes
// from there) in pieces of 1 MB.
// Writing: everything goes into a file called NAME.new. Only when it's all there, and was read back and is right, it gets its
// real name. So if the pendrive is full, or the power goes, there's no half save, and no older one was touched.
u64 pipe_file, pipe_bad, pipe_have, pipe_at, pipe_mark, pipe_all; u8 *pipe_box; u8 pipe_name[120];
u8 save_path_[120];
// (on whichever part it is; a new one on the second, if there is one: mantle/drives/disk.c)
// save_path: the whole name of a save, wherever it lies.
u8 *save_path(u8 *name) { return path_both(save_path_, (u8 *)"saves", name); }
// (A save takes longer than the 5 seconds that Golem waits for an answer if the pendrive is pulled out just now. So every piece
// that goes through the pipe listens too: hurry_heard, mantle/view/screen.c.)
u64 hurry_heard();
// pipe_empty: write what's in the box onto the pendrive.
void pipe_empty()
{
    u8 n[8]; put64((u64)n, pipe_have); if (!pipe_have) return;
    // (a big room takes minutes on a slow pendrive. Each piece that goes through says: we're still alive)
    hurry_heard(); alarm_clock(60);
    if (!pipe_bad && (ask(pipe_file, 40, pipe_file, (u64)n, (u64)pipe_box, 0, 0, 0) || get64((u64)n) != pipe_have)) pipe_bad = 1;
    pipe_mark = marks_on(pipe_mark, pipe_box, pipe_have); pipe_all = pipe_all + pipe_have; pipe_have = 0;
}
// pipe_put: write into the save, in big bites.
void pipe_put(u8 *p, u64 n)
{
    while (n && !pipe_bad) {
        u64 k = PIPE_ROOM - pipe_have;
        if (k > n) k = n;
        copy(pipe_box + pipe_have, p, k); pipe_have = pipe_have + k; p = p + k; n = n - k;
        if (pipe_have == PIPE_ROOM) pipe_empty();
    }
}
// pipe_read: open a file for reading. No path (0): read what lies at pipe_memory instead.   pipe_get: the next n bytes. 0 = there
// aren't so many.   pipe_close: done.
u8 *pipe_memory; u64 pipe_long;                             // (for attacks: a save that never was on the pendrive)
u64 pipe_read(u8 *path)
{
    if (!path) {
        pipe_file = 0; pipe_bad = 0; pipe_at = 0; pipe_have = pipe_long; pipe_all = pipe_long;
        pipe_box = pipe_memory;
        return pipe_long != 0;
    }
    pipe_bad = 0; pipe_have = 0; pipe_at = 0; pipe_all = 0; pipe_box = 0;
    pipe_file = open(path, 1, 0, 0);
    if (!pipe_file) return 0;
    if (get_info(pipe_file) && !(get64((u64)info + 72) & 16)) pipe_all = get64((u64)info + 8);
    if (pipe_all) pipe_box = take(PIPE_ROOM);
    if (pipe_box) return 1;
    close(pipe_file); pipe_file = 0; return 0;
}
// pipe_get: read from it.
u64 pipe_get(u8 *to, u64 n)
{
    while (n) {
        if (pipe_at == pipe_have) {
            if (!pipe_file) return 0;
            alarm_clock(60); hurry_heard(); u8 s[8]; put64((u64)s, PIPE_ROOM);
            if (ask(pipe_file, 32, pipe_file, (u64)s, (u64)pipe_box, 0, 0, 0)) return 0;
            pipe_have = get64((u64)s); pipe_at = 0;
            if (!pipe_have || pipe_have > PIPE_ROOM) {
                pipe_have = 0;
                return 0;
            }
        }
        u64 k = pipe_have - pipe_at;
        if (k > n) k = n;
        copy(to, pipe_box + pipe_at, k); to = to + k; pipe_at = pipe_at + k; n = n - k;
    }
    return 1;
}
// pipe_close: close it. Its box held pieces of a room, so it's wiped before it goes back.
void pipe_close()
{
    if (pipe_file) { close(pipe_file); if (pipe_box) fill(pipe_box, 0, PIPE_ROOM); give(pipe_box); }
    pipe_box = 0; pipe_file = 0;
}
// pipe_whole: read a file to its end. Is the fingerprint, its last 8 bytes, right? pipe_all is its size then.
u64 pipe_whole(u8 *path)
{
    if (!pipe_read(path)) return 0;
    u64 fine = pipe_all > 8; u64 left = pipe_all - 8; u64 h = marks_first();
    u8 *piece = take(65536); u8 last[8];
    if (!piece) fine = 0;
    while (fine && left) {
        u64 k = 65536;
        if (k > left) k = left;
        fine = pipe_get(piece, k); h = marks_on(h, piece, k); left = left - k;
    }
    if (fine) fine = pipe_get(last, 8) && get64((u64)last) == h;
    give(piece); pipe_close(); return fine;
}
// pipe_write: begin a new file, as PATH.new.   pipe_done: everything is in: is it right? Then it gets its name. 0 = no; and
// nothing of it stays.
u64 pipe_write(u8 *path)
{
    pipe_bad = 0; pipe_have = 0; pipe_all = 0; pipe_mark = marks_first(); pipe_name[0] = 0;
    add(pipe_name, path); add(pipe_name, (u8 *)".new"); delete(pipe_name);
    pipe_box = take(PIPE_ROOM); if (!pipe_box) return 0;
    pipe_file = open(pipe_name, 3, 1, 0); if (!pipe_file) { give(pipe_box); pipe_box = 0; return 0; }
    return 1;
}
// pipe_done: put the fingerprint at the end, and give the file its real name only then. A save that was cut off is never taken
// for a good one.
u64 pipe_over;  // 1 = there may be an old one of that name: it goes when the new one is right
u64 pipe_done(u8 *path)
{
    pipe_empty(); u8 h[8]; put64((u64)h, pipe_mark); pipe_put(h, 8); pipe_empty();
    u64 size = pipe_all;
    alarm_clock(300);  // (now the pendrive must really have all of it. That may take a slow one minutes)
    if (ask(pipe_file, 80, pipe_file, 0, 0, 0, 0, 0)) pipe_bad = 1;
    pipe_close(); u64 fine = !pipe_bad && pipe_whole(pipe_name) && pipe_all == size;
    if (fine && pipe_over) delete(path);
    if (fine) fine = !exists(path) && rename(pipe_name, path);
    if (fine) ear_file((u8 *)"wrote", path, size); else delete(pipe_name);
    return fine;
}
void big_sweep();                                          // further down: mantle/drives/sweep.c
// saves_sweep: a save that was cut off (the power went) has left a file NAME.room.new. Nobody can use it, but it takes room.
void saves_sweep()
{
    big_sweep(); for (u64 k = 0; k < 40; k++) {
        u64 folder = folder_both(k / 20, (u8 *)"saves"); u8 one[60]; one[0] = 0; u8 path[100]; if (!folder) continue;
        while (!one[0] && next_in(folder)) if (length(found) < 60 && ends_with(found, (u8 *)".room.new")) copy(one, found,
            length(found) + 1);
        close(folder); if (one[0]) delete(path_put(path, k < 20, (u8 *)"saves", one));
    }
}

// big_clean: a wrong bit in the room's big boxes would stop the whole PC when they go in. So before they do, everything that must
// be 0 there is made 0.
void big_clean()
{
    put32(boxes + 1024 + 24, get32(boxes + 1024 + 24) & 0xffbf);
    put64(boxes + 1024 + 512, get64(boxes + 1024 + 512) & kinds_big);
    fill((u8 *)boxes + 1024 + 520, 0, 56);
}
