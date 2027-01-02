// drivers/sound/stream.c: a room's sound card: sound that goes on and on, a little at a time
// (It belongs to drivers/sound/chip.c, which says what all of it is about.)
//
// sound FILE.wav knows all of its numbers before it begins. A room doesn't: its film or game makes them while they are heard. So
// here our memory is a RING, one second long. The chip goes round in it for ever, and a little way in front of it we lay down
// what just came out of the room (mantle/chips/voice.c gives it to us through golem/open/mantle.c, carry_now).
//
// THE LEAD: what we write is heard 40 thousandths of a second later. That's the cushion for the moments when Mantle has something
// else to do. If it's used up, the chip plays silence, because everything it has played is swept behind it. It never plays an old
// piece again.
// NOBODY WAITS HERE: one turn is a look where the chip is, a small copy, and back. Only waking the chip takes longer (about a
// tenth of a second). That is done once, before the room runs (voice_opens).
// HOW LOUD: as "sound loud" says, and none at all if SETTINGS says that there's no sound.
// THE OLD LOUDSPEAKER of a room (sound_hum) uses the same way out. While the card plays, it is silent.

// the ring, in bytes; the most that is taken at once; the cushion; so much silence at the end
enum { VOICE_RING = 192000, VOICE_MOST = 2048, VOICE_LEAD = 7680, VOICE_TAIL = 3840 };
u64 voice_to;                                              // where in the ring the next piece goes
u64 voice_swept;                                           // up to here everything that was played is swept
u64 voice_loud;                                            // how loud, 0 to 100, looked up when the chip was woken
// voice_part: take the numbers between two places of the ring away.
void voice_part(u64 from, u64 to) { if (to > from) fill((u8 *)sound_memory + M_SOUND + from, 0, to - from); }
// voice_begins: an empty ring, the chip at its beginning, and go.
void voice_begins()
{
    hum_off(); hum_pitch = 0; voice_part(0, VOICE_RING); sound_way_open(VOICE_RING); voice_swept = 0; voice_to = VOICE_LEAD;
    s_put(sound_way + W_SWITCH, 1, 2); voice_runs = 1;
}
// voice_rests: nothing more to play: the chip stops fetching. It stays awake.
void voice_rests() { hum_off(); voice_runs = 0; }
// voice_opens: wake the chip for a room that has a sound card, and see that it really fetches numbers. 1 = it does.
u64 voice_opens()
{
    if (hum_awake) return 1;
    if (exists(sound_off_note()) || !sound_begin(VOICE_RING)) return 0;
    if (!sound_ready()) { sound_end(); return 0; }
    sound_way_open(VOICE_RING); hum_awake = 1; hum_pitch = 0; voice_loud = sound_loud(); voice_begins();
    // (the note on the pendrive may go as soon as it's sure that the PC doesn't freeze of it: as in sound_hum)
    for (u64 i = 0; i < 50 && !s_get(sound_way + W_AT, 4); i++) pause(2);
    if (!s_get(sound_way + W_AT, 4)) { sound_hum_end(); return 0; }
    voice_rests(); ear_part((u8 *)"sound", (u8 *)"played with", (u8 *)"sound chip", 0); delete(sound_note()); return 1;
}
// voice_plays: these bytes come next (4 for each moment: two for the left ear, two for the right one). None: only look after the
// ring. 0 = it can't be done; otherwise 1 and how many moments still wait to be heard. Mantle goes a little slower or quicker by
// that, because no two clocks in a PC run alike.
u64 voice_plays(u64 from, u64 bytes)
{
    if (!hum_awake || bytes > VOICE_MOST || bytes & 3) return 0;
    if (!voice_runs) { if (!bytes) return 1; voice_begins(); }
    // where the chip is now. Sweep behind it
    u64 at = s_get(sound_way + W_AT, 4) & 0xfffffffc; if (at >= VOICE_RING) at = 0;
    if (at >= voice_swept) voice_part(voice_swept, at); else { voice_part(voice_swept, VOICE_RING); voice_part(0, at); }
    voice_swept = at; u64 waits = (voice_to + VOICE_RING - at) % VOICE_RING;
    // (more than half a ring "in front" means: it has overtaken us. Then the cushion is filled anew, with silence)
    if (!waits || waits > VOICE_RING / 2) {
        // (nothing more comes: stop, but not at once. What the chip has fetched is still on its way to the loudspeaker)
        if (!bytes) { if (waits && VOICE_RING - waits < VOICE_TAIL) return 2; voice_rests(); return 1; }
        voice_to = (at + VOICE_LEAD) % VOICE_RING; waits = VOICE_LEAD;
    }
    // (a room that gives too much at once: what doesn't fit is lost)
    if (waits + bytes > VOICE_RING / 2) return 1 + waits / 4;
    u64 ring = sound_memory + M_SOUND;
    for (u64 i = 0; i < bytes; i = i + 2) {
        u64 v = get16(from + i);                           // (numbers above 32767 mean "below the middle")
        if (v < 32768) v = v * voice_loud / 100; else v = 0 - (65536 - v) * voice_loud / 100;
        put16(ring + voice_to, v); voice_to = voice_to + 2; if (voice_to == VOICE_RING) voice_to = 0;
    }
    return 1 + (waits + bytes) / 4;
}
