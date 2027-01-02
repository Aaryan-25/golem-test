// mantle/view/typing.c: a room to type in: screen, keys, clock, Esc, saves
//
// A little program runs in this room, and believes that it has a whole PC for itself: it writes letters into the screen's memory,
// asks the keyboard for keys, and shows the time from the clock. It's there to try all of that. Later a real system takes its
// place.
//
// F7, if the room's settings say so, takes a picture of it (mantle/view/shot.c).
// Esc held down for half a second: the room stands still, and Lantern comes up over its last picture. F12 does the same at once,
// whatever Esc does. (A short press of Esc is the room's own: mantle/view/screen.c.) GO ON in Lantern's menu (or: mantle room)
// goes on, exactly where it was.

// The program, in words:
//   empty the screen, and write the greeting (it lies at 1280 hex)
//   again and again: tell the screen where the cursor is; read the clock, and write it at the top right; is a key waiting?
//   if so, look in the table for its letter (at 1200 hex, and with Shift at 1240), and write it. Enter: next line. Backspace: one back. When the screen is full, it moves up
u8 typing_program[300] = {
    0xbc, 0x00, 0x80, 0x00, 0x00, 0xfc, 0xbf, 0x00, 0x80, 0x0b, 0x00, 0xb9, 0xd0, 0x07, 0x00, 0x00, 0x66, 0xb8, 0x20, 0x07, 0xf3,
        0x66, 0xab, 0xbe, 0x80, 0x12, 0x00, 0x00, 0x31, 0xdb, 0xac, 0x84, 0xc0, 0x74, 0x07, 0xe8, 0x75, 0x00, 0x00, 0x00,
    0xeb, 0xf4, 0xe8, 0xcd, 0x00, 0x00, 0x00, 0x31, 0xc0, 0xbf, 0x9c, 0x80, 0x0b, 0x00, 0xe8, 0xd6, 0x00, 0x00, 0x00, 0xc6, 0x47,
        0x04, 0x3a, 0xb0, 0x02, 0xe8, 0xcb, 0x00, 0x00, 0x00, 0xc6, 0x47, 0x04, 0x3a, 0xb0, 0x04, 0xe8, 0xc0, 0x00, 0x00,
    0x00, 0xe4, 0x64, 0xa8, 0x01, 0x74, 0xd3, 0xe4, 0x60, 0x3c, 0x2a, 0x74, 0x2e, 0x3c, 0x36, 0x74, 0x2a, 0x3c, 0xaa, 0x74, 0x2f,
        0x3c, 0xb6, 0x74, 0x2b, 0xa8, 0x80, 0x75, 0xbd, 0x0f, 0xb6, 0xc0, 0x3c, 0x3a, 0x73, 0xb6, 0x02, 0x05, 0x2a, 0x11,
    0x00, 0x00, 0x8a, 0x80, 0x00, 0x12, 0x00, 0x00, 0x84, 0xc0, 0x74, 0xa6, 0xe8, 0x14, 0x00, 0x00, 0x00, 0xeb, 0x9f, 0xc6, 0x05,
        0x2a, 0x11, 0x00, 0x00, 0x40, 0xeb, 0x96, 0xc6, 0x05, 0x2a, 0x11, 0x00, 0x00, 0x00, 0xeb, 0x8d, 0x3c, 0x0a, 0x74,
    0x0e, 0x3c, 0x08, 0x74, 0x48, 0x88, 0x84, 0x1b, 0x00, 0x80, 0x0b, 0x00, 0x43, 0xeb, 0x10, 0x89, 0xd8, 0x31, 0xd2, 0xb9, 0x50,
        0x00, 0x00, 0x00, 0xf7, 0xf1, 0x40, 0xf7, 0xe1, 0x89, 0xc3, 0x81, 0xfb, 0xd0, 0x07, 0x00, 0x00, 0x72, 0x25, 0x56,
    0x57, 0xbf, 0xa0, 0x80, 0x0b, 0x00, 0xbe, 0x40, 0x81, 0x0b, 0x00, 0xb9, 0x30, 0x07, 0x00, 0x00, 0xf3, 0x66, 0xa5, 0x66, 0xb8,
        0x20, 0x07, 0xb9, 0x50, 0x00, 0x00, 0x00, 0xf3, 0x66, 0xab, 0x5f, 0x5e, 0x83, 0xeb, 0x50, 0xc3, 0x83, 0xfb, 0x50,
    0x76, 0xfa, 0x4b, 0xc6, 0x84, 0x1b, 0x00, 0x80, 0x0b, 0x00, 0x20, 0xc3, 0xba, 0xd4, 0x03, 0x00, 0x00, 0xb0, 0x0e, 0xee, 0x42,
        0x88, 0xf8, 0xee, 0x4a, 0xb0, 0x0f, 0xee, 0x42, 0x88, 0xd8, 0xee, 0xc3, 0xe6, 0x70, 0xe4, 0x71, 0x88, 0xc4, 0xc0,
    0xe8, 0x04, 0x80, 0xe4, 0x0f, 0x66, 0x05, 0x30, 0x30, 0x88, 0x07, 0x88, 0x67, 0x02, 0x83, 0xef, 0x06, 0xc3, 0x00, 0x90
};
// greeting: what the first room says to you.
u8 *greeting()
{
    return (u8 *)"\nThis is a room. The program you're typing into runs in memory of its own,\nand thinks it has a whole PC for itself. Golem is its BIOS.\n\nType something, press F5 to save the room, type more, and then F9.\n\n";
}

