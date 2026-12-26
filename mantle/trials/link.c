// mantle/trials/link.c: are the two ways out of a room as they should be? The internet, and shared folders. Without hands, so it works in a task.
//
//   mantle net test       a room with the right "internet yes": it gets an address, finds the name example.com, and fetches a page; four places near home must stay shut. Then a room
//                         without that right: it has no network card at all.
//   mantle shared test    three rooms, one after the other, and one small shared folder. The first writes a word into it that nobody could guess. The second may see the folder, and
//                         reads the word. The third may not, and finds no such disk. Then the folder is deleted.
//
// The small Linux (mantle/linux) runs in these rooms. It has a little helper in it, "try" (mantle/linux/try): Mantle types its
// name, it tries things, and says through the serial port how they went. But what a room says could be wrong. So Mantle also
// looks from outside: is there really a card? What did the door write down? What stands in the folder's file?
//
// IT ALWAYS ENDS: each wait has an end of its own, and all of them together get 115 seconds. After each tenth of a second in the
// room the PC's alarm clock is wound again, so it only rings if the PC itself stands still. Esc ends it too.
u64 link_from, link_most = 115, link_fine;  // when it began; how many seconds it may take; 1 = nothing went wrong yet
// link_starts: a room for this test, with these settings. 0 = it couldn't be made.
void link_starts() { link_from = ticks(); link_fine = 1; }
// link_left: how many thousandths of a second are left for this test.
u64 link_left()
{
    u64 gone = (ticks() - link_from) / ticks_ms;
    if (gone >= link_most * 1000) return 0;
    return link_most * 1000 - gone;
}
// link_is: one line of the report: OK or NO, and what it is about. One NO, and the whole test isn't good.
u64 link_is(u64 yes_, u8 *what) { if (yes_) good(what); else { bad(what); link_fine = 0; } return yes_; }
// link_wait: let the room run until it has said this, but not longer than so many thousandths of a second. 1 = it said it.
u64 link_wait(u8 *t, u64 most)
{
    u64 from = ticks(); while (!linux_said(t)) {
        if ((ticks() - from) / ticks_ms > most || !link_left()) return 0;
        // (E_HUNG: only its tenth of a second is over. Anything else: it stopped by itself, or you pressed Esc)
        alarm_clock(60); room_run(100); if (ended != E_HUNG) return linux_said(t);
    }
    return 1;
}
// link_said: the words behind this beginning, up to the end of that line. "\0" = it didn't say such a line.
u8 link_words[120];
u8 *link_said(u8 *begin)
{
    u64 n = length(begin); u64 k = 0; link_words[0] = 0;
    for (u64 i = 0; i + n <= said_size; i++) if (same_bytes(said + i, begin, n)) {
        i = i + n;
        while (i < said_size && k < 100 && said[i] >= ' ' && said[i] < 127) {
            link_words[k] = said[i]; k++; i++;
        }
        link_words[k] = 0;
        return link_words;
    }
    return link_words;
}
// link_room: a new room with the small Linux, which may do exactly this: go to the internet (1 or 0), and see this shared folder
// (0 = none). 1 = it's up, and waits for keys.
u64 link_room(u64 net_, u8 *folder)
{
    may_default(); put64((u64)may_next + MA_INTERNET, net_); if (folder) copy(may_next + MA_SHARED, folder, length(folder) + 1);
    alarm_clock(60); u64 made = disk_start((u8 *)"linux"); may_default();
    if (!made) {
        link_is(0, (u8 *)"the room couldn't be made"); room_end();
        return 0;
    }
    if (link_wait((u8 *)"LINUX IS UP", 60000)) { room_run(500); return 1; }
    link_is(0, (u8 *)"Linux didn't come up. The last it said:"); u64 from = 0;
    if (said_size > 1000) from = said_size - 1000;
    show_n(said + from, said_size - from); show((u8 *)"\n"); how_it_ended(); room_end();
    return 0;
}
// link_try: type this command, and wait until the helper is done.
u64 link_try(u8 *words, u64 most)
{
    said_size = 0; type_in(words); type_in((u8 *)"\r"); if (link_wait((u8 *)"TRY IS OVER", most)) return 1;
    if (link_left()) link_is(0, (u8 *)"the helper in the room didn't come to its end. The room's screen:");
    else link_is(0, (u8 *)"the time of this test is over, so it was stopped here. The room's screen:");
    show_screen(); how_it_ended(); return 0;
}

