// needle/extensions/live.c: extensions that stay while a text is open: opening, closing, marks
// (It goes on in needle/extensions/try.c, needle/extensions/turns.c.)
//
// Extensions that stay
//
// While a text is open, every extension that is on and has "touches" or keys is in memory. When one of its moments comes, Needle
// calls it, and looks afterwards at what it did. Their order is the one of the Extensions page, and for each moment: first all
// "before", then the one that does it "instead" (or Needle itself), then all "after".
//
// HOW IT'S CALLED: the firmware loads its program, but doesn't start it. We jump to its first order ourselves, as often as we
// want, with a note. That's just a jump, so it costs no time, and the extension still remembers everything from the time before.
//
// WHAT NEEDLE KEEPS AN EYE ON
//   - it's only called at the moments it named, and only gets its own keys
//   - it changed the text, but never said "text" behind touches? Then the text is put back
//   - it doesn't come back? See live_watch

// the firmware's number for each, and where its first order is. 0 = not in memory
u64 live_image[60], live_go[60];
u64 live_from[60], live_to[60];                             // which letters each of them marks
u64 dirty_from, dirty_to;                                  // these letters have to be drawn again, because marks changed
// how the text is shown (see only_text, narrow and wrap in needle/extend.c)
u64 live_plain, live_narrow, live_wrap;
u64 *live_hide; u64 live_hides;                            // pieces of the text that aren't shown: two numbers for each
// 1 = leave this text, and open the one in go_name.   1 = load the extensions again
u64 live_going; u64 live_reload;
u64 live_built;                                            // 1 = a new Needle or Lantern was built from inside a text
u64 live_keys[2000]; u64 live_key_at, live_key_count;      // keys that one of them wants to be pressed
u64 live_on;                                               // 1 = they are in memory
u8 *live_settings[60];
u8 *live_file;                                             // the open file's name
u64 live_changed;                                          // 1 = the text isn't saved yet
u8 live_said[220];                                         // the last thing one of them told: for the bottom line
u64 live_leaves, live_skips;                               // one of them wants to leave; one said skip()
u64 live_all;                                              // 1 = draw everything again

// live_watch: the firmware calls this every 2 seconds, even when an extension hangs. Is the same call still busy, for the fifth
// time? Then it's frozen: note which one it is, save your text in the folder mine, and restart the PC.
// Not frozen, only slow: it's writing a big text to a slow pendrive. Every piece that is written counts one up in the ears
// (golem/files.c), so as long as that number moves, it gets more time: but never more than 5 minutes (150 times 2 seconds).
u64 live_timer; u64 live_busy, live_turn, live_seen, live_same, live_wrote, live_long;
void live_watch()
{
    if (!live_busy || live_turn != live_seen) { live_seen = live_turn; live_same = 0; live_long = 0; return; }
    u64 wrote = 0; if (ears) wrote = get64(ears + EAR_WROTE);
    live_long++; if (wrote != live_wrote && live_long < 150) { live_wrote = wrote; live_same = 0; return; }
    live_same++; if (live_same < 5) return;
    u8 t[400]; u8 *name = ext_called(live_busy); live_busy = 0; copy(t, name, length(name) + 1);
    u64 last = 0; for (u64 i = 0; live_file[i]; i++) if (live_file[i] == '\\' || live_file[i] == '/') last = i + 1;
    // what to say about your text: only what is true
    u8 *kept = (u8 *)" is frozen. Your text was saved already. Restarting in 5 seconds. ";
    if (live_changed) kept = (u8 *)" is frozen. Your text could NOT be kept: what you changed since the last save is lost. Restarting in 5 seconds. ";
    // (never a copy of the token)
    if (live_changed && text_length < text_room
        && !(lower(live_file[last]) == 't' && lower(live_file[last + 1]) == 'o' && lower(live_file[last + 2]) == 'k')) {
        make_folder((u8 *)"mine"); u8 to[300]; to[0] = 0; add(to, (u8 *)"mine\\"); add_date(to); add(to, (u8 *)"_");
        put_short(to + length(to), live_file + last, 100);
        if (write_file(to, text, text_length)) {
            add(t, (u8 *)"\n"); add(t, to);
            kept = (u8 *)" is frozen. Your text is kept. Restarting in 5 seconds. ";
        }
    }
    write_file((u8 *)"extensions\\running", t, length(t)); cursor(0, 0); color(TURNED); show((u8 *)" The extension "); show(name);
    show(kept); color(NORMAL);
    pause(5000); ask(runtime, 104, 1, 0, 0, 0, 0, 0);
}

