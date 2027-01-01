// drivers/blue/headset.c: headphones: playing, and their commands
// (It belongs to drivers/blue/pipes.c, which says what all of it is about.)

// ---- Playing
// hd_play: "all" moments (4 bytes each) that lie at "from". 1 = all of it went out, or you pressed Esc.
u64 hd_play(u64 from, u64 all)
{
    u64 i = hd_sound - 1; u64 most = hd_most[i]; if (most > hd_big - 4) most = hd_big - 4; if (most > 1000) most = 1000;
    u64 frames = (most - 13) / hd_frame_size();
    if (frames > 15) frames = 15;
    bl_why = (u8 *)"their parcels are too small";
    if (most < 13 || !frames) return 0;
    hd_out[10] = (u8)(hd_ear << 2); bl_why = (u8 *)"they don't start"; if (!hd_question(7, 1)) return 0;
    hd_begin_sound(); u64 done = 0; u64 number = 0; u64 s = ticks(); u64 moved = s; u64 good = 1;
    while (done + 128 <= all) {
        // ahead of the clock, or too many parcels on the way? Then listen a little
        // (news about it got lost)
        u64 full = hd_flying + 1 >= hd_many; if (full && since(moved) > 300) { hd_flying = 0; full = 0; }
        if (done / 48 > since(s) + HD_AHEAD || full) {
            hd_turn(); if (!hd_on) { bl_why = (u8 *)"the connection has gone"; good = 0; break; }
            if (key_now() == ESC) break; continue;
        }
        // The parcel: 12 bytes with its number and its time (biggest part first), how many frames, the frames.
        u8 *o = hd_out + 8; fill(o, 0, 13); o[0] = 0x80; o[1] = 0x60; put_big16(o + 2, number);
        put_big32(o + 4, done); put_big32(o + 8, 1); u64 k = 0;
        while (k < frames && done + 128 <= all) {
            hd_frame(from + done * 4, o + 13 + k * hd_frame_size()); done = done + 128; k++;
        }
        o[12] = (u8)k; number = (number + 1) & 0xffff;
        if (!hd_carry(hd_far[i], 13 + k * hd_frame_size())) { bl_why = (u8 *)"a parcel didn't get through"; good = 0; break; }
        moved = ticks(); if (!(number & 15)) hd_turn();
        if (!(number & 2047)) alarm_clock(120);
    }
    if (good) { u64 e = ticks(); while (since(e) < HD_AHEAD + 200 && hd_on) hd_turn(); }      // the rest plays out
    if (hd_on) { hd_out[10] = (u8)(hd_ear << 2); hd_question(9, 1); } return good;
}

// ---- The commands
// hd_wake: the chip, its repairs, and what headphones need: simple pairing, and what we are (a laptop that sends sound).
u64 hd_wake()
{
    if (!bl_wake()) { bl_failed(); return 0; }
    if (!bl_start()) return 0;
    u8 q[8]; u64 s = ticks(); pause(50); ticks_each = (ticks() - s) / 50 + 1;
    put32((u64)q, 0xfffbffff); put32((u64)q + 4, 0x3dbff807);
    if (!bl_do(BL_RESET, q, 0) || !bl_do(0x0c01, q, 8)) { bl_failed(); return 0; }
    q[0] = 1; bl_do(0x0c56, q, 1); q[0] = 0x0c; q[1] = 1; q[2] = 0x28; bl_do(0x0c24, q, 3);
    if (!bl_do(0x1005, q, 0)) { bl_failed(); return 0; }
    hd_big = get16((u64)bl_e + 6); hd_many = get16((u64)bl_e + 9); if (hd_big > 1100) hd_big = 1100; if (hd_many < 2) hd_many = 2;
    if (hd_big < 200 || !hd_pipes()) { show_line((u8 *)"blue: the chip has no pipes for sound"); return 0; } return 1;
}
// hd_name: show a device's name. In a report it's left out, and no photo is taken while it stands on the screen.
void hd_name(u8 *t)
{
    if (record) show((u8 *)"(name left out)"); else if (*t) {
        token_shown = 1; show(t);
    } else show((u8 *)"(no name)");
}
// hd_join: connection, secret, channels. If the kept secret doesn't fit any more (they were reset), it is forgotten, and you're
// told.
u64 hd_join(u8 *b)
{
    if (!hd_connect(b)) return 0;
    if (!hd_trust()) {
        if (hd_told == 5 || hd_told == 6) bl_why = (u8 *)"they have forgotten us. Put them in pairing mode, and type: blue pair";
        return 0;
    }
    hd_talk = hd_channel(25); return hd_talk && hd_choose();
}

