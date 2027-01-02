// golem/ears.c: what talks to what, written down while it happens (for Where is my eye)
//
// Every program has a copy of this script, but they all write into the same piece of memory, "the ears". Golem makes it once, and
// puts it on the firmware's list of things that everybody can find. The places where something happens (a file is read, a
// connection is opened, a program starts) call ear(...) with a few words. Nothing else in Golem has to know about it.
//
// WHAT IS KEPT: when, who, what they did, with what, how many bytes, how many times. Never what is inside a file, never the
// token.
// WHAT IS NOT KEPT: only looking whether a file is there, and the names in a folder. That happens all the time and says nothing.
//
// WHO ELSE SPEAKS HERE: drivers, about their part of the PC ("wifi joined hardware\\Wi-Fi": ear_part), and rooms, about what they
// do and whom they talk to (mantle/keeping/heard.c).
//
// HOW LONG IT'S KEPT is a setting (SETTINGS, UPDATES, RECORD). As it came, there's no limit in time, only in size. With a limit,
// everything older is wiped (ears_tidy). Golem's timer asks for that every second, whatever program is open (golem/keeps/beat.c).
//
// NOBODY COMES IN BETWEEN: a timer can interrupt anybody at any moment, and timers write and read here too. So whoever changes
// the list keeps the timers waiting for that moment (ears_hold, ears_free).
//
// THE EARS: first a page about them, then the newest 4096 things that happened, each 128 bytes.
enum { EAR_COUNT = 8, EAR_SAVED = 16, EAR_HEARD = 24, EAR_NAME = 32, EAR_ROOM = 64, EAR_STATE = 72, EAR_TENTH = 512,
    EAR_PAGE = 520, EAR_WROTE = 528, EAR_LIMIT = 536, EAR_GONE = 544,
    EAR_PC = 552, EAR_PC_KIND = 560, EAR_PULLED = 568, EAR_TRAFFIC = 576, EAR_GUEST = 584, GUEST_MOST = 23,
    EAR_WATCH = 608, EAR_FILM = 616, EAR_FIRST = 1024,
        ROOM_GROWS = 240, ROOM_LISTS = 248,
        ROOM_FIRST = 256,
    ROOM_GROWS_MARK = 0x4c49535453 };
//   8 how many there were   16 how many of them are on the pendrive   24 the same as 8, but repeats count too   32 the name of the
//   program that is being opened   64 the memory of the eye itself, kept while it is closed   72 where you were in it
//   512 when it was last written to the pendrive   520 which page the eye has to open (0 = the one you were on)
//   528 counts up with every piece of a file that is written: a slow save is still alive (golem/files.c, needle/extensions/live.c)
//   536 the time limit, in seconds (0 = none)   544 everything before this number was wiped, because it was too old
//   Golem on a pendrive of its own (golem/keeps/home.c): 552 the firmware's name for the place on the PC where your files are (0 = they
//   are where Golem is)   560 what kind of place that is   568 1 = the pendrive was pulled out
//   576 the table of the internet's traffic (golem/traffic.c; 0 = it isn't counted)   584 the name of the room that runs, as long as
//   Mantle is open: 23 letters and a 0 (mantle/keeping/heard.c)   608 what a room changed on its disk (mantle/watch/table.c)
//   616 the film of a room (mantle/view/reel.c)
enum { E_WHEN = 0, E_SIZE = 8, E_TIMES = 16, E_NUMBER = 24, E_WHO = 32, E_DID = 48, E_WHAT = 64, EAR_SIZE = 128,
    EAR_MOST = 4096 };
enum { PC_DISK = 1, PC_MEMORY = 2 };                       // the kinds of place
enum { EAR_LOOK_BACK = 100 };                              // a repeat is looked for in so many of the last ones

u64 ears;                    // where they are. 0 = there are none, then nothing is written down
u64 ear_hush;                // more than 0 = don't write anything down now
u8 ear_who[16];              // who we are
u8 name_ears[16] = { 'G', 'O', 'L', 'E', 'M', '-', 'E', 'A', 'R', 'S', '-', '0', '0', '0', '0', '1' };

// ear_text: at most "most" letters of a text, and a 0.
void ear_text(u8 *to, u8 *t, u64 most) { u64 n = 0; while (t[n] && n < most) { to[n] = t[n]; n++; } to[n] = 0; }
// ear_as: from now on we write under this name.
void ear_as(u8 *who) { ear_text(ear_who, who, 15); }

