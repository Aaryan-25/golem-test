// golem/open/program.c: the desk, and opening a program
// (It goes on in golem/open/page.c, golem/open/lantern.c, golem/open/others.c, golem/open/mantle.c, golem/open/round.c.)
//
// Opening Needle, Lantern, Eye, Spider and Mantle
//
// Golem and the program it opens share a piece of memory, the desk. Golem puts it down before it opens the program; the program
// writes on it what it wants before it closes. (needle/commands.c, lantern/start/close.c, eye/start.c and spider/start.c have the
// other half; the numbers must be the same there.)
//   0 "NEEDLE-1"   8 what it wants   16 how long to wait for a key   24 was a key pressed?   32 there is a line to do at once
//   40 Lantern's own memory, which stays while it's closed   48 the room of Mantle's that waits   56 what Mantle has to say   64 the line   512 the older lines   5000 a line for Lantern to show   5200 the keys a task presses
//   5400 the page Lantern shows: its text   5408 how long it is   5416 1 = it's new   5424 1 = it ends with a question   5432 1 = this Lantern can show
//   pages (16 and older can't)   5440 1 = Lantern is black on white   5448 the big word above the page
//   5480 where Golem begins, and 5488 where Lantern does (0 = it's closed), so they can call each other   5496 1 = Needle does one line, and then
//   goes back to Lantern (2 = it also built something)   5504 1 = the page on the desk is from Needle
//   5512 the networks, for Lantern's page WI-FI (drivers/wifi/shelf.c)
//   5520 where Golem begins, for Mantle: it may ask Golem to carry packets, and to play a tone (carry_packets, below)
//   5528 a dark copy of what a room showed last, while it waits: Lantern draws on it (mantle/view/typing.c makes it, lantern/look/pixels.c uses it)
//   5536 fingerprints of the token's pieces, while "mantle attack token" looks for it (carapace/github/github.c, token_prints)
//   5552 1 = Lantern opens with SETTINGS (somebody typed settings on another screen)
//   5560 where Golem begins, for Eye: so it can stay open while Golem looks on GitHub (eye_asks, golem/open/others.c)
//   5568 1 = the pendrive was pulled out. Mantle writes a 2 there: "I heard it, and I'm saving" (golem/keeps/pulled.c)
//   6000 the spider, while Spider is closed for a moment
enum { DESK_SIZE = 8192, DESK_WANTS = 8, DESK_WAIT = 16, DESK_TYPED = 24, DESK_DO = 32, DESK_ROOM = 40, DESK_WAITING = 48,
    DESK_SAID = 56, DESK_LINE = 64, DESK_HISTORY = 512, DESK_NOTE = 5000, DESK_PLAY = 5200 };
// What Golem puts at DESK_SAID before it opens Mantle: "leave your words here". An older Mantle doesn't look at it, and writes
// them to mantle\found.txt; so does a new Mantle under an older Golem, which doesn't put it there. (mantle/start.c has the same
// number.)
enum { SAY_HERE = 0x5341594 };
// Two places in Lantern's own memory (lantern/look/sand.c has the same numbers, as ROOM_LEFT and ROOM_IDLE).
enum { SAND_LEFT = 48, SAND_ASLEEP = 72 };
enum { DESK_PAGE = 5400, DESK_PAGE_SIZE = 5408, DESK_PAGE_NEW = 5416, DESK_ASKS = 5424, DESK_KNOWS = 5432, DESK_FACE = 5440,
    DESK_TITLE = 5448 };
enum { DESK_CALL = 5480, DESK_LANTERN = 5488, DESK_BACK = 5496, DESK_HAND = 5504, DESK_AIR = 5512, DESK_CARRY = 5520,
    DESK_BEHIND = 5528, DESK_PRINTS = 5536, DESK_ONLINE = 5544, DESK_PLACE = 5552, DESK_UNDER = 5560 };
// What it can want: do this line, "nobody is typing", "something was just built", and from Lantern: open Needle (with a line, or
// not), and the answers yes and no.
// (7: nothing, only open it again, or the next one)
enum { WANTS_NOTHING = 0, WANTS_RUN = 1, WANTS_LOOK = 2, WANTS_NEW = 3, WANTS_NEEDLE = 4, WANTS_YES = 5, WANTS_NO = 6,
    WANTS_AGAIN = 7 };
enum { ROOM_SIZE = 6000000 };
u8 *desk;
// desk_waits: does a room of Mantle's wait?
u64 desk_waits() { return desk && get64((u64)desk + DESK_WAITING); }
u8 *open_file_[6]; u64 open_size[6];                       // the programs, kept in memory, so opening one again takes no time
u64 proved[6];                                             // it worked at least once since it was read

// open_failed: it didn't work. The first time that is noted for the newest one ("failed"), so the one before is used. If that one
// fails too, there's a note "broken", and it isn't tried any more until update brings another.
void open_failed(u8 *who)
{
    if (exists(in_folder(who, (u8 *)"failed"))) {
        write_file(in_folder(who, (u8 *)"broken"), (u8 *)"broken\n", 7);
        delete(in_folder(who, (u8 *)"trying"));
    }
    else rename(in_folder(who, (u8 *)"trying"), (u8 *)"failed");
}

