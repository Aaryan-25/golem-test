// mantle/chips/voice.c: the sound card of a room
// (It goes on in mantle/chips/tune.c: playing.)
//
// Real sound: music, films and games. Only if the room's settings say "real sound yes". (The line "sound yes" is something else:
// the beeps of the loudspeaker inside an old PC, mantle/chips/speaker.c.)
//
// WHICH CARD, AND WHY: Intel's 82801AA of 1999, called AC'97. It's the plainest one that systems still know by themselves:
// Windows XP and every Linux have its driver with them. Its younger brother, HD Audio, comes with Windows Vista and newer, but
// XP doesn't have it, and it's several times as big: a second chip behind the first, with a language of its own. Each thing that
// a room can talk to is a thing that can have a hole. So it's the small one. It's written from how the chip works, not from
// anybody's script.
//
// HOW THE REAL ONE WORKS. It has two rows of doors:
//   THE MIXER, 256 doors, two for each number: how loud (2), how loud the numbers from the PC are (18 hex), who made it (7c, 7e).
//   THE BOXES, 64 doors. Box 1 (from 10 on) plays. Boxes 0 and 2 would record. Each has: where its list lies (0), which line it's
//       at (4), which is the last one that is ready (5), what happened (6), how much of this line is left (8), which comes next
//       (a), and the switch (b).
//   THE LIST has 32 lines of 8 bytes in the PC's memory: where a piece of sound lies, how long it is, and whether the card shall
//   call when it's done. Behind line 31 comes line 0. At the last one that is ready it stops, until the system says "that one is
//   ready too". The card fetches the sound by itself, always 48000 moments a second, for two ears, 2 bytes each.
//
// THERE'S NO MICROPHONE. The two boxes that record can be set up, because drivers do that at their start. But they never fetch
// and never write a byte, and the mixer has no number for a microphone. A program that wants to record waits, and gets nothing.
//
// NOTHING THE ROOM SAYS IS BELIEVED. A line of the list, and each piece of sound, is asked for with ram_out at the moment it's
// needed: either all of it lies in the room, or it's silence. All numbers are cut to what they can be each time they are read,
// because they may come from a save that somebody wrote by hand. One turn is over after 512 moments or 64 lines, whatever stands
// in the list: so keys and everything else get their turn.

// In our extra memory, at X_VOICE: first the mixer's numbers (64 of 2 bytes), then the boxes (64 bytes each), then the rest.
enum { X_VOICE = 0x490000, AC_BOXES = 256, AC_BOX = 64, AC_GLOBAL = 512, AC_LOCK = 520, AC_TIME = 528, AC_SIZE = 1024,
    AC_MIXER_DOORS = 256, AC_BOX_DOORS = 64 };
// What a box remembers: the list, this line, the last one that is ready, what happened, how much is left (in numbers of 2 bytes),
// the next line, its switch; then where this piece goes on, and what its line says about calling.
enum { AC_LIST = 0, AC_NOW = 8, AC_LAST = 16, AC_STANDS = 24, AC_LEFT = 32, AC_NEXT = 40, AC_SWITCH = 48, AC_AT = 56 };
enum { AC_HOW = 536, AC_ASKS = 544 };                       // (AC_ASKS: how often somebody asked since the card last moved on)
// What happened (door 6): it stands still; it's at the last line; the last line is done; a piece is done.   Its switch (door b):
// go;
// begin anew; call me at the last line; call me when a piece is done.
enum { AC_HALTED = 1, AC_AT_LAST = 2, AC_LAST_DONE = 4, AC_PIECE_DONE = 8, AC_GO = 1, AC_ANEW = 2, AC_CALL_LAST = 4,
    AC_CALL_PIECE = 16 };

// voice_: one of the numbers the card remembers.   voice_put: change it.
u64 voice_(u64 at) { return get64(extra(X_VOICE + at)); }
void voice_put(u64 at, u64 v) { put64(extra(X_VOICE + at), v); }
// voice_on: has this room got the card? (Its place in the list of parts says so: a save from before the card has none.)
u64 voice_on() { return get32(pci_page(PCI_VOICE)) == 0x24158086; }
// voice_box_at: where the numbers of box b begin. Box 1 is the one that plays.
u64 voice_box_at(u64 b) { return AC_BOXES + b * AC_BOX; }
enum { AC_OUT = 320 };                                     // box 1
// voice_line: should its plug be pulled? Only if something happened that the system wants to hear of.
void voice_line()
{
    u64 s = voice_(AC_OUT + AC_STANDS); u64 w = voice_(AC_OUT + AC_SWITCH);
    u64 up = (s & AC_LAST_DONE && w & AC_CALL_LAST) || (s & AC_PIECE_DONE && w & AC_CALL_PIECE);
    pci_pulls(PCI_VOICE, up && !(pci_byte(PCI_VOICE, 5) >> 2 & 1));
}
// voice_goes: is it playing just now?
u64 voice_goes() { return voice_(AC_OUT + AC_SWITCH) & AC_GO && !(voice_(AC_OUT + AC_STANDS) & AC_HALTED); }
void voice_turn(); void voice_fetch();                     // further down: mantle/chips/tune.c