// ---- The internet
// link_ip: an internet address as text: 10.0.2.15.
void link_ip(u8 *t, u64 ip)
{
    t[0] = 0;
    for (u64 i = 0; i < 4; i++) {
        add_number(t, ip >> (24 - i * 8) & 255, 0);
        if (i < 3) add(t, (u8 *)".");
    }
}
// link_line_has: is there a line in the door's list in which both of these stand?
// link_has: does this text stand anywhere in these n letters?
u64 link_has(u8 *l, u64 n, u8 *t)
{
    u64 m = length(t);
    for (u64 i = 0; i + m <= n; i++) if (same_bytes(l + i, t, m)) return 1;
    return 0;
}
// link_line_has: is there a line in the door's log that has both of these words?
u64 link_line_has(u8 *a, u8 *b)
{
    u8 *l = (u8 *)extra(L_TEXT); u64 n = log_size(); u64 i = 0;
    while (i < n) {
        u64 k = i;
        while (k < n && l[k] != 10) k++;
        if (link_has(l + i, k - i, a) && link_has(l + i, k - i, b)) return 1;
        i = k + 1;
    }
    return 0;
}
// link_list: show the door's list. The laptop's own address isn't said, because this may go into a report.
void link_list(u8 *own_)
{
    u8 *l = (u8 *)extra(L_TEXT); u64 n = log_size(); u64 m = length(own_); u64 fresh = 1;
    show_line((u8 *)"        What the door wrote down:");
    for (u64 i = 0; i < n; i++) {
        if (fresh) show((u8 *)"        | "); fresh = l[i] == 10;
        if (i + m < n && same_bytes(l + i, own_, m) && !is_number(l[i + m]) && (!i || !is_number(l[i - 1]))) {
            show((u8 *)"(the laptop itself)"); i = i + m - 1;
        }
        else if (l[i] != 13) show_n(l + i, 1);
    }
}
// link_shut: this place had to stay shut: the room says so, and the door has refused it, and written that down. "seen" = 0: the
// door can't see a try to go there.
void link_shut(u8 *ip, u8 *name, u64 seen)
{
    u8 t[160]; t[0] = 0; add(t, (u8 *)"TRY shut "); add(t, ip); add(t, (u8 *)"\r"); u8 e[60];
    copy(e, t, length(t) + 1); e[length(e) - 1] = 10; u64 shut = linux_said(t) || linux_said(e);
    u8 w[60]; w[0] = 0; add(w, (u8 *)"  "); add(w, ip); add(w, (u8 *)"  port 80");
    u64 kept = !seen || link_line_has((u8 *)"REFUSED", w);
    t[0] = 0; add(t, name); if (shut) add(t, (u8 *)" is shut"); else add(t, (u8 *)" ISN'T SHUT");
    if (!seen) add(t, (u8 *)" (it's in the same small network as the room's own, so the door isn't asked)");
    else if (kept) add(t, (u8 *)", and it's written down");
    else add(t, (u8 *)", BUT THE DOOR DIDN'T WRITE IT DOWN");
    link_is(shut && kept, t);
}
// net_test: a room that may go out does, and one that may not doesn't.
u64 net_test()
{
    show_line((u8 *)"Mantle of Lies: may a room go to the internet, and only a room that may?");
    watch_start(); link_starts(); outer_on = 0; outer_asked = 0; outer_looked = 0;
    // Is the laptop itself online? If not, Golem tries now, and not in the middle of the room's time.
    u64 t = ticks();
    if (!outer_ready()) {
        link_is(0, (u8 *)"Golem isn't online (or it's too old to carry packets for Mantle), so this can't be tried now");
        return 0;
    }
    show((u8 *)"  ok    the laptop is online, after "); show_number((ticks() - t) / ticks_ms);
    show_line((u8 *)" thousandths of a second");
    // How long does Golem take to say "no packet came"? While a connection is open, the room waits so long each time
    // (mantle/web/door.c, door_beat).
    u64 many = 0; t = ticks();
    while (many < 20) {
        outer_next(); many++;
    }
    show((u8 *)"        (asking Golem for a packet takes ");
    show_number((ticks() - t) / many * 1000 / ticks_ms);
    show_line((u8 *)" millionths of a second)");
    u8 mine[20]; link_ip(mine, our_ip_); u64 near = our_ip_ >> 8 == HOME_DOOR >> 8;
    show_line((u8 *)"  Room one: \"internet yes\""); t = ticks(); if (!link_room(1, 0)) return 0;
    show((u8 *)"  ok    its Linux is up, after "); show_number((ticks() - t) / ticks_ms);
    show_line((u8 *)" thousandths of a second");
    u8 c[120]; c[0] = 0; add(c, (u8 *)"try net 192.168.1.1 127.0.0.1 "); add(c, mine);
    if (!link_try(c, 60000)) {
        room_pause(); link_list(mine); room_end_waiting();
        return 0;
    }
    u8 w[200]; w[0] = 0; add(w, (u8 *)"it has an address: ");
    add(w, link_said((u8 *)"TRY address ")); link_is(same(link_words, (u8 *)"10.0.2.20"), w);
    link_said((u8 *)"TRY name "); u64 has = link_words[0] != 0; w[0] = 0;
    if (has) {
        add(w, (u8 *)"it found the name example.com: "); add(w, link_words);
    } else add(w, (u8 *)"it didn't find the name example.com");
    link_is(has, w);
    link_said((u8 *)"TRY page came "); has = is_number(link_words[0]) && link_words[0] != '0';
    w[0] = 0;
    if (has) {
        add(w, (u8 *)"the page http://example.com/ opened: "); add(w, link_words);
        add(w, (u8 *)" bytes");
    } else add(w, (u8 *)"the page http://example.com/ didn't open");
    link_is(has, w);
    room_pause();                                          // (now all connections have ended, and each has its line)
    link_is(link_line_has((u8 *)"  name  ", (u8 *)"example.com  is ")
        && link_line_has((u8 *)"example.com", (u8 *)"  port 80  sent "), (u8 *)"the door wrote down the name and the page");
    link_shut((u8 *)"192.168.1.1", (u8 *)"192.168.1.1, a home network,", 1);
    link_shut((u8 *)"127.0.0.1", (u8 *)"127.0.0.1, \"this PC itself\",", 1);
    link_shut(mine, (u8 *)"the laptop's own address", !near);
    link_is(log_size() && net_is(L_KEPT) == log_size(), (u8 *)"the list lies on the pendrive too, in mantle\\net");
    link_list(mine); room_end_waiting();

    show_line((u8 *)"  Room two: without that right"); if (!link_room(0, 0)) return 0;
    if (!link_try((u8 *)"try net 192.168.1.1", 30000)) { room_end(); return 0; }
    link_is(linux_said((u8 *)"TRY no card") && linux_said((u8 *)"TRY other cards 0"),
        (u8 *)"it finds no network card, of any kind");
    link_is(linux_said((u8 *)"TRY page none"), (u8 *)"the same page doesn't open there");
    link_is(!net_on() && !net_has(CARD_PORT) && !get32(pci_page(PCI_NET)),
        (u8 *)"and there is none: nothing answers at its ports, and it's not on the list of parts");
    link_is(!log_size(), (u8 *)"nothing of it came to the door"); room_end();
    show((u8 *)"        (all of it took "); show_number((ticks() - link_from) / ticks_ms / 1000); show_line((u8 *)" seconds)");
    if (link_fine) good((u8 *)"A page opens in one room, and another room stays offline");
    else bad((u8 *)"SOMETHING ISN'T AS IT SHOULD BE, see above");
    return link_fine;
}

