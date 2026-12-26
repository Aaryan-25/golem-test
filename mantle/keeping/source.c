// mantle/keeping/source.c: reading a save, or a last moment, page by page
// (It belongs to mantle/keeping/last.c and mantle/keeping/note.c.)
//
// A room can be brought back from two kinds of files: a save that F5 made (one file, mantle/keeping/saves.c), or its last moment
// (a list and a file with pages, mantle/keeping/last.c). For the one who puts the room together again (mantle/keeping/load.c)
// both look the same here: first the room's note, then so many lines, each a page's number and the page.
//
// It's read twice. The first time only to look: do all pages belong where they say, and what may the room do? The pages of a last
// moment aren't fetched for that, except the one with the room's rights: it can be hundreds of MB. Whether they are right is seen
// the second time, each one by its fingerprint.
// EVERY NUMBER HERE IS A LIE UNTIL IT'S CHECKED: somebody could have written these files by hand.

u64 source_lines;                                          // so many lines behind the note
u64 source_last;                                           // 1 = it's a last moment
u64 source_way;                                            // the file with its pages: 1 or 2
u8 *source_list; u64 source_used, source_at;               // its list, how many slots, and the next one
u64 source_file, source_first, source_many; u8 *source_box;      // the file with the pages, and which slots lie in the box
u8 *source_note;                                           // the room's note out of the list
u8 source_name[60];
// source_end: give everything back.
void source_end()
{
    if (source_file) close(source_file);
    give(source_box); give(source_list); give(source_note);
    source_file = 0; source_box = 0; source_list = 0; source_note = 0; source_last = 0;
}
// source_read: read the list of a last moment into memory. "name": the room's. 0 = there's none, or it isn't whole.
u64 source_read(u8 *name)
{
    source_end(); if (!last_there(name)) return 0;
    u8 path[140]; path[0] = 0; add(path, last_file(name, 0)); if (!pipe_whole(path)) return 0;
    u64 all = pipe_all; u8 *h = take(PAGE); source_note = take(PAGE);
    if (!h || !source_note || !pipe_read(path)) {
        give(h);
        return 0;
    }
    u64 fine = pipe_get(h, PAGE) && pipe_get(source_note, PAGE) && same_bytes(h, (u8 *)"GOLEMLAST-1", 12);
    source_used = get64((u64)h + L_SLOTS); u64 way = get64((u64)h + L_FILE); give(h);
    if (fine) fine = source_used && source_used <= SLOT_BEST && (way == 1 || way == 2) && all == 2 * PAGE + source_used * 16 + 8;
    if (fine) { source_list = take(source_used * 16); fine = source_list && pipe_get(source_list, source_used * 16); }
    pipe_close(); if (!fine) return 0;
    copy(source_name, name, length(name) + 1); source_way = way; source_last = 1;
    source_lines = 0; for (u64 i = 0; i < source_used; i++) if (get64((u64)source_list + i * 16)) source_lines++;
    return 1;
}
// source_whole: is it whole? path: a save's file; 0 = the bytes at pipe_memory. (A last moment was looked at by source_read
// already.)
u64 source_whole(u8 *path)
{
    if (source_last) return 1;
    if (!pipe_whole(path)) return 0;
    if (pipe_all < PAGE + 8 || (pipe_all - PAGE - 8) % SAVE_LINE) return 0;
    source_lines = (pipe_all - PAGE - 8) / SAVE_LINE; return 1;
}
// source_open: begin at the beginning, and get the room's note.
u64 source_open(u8 *path, u8 *note)
{
    if (!source_last) return pipe_read(path) && pipe_get(note, PAGE);
    if (!source_file) source_file = open(last_file(source_name, source_way), 1, 0, 0);
    if (!source_box) source_box = take(SLOTS_ONCE * PAGE);
    source_at = 0; source_many = 0; copy(note, source_note, PAGE); return source_file && source_box;
}
// source_line: the next line: 8 bytes with the page's number, then the page. look: 1 = only the numbers matter (and the page with
// the rights).
u64 source_line(u8 *line, u64 look)
{
    if (!source_last) return pipe_get(line, SAVE_LINE);
    while (source_at < source_used && !get64((u64)source_list + source_at * 16)) source_at++;
    if (source_at >= source_used) return 0;
    u64 s = source_at; source_at++; u64 l = (u64)source_list + s * 16; u64 number = get64(l) - 1; put64((u64)line, number);
    if (look && number != of_extra() + X_MAY) return 1;
    if (!source_many || s < source_first || s >= source_first + source_many) {
        // (only as far as there are slots with something in them: behind the last one the file ends)
        u64 n = 1; while (!look && n < SLOTS_ONCE && s + n < source_used && get64(l + n * 16)) n++;
        source_first = s; source_many = n;
        if (big_moves(source_file, s * PAGE, source_box, n * PAGE, 0) != n * PAGE) { source_many = 0; return 0; }
    }
    copy(line + 8, source_box + (s - source_first) * PAGE, PAGE); return disk_marks(line + 8, PAGE) == get64(l + 8);
}
// source_close: done with this time through. (What is kept of a last moment goes in source_end.)
void source_close() { if (!source_last) pipe_close(); }
// source_keeps: the room is there again, out of its last moment: so the table of what lies on the pendrive is known too, and the
// next time only what changed has to be written.
void source_keeps()
{
    if (!keep_make(source_used + source_used / 4 + 1024)) return;
    for (u64 i = 0; i < source_used; i++) {
        u64 l = (u64)source_list + i * 16; u64 q = get64(l); if (!q) continue;
        put64(keep_slot(i), (q - 1) | slot_now() | slot_listed()); put64(keep_slot(i) + 8, get64(l + 8));
    }
    keep_put(K_USED, source_used); keep_put(K_FILE, source_way); keep_order(); put64(room_note + NOTE_KEPT, 1);
}