// THE MIXER
// mixer_is: one of its numbers, by its door.
u64 mixer_is(u64 door)
{
    if (door == 2 || door == 0x18 || door == 0x1c || door == 0x26) return get16(extra(X_VOICE + door));
    // 48000 a second, and nothing else; the makers' name: SigmaTel's STAC9700, which every system knows
    if (door == 0x2c || door == 0x32) return 48000; if (door == 0x7c) return 0x8384; if (door == 0x7e) return 0x7600;
    return 0;
}
// mixer_new: as after switching on: silent, until the system says how loud.
void mixer_new()
{
    put16(extra(X_VOICE + 2), 0x8000); put16(extra(X_VOICE + 0x18), 0x8808); put16(extra(X_VOICE + 0x1c), 0x8000);
    put16(extra(X_VOICE + 0x26), 15);
}
// mixer_told: the room sets one of them. Only these exist: how loud, twice; its sleep (all four parts always say "ready"); and
// how loud it would record. That last number does nothing, but Linux writes into it to see whether there's a mixer at all.
void mixer_told(u64 door, u64 v)
{
    if (!door) mixer_new();
    if (door == 2 || door == 0x18) put16(extra(X_VOICE + door), v & 0x9f1f);
    if (door == 0x1c) put16(extra(X_VOICE + door), v & 0x8f0f);
    if (door == 0x26) put16(extra(X_VOICE + door), (v & 0xff00) | 15);
}

// THE BOXES
// voice_byte: one of their 64 doors, one byte of it.
u64 voice_byte(u64 at)
{
    if (at < 0x2c && (at & 15) < 12) {
        u64 b = voice_box_at(at >> 4); u64 d = at & 15;
        if (d < 4) return voice_(b + AC_LIST) >> d * 8 & 255; if (d == 4) return voice_(b + AC_NOW) & 31;
        if (d == 5) return voice_(b + AC_LAST) & 31; if (d == 6) return voice_(b + AC_STANDS) & 31;
        if (d == 8 || d == 9) return voice_(b + AC_LEFT) >> (d - 8) * 8 & 255; if (d == 10) return voice_(b + AC_NEXT) & 31;
        if (d == 11) return voice_(b + AC_SWITCH) & 29;
        return 0;
    }
    if (at >= 0x2c && at < 0x30) return voice_(AC_GLOBAL) >> (at - 0x2c) * 8 & 255;
    // (what happened, in short: 40 = the box that plays wants something. And 100 = the mixer is awake)
    if (at == 0x30) return (voice_(AC_OUT + AC_STANDS) & 12 && voice_(AC_OUT + AC_SWITCH) & 20) << 6;
    if (at == 0x31) return voice_(AC_GLOBAL) >> 1 & 1;
    // (34: "may I talk to the mixer now?" Who reads a 0 may, and for the next one it's a 1, until the mixer was asked something)
    if (at == 0x34) { u64 l = voice_(AC_LOCK) & 1; voice_put(AC_LOCK, 1); return l; }
    return 0;
}
// voice_anew: a box as after switching on.
void voice_anew(u64 b)
{
    fill((u8 *)extra(X_VOICE + b), 0, AC_BOX); voice_put(b + AC_STANDS, AC_HALTED); if (b == AC_OUT) voice_put(AC_HOW, 0);
}
// voice_switched: the switch of a box (door b).
void voice_switched(u64 b, u64 v)
{
    // (begun anew, it still knows for what it shall call: so the handbook says)
    if (v & AC_ANEW) { u64 calls = voice_(b + AC_SWITCH) & 28; voice_anew(b); voice_put(b + AC_SWITCH, calls); return; }
    u64 was = voice_(b + AC_SWITCH) & AC_GO; voice_put(b + AC_SWITCH, v & 29); u64 s = voice_(b + AC_STANDS) & 30;
    if (!(v & AC_GO)) { voice_put(b + AC_STANDS, s | AC_HALTED); return; }
    if (was) return;
    // go: from now on its time counts. In the middle of a piece it goes on there, otherwise with the next line
    voice_put(b + AC_STANDS, s & 28); if (b != AC_OUT) return;
    voice_put(AC_TIME, room_ticks()); if (!(voice_(b + AC_LEFT) & 0xffff)) voice_fetch();
}
// voice_told: the room writes one byte to one of these doors.
void voice_told(u64 at, u64 v)
{
    if (at < 0x2c && (at & 15) < 12) {
        u64 b = voice_box_at(at >> 4); u64 d = at & 15;
        if (d < 4) {
            u64 up = d * 8; u64 l = voice_(b + AC_LIST); l = (l & (0xffffffff ^ (u64)255 << up)) | v << up;
            voice_put(b + AC_LIST, l & 0xfffffff8);
        }
        // (one more line is ready: if it stood still because there was none, it goes on)
        if (d == 5) {
            voice_put(b + AC_LAST, v & 31); u64 s = voice_(b + AC_STANDS);
            if (b == AC_OUT && voice_(b + AC_SWITCH) & AC_GO && s & AC_HALTED) {
                voice_put(b + AC_STANDS, s & 28); voice_put(AC_TIME, room_ticks());
                if (!(voice_(b + AC_LEFT) & 0xffff)) voice_fetch();
            }
        }
        // (a 1 means: "I know, forget it")
        if (d == 6) voice_put(b + AC_STANDS, voice_(b + AC_STANDS) & 31 & ((v & 28) ^ 31));
        if (d == 11) voice_switched(b, v);
        return;
    }
    if (at < 0x2c || at > 0x2f) return;
    u64 up = (at - 0x2c) * 8; u64 g = (voice_(AC_GLOBAL) & (0xffffffff ^ (u64)255 << up)) | v << up;
    // (2 = the mixer may be awake, and going off wipes everything; 4 = "wake up", which is done at once)
    voice_put(AC_GLOBAL, g & 0x3b); if (!(g & 2)) { mixer_new(); for (u64 i = 0; i < 3; i++) voice_anew(voice_box_at(i)); }
}