// show_doing: Mantle writes into its note which command it was doing. Say it: then it's known what to look at.
void show_doing(u8 *who)
{
    u8 *t = read_file(in_folder(who, (u8 *)"failed"));
    if (!t) return;
    u64 n = 0;
    while (n < file_size && n < 90 && t[n] >= ' ' && t[n] < 127) n++;
    t[n] = 0;
    if (n > 7 && starts(t, (u8 *)"trying ")) { show((u8 *)"The last thing it did: "); show_line(t + 7); } give(t);
}

// get_program: read the newest one from the pendrive, or the one before it if the newest didn't work. 0 = there is none.
u64 get_program(u64 i)
{
    u8 *who = program(i); give(open_file_[i]); open_file_[i] = 0; is_new[i] = 0; proved[i] = 0;
    // a new eye starts with empty memory
    if (i == EYE && ears) { ears_forget(); fill((u8 *)(ears + EAR_ROOM), 0, 200); }
    if (exists(in_folder(who, (u8 *)"trying"))) open_failed(who);      // it froze last time
    if (exists(in_folder(who, (u8 *)"broken"))) return 0;
    for (u64 k = 0; k < 2; k++) {
        u8 *name = in_folder(who, (u8 *)"newest.efi"); if (k == 1) name = in_folder(who, (u8 *)"before.efi");
        if (k == 0 && exists(in_folder(who, (u8 *)"failed"))) {
            if (exists(in_folder(who, (u8 *)"newest.efi"))) {
                show((u8 *)"The newest "); show(who);
                show_line((u8 *)" didn't open, so it's set aside until the next update.");
                show_doing(who);
            }
            continue;
        }
        open_file_[i] = read_file(name); if (whole(open_file_[i], file_size)) { open_size[i] = code_at; return 1; }
        give(open_file_[i]); open_file_[i] = 0;
    }
    return 0;
}

u64 open_now;                                              // which one is open (plus 1). 0 = none
void pulled_now();                                         // further down: golem/keeps/pulled.c
u64 only_back;  // which one closed by itself for the look on GitHub (plus 1), and comes back

// open_program: open it, and wait until it closes. The first time there is a note on the pendrive and an alarm clock, as with a
// new Golem: the program takes both away when it works. If the newest doesn't open, the one before gets its turn. The answer is
// what it wants; WANTS_NOTHING = it didn't open.
u64 open_program(u64 i)
{
    for (u64 tries = 0; tries < 2; tries++) {
        if ((!open_file_[i] || is_new[i]) && !get_program(i)) return WANTS_NOTHING;
        if (!proved[i]) { write_file(in_folder(program(i), (u8 *)"trying"), (u8 *)"trying\n", 7); alarm_clock(60); }
        put64((u64)desk + DESK_WANTS, WANTS_NOTHING); put64((u64)desk + DESK_TYPED, 0);
        // (it only closed for a look on GitHub: then it isn't somebody who opens it, and nothing is written down)
        if (only_back == i + 1) ear_hush++;
        glass_over(i); ear_open(program(i), open_size[i]); if (only_back == i + 1) ear_hush--;
        stay_free = 1; open_now = i + 1;
        u64 went = start_program(open_file_[i], open_size[i], desk, DESK_SIZE);
        stay_free = 0; open_now = 0; pulled_now(); u64 wants = get64((u64)desk + DESK_WANTS);
        only_back = 0; if (wants == WANTS_LOOK) only_back = i + 1;
        alarm_clock(0); if (record && !play) alarm_clock(1800);
        // It came back and says what it wants, so it didn't freeze: the note may go, whatever way it went inside. (Mantle leaves
        // it there now and then, and was set aside for nothing.)
        if (went && wants) {
            if (!proved[i] || i == MANTLE) delete(in_folder(program(i), (u8 *)"trying"));
            proved[i] = 1;
            return wants;
        }
        open_failed(program(i)); give(open_file_[i]); open_file_[i] = 0;                  // next time: the one before
    }
    return WANTS_NOTHING;
}

// tell_about: a new one came with an update, and it opened: say so on GitHub, once.
void tell_about(u64 i)
{
    if (!tell_new[i] || is_new[i] || !proved[i]) return;
    tell_new[i] = 0; auto_line = 0; if (!auto_note) show((u8 *)"\n");
    u8 t[80]; t[0] = 0; add(t, (u8 *)"a new "); add(t, program(i)); write_log(t, (u8 *)" opened"); quiet = auto_note != 0;
    u8 *b = read_file(in_folder(program(i), (u8 *)"speed.txt")); u8 *say_ = b;
    if (!b) say_ = (u8 *)"It opened, and waits for keys.\n";
    write_report(t, say_, length(say_)); give(b); quiet = 0;
}
