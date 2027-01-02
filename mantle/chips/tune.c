// mantle/chips/tune.c: the sound card of a room: playing
// (It belongs to mantle/chips/voice.c, which says what all of it is about.)
//
// WHO PLAYS IT: Golem, with its own driver for the PC's sound chip (drivers/sound/stream.c). Mantle fetches what is due out of
// the room's memory, makes it as loud as the room's mixer says, and hands it over, at most 512 moments at once. That's all that
// ever leaves the room here: numbers between -32768 and 32767. If Golem can't play (no sound chip, switched off in SETTINGS, a
// task), the card goes on all the same, and the room doesn't notice.
//
// THE TIME: the card plays 48000 moments in a second of the room's own time. Each turn works out how many are due since the last
// one. If a turn came late, the rest follows with the next ones; if it's more than 40
// thousandths of a second late, that time is lost. (So long Golem's cushion lasts. After that there was silence already, and
// hurrying after it would only make the sound come later and later behind the picture)
//
// IN STEPS of a thousandth of a second (TUNE_STEP), and it holds still while somebody asks: for 8 questions (TUNE_ASKS). Drivers
// ask twice how far the card is, and only believe it if both answers are the same. On a slow PC each question takes long. A card
// that moved on all the time never gave the same answer twice: then Linux's driver, which has a slip there, asked for ever, and
// its room stood still (seen on real Intels, 2 January 2027).