// THE SOCKETS, for mantle/chips/plugs.c
// voice_door: which door of the card is this port? Below 256: the mixer. From 256 on: the boxes. 999 = it isn't the card's.
u64 voice_door(u64 port)
{
    if (port < 0x1000 || !voice_on()) return 999;
    u64 p = pci_place(PCI_VOICE, 0); if (p && port >= p && port < p + AC_MIXER_DOORS) return port - p;
    p = pci_place(PCI_VOICE, 1); if (p && port >= p && port < p + AC_BOX_DOORS) return 256 + port - p;
    return 999;
}
// voice_has: is this port one of the card's?
u64 voice_has(u64 port) { return voice_door(port) != 999; }
// voice_in: the room reads there. First the card catches up with the time: drivers look how far it is, to the single moment.
u64 voice_in(u64 port, u64 bytes)
{
    u64 d = voice_door(port); if (d > 511) return 0xffffffff;
    if (d < 256) {
        voice_put(AC_LOCK, 0); if (d > 127 || bytes != 2) return 0xffffffff;  // (behind 127: a second mixer, and there's none)
        return mixer_is(d & 126);
    }
    voice_turn(); u64 v = 0; d = d - 256; voice_put(AC_ASKS, (voice_(AC_ASKS) & 255) + 1);
    for (u64 i = 0; i < bytes; i++) if (d + i < AC_BOX_DOORS) v = v | voice_byte(d + i) << i * 8;
    return v;
}
// voice_out: the room writes there.
void voice_out(u64 port, u64 value, u64 bytes)
{
    u64 d = voice_door(port); if (d > 511) return;
    if (d < 256) { voice_put(AC_LOCK, 0); if (d < 128 && bytes == 2) mixer_told(d & 126, value & 0xffff); return; }
    voice_turn(); d = d - 256;
    for (u64 i = 0; i < bytes; i++) if (d + i < AC_BOX_DOORS) voice_told(d + i, value >> i * 8 & 255);
    voice_line();
}
// voice_start: as after switching on: into the list of parts with it, if the room may have it. Made by Intel (8086), a sound card
// (0401), 256 doors and 64 doors, line 5. (The line can't be changed: our tables name it too.)
void voice_start()
{
    fill((u8 *)extra(X_VOICE), 0, AC_SIZE); if (!may_real()) return;
    pci_part(PCI_VOICE, 0x24158086, 0x040100); u8 *p = (u8 *)pci_page(PCI_VOICE); p[8] = 1; put32((u64)p + 0x2c, 0x00008086);
    pci_wants(PCI_VOICE, 0, AC_MIXER_DOORS, 1, 0xc400); pci_wants(PCI_VOICE, 1, AC_BOX_DOORS, 1, 0xc800);
    p[0x3c] = LINE_VOICE; p[0x3d] = 1; pci_may(PCI_VOICE, 0x3c, 0);
    mixer_new(); for (u64 i = 0; i < 3; i++) voice_anew(voice_box_at(i));
    voice_put(AC_GLOBAL, 2);                               // (the BIOS has woken the mixer already)
}
// voice_wake: a room goes on: its sound goes on from now, not from when it was saved.
void voice_wake() { voice_put(AC_TIME, room_ticks()); }