// ears_find: look for them on the firmware's list (each line of it: a name of 16 bytes, and a place). Whoever opened us left our
// name there.
void ears_find()
{
    u64 n = get64(system_table + 104); u64 line = get64(system_table + 112); ears = 0;
    for (u64 i = 0; i < n; i++) if (same_bytes((u8 *)(line + i * 24), name_ears, 16)) ears = get64(line + i * 24 + 16);
    if (ears) ear_as((u8 *)(ears + EAR_NAME));
}
// ears_start: only Golem does this, once, at the start.
void ears_start()
{
    ears_find();
    if (!ears) {
        ears = (u64)take(EAR_FIRST + EAR_MOST * EAR_SIZE);
        if (ears && ask(boot, 192, (u64)name_ears, ears, 0, 0, 0, 0)) { give((u8 *)ears); ears = 0; }
    }
    ear_as((u8 *)"golem");
}

// ears_forget: throw away what Eye remembers (EAR_ROOM), with all lists in it. How many lists there are stands at ROOM_LISTS, and
// they begin at ROOM_FIRST. (The rooms of an Eye before 26 were one piece of memory. They don't have this mark.)
void ears_forget()
{
    u64 r = get64(ears + EAR_ROOM); if (!r) return;
    if (get64(r + ROOM_GROWS) == ROOM_GROWS_MARK) for (u64 i = 0; i < get64(r + ROOM_LISTS); i++) {
        u64 *l = (u64 *)(r + ROOM_FIRST); list_end(l + i * LIST_LONG);
    }
    give((u8 *)r); put64(ears + EAR_ROOM, 0);
}

// ear_now: the time as one number: 20261223165504.
u64 ear_now()
{
    u8 t[16]; u64 r = (u64)t; if (ask(runtime, 24, r, 0, 0, 0, 0, 0)) return 0;
    return ((((get16(r) * 100 + t[2]) * 100 + t[3]) * 100 + t[4]) * 100 + t[5]) * 100 + t[6];
}
// ear_at: where number i is. They go round: number 4096 is written over number 0.
u64 ear_at(u64 i) { return ears + EAR_FIRST + i % EAR_MOST * EAR_SIZE; }

// ear_changes: was this one about changing a file? 0 = no   1 = yes   2 = yes, and it was a script.
u64 ear_changes(u64 e)
{
    u8 *did = (u8 *)(e + E_DID); u8 *t = (u8 *)(e + E_WHAT); u64 n = length(t); if (!get64(e + E_TIMES)) return get64(e + E_SIZE);
    if (!same(did, (u8 *)"wrote") && !same(did, (u8 *)"renamed") && !same(did, (u8 *)"deleted")) return 0;
    if (n > 2 && same(t + n - 2, (u8 *)".c")) return 2;
    return 1;
}
// second_of: that number as seconds, counted from long ago, to see how long ago something was, also over midnight and the end of
// a month. The year begins in March here, then the day that is sometimes missing is its last one; the months have 153 days in
// every five.
u64 second_of(u64 w)
{
    u64 y = w / 10000000000; u64 m = w / 100000000 % 100; u64 d = w / 1000000 % 100; if (!w) return 0;
    if (m < 3) { y--; m = m + 12; }
    u64 days = y * 365 + y / 4 - y / 100 + y / 400 + ((m - 3) * 153 + 2) / 5 + d;
    return days * 86400 + w / 10000 % 100 * 3600 + w / 100 % 100 * 60 + w % 100;
}
// ears_hold: keep all timers waiting for a moment (the firmware's level 16; theirs is 8).   ears_free: let them go on. "was" is
// what ears_hold said.
u64 ears_hold() { if (!boot) return 0; return ask(boot, 24, 16, 0, 0, 0, 0, 0); }
// ears_free: the timers may come again.
void ears_free(u64 was) { if (boot) ask(boot, 32, was, 0, 0, 0, 0, 0); }
// ear_old: is something from this moment older than the limit? "now": in seconds. Without a limit nothing ever is.
u64 ear_old(u64 when, u64 now)
{
    u64 most = get64(ears + EAR_LIMIT); return most && now && second_of(when) + most <= now;
}
// line_when: the moment at the beginning of a line of the record (golem/keeps/diary.c), as the ears count it: only its digits. 0
// = there's no date.
u64 line_when(u8 *l, u64 n)
{
    u64 w = 0; if (n < 19 || l[4] != '-' || l[13] != ':') return 0;
    for (u64 i = 0; i < 19; i++) if (is_number(l[i])) w = w * 10 + l[i] - '0';
    return w;
}
// ears_tidy: wipe what is too old: who, what and when. The place stays empty (0 times), and says only one thing, which Eye needs
// to know whether its map still counts: 1 = some file was changed, 2 = one of the scripts was.
void ears_tidy()
{
    if (!ears || !get64(ears + EAR_LIMIT)) return;
    u64 now = second_of(ear_now()); if (!now) return;
    u64 was = ears_hold(); u64 all = get64(ears + EAR_COUNT); u64 i = get64(ears + EAR_GONE);
    if (all > EAR_MOST && i < all - EAR_MOST) i = all - EAR_MOST;
    while (i < all && ear_old(get64(ear_at(i) + E_WHEN), now)) {
        u64 e = ear_at(i); u64 changed = ear_changes(e); fill((u8 *)e, 0, E_NUMBER); fill((u8 *)e + E_WHO, 0, EAR_SIZE - E_WHO);
        put64(e + E_SIZE, changed); i++;
    }
    put64(ears + EAR_GONE, i); ears_free(was);
}
// ear_outside: does this word mean that it went out to the internet? Golem's own words, and those of a room (the last four).
u64 ear_outside(u8 *did)
{
    return same(did, (u8 *)"fetched") || same(did, (u8 *)"sent") || same(did, (u8 *)"connected to")
        || same(did, (u8 *)"looked up") || same(did, (u8 *)"online by") || same(did, (u8 *)"went online by")
        || same(did, (u8 *)"got from") || same(did, (u8 *)"gave to") || same(did, (u8 *)"was refused")
        || same(did, (u8 *)"called");
}

