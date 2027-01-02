// golem/open/mantle.c: Mantle: what it needs, and what Golem carries for it
// (It belongs to golem/open/program.c, which says what all of it is about.)

// linux_right: is this the small Linux that this Golem knows? Its size and its fingerprint say so.
// (mantle/linux/make.sh writes both here when it makes a new one. It's the strong fingerprint, SHA-256. The quick one of
// golem/code/programs.c only finds damage: somebody who means it can make another file with the same one.)
enum { LINUX_SIZE = 3224576 };
// linux_mark: the fingerprint of the small Linux that belongs to this Golem.
u8 *linux_mark() { return (u8 *)"9dfd454a6bd401434e45eb0f9a9dec1106905b7bf4488ef32348a799d76c8711"; }
// linux_right: is this file our Linux for the rooms, whole and in the version we know?
u64 linux_right(u8 *p, u64 n) { return p && n == LINUX_SIZE && get_right(p, n, linux_mark()); }
// linux_here: is it on the pendrive (mantle\linux.bin)? If not, get it from GitHub: 3 MB, once. (mantle/making/linux.c says what
// it is.) An older one is exchanged: the first ones had no driver for the network card. If that can't be done now, the older one
// stays, if you say yes. It's looked at once after each start; after that Golem knows.
u64 linux_seen;                                            // 1 = it was looked at, or fetched, since the start
u8 linux_yes[32];                                          // the fingerprint of another one that you said yes to, since the start
// linux_ask: this isn't the Linux that this Golem knows, and the right one can't be fetched now. May it be used? It lies on the
// PC's disk, and somebody who was there could have put another one in its place. So only you can say yes, never a task; and the
// yes counts for exactly this file, until the PC is switched off. (K5, 1 January 2027)
u64 linux_ask(u8 *mark)
{
    if (same_bytes(mark, linux_yes, 32)) return 1;
    show_line((u8 *)"mantle\\linux.bin isn't the Linux that this Golem knows. It may be an older one of Golem's, but it may also be one that somebody else put there. In a room it could use what that room may: its internet, its shared folder.");
    if (token_nobody()) { show_line((u8 *)"Nobody is here to say yes, so it isn't used."); return 0; }
    show((u8 *)"Use it all the same?");
    if (!page_yes()) { show_line((u8 *)"It isn't used. With internet, Golem fetches the right one by itself."); return 0; }
    copy(linux_yes, mark, 32); return 1;
}
u64 linux_here()
{
    u8 *f = 0; if (!linux_seen) { f = read_file((u8 *)"mantle\\linux.bin"); if (linux_right(f, file_size)) linux_seen = 1; }
    u64 old = f != 0; u8 mark[32]; if (old && !linux_seen) sha256(mark, f, file_size);
    give(f); if (linux_seen && exists((u8 *)"mantle\\linux.bin")) return 1;
    if (old) show_line((u8 *)"mantle\\linux.bin isn't the Linux that this Golem knows: getting the right one from GitHub, once (3 MB) ...");
    else show_line((u8 *)"Getting Linux from GitHub, once (3 MB) ...");
    u8 *why = 0; if (!online && !go_online(1)) why = (u8 *)"No internet";
    else if (!github((u8 *)"GET", golem_repo(), (u8 *)"mantle/linux/linux.bin?ref=main", (u8 *)".raw", 0, 0)
        || answer_size < 0x10000 || !same_bytes(answer + 0x202, (u8 *)"HdrS", 4)) why = (u8 *)"Linux couldn't be fetched";
    else if (!write_file((u8 *)"mantle\\linux.bin", answer, answer_size)) why = (u8 *)"Linux doesn't fit onto the pendrive";
    if (!why) { linux_seen = 1; return 1; }
    show(why);
    if (!old) { show_line((u8 *)", so there's no Linux yet."); return 0; }
    show_line((u8 *)", so only the other one is there."); return linux_ask(mark);
}
// room_has_linux: "start NAME": do the settings of this room say that it starts from the disk "linux"? (mantle/walls/may.c reads
// them properly; this is only to have Linux there in time.) The same for "room go NAME", but only if there is a Linux: then it
// has to be looked at. If there's none, a room that waits, or was saved, goes on all the same.
u64 room_has_linux(u8 *words)
{
    u8 *w = 0; if (starts(words, (u8 *)"start ")) w = words + 6;
    if (starts(words, (u8 *)"room go ") && exists((u8 *)"mantle\\linux.bin")) {
        w = words + 8; if (starts(w, (u8 *)"save ")) w = w + 5;
        if (starts(w, (u8 *)"throw ")) w = w + 6;
    }
    if (!w || length(w) > 54) return 0;
    u8 t[100]; t[0] = 0; add(t, (u8 *)"mantle\\rooms\\"); add(t, w); add(t, (u8 *)".txt");
    u8 *f = read_file(t); u64 n = file_size;
    if (!f) return 0;
    u64 has = 0; for (u64 i = 0; i + 10 <= n; i++) if (same_bytes(f + i, (u8 *)"disk linux", 10)) has = 1;
    give(f); return has;
}
// uefi_here: the same for the UEFI of the rooms (mantle\ovmf.fd, 3.5 MB; mantle/making/uefi.c says what it is).
u64 uefi_here()
{
    if (exists((u8 *)"mantle\\ovmf.fd")) return 1;
    show_line((u8 *)"Getting the UEFI for rooms from GitHub, once (3.5 MB) ...");
    if (!online && !go_online(1)) {
        show_line((u8 *)"No internet, so it isn't there yet.");
        return 0;
    }
    if (!github((u8 *)"GET", golem_repo(), (u8 *)"mantle/uefi/ovmf.fd?ref=main", (u8 *)".raw", 0, 0) || answer_size != 3653632) {
        show_line((u8 *)"It couldn't be fetched.");
        return 0;
    }
    if (!write_file((u8 *)"mantle\\ovmf.fd", answer, answer_size)) {
        show_line((u8 *)"It doesn't fit onto the pendrive.");
        return 0;
    }
    return 1;
}
// carry_now: Mantle's door to the internet (mantle/web/log.c) asks for one of a few things. Golem keeps the phone and the
// Wi-Fi in its own hands, and Mantle never sees a password or the token.
//   n is Mantle's note: 0 what   1 = are we online? If not, try. The answer: at 24 our address, 32 the box that leads out, 40 who knows names, 48 our card's number, 54 the box's
//   6 = the same question, but only look, and don't try: that takes no time
//   2 = send this packet (8 where it is, 16 how long). The answer 2 = not now, the Wi-Fi chip still has a lot to send: ask again in a moment       3 = is there one that came? (8 where to put it, 16 how much fits; then how long it is)
//   4 = the room's old loudspeaker: play this tone from now on (8 how many times a second; 0 = silence)       5 = the room stands still, or is over: put the sound chip to sleep
//   7 = the room's sound card: play these bytes next (8 where they are, 16 how many: 2048 at most). The answer: 0 = no, otherwise 1 and how many moments still wait to be heard       8 = the same card: wake the sound chip for it, before the room runs
// The tones come from mantle/chips/speaker.c, and only if the room's settings say "sound yes". In a task a room is always silent:
// nothing may make a noise while nobody asked for it.
// Mantle gives one number, the pitch, and Golem looks at it again (drivers/sound/sound.c, sound_hum): so the sound chip stays in
// Golem's hands. The same with the card: bytes, and how many. Never a place inside the chip (drivers/sound/stream.c).
enum { CARRY = 0x43415252 };
u64 carry_now(u64 n)
{
    u64 what = get64(n); if (what == 5) { sound_hum_end(); return 1; }
    if (what == 4) { if (record) return 0; u64 q = quiet; quiet = 1; u64 went = sound_hum(get64(n + 8)); quiet = q; return went; }
    if (what == 7) { if (record) return 0; return voice_plays(get64(n + 8), get64(n + 16)); }
    if (what == 8) { if (record) return 0; u64 q = quiet; quiet = 1; u64 went = voice_opens(); quiet = q; return went; }
    // (somebody pulled the phone out)
    u8 *p = (u8 *)get64(n + 8); u64 size = get64(n + 16);
    if (online && ((air && !air_on) || (!air && !phone_there()))) online = 0;
    if (what == 1 || what == 6) {
        u64 was = quiet; quiet = 1; if (!online && what == 1) go_online(0);
        quiet = was; if (!online) return 0;
        put64(n + 24, our_ip); put64(n + 32, gateway); put64(n + 40, name_server);
        copy((u8 *)n + 48, our_card, 6); copy((u8 *)n + 54, gateway_card, 6);
        return 1;
    }
    if (!online) return 0;
    if (what == 2 && size >= 14 && size <= 1514) {
        if (air && air_full()) return 2;
        copy(out + 44, p, size); count_guest = 1; send_ethernet(size); count_guest = 0;
        return 1;
    }
    if (what == 3) {
        // (Wi-Fi: only a look into memory. A phone: the firmware asks it over the cable, and waits up to 5 thousandths of a
        // second)
        only_look = 1; count_guest = 1; u64 came = next_packet(); count_guest = 0; only_look = 0;
        if (came && packet_size <= size) { copy(p, packet, packet_size); put64(n + 16, packet_size); return 1; }
    }
    return 0;
}
// carry_packets: the same. Meanwhile the timer of drivers/wifi/stay.c keeps its hands off the chip.
u64 carry_packets(u64 n) { stay_free = 0; u64 r = carry_now(n); stay_free = 1; return r; }
// room_opens: may a room run with these words? Only the ones here just show or change something. What isn't here counts as a
// room.
u64 room_opens(u8 *w)
{
    if (starts(w, (u8 *)"save load")) return 1;
    return !(same(w, (u8 *)"check") || same(w, (u8 *)"disk") || starts(w, (u8 *)"disk new ") || starts(w, (u8 *)"save")
        || starts(w, (u8 *)"may") || same(w, (u8 *)"virus") || same(w, (u8 *)"net show") || same(w, (u8 *)"shared")
        || starts(w, (u8 *)"shared new ") || same(w, (u8 *)"room keep") || starts(w, (u8 *)"room give ")
        || starts(w, (u8 *)"room name ")
        || same(w, (u8 *)"pulled"));
}
// mantle_open: open Mantle (Mantle of Lies: rooms) with the words behind the command. It works, closes, and you're back. In a
// task, what it said goes into the report.
void mantle_open(u8 *words)
{
    if (!desk) { show_line((u8 *)"mantle: not now"); return; }
    // (Golem does this itself: carapace/github/get.c)
    // get and browser need the internet, so Golem does them, not Mantle.
    if (same(words, (u8 *)"get") || starts(words, (u8 *)"get ")) {
        words = words + 3;
        while (*words == ' ') words++;
        disk_get(words);
        return;
    }
    if (same(words, (u8 *)"browser")) {
        if (!browser_ready()) return;
        if (record && !play) {
            show_line((u8 *)"The browser's room is ready. (It isn't started from inside a task.)");
            return;
        }
        words = (u8 *)"start browser";
    }
    // (the names of files in a room are a stranger's words: a report only gets the sums. mantle/watch/tell.c)
    if (record && !play && same(words, (u8 *)"watch")) words = (u8 *)"watch sums";
    // Rooms that wait for your keys are never started by a task: only their tests are.
    if (record && !play && (starts(words, (u8 *)"start ") || (starts(words, (u8 *)"room") && !same(words, (u8 *)"room test"))
        || (starts(words, (u8 *)"linux") && !same(words, (u8 *)"linux test")) || starts(words, (u8 *)"save load")
        || (starts(words, (u8 *)"disk ") && !starts(words, (u8 *)"disk test"))
        || (starts(words, (u8 *)"golem") && !starts(words, (u8 *)"golem test"))
        || (starts(words, (u8 *)"uefi") && !starts(words, (u8 *)"uefi test"))
        || (starts(words, (u8 *)"net ") && !starts(words, (u8 *)"net show") && !same(words, (u8 *)"net test")
        && !starts(words, (u8 *)"net try") && !starts(words, (u8 *)"net attack")))) {
        show_line((u8 *)"mantle room, linux, disk, golem, uefi: not from inside a task (room test, linux test, disk test NAME, golem test and uefi test NAME work)");
        return;
    }
    // Some words need our Linux or the room's own firmware. Fetch them first, if they aren't here yet.
    if ((starts(words, (u8 *)"linux") || same(words, (u8 *)"disk linux") || same(words, (u8 *)"net linux")
        || starts(words, (u8 *)"disk test linux") || same(words, (u8 *)"net test") || same(words, (u8 *)"shared test")
        || room_has_linux(words)) && !linux_here()) return;
    if ((same(words, (u8 *)"golem") || starts(words, (u8 *)"golem ") || starts(words, (u8 *)"uefi ")) && !uefi_here()) return;
    // The line goes onto the desk, where Mantle finds it.
    u8 was[256]; copy(was, desk + DESK_LINE, 256); u8 now[256]; u64 n = 0;
    while (words[n] && n < 200) {
        now[n] = words[n]; n++;
    }
    now[n] = 0; copy(desk + DESK_LINE, now, n + 1);
    u8 *prints = 0; if (same(now, (u8 *)"attack token") || same(now, (u8 *)"attack all")) prints = token_prints();
    // (whatever runs in a room: the token isn't in memory meanwhile)
    put64((u64)desk + DESK_PRINTS, (u64)prints); token_forget(); if (room_opens(now)) token_room();
    put64((u64)desk + DESK_SAID, SAY_HERE); put64((u64)desk + DESK_CARRY, my_entry());
    u64 went = open_program(MANTLE); sound_hum_end(); put64((u64)desk + DESK_PRINTS, 0);
    if (prints) fill(prints, 0, PRINTS_SIZE);
    give(prints); copy(desk + DESK_LINE, was, 256); u8 *said_ = (u8 *)get64((u64)desk + DESK_SAID);
    put64((u64)desk + DESK_SAID, 0);
    if (went == WANTS_NEEDLE) {                            // Esc in a room: Lantern comes up, and the room waits
        // Was Lantern asleep when it closed (its words blown away)? Then it would come back black, and swallow your first key. So
        // tell it "you left": its words gather anew.
        u64 sand = get64((u64)desk + DESK_ROOM);
        if (sand && get64(sand + SAND_ASLEEP)) {
            put64(sand + SAND_ASLEEP, 0); put64(sand + SAND_LEFT, 1);
        }
        open_lantern = 1;
    }
    if (!went) show_line((u8 *)"Mantle can't be opened now. If it stopped the PC last time, it's set aside until update brings another one.");
    // (an older Mantle: it has written on the screen itself already)
    if ((u64)said_ == SAY_HERE) { said_ = 0; if (went && (page_text || record)) said_ = read_file((u8 *)"mantle\\found.txt"); }
    if (said_) { show(said_); give(said_); }  // what it had to say: onto the screen, onto Lantern's page, or into a report
}
