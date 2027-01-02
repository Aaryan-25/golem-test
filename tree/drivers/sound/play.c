// drivers/sound/play.c: playing: how loud, a tone, and a WAV file
// (It belongs to drivers/sound/chip.c, which says what all of it is about.)

// ---- Playing

// sound_loud: how loud, 0 to 100. It's kept in golem\loud. Without that file: 30.
// loud_note: the file in which the loudness is kept.
u8 *loud_note() { return (u8 *)"golem\\loud"; }
// number_in: the number at the beginning of a text.
u64 number_in(u8 *t) { u64 n = 0; for (u64 i = 0; is_number(t[i]) && i < 6; i++) n = n * 10 + t[i] - '0'; return n; }
// sound_loud: your loudness, 0 to 100. Never set: 30.
// sound_off_note: the note that says: no sound at all (a setting).
u8 *sound_off_note() { return (u8 *)"golem\\sound-off"; }
// sound_loud: the same; and 0 as long as SETTINGS says that there's no sound at all.
u64 sound_loud()
{
    if (exists(sound_off_note())) return 0;
    u8 *t = read_file(loud_note()); u64 n = 30; if (t && is_number(t[0])) n = number_in(t); give(t); if (n > 100) n = 100;
    return n;
}

// sound_way_open: tell the chip where the sound lies: "all" bytes from M_SOUND on, in two pieces of the same size (each a
// multiple of 128). After the end it begins again, until its switch goes off.
void sound_way_open(u64 all)
{
    u64 half = all / 2; u64 list_ = sound_memory + M_PIECES;
    put64(list_, sound_memory + M_SOUND); put32(list_ + 8, half); put32(list_ + 12, 0);
    put64(list_ + 16, sound_memory + M_SOUND + half); put32(list_ + 24, half); put32(list_ + 28, 0);
    // the ways out lie behind the ways in
    sound_way = 0x80 + (s_get(S_CAN, 2) >> 8 & 15) * 32; u64 w = sound_way;
    // from the beginning
    s_put(w + W_SWITCH, 1, 0); s_wait(w + W_SWITCH, 1, 2, 0, 50); s_put(w + W_SWITCH, 1, 1); s_wait(w + W_SWITCH, 1, 1, 1, 50);
    s_put(w + W_SWITCH, 1, 0); s_wait(w + W_SWITCH, 1, 1, 0, 50);
    s_put(w + W_NAME, 1, 0x10); s_put(w + W_LENGTH, 4, all); s_put(w + W_LAST, 2, 1); s_put(w + W_KIND, 2, 0x11);
    s_put(w + W_LOW, 4, list_); s_put(w + W_HIGH, 4, list_ >> 32); s_put(w + W_STATE, 1, 0x1c);
}
// sound_run: play what lies in our memory from M_SOUND on ("bytes" long). It ends by itself, or with Esc. 1 = the chip really
// fetched it.
u64 sound_run(u64 bytes)
{
    // Behind the sound a tenth of a second of silence, so the end isn't cut off. And the chip wants whole pieces of 128, at least
    // two.
    u64 all = (bytes + SOUND_EACH * 4 / 10 + 255) / 256 * 256; sound_way_open(all); u64 w = sound_way;
    s_put(w + W_SWITCH, 1, 2); u64 time = 0; u64 last_ = 0; u64 still = 0; u64 most = all / (SOUND_EACH * 4 / 1000) + 500;
    u64 went = 0;
    while (time < most) {
        pause(10); time = time + 10; u64 at = s_get(w + W_AT, 4); if (at >= bytes) { went = 1; break; }
        if (at < last_) { went = 1; break; }               // it began again: we were late
        if (at == last_) still = still + 10; else still = 0;
        if (still > 500) { sound_why = (u8 *)"the chip doesn't fetch the numbers"; break; }
        last_ = at; if (key_now() == ESC) { went = 1; break; }
    }
    if (!went && still <= 500) sound_why = (u8 *)"it took too long";
    s_put(w + W_SWITCH, 1, 0); s_wait(w + W_SWITCH, 1, 2, 0, 50); return went;
}

