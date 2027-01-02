// mantle/chips/speaker.c: the loudspeaker inside an old PC: which tone does the room want now?
//
// Before there were sound cards, a PC could only beep. The metronome's third counter (mantle/chips/chips.c) makes a steady up and
// down, so many times a second, and two bits at port 61 say: let the counter run (1), and let the loudspeaker hear it (2). Old
// games play whole tunes with that, one note at a time.
//
// WHO PLAYS IT: Golem, with its own driver for the sound chip (drivers/sound/sound.c, sound_hum). Mantle only tells it the pitch,
// through the same door as the packets (golem/open/mantle.c, carry_packets), and only if the room's settings say "sound yes". The
// room itself finds no sound chip: it has the two bits and the counter, and all that ever leaves it is one number from 40 to
// 8000.

// speaker_now: the tone, as "so many times a second" (440 is the note a). 0 = silence, or a tone that's too low or too high.
u64 speaker_now()
{
    if ((chip(C_GATE) & 3) != 3 || !may_sound()) return 0;
    u64 at = C_BEATS + B_SIZE; u64 count = chip(at + B_COUNT); if (!count || !beat_again(at)) return 0;
    u64 tone = 1193182 / count; if (tone < 40 || tone > 8000) return 0;
    return tone;
}

u64 speaker_told;                                          // the tone Golem was told last
u64 speaker_used;                                          // 1 = Golem was asked at least once since the room began, or went on
// speaker_tells: tell Golem the tone. 0 = it can't play it, or the room may not.
u64 speaker_tells(u64 tone)
{
    if (small_side) return hatch(ASK_TONE, tone, 0, 0);
    if (!may_sound() || tone > 8000) return 0;
    put64((u64)carry_note + 8, tone); speaker_used = 1; return carry_do(4);
}
// speaker_look: a hundred times a second, while the room runs: if another tone is on than before, tell Golem.   speaker_stops:
// the room stands still, or is over: silence, and the sound chip may sleep.
u64 speaker_no;  // 1 = it can't play (no sound chip, an older Golem, or this is a task): don't ask again and again
u64 speaker_last;                                          // when we looked last
void speaker_look(u64 now)
{
    if (now - speaker_last < ticks_ms * 10) return;
    speaker_last = now; u64 tone = speaker_now(); if (tone == speaker_told || speaker_no) return;
    speaker_told = tone; speaker_used = 1; if (!speaker_tells(tone)) speaker_no = 1;
}
// speaker_stops: the tone ends with the room.
void speaker_stops() { if (speaker_used) carry_do(5); speaker_used = 0; speaker_told = 0; speaker_no = 0; }
