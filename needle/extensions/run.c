// needle/extensions/run.c: running an extension that is a command
// (It belongs to needle/extensions/build.c, which says what all of it is about.)

// ---- Running a command
// ext_run: run one that is on. If it says please_go, that text's name is in go_name afterwards. "words" is what stands behind its
// name. 0 = it didn't run.
u8 go_name[210]; u64 go_line;
u64 ext_run(u8 *name, u8 *words)
{
    u64 went = 0; u64 i = ext_find(name);
    if (!ext_command[i]) { show(name); show_line((u8 *)" isn't a command: it works by itself while a text is open"); return 1; }
    u8 *f = ext_get(name); u8 *kept = note; note = take(NOTE_SIZE); u8 *mine = note_settings(i);
    if (f && note) {
        copy(note, (u8 *)"NEEDLE-Y", 8); note_write(); put_short(note + NOTE_WORDS, words, 400); go_name[0] = 0;
        put64((u64)note + NOTE_PLAY, play); put64((u64)note + NOTE_SETTINGS, (u64)mine);
        // For Lantern: what it shows goes onto our page. One that was built before there were pages doesn't know them, and writes
        // on the plain screen.
        u8 *p = page_text; put64((u64)note + NOTE_PAGE, (u64)p); put64((u64)note + NOTE_PAGE_LENGTH, page_length);
        if (p) { page_text = 0; clear(); page_text = p; }
        write_file((u8 *)"extensions\\running", name, length(name)); ear_open(name, ext_size);
        went = start_program(f, ext_size, note, NOTE_SIZE); delete((u8 *)"extensions\\running");
        if (p && went) {
            if (get64((u64)note + NOTE_PAGE_KNOWN)) {
                page_text = (u8 *)get64((u64)note + NOTE_PAGE); page_length = get64((u64)note + NOTE_PAGE_LENGTH);
            }
            else { page_text = 0; if (page_length) show_n(p, page_length); give(p); }
        }
        if (went) {
            note_read(); if (at > text_length) at = text_length; give((u8 *)get64((u64)note + NOTE_WAS));
            if (get64((u64)note + NOTE_WANT) == WANT_GO) {
                put_short(go_name, note + NOTE_QUESTION, 200); go_line = get64((u64)note + NOTE_LINE);
            }
        }
    }
    if (!went) { show(name); show_line((u8 *)": this extension couldn't be started"); }
    give(mine); give(note); note = kept; give(f); return went;
}

// ext_check: when Needle opens. Is the note still there? Then that extension never came back: switch it off.
void ext_check()
{
    u8 *t = read_file((u8 *)"extensions\\running"); if (!t) return;
    u64 n = 0; while (t[n] && t[n] != '\n') n++;
    u64 more = t[n] != 0; t[n] = 0; delete((u8 *)"extensions\\running");
    if (ext_name(t)) {
        delete(ext_path(t, (u8 *)".efi")); fail_put(t, (u8 *)"it froze, so it was switched off", (u8 *)"");
        show((u8 *)"The extension "); show(t); show_line((u8 *)" froze last time, so it's switched off.");
    }
    if (more) { show((u8 *)"The text you had open is kept in "); show_line(t + n + 1); }
    give(t);
}
