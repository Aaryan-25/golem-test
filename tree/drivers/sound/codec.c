// drivers/sound/codec.c: the codec: which way leads to the loudspeaker
// (It belongs to drivers/sound/chip.c, which says what all of it is about.)

// ---- Talking to the codec

// codec: one letter to station "who", and its answer. Most orders are 3 hex digits and one byte; the few with 1 digit carry two
// bytes (codec_long).
u64 codec_no;                                              // 1 = no answer came
// codec_send: put one letter into the ring of orders, and wait for the answer that belongs to it.
u64 codec_send(u64 letter)
{
    sound_answers = s_get(A_WRITTEN, 2) & 255;             // (an answer that came too late last time isn't taken for this one)
    u64 n = (s_get(L_WRITTEN, 2) + 1) & 255; put32(sound_memory + n * 4, letter); s_put(L_WRITTEN, 2, n);
    u64 want = (sound_answers + 1) & 255; codec_no = !s_wait(A_WRITTEN, 2, 255, want, 100); if (codec_no) return 0;
    sound_answers = want; u64 a = get32(sound_memory + M_ANSWERS + want * 8); s_put(A_STATE, 1, 5); return a;
}
// codec: an order to the part that makes sound out of numbers: to whom, what, and a small number.
u64 codec(u64 who, u64 order_, u64 n) { return codec_send(sound_codec << 28 | who << 20 | order_ << 8 | n); }
// codec_long: the same, with a bigger number.
u64 codec_long(u64 who, u64 order_, u64 n) { return codec_send(sound_codec << 28 | who << 20 | order_ << 16 | n); }
// codec_fact: ask it for something about itself.
u64 codec_fact(u64 who, u64 which) { return codec(who, 0xf00, which); }
// the facts we ask for
enum { F_MAKER = 0, F_PARTS = 4, F_GROUP = 5, F_STATION = 9, F_PIN = 12, F_IN_LOUD = 13, F_WIRES = 14, F_OUT_LOUD = 18 };
enum { CONVERTER = 0, MIXER = 2, CHOICE = 3, PIN = 4 };    // kinds of stations

// the group of stations for sound, its first station, and how many there are
u64 sound_group, station_first, station_many;
// station_kind: what a station is: a way out, a mixer, a chooser, a plug.
u64 station_kind(u64 w) { return codec_fact(w, F_STATION) >> 20 & 15; }

// station_wire: station number i that leads into w. The list comes in fours (or in twos, if the numbers are long). A mark on a
// number means "all from the one before up to this one". That's rare, but it exists, so we walk along the list and count.
u64 station_wire(u64 w, u64 i)
{
    u64 f = codec_fact(w, F_WIRES); u64 n = f & 127; u64 wide_ = f >> 7 & 1; u64 each = 4; u64 bits = 8;
    if (wide_) { each = 2; bits = 16; }
    u64 mark = (u64)1 << (bits - 1); u64 count = 0; u64 before_ = 0; u64 four = 0;
    for (u64 k = 0; k < n; k++) {
        if (k % each == 0) four = codec(w, 0xf02, k);
        u64 e = four >> (k % each * bits) & (mark * 2 - 1); u64 to = e & (mark - 1);
        if (e & mark && before_) { while (before_ < to) { before_++; if (count == i) return before_; count++; } }
        else { if (count == i) return to; count++; }
        before_ = to;
    }
    return 0;                                              // there are no more
}

// station_loud: "as it is" for the loudness at its way out (out_ = 1) or at way in number i, and not silent. The station says
// which step means "as it is".
void station_loud(u64 w, u64 out_, u64 i)
{
    u64 s = codec_fact(w, F_STATION); if (out_ && !(s & 4)) return;
    if (!out_ && !(s & 2)) return;
    u64 from = sound_group; if (s & 8) from = w;           // (it has steps of its own, or those of its group)
    u64 which = F_IN_LOUD; if (out_) which = F_OUT_LOUD;
    u64 step = codec_fact(from, which) & 127; u64 n = 0x7000 | i << 8 | step; if (out_) n = 0xb000 | step;
    codec_long(w, 3, n);
}

