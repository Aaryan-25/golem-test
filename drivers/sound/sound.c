// drivers/sound/sound.c: the command sound, and the hum of a room
// (It belongs to drivers/sound/chip.c, which says what all of it is about.)

// ---- The command sound

// sound_note: the file that says "trying".
u8 *sound_note() { return (u8 *)"golem\\sound-trying"; }
// sound_begin: the note, and waking up. "bytes" of sound. If it says 0, everything was put away again.
u64 sound_begin(u64 bytes)
{
    if (exists(sound_note())) {
        show_line((u8 *)"sound: the PC stopped in the middle of it last time, so it isn't tried again. To try again anyway: sound again");
        return 0;
    }
    make_folder((u8 *)"golem");
    if (!write_file(sound_note(), (u8 *)"trying\n", 7)) {
        show_line((u8 *)"sound: the pendrive can't be written to, so it isn't tried"); return 0;
    }
    sound_memory = 0; if (sound_wake(bytes) && sound_look()) return 1;
    sound_sleep(); delete(sound_note()); show((u8 *)"sound: "); show_line(sound_why); return 0;
}
// sound_end: let the chip sleep again.
void sound_end() { sound_sleep(); delete(sound_note()); }

// sound_hum: the loudspeaker of an old PC, for a room of Mantle's (golem/open/mantle.c, carry_packets): this tone from now on,
// until another one comes. 0 = silence. 1 = it went well.
// One second of the tone lies in memory, and the chip plays it round and round. In a second every pitch goes up and down a whole
// number of times, so the end fits the beginning.
// It's always quiet: about as "sound loud 12", whatever golem\loud says. The chip is woken by the first tone, and stays awake
// until sound_hum_end.
enum { HUM_LOW = 40, HUM_HIGH = 8000 };
u64 hum_awake, hum_pitch;
u64 voice_runs;                                            // 1 = the sound card of a room plays just now (drivers/sound/stream.c)
// hum_into: make the numbers for a tone of this pitch.
void hum_into(u64 to, u64 pitch)  // (as tone_into, but without a division for each number: a game changes its tone often)
{
    u64 step = (pitch << 32) / SOUND_EACH; u64 p = 0;
    for (u64 i = 0; i < SOUND_EACH; i++) {
        u64 x = p >> 16 & 32767; u64 v = x * (32768 - x) >> 17; if (p >> 31 & 1) v = 0 - v;
        v = v & 0xffff; put32(to + i * 4, v << 16 | v); p = p + step;
    }
}
// hum_off: stop the tone.
void hum_off() { s_put(sound_way + W_SWITCH, 1, 0); s_wait(sound_way + W_SWITCH, 1, 2, 0, 50); }
// sound_hum_end: no more tone: let the chip sleep.
void sound_hum_end() { if (!hum_awake) return; hum_off(); sound_end(); hum_awake = 0; hum_pitch = 0; voice_runs = 0; }
// sound_hum: a tone that goes on until the next one, for a room's beeper. The same tone again changes nothing.
u64 sound_hum(u64 pitch)
{
    if (voice_runs) return 1;                              // (the sound card goes first)
    if (pitch < HUM_LOW || pitch > HUM_HIGH) pitch = 0;
    if (pitch && !hum_awake && exists(sound_off_note())) return 0;
    if (pitch == hum_pitch) return 1;
    if (hum_pitch) hum_off();
    hum_pitch = pitch; if (!pitch) return 1;
    u64 first_ = !hum_awake;
    if (first_) {
        hum_pitch = 0; if (!sound_begin(SOUND_EACH * 4)) return 0;
        if (!sound_ready()) { sound_end(); return 0; }
        sound_way_open(SOUND_EACH * 4); hum_awake = 1; hum_pitch = pitch;
    }
    hum_into(sound_memory + M_SOUND, pitch); s_put(sound_way + W_SWITCH, 1, 2); if (!first_) return 1;
    // Does it fetch the numbers? Then the note on the pendrive may go: the dangerous part is over, and switching the laptop off
    // inside a room isn't a freeze.
    for (u64 i = 0; i < 50 && !s_get(sound_way + W_AT, 4); i++) pause(2);
    if (!s_get(sound_way + W_AT, 4)) { sound_hum_end(); return 0; }
    ear_part((u8 *)"sound", (u8 *)"hummed with", (u8 *)"sound chip", 0); delete(sound_note()); return 1;
}
// sound_play: open the way, play so many bytes, and say how it went.
void sound_play(u64 bytes)                                 // open the way, play, and say how it went
{
    if (sound_ready() && sound_run(bytes)) {
        ear_part((u8 *)"sound", (u8 *)"played with", (u8 *)"sound chip", bytes);
        show((u8 *)"Played through the ");
        if (sound_pin == pin_speaker) show((u8 *)"loudspeaker");
        else if (sound_pin == pin_plug) show((u8 *)"headphones");
        else show((u8 *)"plug");
        show((u8 *)", at "); show_number(sound_loud()); show_line((u8 *)" of 100.");
    }
    else { show((u8 *)"sound: "); show_line(sound_why); }
}
// sound_parts: every station that can be heard from outside, and the way to it.
void sound_parts()
{
    // Who made the part that turns numbers into sound, and how many stations it has inside.
    u64 m = codec_fact(0, F_MAKER); show((u8 *)"  codec "); show_number(sound_codec); show((u8 *)": "); show_hex(m >> 16, 4);
    show((u8 *)":"); show_hex(m & 0xffff, 4); show((u8 *)", "); show_number(station_many); show((u8 *)" stations from ");
    show_hex(station_first, 2); show((u8 *)"\n");
    // Every station: what it is, and which others it hears.
    for (u64 w = station_first; w < station_first + station_many; w++) {
        u64 f = codec_fact(w, F_STATION); u64 k = f >> 20 & 15; if (k > 6) continue;
        show((u8 *)"  "); show_hex(w, 2);
        if (k == CONVERTER) show((u8 *)"  converter, out");
        else if (k == 1) show((u8 *)"  converter, in");
        else if (k == MIXER) show((u8 *)"  mixer");
        else if (k == CHOICE) show((u8 *)"  choice");
        else if (k == PIN) show((u8 *)"  pin");
        else show((u8 *)"  other");
        show((u8 *)"  facts "); show_hex(f, 8);
        if (k == PIN) {
            show((u8 *)" "); show_hex(codec_fact(w, F_PIN), 8); show((u8 *)" "); show_hex(codec(w, 0xf1c, 0), 8);
            if (w == pin_speaker) show((u8 *)"  THE LOUDSPEAKER"); if (w == pin_plug) show((u8 *)"  THE PLUG");
        }
        if (f & 256) {
            show((u8 *)"  from");
            for (u64 i = 0; i < 32; i++) { u64 n = station_wire(w, i); if (!n) break; show((u8 *)" "); show_hex(n, 2); }
        }
        show((u8 *)"\n");
    }
    if (plug_in()) show_line((u8 *)"  something is in the plug");
    else show_line((u8 *)"  nothing is in the plug, or it can't tell");
}
// sound_state: only a look, nothing is changed.
void sound_state()
{
    sound_chip = chip_of_kind(SOUND_KIND);
    if (!sound_chip) { show_line((u8 *)"sound: Golem doesn't find a sound chip that it knows"); return; }
    chip_line(sound_chip); u64 on_ = chip_card(sound_chip, CARD_SWITCHES);
    if (!(on_ & 2)) { show((u8 *)"  its places are switched off (switches "); show_hex(on_ & 0xffff, 4); show_line((u8 *)")"); }
    else {
        u64 can = s_get(S_CAN, 2); show((u8 *)"  can "); show_hex(can, 4); show((u8 *)" (ways out: ");
        show_number(can >> 12 & 15); show((u8 *)", ways in: "); show_number(can >> 8 & 15);
        show((u8 *)")  version "); show_hex(s_get(S_VERSION, 2), 4); u64 m = s_get(S_MAIN, 4); show((u8 *)"\n  main switch ");
        show_hex(m, 8); if (m & 1) show((u8 *)" (awake)"); else show((u8 *)" (asleep: Golem only wakes it to play)");
        show((u8 *)"  on the wire "); show_hex(s_get(S_WHO, 2), 4); show((u8 *)"\n");
    }
    show((u8 *)"  loudness "); show_number(sound_loud());
    show_line((u8 *)" of 100.   Try: sound tone, sound FILE.wav, sound loud 40, sound parts, sound usb");
}