// tone_into: a tone. "pitch" = how many times a second it goes up and down. Half a wave is a bow like a thrown ball: up quickly,
// slower, and down again (x times what is left of x).
// The first and last hundredth of a second get louder and softer, otherwise it clicks.
void tone_into(u64 to, u64 pitch, u64 n, u64 loud_)
{
    for (u64 i = 0; i < n; i++) {
        u64 p = (i * pitch * 65536 / SOUND_EACH) & 65535; u64 x = p & 32767; u64 v = x * (32768 - x) >> 13;
        v = v * loud_ / 100 / 2; u64 soft = 480;
        if (i < 480) soft = i; else if (n - i < 480) soft = n - i;
        v = v * soft / 480; if (p > 32767) v = 0 - v;      // the other half of the wave goes the other way
        put16(to + i * 4, v); put16(to + i * 4 + 2, v);
    }
}

// wav_into: a file of the kind .wav holds the same sort of numbers, with a few facts in front. Other speeds are stretched to
// ours: for each of our moments, take the number that is nearest.
// wav_look finds the facts, wav_into fills the memory.
// where its numbers begin, how many bytes, one ear or two, how many a second
u64 wav_at, wav_bytes, wav_ears, wav_each;
// wav_look: the facts of a WAV file: where its sound begins, how long it is, how many ears, how many numbers a second. 0 = it
// isn't one we know.
u64 wav_look(u8 *f, u64 n)
{
    wav_at = 0; wav_ears = 0;
    if (n < 44 || !same_bytes(f, (u8 *)"RIFF", 4) || !same_bytes(f + 8, (u8 *)"WAVE", 4)) {
        sound_why = (u8 *)"that isn't a .wav file"; return 0;
    }
    u64 i = 12; u64 right = 0;
    // the file is in pieces: 4 letters name, 4 bytes length, and what is in it
    while (i + 8 <= n && !wav_at) {
        u64 l = get32((u64)f + i + 4); u64 in_ = (u64)f + i + 8;
        if (same_bytes(f + i, (u8 *)"fmt ", 4) && l >= 16 && i + 24 <= n) {
            u64 k = get16(in_); right = (k == 1 || k == 0xfffe) && get16(in_ + 14) == 16; wav_ears = get16(in_ + 2);
            wav_each = get32(in_ + 4);
        }
        if (same_bytes(f + i, (u8 *)"data", 4)) {
            wav_at = i + 8; wav_bytes = l; if (wav_bytes > n - wav_at) wav_bytes = n - wav_at;
        }
        i = i + 8 + l + (l & 1);
    }
    if (!wav_at || !right || !wav_ears || wav_ears > 2 || wav_each < 4000 || wav_each > 200000) {
        sound_why = (u8 *)"Golem can only play .wav files with 16 bits and one or two ears"; return 0;
    }
    return 1;
}
// wav_moments: how many moments of sound the file gives, at our speed. At most so many as fit.
u64 wav_moments()
{
    u64 n = wav_bytes / (wav_ears * 2) * SOUND_EACH / wav_each; if (n > SOUND_EACH * SOUND_MOST) n = SOUND_EACH * SOUND_MOST;
    return n;
}
// wav_into: a WAV into our memory, at our speed, and as loud as you want it.
void wav_into(u64 to, u8 *f, u64 n, u64 loud_)
{
    u64 from = (u64)f + wav_at; u64 have = wav_bytes / (wav_ears * 2);
    for (u64 i = 0; i < n; i++) {
        u64 k = i * wav_each / SOUND_EACH; if (k >= have) k = have - 1;
        for (u64 ear_ = 0; ear_ < 2; ear_++) {
            u64 v = get16(from + (k * wav_ears + ear_ * (wav_ears - 1)) * 2);
            // (numbers above 32767 mean "below the middle")
            if (v < 32768) v = v * loud_ / 100; else v = 0 - (65536 - v) * loud_ / 100;
            put16(to + i * 4 + ear_ * 2, v);
        }
    }
}
