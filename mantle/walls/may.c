// mantle/walls/may.c: what each room may do
//
// WHAT ISN'T ALLOWED IS OFF. For every room of yours there's a small file, mantle\rooms\NAME.txt, that you can read and change in
// Needle. "mantle start NAME" starts the room with it.
// Each line is one thing, first what, then how much:
//     disk linux                  which disk it starts from (a file in mantle\disks, or "linux")
//     memory 64                   how many MB of memory it gets, 4 to 2048
//     internet no                 may it go out? Only through the one door that writes everything down
//     shared no                   yes = SHARING: it sees the one shared folder, and gets files from you on its CD (mantle/drives/given.c). A name instead = a shared folder of its own
//     sound no                    yes = the tones of its old loudspeaker sound, quietly (mantle/chips/speaker.c)
//     real sound no               yes = it has a sound card, for music, films and games (mantle/chips/voice.c). Never a microphone
//     disk read only no           yes = it can't write, not even into its own copy of the disk
//     disk stays no               yes = what it writes on its disk goes into the disk's own file when it stops, for good (mantle/drives/back.c). An installed system needs that
//     letters only no             yes = no pictures
//     hide the date no            yes = its clock says 1 January 2020, and goes on from there
//     true shape no               yes = its picture keeps its shape, with black at the sides. no = it fills the whole screen (mantle/view/stretch.c)
//     big picture no              yes = its picture card has 16 MB instead of 4, for pictures up to 1920 by 1200 (mantle/chips/extra.c)
//     picture key no              yes = F7 takes a picture of the room, from outside (mantle/view/shot.c). The room isn't told. no = F7 is the room's own key
//     uefi no                     yes = it has a UEFI instead of a BIOS, for new Windows and new Linux (mantle/making/uefi.c). It gets 128 MB at least
//     new disk 8                  its own disk isn't there yet: 8 GB, made when it starts for the first time (1 to 64)
//     second wall full            full = while Mantle answers this one, it sits in a small room itself, and has none of the processor's rights there. yes = only the small room. no = neither (mantle/walls/second.c). Each new room says full; an older file without this line means no
//     minutes 30                  so long it may run each time you go in. Not said = as long as you like
//     newer network card yes      Intel's 82540EM, for Windows 7 to 10, which don't know the older one. Our own Linuxes only know the older one
//     hide the newer interrupt chip no   yes = the tables don't name it, so a system takes the old ones. Windows XP is much faster that way (mantle/chips/power.c)
//     hide the power saving no    yes = the tables don't name the processor. Windows XP needs that, or it stops with a blue screen (mantle/chips/power.c)
//     throw away afterwards yes   nothing of it stays: no saves, and when you leave it, it's wiped
//     virus room yes              only in older files: everything above is off, thrown away, wiped twice, and there's a report of what it tried. Such a room stays locked. (There's no virus room beside the others any more: every room has the same walls, and a virus is a room with everything off. His words, 26 Dec 2026)
//     # a line like this is only for you
// A line that Mantle doesn't understand means NO. A thing said twice, once yes and once no, means NO. No file at all means NO to
// everything.
//
// The lines themselves are read, written and changed in mantle/walls/rights.c, which Lantern has too.
//
// WHERE IT'S KEPT: in the room's extra memory, at X_MAY, which the room itself never sees. So a room that waits knows it still,
// and a save too. But a save is only a file. So after loading one, Mantle reads the room's settings again, and the room gets only
// what BOTH allow. Take a right away in the file, and all older saves of that room have lost it too.
//
// THE OTHER PARTS ASK HERE, each time, before they do something: may_internet(), may_sound(), may_real(), may_shared() (0, or the
// folder's name), may_memory() (0 = not said), may_throw(), may_virus(), may_not_write(), may_not_draw(), may_not_date(),
// may_minutes() (0 = as long as you like).
// may_at: the settings of the room that is there; if there's none, those for the next one.
u64 may_at() { if (room_note && get64(room_note + NOTE_EXTRA)) return extra(X_MAY); return (u64)may_next; }
// may_is: one of the settings of the room that runs.
u64 may_is(u64 what) { return get64(may_at() + what); }
// may_name: its name.
u8 *may_name() { return (u8 *)may_at() + MA_NAME; }
// may_disk: its disk.
u8 *may_disk() { return (u8 *)may_at() + MA_DISK; }
// may_virus: a virus was found or tried in it: then nearly everything is forbidden, whatever its settings say.
u64 may_virus() { return may_is(MA_VIRUS) != 0; }
// (DANGER: in danger mode no room has these, whatever its file says. The scripts behind them aren't even in that program.)
// may_internet: may this room go to the internet?
u64 may_internet() { return may_is(MA_INTERNET) == 1 && !may_virus() && !DANGER; }
// may_sound: may it make sounds?
u64 may_sound() { return may_is(MA_SOUND) == 1 && !may_virus() && !DANGER; }
// may_real: may it have a sound card?
u64 may_real() { return may_is(MA_REAL) == 1 && !may_virus() && !DANGER; }
// may_throw: is it thrown away at the end?
u64 may_throw() { return may_is(MA_THROW) == 1 || may_virus(); }
// may_not_write: is its disk read only?
u64 may_not_write() { return may_is(MA_NO_WRITE) == 1; }
// may_stays: do its changes stay on the disk itself?
u64 may_stays() { return may_is(MA_STAYS) == 1 && !may_throw() && !may_not_write(); }
// may_not_draw: may it only show letters?
u64 may_not_draw() { return may_is(MA_NO_DRAW) == 1; }
// may_not_date: is the real date hidden from it?
u64 may_not_date() { return may_is(MA_NO_DATE) == 1; }
// may_new_card: does it get the newer network card?
u64 may_new_card() { return may_is(MA_NEW_CARD) == 1; }
// may_old_chips: do its tables keep quiet about the newer interrupt chip?
u64 may_old_chips() { return may_is(MA_OLD_CHIPS) == 1; }
// may_no_power: do its tables keep quiet about the processor, and its ways to save power?
u64 may_no_power() { return may_is(MA_NO_POWER) == 1; }
// may_second: does Mantle sit in the small room while it answers this one (mantle/walls/second.c)? 2 = and without the
// processor's rights (mantle/walls/porter.c).
u64 may_second() { u64 v = may_is(MA_SECOND); if (v > 1) return 2; return v; }
// may_shape: does its picture keep its shape?
u64 may_shape() { return may_is(MA_SHAPE) == 1; }
// may_pictured: may you take pictures of it with F7? (Nothing that the room gets, or hears of. So also in a room with everything
// off.)
u64 may_pictured() { return may_is(MA_PICTURED) == 1; }
// may_big_next: does the next room get the big picture card? (Asked once, when its memory is taken. After that the memory itself
// says it: extra_more.)
u64 may_big_next() { return get64((u64)may_next + MA_BIG) == 1; }
// may_minutes: how long it may run. 0 = as long as it wants.
u64 may_minutes() { return may_is(MA_MINUTES); }
// may_memory: how many MB it gets. 0 = not set.
u64 may_memory() { return may_is(MA_MEMORY); }
// may_shared: the folder that it shares. 0 = none.
u8 *may_shared() { u8 *n = (u8 *)may_at() + MA_SHARED; if (!n[0] || may_virus() || DANGER) return 0; return n; }