// live_holds: this one has the keys now (see hold_keys in needle/extend.c). 0 = nobody.
u64 live_holds;

// live_call_raw: jump into it. Nothing else.
void live_call_raw(u64 i)
{
    live_turn++; live_busy = i; firmware_function go = (firmware_function)live_go[i];
    go(live_image[i], system_table, 0, 0, 0, 0, 0, 0, 0, 0); live_busy = 0;
}

// live_load: get it into memory. The firmware's note about it says where it lies; its own first lines (see
// needle/compiler/words.c, part 5) say where its first order is.
u64 live_load(u64 i)
{
    u8 name[40]; copy(name, ext_called(i), NAME_WIDE); u8 *f = ext_get(name);
    if (!f) { fail_put(name, (u8 *)"it couldn't be opened", (u8 *)""); return 0; }
    u64 other = 0; u64 about = 0; u64 bad = ask(boot, 200, 0, self, get64(me + 32), (u64)f, ext_size, (u64)&other); give(f);
    if (bad) { fail_put(name, (u8 *)"the PC didn't load it", (u8 *)""); return 0; }
    if (ask(boot, 152, other, (u64)name_loaded_image, (u64)&about, 0, 0, 0)) { ask(boot, 224, other, 0, 0, 0, 0, 0); return 0; }
    put64(about + 24, get64(me + 24)); put64(about + 56, (u64)note); put32(about + 48, NOTE_SIZE);
    u64 base = get64(about + 64); live_go[i] = base + get32(base + get32(base + 60) + 40); live_image[i] = other;
    live_settings[i] = note_settings(i);
    // it finds its own name with the ears now (golem/ears.c)
    ear_open(name, ext_size); put64((u64)note + NOTE_WHEN, WHEN_BEGIN); live_call_raw(i); return 1;
}

// live_begin: all of them into memory.   live_end: and out again.
void live_begin()
{
    if (live_on) return;
    heads_read(); if (!note) { note = take(NOTE_SIZE); if (!note) return; }
    copy(note, (u8 *)"NEEDLE-Y", 8); live_on = 1; live_said[0] = 0;
    // The timer: a kind that calls a function of ours. Needle's own first order is the only place in us the firmware can jump to,
    // so it jumps there, with the timer's number, and efi_main (needle/commands.c) passes it on to live_watch.
    if (!live_timer) {
        u64 base = get64(me + 64);
        if (ask(boot, 80, 0x80000200, 8, base + get32(base + get32(base + 60) + 40), 0, (u64)&live_timer, 0)) live_timer = 0;
        else ask(boot, 88, live_timer, 1, 20000000, 0, 0, 0);
    }
    for (u64 i = 1; i < ext_count; i++) if (ext_is_on[i] && stays(i) && !live_load(i)) {
        ext_is_on[i] = 0; put_short(live_said, ext_called(i), 40); add(live_said, (u8 *)" doesn't work: look under Extensions");
    }
}
// live_end: the text closes: tell every extension that it's over, and let go of all of them.
void live_end()
{
    if (live_timer) { ask(boot, 112, live_timer, 0, 0, 0, 0, 0); live_timer = 0; }
    if (!live_on) return;
    for (u64 i = 1; i < EXT_MOST; i++) if (live_go[i]) {
        // Does it want to hear of the end ("touches: end")? Then it gives its memory back.
        put64((u64)note + NOTE_WHAT, ext_after[i] >> WHEN_END & 1);
        put64((u64)note + NOTE_WHEN, WHEN_END); live_call_raw(i); ask(boot, 224, live_image[i], 0, 0, 0, 0, 0); live_go[i] = 0;
        live_from[i] = 0; live_to[i] = 0; give(live_settings[i]); live_settings[i] = 0;
    }
    live_on = 0; live_holds = 0; give(note); note = 0; live_plain = 0; live_narrow = 0;
    live_wrap = 0; live_hides = 0; live_key_count = 0;
}

