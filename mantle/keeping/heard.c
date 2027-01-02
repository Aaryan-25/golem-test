// mantle/keeping/heard.c: rooms in Eye: what they do, and whom they talk to
//
// A room can't be heard as a program can: it doesn't use Golem's scripts, and doesn't know that Golem is there. But whatever it
// wants from outside goes through Mantle. So Mantle writes it down for it, in the same record as everything else (golem/ears.c):
//   mantle  began, stopped, saved ...   room\\NAME
//   room NAME  called, gave to, got from, looked up, was refused   PLACE/PORT
// Never what was in it. The long list with every connection is still mantle\\net (mantle/web/log.c).
//
// Mantle's own trials make hundreds of rooms in a minute. Those stay out, or they'd push out everything else (heard_trial).
//
// A ROOM THAT DOESN'T WANT TO BE SEEN has four tricks. What stands against each:
//   it never hangs up         a line when it calls, and then every minute what went there and back since (door_tells, talk_tells)
//   it hides words in names   "looked up" counts for the main name: "what-i-stole.evil.com" is one more letter count at evil.com
//   it makes noise            after HEARD_MOST lines there's a warning, once: "found noisy". From then on small things are put
//                             together as "many more", with their sizes added up. What is as big as HEARD_BIG still gets its own
//                             line, up to HEARD_LAST lines
//   it restarts all the time  "restarted", each time (bios_again, mantle/bios/bios.c)

u8 trying_what[80];                                        // the command that Mantle was opened with (mantle/begin.c)
u64 heard_lines; enum { HEARD_MOST = 1000, HEARD_LAST = 3000, HEARD_BIG = 65536 };
// heard_trial: is this only one of Mantle's own trials?
u64 heard_trial()
{
    u8 *t = trying_what;
    if (!t[0] || same(t, (u8 *)"room test")) return 1;
    if (starts(t, (u8 *)"start ")) return 0;               // (a room of yours may be called "test")
    for (u64 i = 0; t[i]; i++) if (!i || t[i - 1] == ' ') if (starts(t + i, (u8 *)"test") || starts(t + i, (u8 *)"attack")
        || starts(t + i, (u8 *)"check") || starts(t + i, (u8 *)"walls") || starts(t + i, (u8 *)"try")) return 1;
    return 0;
}
// heard_name: the room's name. One without settings is called after its command. A name can come out of a save, and then it may
// have any letters in it: what would spoil the record becomes a ?, and a space a -.
void heard_name(u8 *to, u64 most)
{
    u8 *n = may_name(); if (!*n) n = trying_what;
    ear_text(to, n, most); for (u64 i = 0; to[i]; i++) if (to[i] == ' ') to[i] = '-';
    for (u64 i = 0; to[i]; i++) if (to[i] <= ' ' || to[i] > 126 || to[i] == '|' || to[i] == '\\') to[i] = '?';
}
// heard_guest: who the room is, for the table of the traffic (golem/traffic.c). Golem counts the packets, and finds the name on
// the first page of the ears. Mantle's own trials stand there too: what they send really leaves.
void heard_guest()
{
    if (!ears || small_side) return;
    u8 t[GUEST_MOST + 1]; fill(t, 0, GUEST_MOST + 1);
    if (heard_trial()) add(t, (u8 *)"(Mantle's tests)"); else heard_name(t, GUEST_MOST);
    copy((u8 *)(ears + EAR_GUEST), t, GUEST_MOST + 1);
}
// heard_room: Mantle did this with the room.
void heard_room(u8 *did)
{
    heard_guest(); if (heard_trial()) return;
    u8 t[64]; t[0] = 0; add(t, (u8 *)"room\\"); heard_name(t + 5, 50); ear(did, t, 0);
}
// heard_noise: this room makes so many lines that something else could hide between them. Said once, as long as Mantle is open.
u64 heard_noisy;
void heard_noise()
{
    if (small_side) { hatch(ASK_EYE, 1, 0, 0); return; }
    if (!heard_noisy) heard_room((u8 *)"found noisy"); heard_noisy = 1;
}
// heard_place: the room did this with a place on the internet. Its name comes from the room, so it's cleaned the same way. Only
// what becomes a new line counts for the limit: something said again is only counted one higher (ear, golem/ears.c).
void heard_place(u8 *did, u8 *name, u64 port, u64 size)
{
    if (small_side) { box_text(0, did, 15); box_text(64, name, 50); hatch(ASK_EYE, 0, port, size); return; }
    if (heard_trial()) return;
    u8 t[64]; u8 was[16]; u8 who[16]; ear_text(t, name, 50);
    for (u64 i = 0; t[i]; i++) if (t[i] <= ' ' || t[i] > 126 || t[i] == '|' || t[i] == '/' || t[i] == '\\') t[i] = '?';
    if (port) { add(t, (u8 *)"/"); add_number(t, port, 0); }
    u64 more = heard_lines >= HEARD_LAST || (heard_lines >= HEARD_MOST && size < HEARD_BIG);
    if (heard_lines >= HEARD_MOST) heard_noise();
    if (more) { t[0] = 0; add(t, (u8 *)"many more"); }
    copy(was, ear_who, 16); who[0] = 0; add(who, (u8 *)"room "); heard_name(who + 5, 10); u64 before = 0;
    if (ears) before = get64(ears + EAR_COUNT);
    ear_as(who); ear(did, t, size); copy(ear_who, was, 16); if (!more && ears && get64(ears + EAR_COUNT) > before) heard_lines++;
}
// heard_second: is this piece of a name (n letters) only a kind of place, as the co in evil.co.in? Then the main name is one
// piece longer.
u64 heard_second(u8 *t, u64 n)
{
    u8 *all = (u8 *)" co com net org gov edu ac gen ind "; u8 w[8]; if (n > 3) return 0;
    w[0] = ' '; for (u64 i = 0; i < n; i++) w[i + 1] = (u8)lower(t[i]);
    w[n + 1] = ' '; w[n + 2] = 0; for (u64 i = 0; all[i]; i++) if (starts(all + i, w)) return 1;
    return 0;
}
// heard_question: the room asks for the address of this name, and the question goes out. Whoever owns the main name gets to read
// the whole question, so data can leave that way without any connection. So all questions about one main name (evil.com, or
// evil.co.in) stand in one line, and the size is how many letters went out in them.
void heard_question(u8 *name)
{
    u8 t[64]; u64 n = length(name); u64 i = n; u64 dots = 0; u64 most = 2; u64 last = n;
    while (i > 0) {
        if (name[i - 1] == '.') {
            dots++; if (dots == 2 && heard_second(name + i, last - i)) most = 3;
            if (dots == most) break;
            last = i - 1;
        }
        i--;
    }
    ear_text(t, name + i, 50); for (u64 k = 0; t[k]; k++) t[k] = (u8)lower(t[k]);
    heard_place((u8 *)"looked up", t, 0, n);
}
