// drivers/usb/loud.c: USB loudspeakers
// (It goes on in drivers/usb/photo.c.)
//
// What flows without a pause over USB: loudspeakers, and the webcam's pictures
//
// Both stand on drivers/usb/beside.c, so they only work after "usb beside on". NOT TRIED YET, on no PC: written on 24 Dec 2026.
//
// A PIECE of the stream goes at every tick, whether it's ready or not. So many pieces are handed over ahead of time, and each one
// that is finished makes room for the next.
// If a piece gets lost nobody sends it again: in sound that's a small click, in a picture a wrong line. That's how USB wants it.
//
//   sound usb                a tone through a USB loudspeaker      sound usb FILE.wav    a file. Esc: stop
//   cam photo                one picture from the webcam, kept as photos\DATE.bmp. Its light goes on. Only when you type it: never in a task

// ---- USB loudspeakers
// They follow the open rules for sound on USB, version 1. The setting we look for: plain numbers, 16 bits, two sides, 48000 a
// second (nearly all can do that).
u64 sp_face, sp_setting, sp_pipe, sp_size, sp_times, sp_pace, sp_tunes, sp_first, sp_loud;
// sp_look: go through the device's description, and find the setting with this sound.
u64 sp_look()
{
    u64 at = 0; u64 face = 0; u64 setting = 0; u64 sort = 0; u64 plain = 0; u64 fits_ = 0; sp_pipe = 0; sp_loud = 0; sp_tunes = 0;
    while (at + 2 <= us_row_size) {
        u8 *p = us_row + at; u64 l = p[0]; if (l < 2 || at + l > us_row_size) break; at = at + l;
        if (p[1] == 4 && l >= 9) {
            sort = 0;
            if (p[5] == 1 && !p[7]) sort = p[6];
            face = p[2]; setting = p[3]; plain = 0; fits_ = 0;
            if (sort == 1) sp_first = face;
        }
        // where its loudness and "silent" are
        else if (p[1] == 0x24 && sort == 1 && l >= 7 && p[2] == 6 && !sp_loud) sp_loud = p[3];
        else if (p[1] == 0x24 && sort == 2 && l >= 7 && p[2] == 1) plain = get16((u64)p + 5) == 1;
        else if (p[1] == 0x24 && sort == 2 && l >= 14 && p[2] == 2 && p[3] == 1 && p[4] == 2 && p[5] == 2 && p[6] == 16) {
            // its speeds: a list, or from the first to the second
            u64 low = get16((u64)p + 8) | (u64)p[10] << 16;
            u64 high = get16((u64)p + 11) | (u64)p[13] << 16;
            if (!p[7]) fits_ = low <= 48000 && high >= 48000;
            for (u64 i = 0; i < p[7] && 11 + i * 3 <= l; i++) if ((get16((u64)p + 8 + i * 3) | (u64)p[10 + i * 3] << 16) == 48000) fits_ = 1;
        }
        else if (p[1] == 0x24 && sort == 2 && l == 11 && p[2] == 2 && p[3] == 1 && p[4] == 2 && p[5] == 2 && p[6] == 16
            && p[7] == 1) fits_ = (get16((u64)p + 8) | (u64)p[10] << 16) == 48000;
        else if (p[1] == 5 && l >= 7 && sort == 2 && plain && fits_ && !sp_pipe && !(p[2] & 128) && (p[3] & 3) == 1) {
            u64 w = get16((u64)p + 4); sp_face = face; sp_setting = setting; sp_pipe = p[2];
            sp_size = w & 2047; sp_times = (w >> 11 & 3) + 1; sp_pace = us_pace(p[6]);
        }
        // its speed can be chosen
        else if (p[1] == 0x25 && l >= 4 && sp_pipe && face == sp_face && setting == sp_setting) sp_tunes = p[3] & 1;
    }
    return sp_pipe != 0;
}
// sp_run: "all" moments (4 bytes each) that lie at "from". 1 = they were carried.
u64 sp_run(u64 from, u64 all)
{
    // How many bytes go out each time, and how many pieces are kept waiting ahead, so that there is no gap.
    u64 each = (u64)24 << sp_pace; u64 done = 0; u64 sent = 0; u64 finished = 0; u64 lost = 0;
    all = all * 4; u64 ahead = 1200 >> sp_pace;
    if (ahead > BE_MANY - 1) ahead = BE_MANY - 1;
    if (ahead < 4) ahead = 4;
    u64 s = ticks(); pause(50); ticks_each = (ticks() - s) / 50 + 1; s = ticks(); u64 again = s; u64 stop_ = 0;
    while (1) {
        u64 fresh = 0;
        // Put new pieces on the list, as long as there's room ahead.
        while (sent - finished < ahead && done < all && !stop_) {
            u64 n = all - done;
            if (n > each) n = each;
            u8 *p = (u8 *)be_piece(be_at); fill(p, 0, each); copy(p, (u8 *)from + done, n);
            be_add(each, sp_size); done = done + n; sent++; fresh = 1;
        }
        if (fresh) be_ring();
        // Which ones are done?
        while (be_done()) { finished++; s = ticks(); if (xh_code != 1 && xh_code != 13) lost++; }
        if (sent == finished && (done >= all || stop_)) break;
        // If nothing gets done for two seconds, stop. The alarm clock is set again and again as long as it goes well.
        if (since(s) > 2000) { xh_why = (u8 *)"the loudspeaker takes nothing"; return 0; }
        if (since(again) > 60000) { alarm_clock(120); again = ticks(); }
        if (key_now() == ESC) stop_ = 1;
        pause(2);
    }
    show_line((u8 *)"Played through the USB loudspeaker.");
    ear_part((u8 *)"sound", (u8 *)"played with", (u8 *)"USB loudspeaker", 0);
    if (lost) {
        show((u8 *)"  "); show_number(lost); show((u8 *)" of "); show_number(sent);
        show_line((u8 *)" pieces were lost on the way.");
    }
    return 1;
}
// sp_play: play this through a USB speaker or headset.
void sp_play(u64 from, u64 moments)
{
    if (!us_find(1, 2)) { show((u8 *)"sound usb: "); show_line(xh_why); return; }
    u64 fits_ = sp_look(); give(us_row); us_row = 0;
    if (!fits_) {
        show_line((u8 *)"sound usb: it can't do 48000 a second with 16 bits and two sides (by the first rules for USB sound), and Golem knows no other way yet");
        return;
    }
    if (((u64)24 << sp_pace) > sp_size * sp_times || ((u64)24 << sp_pace) > 4096) {
        show_line((u8 *)"sound usb: its pipe is too narrow for that");
        return;
    }
    if (!be_may()) return;
    u64 good = be_begin(sp_pipe, sp_size, sp_times, sp_pace);
    if (good) {
        u8 q[4]; xh_why = (u8 *)"it doesn't take its setting"; good = us_order(1, 11, sp_setting, sp_face, q, 0);
        if (good && sp_tunes) { put32((u64)q, 48000); us_order(0x22, 1, 0x100, sp_pipe, q, 3); }
        // (not silent. If it has no such switch, it says no, and that's fine)
        if (good && sp_loud) { q[0] = 0; us_order(0x21, 1, 0x100, sp_loud << 8 | sp_first, q, 1); }
        if (good) good = sp_run(from, moments);
        u8 *why = xh_why; us_order(1, 11, 0, sp_face, q, 0); if (!be_end()) good = 0; else xh_why = why;
    }
    if (!good && !be_broken) { show((u8 *)"sound usb: "); show_line(xh_why); }
    be_over();
}
// sp_command: sound usb, or sound usb FILE.
void sp_command(u8 *w)
{
    while (*w == ' ') w++;
    if (!*w) {
        u8 *m = take(SOUND_EACH * 4); if (!m) { show_line((u8 *)"sound: there isn't enough memory"); return; }
        tone_into((u64)m, 440, SOUND_EACH, sound_loud()); sp_play((u64)m, SOUND_EACH); give(m); return;
    }
    u8 *f = read_file(w); if (!f) { show_line((u8 *)"sound usb: no such file"); return; }
    if (!wav_look(f, file_size)) { show((u8 *)"sound: "); show_line(sound_why); give(f); return; }
    u64 n = wav_moments(); u8 *m = 0; if (n) m = take(n * 4);
    if (!m) show_line((u8 *)"sound usb: there is nothing in it, or not enough memory"); else {
        wav_into((u64)m, f, n, sound_loud()); sp_play((u64)m, n);
    }
    give(m); give(f);
}