void live_change(u64 but, u64 place_, u8 *old, u64 old_size, u64 new_size, u64 deep);
void live_moment(u64 when, u64 what, u64 but, u64 deep);
// live_compare: what is different from before? Skip what is the same at the start, and at the end; the piece between is it. 1 =
// something.
u64 live_compare(u64 but, u8 *was, u64 was_size, u64 deep)
{
    u64 a = 0; while (a < was_size && a < text_length && was[a] == text[a]) a++;
    u64 z = 0; while (z < was_size - a && z < text_length - a && was[was_size - 1 - z] == text[text_length - 1 - z]) z++;
    if (was_size == text_length && a == text_length) return 0;
    live_change(but, a, was + a, was_size - a - z, text_length - a - z, deep + 1); return 1;
}
void live_save();
u64 top;                                                   // where the top line of the screen starts
u64 text_lines;                                            // how many lines of the screen the text has
u64 live_peeks;                                            // 1 = another text is on the screen for a moment: no marks

// live_mark: did it change its marks? Then remember which letters have to be drawn again.
void live_mark(u64 i)
{
    u64 a = get64((u64)note + NOTE_MARK_FROM); u64 z = get64((u64)note + NOTE_MARK_TO); u64 a0 = live_from[i];
    u64 z0 = live_to[i];
    if (!ext_marks[i] || a >= z) { a = 0; z = 0; }
    if (a == a0 && z == z0) return;
    u64 f = a; u64 t = z;                                  // only the difference: when just one end moved, only what's between
    if (!z) { f = a0; t = z0; } else if (z0) {
        if (a == a0) { f = z0; t = z; } else if (z == z0) { f = a0; t = a; } else { if (a0 < f) f = a0; if (z0 > t) t = z0; }
        if (f > t) { u64 x = f; f = t; t = x; }
    }
    if (dirty_from == dirty_to) { dirty_from = f; dirty_to = t + 1; }
    else { if (f < dirty_from) dirty_from = f; if (t + 1 > dirty_to) dirty_to = t + 1; }
    live_from[i] = a; live_to[i] = z;
}
// is_marked: has an extension marked this letter?
u64 is_marked(u64 p) { for (u64 i = 1; i < ext_count; i++) if (p >= live_from[i] && p < live_to[i]) return 1; return 0; }

// any_marked: did you mark something, to copy or type over it? Only marks of one that also listens to the keys before Needle does
// (select).
// Others mark too (brackets, replace), but only to show something.
u64 any_marked() { for (u64 i = 1; i < ext_count; i++) if (live_to[i] && ext_before[i] >> WHEN_KEY & 1) return 1; return 0; }

// live_view: does it want the text shown in another way?
void live_view(u64 i)
{
    if (get64((u64)note + NOTE_REDRAW)) live_all = 1;
    if (!ext_views[i]) return;
    u64 a = get64((u64)note + NOTE_PLAIN); u64 b = get64((u64)note + NOTE_NARROW); u64 c = get64((u64)note + NOTE_WRAP);
    if (a != live_plain || b != live_narrow || c != live_wrap) live_all = 1;
    live_plain = a; live_narrow = b; live_wrap = c; live_hide = (u64 *)get64((u64)note + NOTE_HIDE);
    live_hides = get64((u64)note + NOTE_HIDE_COUNT);
}

// live_go_to: to another text, or to another line in this one. (edit sees live_going, and does it.)
// line_place: where line number so and so of the open text begins.
u64 line_place(u64 line) { u64 p = 0; while (line > 1 && line_end(p) < text_length) { p = line_end(p) + 1; line--; } return p; }
// live_go_to: an extension wants another text to be opened, or another line.
void live_go_to(u8 *name, u64 line)
{
    if (!name[0]) return;
    if (same_path(name, live_file)) { if (line) at = line_place(line); go_name[0] = 0; return; }
    if (name != go_name) put_short(go_name, name, 200);
    go_line = line; live_going = 1;
}