enum { TUNE_STEP = 48, TUNE_ASKS = 8, TUNE_HOLDS = 4, TUNE_MOST = 512, TUNE_LINES = 64, TUNE_LATE = 40 };
u8 tune_box[2048];                                         // what is handed over: 4 bytes for each moment
u64 tune_open;                                             // 1 = Golem has woken the PC's sound chip for this room
u64 tune_no;                                               // 1 = Golem can't play. Asked again when somebody goes into the room
u64 sound_sounds;  // 1 = the last room that played was really heard by the PC's sound chip
u64 tune_plays, tune_looked;                               // 1 = Golem's ring may still hold something; when it was looked after
u64 tune_waits;                                            // how many moments waited there the last time
u64 tune_test, tune_count, tune_marks;  // for tests: 1 = count what goes out, and make a fingerprint of it
// tune_gives: hand so many bytes over (0 = only let Golem look after its ring). From the small room through the hatch.
u64 tune_gives(u64 n)
{
    if (small_side) { copy(box_bytes(), tune_box, n); return hatch(ASK_VOICE, n, 0, 0); }
    if (n > TUNE_MOST * 4 || n & 3 || !may_real()) return 0;
    // (counted here, where it arrives: with the second wall, what the small room counts stays in there)
    if (tune_test) { tune_count = tune_count + n / 4; tune_marks = marks_on(tune_marks, tune_box, n); }
    if (!tune_open) return 0;
    put64((u64)carry_note + 8, (u64)tune_box); put64((u64)carry_note + 16, n); return carry_do(7);
}
// tune_opens: before the room runs: let Golem wake the sound chip. That takes about a tenth of a second, so it isn't done in the
// middle of things.   tune_stops: the room stands still, or is over. (speaker_stops lets the chip sleep)
void tune_opens()
{
    if (tune_open || tune_no || !voice_on() || !may_real()) return;
    tune_open = carry_do(8) == 1; tune_no = !tune_open; sound_sounds = tune_open; tune_plays = 0; tune_waits = 0;
}
// tune_stops: the chip may sleep, and the next time it's asked anew.
void tune_stops() { if (tune_open) carry_do(5); tune_open = 0; tune_no = 0; tune_plays = 0; }
// tune_loud: how loud is this ear (0 left, 1 right)? 65536 = as it is. Each step in the mixer is a little softer, by a tenth of
// what is left of it (1.5 decibels). The numbers from the PC have 8 steps for "louder than it is": those count as "as it is".
u64 tune_loud(u64 ear_)
{
    u64 all = mixer_is(2); u64 pc = mixer_is(0x18); if ((all | pc) >> 15 || mixer_is(0x26) >> 9 & 1) return 0;
    u64 up = (ear_ ^ 1) * 8; u64 steps = all >> up & 31; u64 more = pc >> up & 31; if (more > 8) steps = steps + more - 8;
    u64 loud_ = 65536; for (u64 i = 0; i < steps; i++) loud_ = loud_ * 55142 >> 16;
    return loud_;
}
// voice_fetch: the next line of the list. If it can't be read, it counts as an empty one.
void voice_fetch()
{
    u64 i = voice_(AC_OUT + AC_NEXT) & 31; voice_put(AC_OUT + AC_NOW, i); voice_put(AC_OUT + AC_NEXT, (i + 1) & 31); u8 line[8];
    u64 at = (voice_(AC_OUT + AC_LIST) & 0xfffffff8) + i * 8;
    if (!(pci_byte(PCI_VOICE, 4) >> 2 & 1) || !ram_out(at, line, 8)) fill(line, 0, 8);
    voice_put(AC_OUT + AC_AT, get32((u64)line) & 0xfffffffe); voice_put(AC_OUT + AC_LEFT, get16((u64)line + 4));
    voice_put(AC_HOW, get16((u64)line + 6));
}
// voice_done: this piece is done. Say so, if its line wants that, and go on with the next one; or stop, if it was the last.
void voice_done()
{
    u64 s = voice_(AC_OUT + AC_STANDS) & 31; if (voice_(AC_HOW) >> 15 & 1) s = s | AC_PIECE_DONE;
    if ((voice_(AC_OUT + AC_NOW) & 31) != (voice_(AC_OUT + AC_LAST) & 31)) {
        voice_put(AC_OUT + AC_STANDS, s); voice_fetch();
        return;
    }
    voice_put(AC_OUT + AC_STANDS, s | AC_HALTED | AC_AT_LAST | AC_LAST_DONE);
}
// tune_fetches: so many numbers (two for each moment) out of the room into our box. It's less if the list ends. What doesn't lie
// in the room is silence.
u64 tune_fetches(u64 want)
{
    u64 got = 0; u64 lines = 0;
    while (got < want && lines < TUNE_LINES && voice_goes()) {
        u64 left = voice_(AC_OUT + AC_LEFT) & 0xffff; u64 at = voice_(AC_OUT + AC_AT) & 0xfffffffe; u64 n = want - got;
        if (n > left) n = left;
        if (n && !ram_out(at, tune_box + got * 2, n * 2)) fill(tune_box + got * 2, 0, n * 2);
        voice_put(AC_OUT + AC_AT, at + n * 2); voice_put(AC_OUT + AC_LEFT, left - n); got = got + n;
        if (n == left) { voice_done(); lines++; }
    }
    return got;
}
// tune_mixes: make the numbers in our box as loud as the mixer says.
void tune_mixes(u64 many)
{
    u64 left = tune_loud(0); u64 right = tune_loud(1); if (left == 65536 && right == 65536) return;
    for (u64 i = 0; i < many; i++) {
        u64 l = left; if (i & 1) l = right; u64 p = (u64)tune_box + i * 2; u64 v = get16(p);
        if (v < 32768) v = v * l >> 16; else v = 0 - ((65536 - v) * l >> 16); put16(p, v);
    }
}
// voice_turn: the card catches up with the time.
void voice_turn()
{
    if (!voice_goes() || !(pci_byte(PCI_VOICE, 4) >> 2 & 1)) return;
    u64 now = room_ticks(); u64 gone = now - voice_(AC_TIME);
    // (when it goes a little slower, its time can be a hair ahead of the room's. Then nothing is due yet)
    if (voice_(AC_TIME) - now < ticks_ms) return;
    if (gone > ticks_ms * TUNE_LATE) { gone = ticks_ms * TUNE_LATE; voice_put(AC_TIME, now - gone); }
    u64 due = gone * 48 / ticks_ms; if (due < TUNE_STEP) return;
    // (somebody is asking: hold still until the eighth question, but not longer than 4 thousandths of a second)
    u64 asks = voice_(AC_ASKS); if (asks && asks < TUNE_ASKS && gone < ticks_ms * TUNE_HOLDS) return;
    voice_put(AC_ASKS, 0);
    if (due > TUNE_MOST) due = TUNE_MOST;
    // (no two clocks in a PC run alike: with too much or too little waiting in Golem's ring, this one goes half of a hundredth
    // slower or quicker)
    u64 each = ticks_ms * 1000; if (tune_plays) { if (tune_waits > 2900) each = ticks_ms * 1005;
        if (tune_waits < 1400) each = ticks_ms * 995; }
    voice_put(AC_TIME, voice_(AC_TIME) + due * each / 48000);
    u64 got = tune_fetches(due * 2); voice_line(); if (!got) return;
    if (got & 1) { put16((u64)tune_box + got * 2, 0); got++; }
    tune_mixes(got);
    if (tune_no && !tune_test) return;
    u64 r = tune_gives(got * 2); tune_looked = ticks(); if (r) { tune_waits = r - 1; tune_plays = 1; } else tune_no = 1;
}
// voice_beat: from time to time: play what is due. And when the room's sound is over, let Golem look after its ring until it's
// empty.
void voice_beat()
{
    if (!voice_on()) return;
    voice_turn(); voice_line(); if (!tune_plays || tune_no || voice_goes() || ticks() - tune_looked < ticks_ms * 20) return;
    tune_looked = ticks(); tune_waits = tune_gives(0); if (tune_waits < 2) tune_plays = 0; else tune_waits = tune_waits - 1;
}
// voice_nap: how long may Mantle look away while the card plays? Until this piece is done, but not longer than 5 thousandths of a
// second, and not shorter than one. 0 = it doesn't play.
u64 voice_nap()
{
    if (!voice_on() || !voice_goes()) return 0;
    u64 t = (voice_(AC_OUT + AC_LEFT) & 0xffff) * ticks_ms / 96; if (t > ticks_ms * 5) t = ticks_ms * 5;
    if (t < ticks_ms) t = ticks_ms;
    return t;
}