void sp_command(u8 *w);                                    // further down: drivers/usb/loud.c
// sound: what happens when you type it.
void sound(u8 *what)
{
    // First the words that need no sound.
    if (same(what, (u8 *)"usb") || starts(what, (u8 *)"usb ")) { sp_command(what + 3); return; }
    if (!*what) { sound_state(); return; }
    if (same(what, (u8 *)"again")) { delete(sound_note()); show_line((u8 *)"sound: it may be tried again"); return; }
    if (starts(what, (u8 *)"loud")) {
        u8 *n = what + 4; while (*n == ' ') n++;
        if (is_number(*n)) {
            u64 l = number_in(n); if (l > 100) l = 100; u8 t[24]; t[0] = 0; add_number(t, l, 0); make_folder((u8 *)"golem");
            write_file(loud_note(), t, length(t));
        }
        show((u8 *)"The loudness is "); show_number(sound_loud()); show_line((u8 *)" of 100."); return;
    }
    if (same(what, (u8 *)"parts")) { if (sound_begin(0)) { sound_parts(); sound_end(); } return; }
    // A tone: make it in memory, and play it.
    if (same(what, (u8 *)"tone") || starts(what, (u8 *)"tone ")) {
        u64 pitch = 440; if (what[4]) pitch = number_in(what + 5);
        if (pitch < 50 || pitch > 10000) { show_line((u8 *)"sound: a pitch from 50 to 10000"); return; }
        u64 n = SOUND_EACH; if (!sound_begin(n * 4 + 65536)) return;
        tone_into(sound_memory + M_SOUND, pitch, n, sound_loud()); sound_play(n * 4); sound_end(); return;
    }
    // Else it's the name of a file. It's read and looked at before the chip is woken.
    u8 *f = read_file(what);
    if (!f) { show_line((u8 *)"sound: no such file. Else: sound tone, sound loud 40, sound parts"); return; }
    if (!wav_look(f, file_size)) { show((u8 *)"sound: "); show_line(sound_why); give(f); return; }
    u64 n = wav_moments(); if (!n) { show_line((u8 *)"sound: there is nothing in it"); give(f); return; }
    if (sound_begin(n * 4 + 65536)) {
        wav_into(sound_memory + M_SOUND, f, n, sound_loud()); show_line((u8 *)"Playing. Esc: stop"); sound_play(n * 4);
        sound_end();
    }
    give(f);
}