// ---- A shared folder
// the folder's name: only for this test, so an old one that a power cut left behind may be deleted
// link_folder: the name of the folder for this test. An old one that a power cut left behind may be deleted.
u8 *link_folder() { return (u8 *)"mantle-try"; }
// shared_rooms: one room writes into the shared folder, the next one reads it, a third one that has no such folder can't.
u64 shared_rooms(u8 *word)
{
    u8 c[120]; show_line((u8 *)"  Room one: its settings name the folder"); if (!link_room(0, link_folder())) return 0;
    c[0] = 0; add(c, (u8 *)"try write "); add(c, word); u64 went = link_try(c, 30000);
    if (went) link_is(linux_said((u8 *)"TRY written") && linux_said((u8 *)"TRY closed"),
        (u8 *)"it wrote a word into a file there");
    room_pause(); link_is(!shared_trouble, (u8 *)"what it wrote was kept on the pendrive");
    room_end_waiting();
    if (!went) return 0;
    u8 *f = read_file(shared_path(link_folder())); u64 n = file_size;
    link_is(f && link_has(f, n, word), (u8 *)"the word stands in the folder's file"); give(f);

    show_line((u8 *)"  Room two: another room, whose settings name it too"); if (!link_room(0, link_folder())) return 0;
    went = link_try((u8 *)"try read", 30000);
    if (went) {
        u64 same_ = same(link_said((u8 *)"TRY word "), word);
        link_is(same_, (u8 *)"it reads the same word");
    }
    room_end(); if (!went) return 0;

    show_line((u8 *)"  Room three: its settings don't name it"); if (!link_room(0, 0)) return 0;
    went = link_try((u8 *)"try read", 30000);
    if (went) {
        link_is(linux_said((u8 *)"TRY no disk"), (u8 *)"it finds no such disk");
        link_is(!drive_(DRIVE_SHARED, D_AT) && ide_drive(0, 1) == NO_DRIVE && !linux_said(word),
            (u8 *)"and there is none: nothing hangs on that cable");
    }
    room_end(); return went;
}
// shared_test: that test, and what must be left on the pendrive afterwards.
u64 shared_test()
{
    show_line((u8 *)"Mantle of Lies: does a file go from one room to another, and only through a shared folder?");
    watch_start(); link_starts();
    if (exists(shared_path(link_folder()))) delete(shared_path(link_folder()));
    u8 word[12]; for (u64 i = 0; i < 10; i++) word[i] = (u8)('a' + door_random() % 26); word[10] = 0;
    if (!shared_new(link_folder(), 9)) {
        link_is(0, (u8 *)"the folder couldn't be made: is there no room for 9 MB on the pendrive?");
        if (exists(shared_path(link_folder()))) delete(shared_path(link_folder()));
        return 0;
    }
    good((u8 *)"a shared folder of 9 MB was made"); if (!shared_rooms(word)) link_fine = 0;
    delete(shared_path(link_folder()));
    link_is(!exists(shared_path(link_folder())), (u8 *)"the folder is deleted again");
    shared_trouble = 0;
    show((u8 *)"        (all of it took "); show_number((ticks() - link_from) / ticks_ms / 1000); show_line((u8 *)" seconds)");
    if (link_fine) good((u8 *)"A file goes from one room to another, and only that way");
    else bad((u8 *)"SOMETHING ISN'T AS IT SHOULD BE, see above");
    return link_fine;
}