// may_put: a new room was made: these are its settings from now on. And nothing was tried yet.
u64 tried_orders, tried_numbers, tried_bios, tried_count, tried_doors[16];
u64 ports_refused;                                         // how often it tried a port with nothing behind it
u64 may_put()
{
    copy((u8 *)extra(X_MAY), may_next, MA_SIZE); tried_orders = 0; tried_numbers = 0;
    tried_bios = 0; tried_count = 0;
    return 1;
}
// tried_door: the room tried a port with nothing behind it. The first sixteen different ones are kept, for the report.
void tried_door(u64 port)
{
    for (u64 i = 0; i < tried_count; i++) if (tried_doors[i] == port) return;
    if (tried_count < 16) {
        tried_doors[tried_count] = port; tried_count++;
    }
}

// may_asked: whose last moment is being brought back? You named the room, so that's its name, whatever stands inside. Empty:
// it's another save, and its own word counts.
u8 may_asked[60];
// may_whose: which room does a save belong to, that has this name inside?
void may_whose(u8 *in_save, u8 *to) { if (may_asked[0]) copy(to, may_asked, 60); else may_today(in_save, to); }
// may_fits: may a save with these settings (as they lie in the file) and this much memory be loaded at all? 0 = its room may have
// less memory now, or it's a room that is never saved.
u64 may_fits(u8 *m, u64 size)
{
    u8 name[60]; copy(name, m + MA_NAME, 59); name[59] = 0; if (get64((u64)m + MA_VIRUS)) return 0;
    if (!name[0]) return 1;
    u8 now[60]; may_whose(name, now); copy(name, now, 60);
    u8 was[MA_ROOM]; copy(was, may_next, MA_ROOM); u64 there = may_read(name); u64 most = 64;
    if (there && get64((u64)may_next + MA_MEMORY)) most = get64((u64)may_next + MA_MEMORY);
    u64 fine = size <= most * 1048576 && !get64((u64)may_next + MA_VIRUS); copy(may_next, was, MA_ROOM); return fine;
}
// may_by_word: is there a room without settings of its own now, that goes out because you said so ("mantle net")? Then going back
// to one of its saves (F9) doesn't take that away.
// may_both: "was" are the settings that came with a room. What it may do from now on, is what they and today's file both allow.
// The answer lies in may_next.
u64 may_by_word() { return room_note && get64(room_note + NOTE_EXTRA) && !may_name()[0] && may_internet(); }
// may_both: a save is loaded, and the settings have changed since: from both, take what allows less.
void may_both(u8 *from, u64 word)
{
    u8 was[MA_SIZE]; copy(was, from, MA_SIZE); was[MA_NAME + 59] = 0; was[MA_SHARED + 59] = 0; u64 w = (u64)was;
    // (the room may have another name today)
    u8 now[60]; now[0] = 0; if (was[MA_NAME]) may_whose(was + MA_NAME, now); copy(was + MA_NAME, now, 60);
    may_read(was + MA_NAME); u64 n = (u64)may_next;
    if (get64(w + MA_INTERNET) != 1) put64(n + MA_INTERNET, 0); else if (!was[MA_NAME] && word) put64(n + MA_INTERNET, 1);
    if (get64(w + MA_SOUND) != 1) put64(n + MA_SOUND, 0);
    if (get64(w + MA_REAL) != 1) put64(n + MA_REAL, 0);
    if (get64(w + MA_STAYS) != 1) put64(n + MA_STAYS, 0);
    if (!same(was + MA_SHARED, may_next + MA_SHARED)) may_next[MA_SHARED] = 0;
    // what was promised, stays promised
    if (get64(w + MA_THROW)) put64(n + MA_THROW, 1);
    if (get64(w + MA_VIRUS)) put64(n + MA_VIRUS, 1);
    if (get64(w + MA_NO_WRITE)) put64(n + MA_NO_WRITE, 1);
    if (get64(w + MA_NO_DRAW)) put64(n + MA_NO_DRAW, 1);
    if (get64(w + MA_NO_DATE)) put64(n + MA_NO_DATE, 1);
    if (get64(w + MA_SECOND) > get64(n + MA_SECOND)) put64(n + MA_SECOND, get64(w + MA_SECOND));
    // these three are no rights: the system in the save has read its tables long ago, and knows its picture card. So they stay as
    // they were
    put64(n + MA_BIG, get64(w + MA_BIG) == 1);
    put64(n + MA_OLD_CHIPS, get64(w + MA_OLD_CHIPS)); put64(n + MA_NO_POWER, get64(w + MA_NO_POWER));
    u64 m = get64(w + MA_MINUTES); if (m && (!get64(n + MA_MINUTES) || m < get64(n + MA_MINUTES))) put64(n + MA_MINUTES, m);
    if (may_good_name(was + MA_NAME)) copy(may_next + MA_NAME, was + MA_NAME, length(was + MA_NAME) + 1);
}
// may_again: a room that waited goes on: its file may say less now.
void drive_wipe(u64 d);                                    // (mantle/drives/disk.c)
void may_again()
{
    may_both((u8 *)extra(X_MAY), 1); may_put(); may_default(); u8 *s = may_shared();
    // (what it wrote there is on the pendrive already: that happened when it stood still)
    if (drive_(DRIVE_SHARED, D_AT) && !s) drive_wipe(DRIVE_SHARED);
}
// may_same: does the room that waits belong to the settings that were read for the next one? (Two rooms can have the same disk.)
u64 may_same() { return same(may_name(), may_next + MA_NAME); }