// typing_start: a new room, with the program, its two tables of letters and the greeting.
u64 typing_start()
{
    if (!room_make(ROOM_16, typing_program, 300)) return 0;
    u8 *a = (u8 *)room_at + 0x1200; copy(a, plain_keys(), 58); copy(a + 64, shift_keys(), 58);
    for (u64 i = 0; i < 122; i++) if (a[i] == ' ' || a[i] == 0) a[i] = 0;
    for (u64 i = 0; i < 128; i = i + 64) { a[i + 57] = ' '; a[i + 28] = 10; a[i + 14] = 8; }
    copy((u8 *)room_at + 0x1280, greeting(), length(greeting()) + 1); return 1;
}

// keys_line: the line under a room, with the keys that work there.
u8 *keys_line()
{
    if (may_pictured()) return (u8 *)" F12, or hold Esc: out, the room waits  F5 save  F7 picture  F9 newest save  F10 throw away";
    if (DANGER) return (u8 *)" F12, or hold Esc: back, the room waits  F5 save  F9 newest save  F10 throw away";
    return (u8 *)" F12, or hold Esc: Lantern, the room waits  F5 save  F9 newest save  F10 throw away";
}
u8 say_line[120];
// say_two: two texts on that line.
void say_two(u8 *a, u8 *b) { say_line[0] = 0; add(say_line, a); add(say_line, b); screen_line(say_line); }

// room_end_waiting: throw away a room that stands still: there's no engine to switch off.
void room_end_waiting() { disk_goes_back(); memory_wipe(); note_wipe(); }

// The page that Mantle writes on is put aside while the room has the screen.
u8 *page_kept;
// page_away: put Mantle's page aside, before the room gets the screen.   page_back: and show it again.
void page_away() { page_kept = page_text; page_text = 0; }
void page_back() { page_text = page_kept; ask(screen, 64, screen, 1, 0, 0, 0, 0); }      // (and the cursor may blink again)
// page_away_end: a room's end: first the page goes, then the end: the report of a virus room is written on it.
void page_away_end() { clear(); page_back(); }

// picture_keep: Lantern comes up OVER the room's last picture: so a copy of our screen goes along on the desk, four times darker
// (lantern/look/pixels.c draws on it). The room itself gets nothing of that.
// Only if the room had shown something; without memory for it, Lantern's ground is black, as always.   picture_forget: the copy
// isn't needed any more. It's what the room showed, so it's wiped.
void picture_forget()
{
    u8 *p = (u8 *)get64((u64)desk + DESK_BEHIND);
    if (p) {
        fill(p, 0, get64((u64)p)); give(p);
    }
    put64((u64)desk + DESK_BEHIND, 0);
}
// picture_keep: keep the room's last picture: Lantern shows it behind the sand while the room waits.
void picture_keep()
{
    picture_forget(); u64 was = token_shown; token_shown = 0; u8 *dots = screen_copy(); token_shown = was; if (!dots) return;
    u64 n = copy_wide * copy_high * 4; u8 *p = take(n + 24); if (!p) { give(dots); return; }
    put64((u64)p, n + 24); put64((u64)p + 8, copy_wide); put64((u64)p + 16, copy_high);
    u64 *from = (u64 *)dots; u64 *to = (u64 *)(p + 24);
    for (u64 i = 0; i < n / 8; i++) to[i] = from[i] >> 2 & 0x3f3f3f003f3f3f;
    fill(dots, 0, n); give(dots); put64((u64)desk + DESK_BEHIND, (u64)p);
}