// sound_route: from station w backwards to a converter. The converter's number, or 0 = this way leads nowhere. "deep" keeps it
// from going round in circles.
u64 sound_route(u64 w, u64 deep)
{
    u64 k = station_kind(w); if (codec_no) return 0;
    if (k == CONVERTER) { codec(w, 0x705, 0); station_loud(w, 1, 0); return w; }
    if (deep > 5 || (k == PIN && deep) || (k != PIN && k != MIXER && k != CHOICE)) return 0;
    for (u64 i = 0; i < 32; i++) {
        u64 next = station_wire(w, i); if (!next) return 0;
        u64 c = sound_route(next, deep + 1); if (!c) continue;
        // switch it on, and choose this wire (a mixer has nothing to choose: it takes all)
        codec(w, 0x705, 0); if (k != MIXER) codec(w, 0x701, i);
        if (k == MIXER) station_loud(w, 0, i); else station_loud(w, 0, 0);
        station_loud(w, 1, 0); return c;
    }
    return 0;
}

// sound_look: find the codec with a way out, its loudspeaker and its plug. (A second codec, for sound through a screen's cable,
// has none of these.)
u64 pin_speaker, pin_plug, pin_other;                      // the station numbers. 0 = there is none
u64 sound_look()
{
    u64 who = s_get(S_WHO, 2);
    for (u64 a = 0; a < 15; a++) {
        if (!(who >> a & 1)) continue;
        sound_codec = a; pin_speaker = 0; pin_plug = 0; pin_other = 0; u64 g = codec_fact(0, F_PARTS); if (codec_no) continue;
        for (u64 i = 0; i < (g & 255); i++) {
            sound_group = (g >> 16 & 255) + i; if ((codec_fact(sound_group, F_GROUP) & 255) != 1) continue;
            codec(sound_group, 0x705, 0); pause(10); u64 f = codec_fact(sound_group, F_PARTS); station_first = f >> 16 & 255;
            station_many = f & 255;
            for (u64 w = station_first; w < station_first + station_many; w++) {
                if (station_kind(w) != PIN || !(codec_fact(w, F_PIN) & 16)) continue;        // (16 = something can go out here)
                // what the maker wrote about it; 1 = nothing is joined to it
                u64 d = codec(w, 0xf1c, 0); if (d >> 30 == 1) continue;
                d = d >> 20 & 15; if (d == 1 && !pin_speaker) pin_speaker = w; if (d == 2 && !pin_plug) pin_plug = w;
                if (d == 0 && !pin_other) pin_other = w;
            }
            if (pin_speaker || pin_plug || pin_other) return 1;
        }
    }
    sound_why = (u8 *)"no loudspeaker or plug was found"; return 0;
}
// plug_in: is something in the plug? Only asked if the plug can tell.
u64 plug_in() { return pin_plug && codec_fact(pin_plug, F_PIN) & 4 && codec(pin_plug, 0xf09, 0) >> 31; }

// sound_ready: open the way to the loudspeaker, or to the plug if something is in it, and close the other one. 1 = the converter
// waits for numbers.
u64 sound_pin;
u64 sound_ready()
{
    sound_pin = pin_speaker; if (plug_in() || !sound_pin) sound_pin = pin_plug; if (!sound_pin) sound_pin = pin_other;
    if (pin_speaker && pin_speaker != sound_pin) codec(pin_speaker, 0x707, 0);
    if (pin_plug && pin_plug != sound_pin) codec(pin_plug, 0x707, 0);
    u64 c = sound_route(sound_pin, 0); if (!c) { sound_why = (u8 *)"no way leads from the numbers to the loudspeaker"; return 0; }
    // the kind of numbers: 48000 a second, 16 bits, two ears; and it listens to way "1"
    codec_long(c, 2, 0x11); codec(c, 0x706, 0x10);
    // out, and for headphones with more strength
    u64 how = 0x40; if (sound_pin == pin_plug) how = 0xc0; codec(sound_pin, 0x707, how);
    // the loudspeaker's own amplifier on, if it has one
    if (codec_fact(sound_pin, F_PIN) >> 16 & 1) codec(sound_pin, 0x70c, 2);
    pause(20); return !codec_no;
}