// may_command: "mantle may": which rooms are there; "mantle may NAME": what may it do; "mantle may new NAME DISK": a new file,
// with no to everything. (Only the big picture card is a yes: it's no right, it only takes 12 MB. And the second wall stands.)
void may_command(u8 *w)
{
    while (*w == ' ') w++;
    if (!*w) {
        u64 n = may_list(); for (u64 i = 0; i < n; i++) { show((u8 *)"    "); show_line(may_row(i)); }
        if (!n) show_line((u8 *)"No rooms with settings of their own yet. mantle may new NAME DISK makes one.");
        else show_line((u8 *)"mantle start NAME starts one, mantle may NAME shows what it may do.");
        return;
    }
    if (same(w, (u8 *)"new")) {
        show_line((u8 *)"mantle may new NAME DISK: a room with settings of its own. NAME is up to you, DISK is one of mantle disk, or linux.");
        return;
    }
    if (starts(w, (u8 *)"new ")) {
        w = w + 4; u8 name[60]; u64 k = 0; while (*w && *w != ' ' && k < 50) { name[k] = *w; k++; w++; }
        name[k] = 0; while (*w == ' ') w++;
        if (!*w) w = (u8 *)"linux";
        if (!may_good_name(name) || !may_good_name(w)) { show_line((u8 *)"A name may have letters, digits, - and _"); return; }
        if (exists(may_file(name))) { show_line((u8 *)"There's a room of that name already."); return; }
        may_default(); may_new_wall(); put64((u64)may_next + MA_BIG, 1);
        copy(may_next + MA_DISK, w, length(w) + 1);
        if (may_write(name)) {
            show((u8 *)"Made: "); show_line(may_file(name));
        } else show_line((u8 *)"It couldn't be written to the pendrive.");
        return;
    }
    if (!may_read(w)) { show_line((u8 *)"There's no such room. (mantle may: which ones are there?)"); return; }
    u8 t[900]; t[0] = 0; may_text(t, (u64)may_next); show(may_file(w)); show((u8 *)":\n"); show(t);
}