// room_over: the room ended, or is thrown away: its last moment goes too, or it would come back from there. But if it fell over
// (crashed), or what it wrote couldn't be put into its disk, the last moment stays: then you can still go back.
void room_over(u64 waits)
{
    u8 name[60]; copy(name, may_name(), 48); name[48] = 0;
    last_goes = waits || (ended != E_CRASHED && ended != E_REFUSED && ended != E_UNKNOWN && ended != E_BROKEN
        && ended != E_WALL);
    if (waits) room_end_waiting(); else room_end();
    if (last_goes && !back_lost && !spoiled) last_delete(name);
    last_goes = 0;
}
// room_keeps: Lantern comes, and the room stands still: its last moment is written down by itself. "hurry": the pendrive was
// pulled out:
// no key can stop it. The answer: 1 = it's safe on the pendrive (or there's nothing to save), 0 = no, 2 = you stopped it.
u64 room_keeps(u64 hurry)
{
    if (!*may_name() || may_throw()) return 1;
    alarm_clock(60); u64 r = keep_room(!hurry); alarm_clock(60); return r;
}
// room_caught: Mantle was caught at the second wall in the last moment, while the room was already standing still. It's gone, and
// its last moment from before stays.
u64 room_caught()
{
    ended = E_WALL; page_away_end(); room_end_waiting(); how_it_ended(); show_line((u8 *)"Golem is fine."); return 0;
}
// room_session: you're in the room, until Esc, or until it's thrown away. "waiting" is where the note of a waiting room is (0 =
// there is none). The answer is the same for next time.   kind: 1 = it's about a room with Linux, 2 = about one with a disk, 3 =
// the same with a UEFI; then "words" is the disk's name.
u64 linux_start();                                         // further down: mantle/making/linux.c
u64 disk_start(u8 *name); u64 uefi_start(u8 *name);        // further down: mantle/bios/tools.c and mantle/making/uefi.c
u64 room_session(u64 waiting, u8 *words, u64 kind)
{
    u64 there = note_find(waiting); u64 first_ = 0; watch_start(); picture_forget();
    if (there && same(words, (u8 *)"throw")) { room_over(1); show_line((u8 *)"The room is wiped, and gone."); return 0; }
    // save: the same as F5, but from outside, for a room that waits (Lantern: ROOMS, SAVE). It stands still already, and goes on
    // waiting afterwards.
    // Words about the room that waits: save it, or throw it away.
    if (same(words, (u8 *)"save")) {
        if (!there) {
            show_line((u8 *)"No room waits, so there's nothing to save. Start one first (mantle room, mantle linux), and hold Esc in it.");
            return waiting;
        }
        may_again(); if (may_throw()) { show_line((u8 *)"This room is one to throw away: no saves."); return room_note; }
        alarm_clock(180);
        if (save_room()) {
            show((u8 *)"Saved: "); show_line(save_name);
        } else show_line((u8 *)"NOT SAVED: the pendrive is full, or can't be written to.");
        alarm_clock(60);
        return room_note;
    }
    if (there && same(words, (u8 *)"forget")) {
        memory_wipe(); note_wipe();
        show_line((u8 *)"The room is wiped, and gone, and its disk is as it was before.");
        return 0;
    }
    // Bring back its last moment (mantle/making/go.c).
    if (starts(words, (u8 *)"last ")) {
        if (!load_last(words + 5)) {
            show_line((u8 *)"Its last moment can't be brought back (damaged, its disk is gone or was changed from outside, or not enough memory).");
            show((u8 *)"To begin from its disk again: mantle room throw "); show_line(words + 5);
            if (room_note && !room_at) note_wipe();
            return room_note;
        }
        there = 1;
    }
    // Go back to a save.
    if (starts(words, (u8 *)"load ")) {
        if (!save_pick(words + 5) || !load_room()) {
            show_line((u8 *)"That save isn't there, or can't be loaded (damaged, its disk is gone or changed, or not enough memory). mantle saves: the list.");
            if (room_note && !room_at) note_wipe();
            return room_note;
        }
        there = 1;
    }
    if (same(words, (u8 *)"load")) {
        if (!newest_save()) {
            show_line((u8 *)"There are no saves yet: F5 in a room makes one.");
            return waiting;
        }
        if (!load_room()) {
            show_line((u8 *)"That save can't be loaded (damaged, or not enough memory).");
            return room_note;
        }
        there = 1;
    }
    // A room waits, and you want another one: only one can be there, and the waiting one is never thrown away without a clear
    // word.
    if (there && same(words, (u8 *)"new")) { room_over(1); there = 0; }
    if (there && kind == 1 && get64(room_note + NOTE_KIND) != 1) {
        show_line((u8 *)"Another room waits. mantle room: go on there. mantle linux new: throw it away, and start Linux.");
        return waiting;
    }
    if (there && kind > 1 && (!same(words, disk_name()) || !may_same())) {
        show_line((u8 *)"Another room waits. mantle room: go on there. mantle room throw: throw it away; then try again.");
        return waiting;
    }
    if (there) may_again();                                // (its settings may have changed while it waited)
    // (a new room without settings of its own, as with "mantle linux": nobody could have said no to the second wall, so it
    // stands)
    if (!there && !may_next[MA_NAME]) may_new_wall();
    if (there) first_ = room_wake(); else if (kind) {
        if (kind == 1) first_ = linux_start(); else if (kind == 3) first_ = uefi_start(words);
        else first_ = disk_start(words);
        if (!first_) {
            room_end();
            return 0;
        }
    } else first_ = typing_start();
    if (!first_) {
        show_line((u8 *)"The room can't be started: not enough memory, or the processor refused.");
        room_end();
        return 0;
    }
    u64 since = ticks(); u64 hurry = 0; u64 late = 0; u64 calm = 0; u64 told = 0; page_away(); clear(); screen_place();
    with_screen = 1; screen_line(keys_line()); screen_draw(1);
    if (!in_picture) ask(screen, 64, screen, 1, 0, 0, 0, 0);
    while (1) {
        // every ten seconds: "we're still alive", so the PC's alarm clock doesn't ring
        room_key = 0; room_run(10000); alarm_clock(60);
        // It ran for a minute without a freeze? Then the note goes: if you switch the laptop off now, inside the room, that isn't
        // Mantle's fault, and it isn't set aside for it.
        // (The alarm clock stays on. Should it freeze later, the PC still restarts by itself.)
        if (!calm && ended == E_HUNG && (ticks() - since) / ticks_ms > 60000) { calm = 1; delete((u8 *)"mantle\\trying"); }
        // (its settings say how long)
        if (ended == E_HUNG && may_minutes() && (ticks() - since) / ticks_ms / 60000 >= may_minutes()) {
            late = 1; ended = E_YOU; room_key = ESC;
        }
        // (only the ten seconds were over. The line that said where a picture lies goes, and the one about the keys comes back)
        if (ended == E_HUNG) { if (told) { told = 0; screen_line(keys_line()); } continue; }
        if (ended != E_YOU) {
            u64 wall_ = ended == E_WALL; page_away_end(); room_over(0); how_it_ended();
            if (wall_) show_line((u8 *)"Golem is fine.");
            else show_line((u8 *)"The room ended by itself, and is gone. Golem is fine.");
            return 0;
        }
        if ((room_key == ESC || room_key == HURRY) && may_throw()) {
            page_away_end(); room_end();
            show_line((u8 *)"This room is one to throw away: it's wiped, and gone.");
            return 0;
        }
        if (room_key == HURRY) hurry = 1;
        if (room_key == ESC || hurry) break;
        // (a picture: the room only stands still for that moment, and goes on by itself)
        if (room_key == F7) { shot_key(); told = 1; continue; }
        if ((room_key == F5 || room_key == F9) && may_throw()) {
            screen_line((u8 *)" this room is one to throw away: no saves"); continue;
        }
        if (room_key == F10) {
            page_away_end(); room_over(0);
            show_line((u8 *)"The room is wiped, and gone. Its saves are still there.");
            return 0;
        }
        // F5 and F9 need it to stand still
        alarm_clock(180); room_pause(); if (spoiled) return room_caught(); u64 asked = room_key;
        if (asked == F5) {
            screen_line((u8 *)" saving ...");
            if (save_room()) say_two((u8 *)" saved: ", save_name);
            else screen_line((u8 *)" NOT SAVED: the pendrive is full, or can't be written to");
        }
        else {
            if (!newest_save()) screen_line((u8 *)" there are no saves yet: F5 makes one");
            else if (load_room()) say_two((u8 *)" back to: ", save_name);
            else screen_line((u8 *)" that save can't be loaded: it's damaged, or there isn't enough memory");
        }
        if (!room_note || !room_at || !room_wake()) {
            room_end(); clear(); page_back();
            show_line((u8 *)"The room couldn't go on, and is gone.");
            return 0;
        }
        screen_draw(1); room_run(2500);
        if (ended == E_HUNG) screen_line(keys_line());
        else if (ended == E_YOU && room_key == ESC && !may_throw()) break;
    }
    if (!hurry) esc_over();
    room_pause();
    // (saying goodbye on the internet is done in the small room too: even there Mantle can be caught)
    if (spoiled) return room_caught();
    picture_keep(); u64 kept = room_keeps(hurry); clear(); page_back();
    if (!kept) show_line((u8 *)"ITS LAST MOMENT COULDN'T BE SAVED: is the pendrive full? The room waits, but only as long as the PC is on. (mantle room keep tries it again)");
    if (late) show_line((u8 *)"Its minutes are over (its settings say how many). It waits: mantle room gives it the same time again.");
    return room_note;
}