// ear: write one thing down: "we did this, with that, so many bytes". If the same thing happened a moment ago, it isn't written
// twice:
// the old one is taken out, the ones after it move up, and it comes at the end again with its count one higher.
void ear(u8 *did, u8 *what, u64 size)
{
    if (!ears || ear_hush) return;
    u8 e[128]; fill(e, 0, 128); u64 p = (u64)e; u64 now = ear_now(); u64 was = ears_hold();
    u64 all = get64(ears + EAR_COUNT); u64 first = 0; u64 times = 1; u64 heard = get64(ears + EAR_HEARD) + 1;
    // With a time limit only things from the same minute are put together (or from the same second, if the limit is that short):
    // else "x 300" would still tell of what is too old.
    u64 near = 0; if (get64(ears + EAR_LIMIT)) near = 100;
    if (near && get64(ears + EAR_LIMIT) < 120) near = 1;
    ear_text(e + E_WHO, ear_who, 15); ear_text(e + E_DID, did, 15); ear_text(e + E_WHAT, what, 63);
    if (all > EAR_LOOK_BACK) first = all - EAR_LOOK_BACK;
    if (first < get64(ears + EAR_SAVED)) first = get64(ears + EAR_SAVED);      // what is on the pendrive already stays as it is
    for (u64 i = all; i > first;) {
        i--; if (!same_bytes((u8 *)ear_at(i) + E_WHO, e + E_WHO, 96)) continue;
        if (near && get64(ear_at(i) + E_WHEN) / near != now / near) continue;
        times = get64(ear_at(i) + E_TIMES) + 1;
        // (what went over the internet is added up. For a file it's its size, so there the last one counts)
        if (ear_outside(did)) size = size + get64(ear_at(i) + E_SIZE);
        for (u64 k = i; k + 1 < all; k++) copy((u8 *)ear_at(k), (u8 *)ear_at(k + 1), EAR_SIZE);
        all--; break;
    }
    put64(p + E_WHEN, now); put64(p + E_SIZE, size); put64(p + E_TIMES, times); put64(p + E_NUMBER, heard);
    copy((u8 *)ear_at(all), e, EAR_SIZE); put64(ears + EAR_COUNT, all + 1); put64(ears + EAR_HEARD, heard);
    ears_free(was);
}
// ear_take: a copy of number i, whole: no timer wipes it or moves it just then. 0 = it was wiped, because it was too old.
u64 ear_take(u8 *to, u64 i)
{
    u64 was = ears_hold(); copy(to, (u8 *)ear_at(i), EAR_SIZE); ears_free(was); return get64((u64)to + E_TIMES) != 0;
}
// ear_file: the same for a file: its name is always written with \ between the folders.
void ear_file(u8 *did, u8 *name, u64 size)
{
    u8 t[64]; ear_text(t, name, 63); for (u64 i = 0; t[i]; i++) if (t[i] == '/') t[i] = '\\'; ear(did, t, size);
}
// ear_part: a driver says what its part of the PC did: ear_part("wifi", "joined", "Wi-Fi", 0). It stands under "hardware".
void ear_part(u8 *who, u8 *did, u8 *part_, u64 size)
{
    u8 was[16]; u8 t[64]; copy(was, ear_who, 16); t[0] = 0; add(t, (u8 *)"hardware\\"); ear_text(t + 9, part_, 50);
    ear_as(who); ear(did, t, size); copy(ear_who, was, 16);
}
// ear_open: we are going to open this program. It will find its name there.
void ear_open(u8 *who, u64 size) { ear((u8 *)"opened", who, size); if (ears) ear_text((u8 *)(ears + EAR_NAME), who, 15); }