// THE VIRUS ROOM. Its recipe is one line in the settings, "virus room yes": all rights are off (above: every question answers
// no), it can't be saved, it's wiped twice, and there's a report.
// may_farewell: the room is over, its engine is off, its memory is still there. Write the report, in Mantle's words only: never a
// word of the room's own, because somebody will read this and believe it. Then write ones over everything it had; room_end writes
// zeros over that, and gives it back.
u8 may_report_name[100];
// tell_count: one line of the report: words, and a number.
void tell_count(u8 *t, u8 *what, u64 n) { add(t, what); add_number(t, n, 0); add(t, (u8 *)"\r\n"); }
// may_report: write down what a locked room did, as it was counted from outside.
u64 may_report()
{
    u8 *t = take(3000); if (!t) return 0;
    add(t, (u8 *)"What the room did. (Counted by Mantle, from outside. Nothing here was written by the room.)\r\n");
    tell_count(t, (u8 *)"  places outside its memory it reached for:   ", refused);
    if (refused) {
        add(t, (u8 *)"      the last one at page                    ");
        add_number(t, refused_at / PAGE, 0); add(t, (u8 *)"\r\n");
    }
    tell_count(t, (u8 *)"  tries at ports with nothing behind them:    ", ports_refused);
    if (tried_count) {
        add(t, (u8 *)"      which:                                 ");
        for (u64 i = 0; i < tried_count; i++) {
            add(t, (u8 *)" "); add_number(t, tried_doors[i], 0);
        }
        if (tried_count == 16) add(t, (u8 *)" ...");
        add(t, (u8 *)"\r\n");
    }
    tell_count(t, (u8 *)"  orders of the room maker (it wanted rooms of its own, or to know if it's in one): ", tried_orders);
    tell_count(t, (u8 *)"  numbers of the processor it may not have:   ", tried_numbers);
    tell_count(t, (u8 *)"  questions to the BIOS:                      ", tried_bios);
    u64 pieces = 0; u64 first_ = 0;
    if (disk_(D_AT)) {
        pieces = disk_pages(disk_(D_SIZE)); first_ = drive_is_changed(DRIVE_DISK, 0);
    }
    u64 n = 0;
    for (u64 i = 0; i < pieces; i++) if (drive_is_changed(DRIVE_DISK, i)) n++;
    tell_count(t, (u8 *)"  pieces of its disk it changed (4 KB each):  ", n);
    if (first_) add(t, (u8 *)"  IT WROTE AT THE START OF ITS DISK, where a PC begins. (Only in the room's own copy: the file is as it was.)\r\n");
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\reports"); u8 *r = may_report_name;
    r[0] = 0; add(r, (u8 *)"mantle\\reports\\"); add_date(r); add(r, (u8 *)".txt");
    u64 went = write_file(r, t, length(t)); show(t); give(t); return went;
}
// may_farewell: a locked room ends: write its report, and wipe its memory and disk.
void may_farewell()
{
    if (!room_note || !room_at || !may_virus()) return;
    if (spoiled) show_line((u8 *)"        (Mantle was caught at the second wall: what follows was counted by it, so it may be wrong)");
    if (!may_report()) show_line((u8 *)"        (the report couldn't be written to the pendrive)");
    // (a big one: its boxes. Its lists are needed once more)
    ram_fill(255);
    if (disk_(D_AT)) {
        if (drive_big(DRIVE_DISK)) fill((u8 *)disk_(D_AT), 255, disk_(D_BOXES) * BIG_CHUNK);
        else fill((u8 *)disk_(D_AT), 255, disk_(D_SIZE));
    }
    fill((u8 *)extra(0) - extra_more(), 255, extra_all()); fill((u8 *)room_note + NOTE_BOXES, 255, PAGE - NOTE_BOXES);
}

// THE LOCK. No real virus runs in any room until his list is done and he says so. This number only stands before the older rooms
// with "virus room yes"; for all others it's his word that counts, and no chat brings a virus. The list from notes/MANTLE.md,
// "Before the first virus". Only when every line is a yes, seen on the real Dell, may somebody make this 1. Never before, and
// never for a try.
enum { VIRUS_ROOM_OPEN = 0 };
// virus_points: how many points of that list aren't done yet.
void virus_points()
{
    show_line((u8 *)"No real virus in any room yet. Only he says when, and only when all of the list \"Before the first virus\" (notes/MANTLE.md) was seen on this PC:");
    show_line((u8 *)"  mantle attack all   goes through the whole list, and says OK or NO for each line (about four minutes)");
    show_line((u8 *)"Even then nobody can prove that there's no hole, only that these tests found none.");
}