// hd_pair: find a headset that waits to be found, and get to know it.
void hd_pair(u8 *want)
{
    if (!bl_all) bl_all = take(B_MOST * B_EACH); if (!bl_all) { show_line((u8 *)"blue: there isn't enough memory"); return; }
    if (!bl_begin()) return; alarm_clock(180); bl_many = 0;
    if (hd_wake()) {
        show_line((u8 *)"Looking for headphones. They have to be in pairing mode now ...");
        u8 *best = 0; bl_many = 0; u8 none[8]; none[0] = 1;
        if (!bl_call_out()) bl_failed();
        for (u64 i = 0; i < bl_many; i++) {
            u8 *b = bl_all + i * B_EACH; if (b[6] || (!*want && (b[9] & 31) != 4)) continue;      // (4 = sound and pictures)
            if (*want && !starts(b + 16, want)) continue;
            if (!best || b[7] < best[7]) best = b;
        }
        if (!best) {
            show_line((u8 *)"No headphones were found. Hold their button until they blink or say \"pairing\", then again. Who is around: blue list");
        }
        else {
            bl_do(0x0c56, none, 1); copy(hd_who, best, 6); show((u8 *)"Found: ");
            hd_name(best + 16); show_line((u8 *)". Pairing ...");
            hd_read(); u8 *old = hd_find(hd_who); if (old) fill(old, 0, HD_EACH);      // (a fresh secret)
            u64 good = hd_join(best); u8 *k = hd_find(hd_who);
            if (k && hd_paired) {
                copy(k + 22, best + 11, 1); fill(k + 25, 0, 39); u64 n = length(best + 16);
                if (n > 38) n = 38;
                copy(k + 25, best + 16, n);
            }
            if (k && hd_paired && !hd_write()) show_line((u8 *)"(The secret couldn't be kept on the pendrive, so it only lasts until they're switched off.)");
            if (good) show_line((u8 *)"Paired, and their ear is open. Now: blue tone, or blue play FILE.wav"); else bl_failed();
            hd_leave();
        }
        bl_do(BL_RESET, none, 0);
    }
    fill(hd_kept, 0, 256); bl_end();
}
// hd_hear: play what lies at "from", through the first of the kept ones that answers.
void hd_hear(u64 from, u64 moments)
{
    if (!bl_begin()) return; alarm_clock(120); hd_read(); u64 any = 0; u64 good = 0;
    if (hd_wake()) {
        for (u64 i = 0; i < HD_KEPT && !good; i++) {
            u8 *k = hd_kept + i * HD_EACH;
            if (k[24] != 1) continue;
            any = 1; copy(hd_who, k, 6); show((u8 *)"Calling "); hd_name(k + 25);
            show_line((u8 *)" ...");
            if (!hd_join(0)) { bl_failed(); hd_leave(); continue; }
            show_line((u8 *)"Playing. Esc: stop"); good = 1;
            if (hd_play(from, moments)) {
                show_line((u8 *)"Played.");
                ear_part((u8 *)"blue", (u8 *)"played with", (u8 *)"headphones", 0);
            } else bl_failed();
            hd_leave();
        }
        if (!any) show_line((u8 *)"blue: no headphones are paired yet. Put yours in pairing mode, and type: blue pair");
        bl_do(BL_RESET, hd_who, 0);
    }
    fill(hd_kept, 0, 256); bl_end();
}
// hd_home: at the start of a pendrive of Golem's own: it has no headphones yet, but the Golem on the PC's disk has some? Then
// they come along, once, so nobody has to pair them again (his words, 27 Dec 2026: "let it remember my bluetooth device"). The
// file on the PC isn't trusted blindly: it has to be exactly as long as ours, and the names in it get an end. The worst that a
// false one could do is to send a tone to the wrong ears.
void hd_home()
{
    if (!root_pc || exists(hd_file()) || stick_locked()) return;
    u64 f = open_in(root_pc, hd_file(), 1, 0, 0); if (!f) return;
    u8 t[264]; u8 n[8]; put64((u64)n, 257); u64 bad = ask(f, 32, f, (u64)n, (u64)t, 0, 0, 0); close(f);
    if (!bad && get64((u64)n) == 256) {
        for (u64 i = 0; i < HD_KEPT; i++) t[i * HD_EACH + 63] = 0;
        copy(hd_kept, t, 256); if (hd_write()) write_log((u8 *)"the headphones came along from the PC's disk", (u8 *)"");
        fill(hd_kept, 0, 256);
    }
    fill(t, 0, 264);
}
// hd_command: the words of "blue" that belong here. 1 = it was one of them.
u64 hd_command(u8 *w)
{
    if (same(w, (u8 *)"pair") || starts(w, (u8 *)"pair ")) { w = w + 4; while (*w == ' ') w++; hd_pair(w); return 1; }
    if (same(w, (u8 *)"forget")) { delete(hd_file()); show_line((u8 *)"blue: all paired headphones are forgotten."); return 1; }
    if (same(w, (u8 *)"tone")) {
        u8 *m = take(SOUND_EACH * 4); if (!m) { show_line((u8 *)"blue: there isn't enough memory"); return 1; }
        tone_into((u64)m, 440, SOUND_EACH, sound_loud()); hd_hear((u64)m, SOUND_EACH); give(m); return 1;
    }
    if (!starts(w, (u8 *)"play ")) return 0;
    w = w + 5; while (*w == ' ') w++; u8 *f = read_file(w); if (!f) { show_line((u8 *)"blue: no such file"); return 1; }
    if (!wav_look(f, file_size)) { show((u8 *)"blue: "); show_line(sound_why); give(f); return 1; }
    u64 n = wav_moments(); u8 *m = 0; if (n) m = take(n * 4);
    if (!m) show_line((u8 *)"blue: there is nothing in it, or not enough memory"); else {
        wav_into((u64)m, f, n, sound_loud()); hd_hear((u64)m, n);
    }
    give(m); give(f); return 1;
}
