// lantern/menu/rooms.c: MANTLE OF LIES in the menu: your rooms, as words
//
// Lantern's menu is a text (lantern/menu/menu.c). This writes a few more menus into it, each time Lantern opens, so nothing needs
// typing.
// The first is called ROOMS (that's the name in ">ROOMS"; if your own lantern.txt has a menu of that name, yours counts), and has
// four words (his, 26 Dec 2026):
//   GO ON         back into the room that waits; or, after the PC was off, into the one you were in last
//   SAVES         every room. A room is a save: its disk, what it may do, and its last moment belong together
//   SHARED ROOM   a file for the room that waits: it finds it on its CD (mantle/drives/given.c)
//   NEW ROOM      choose the system, then what it may do, then it starts
// A word that could do nothing now isn't there: GO ON without any room that can go on, SAVES without a room.
//
// Each room has a menu of its own: GO ON or START, THROW AWAY, PERMISSIONS, RENAME, DELETE. And one for its permissions: Enter on
// such a word turns it round, in the room's file (mantle/walls/rights.c). Only one room can wait. If you choose another, a small
// menu asks first: save the one that waits, or throw it away?
// What the words do:
//   @may 0 NAME     turn number 0 round (see right_name)      @may 9 NAME   the next step of memory      @may < NAME   of the disk's size
//   @drop NAME      delete the room: its settings and its last moment, after a yes          @new DISK     make a room that starts from this disk
//   mantle room go NAME, throw, give FILE: Mantle does it (mantle/making/go.c)

enum { ROOMS_MOST = 8 };  // so many rooms, or disks to choose from, at most, or the words get too small
// rooms_same: is it this name? Big or small letters don't matter: a pendrive may give a short name back in big ones.
u64 rooms_same(u8 *a, u8 *b) { u64 i = 0; while (a[i] && lower(a[i]) == lower(b[i])) i++; return !a[i] && !b[i]; }

// THE ROOM THAT WAITS. Mantle leaves its note in memory, and the desk says where. What Lantern reads there must be at the same
// places as in Mantle: 40 where its extra memory is (there its settings lie, at 460000 hex), 944 whether its last moment is on
// the pendrive.
enum { NOTE_EXTRA_ = 40, NOTE_KEPT_ = 944, X_MAY_ = 0x460000, DESK_ROOM_WAITS = 48 };
// rooms_note: where the note of the room that waits is. 0 = none waits. (The desk is what Golem gave Lantern at its start.)
u64 rooms_note() { u64 d = 0; if (me) d = get64(me + 56); if (!d) return 0; return get64(d + DESK_ROOM_WAITS); }
// rooms_waits: the name of the room that waits. Empty: it has none. 0 = no room waits.
u8 *rooms_waits()
{
    u64 n = rooms_note(); if (!n || !same_bytes((u8 *)n, (u8 *)"GOLEMROOM-2", 12) || !get64(n + NOTE_EXTRA_)) return 0;
    return (u8 *)get64(n + NOTE_EXTRA_) + X_MAY_ + MA_NAME;
}
// THE LAST MOMENT of a room lies on the pendrive: mantle\saves\NAME.last (mantle/keeping/swap.c).
// rooms_last: when was it? "to" gets the date in words. 0 = it has none.
u64 rooms_last(u8 *name, u8 *to)
{
    u8 h[128]; to[0] = 0;
    for (u64 k = 0; k < 2; k++) {
        u8 p[100]; p[0] = 0; if (!k) add(p, (u8 *)"2:\\"); add(p, (u8 *)"mantle\\saves\\"); add(p, name); add(p, (u8 *)".last");
        u64 f = open(p, 1, 0, 0); if (!f) continue;
        u8 size[8]; put64((u64)size, 128); u64 no = ask(f, 32, f, (u64)size, (u64)h, 0, 0, 0); close(f);
        if (no || get64((u64)size) != 128 || !same_bytes(h, (u8 *)"GOLEMLAST-1", 12)) continue;
        // (2026-12-26_1705-33 becomes 2026-12-26 17:05. This goes into the text of the menu, so anything but a date ends here: a
        // file from a stranger could bring a line end, and behind it a word of its own)
        h[87] = 0; for (u64 i = 64; h[i]; i++) if (!is_number(h[i]) && h[i] != '-' && h[i] != '_') h[i] = 0;
        copy(to, h + 64, 24);
        if (length(to) > 14) {
            to[10] = ' '; to[16] = 0; to[15] = h[78]; to[14] = h[77]; to[13] = ':';
        }
        return 1;
    }
    return 0;
}
// rooms_word: one line of the menu text: the word, something behind it, what it does (in two pieces), and what stands under it.
void rooms_word(u8 *word, u8 *more, u8 *does, u8 *name, u8 *says)
{
    add(menu_text, (u8 *)"word "); add(menu_text, word); add(menu_text, more);
    add(menu_text, (u8 *)" | "); add(menu_text, does); add(menu_text, name);
    add(menu_text, (u8 *)" | "); txt(says);
}
// rooms_has: does one of your rooms start from this disk? Then it's a save already, and no system for a new one.
u64 rooms_has(u8 *disk)
{
    u64 n = may_list(); u64 l = length(disk);
    for (u64 i = 0; i < n; i++) {
        if (!may_read(may_row(i))) continue;
        u8 *d = may_next + MA_DISK; u64 k = 0; while (k < l && lower(d[k]) == lower(disk[k])) k++;
        if (k == l && (!d[l] || d[l] == ' ')) return 1;
    }
    return 0;
}
// rooms_disks: one word for each disk and each CD in this folder that a new room could start from.
u64 rooms_disks(u8 *folder_, u64 n)
{
    u64 folder = open(folder_, 1, 0, 0); if (!folder) return n;
    // (first only the names: looking into the rooms would lose the place in this folder's list)
    u8 *names = take(ROOMS_MOST * 48); u64 many = 0;
    while (names && n + many < ROOMS_MOST && next_in(folder)) {
        if (name_is_part(found) || !may_good_name(found) || rooms_same(found, (u8 *)"browser.img")) continue;
        if (folder_[0] != '2') {  // (the same name on both parts: the second part's counts, as in Mantle)
            u8 two[340]; two[0] = 0; add(two, (u8 *)"2:\\"); add(two, folder_); add(two, (u8 *)"\\"); add(two, found);
            if (exists(two)) continue;
        }
        copy(names + many * 48, found, length(found) + 1); many++;
    }
    close(folder);
    for (u64 i = 0; i < many; i++) {
        u8 *d = names + i * 48; u64 l = length(d);
        u64 cd = l > 4 && rooms_same(d + l - 4, (u8 *)".iso");
        if (!cd && rooms_has(d)) continue;
        u8 *says = (u8 *)"your disk: the room starts from it";
        if (cd) says = (u8 *)"your CD: the room starts from it, and gets an empty disk of its own to install on";
        rooms_word(d, (u8 *)"", (u8 *)"@new ", d, says); n++;
    }
    give(names); return n;
}

// The things a room may do, by number: how the file calls them, the word in the menu, and what it says under it. (0 to 9 stand in
// SETTINGS too, lantern/sets/more.c; that page only knows numbers of one digit.)
// (Each number belongs to one right only: the menu, SETTINGS and the word @may all go by it. 13 and 14 were made on the same
// night by two helpers, both as 13.)
enum { RIGHTS = 9, RIGHT_MEMORY = 9, RIGHT_SHARED = 10, RIGHT_SHAPE = 11, RIGHT_SIZE = 12, RIGHT_BIG = 13, RIGHT_UEFI = 14,
    RIGHT_SECOND = 15, RIGHT_REAL = 16, RIGHT_PICTURED = 17, RIGHTS_ALL = 18 };
// right_name: what the file calls this right.   right_word: the word in the menu.   right_says: what stands under it.
u8 *right_name(u64 i)
{
    if (i == 0) return (u8 *)"internet";
    if (i == 1) return (u8 *)"disk read only";
    if (i == 2) return (u8 *)"letters only";
    if (i == 3) return (u8 *)"hide the date";
    if (i == 5) return (u8 *)"sound";
    if (i == 6) return (u8 *)"disk stays";
    if (i == 7) return (u8 *)"hide the newer interrupt chip";
    if (i == 8) return (u8 *)"hide the power saving";
    if (i == RIGHT_SHARED) return (u8 *)"shared";
    if (i == RIGHT_SHAPE) return (u8 *)"true shape";
    if (i == RIGHT_SECOND) return (u8 *)"second wall";
    if (i == RIGHT_REAL) return (u8 *)"real sound";
    if (i == RIGHT_BIG) return (u8 *)"big picture";
    if (i == RIGHT_PICTURED) return (u8 *)"picture key";
    if (i == RIGHT_MEMORY) return (u8 *)"memory";
    if (i == RIGHT_SIZE) return (u8 *)"new disk";
    if (i == RIGHT_UEFI) return (u8 *)"uefi";
    return (u8 *)"throw away afterwards";
}
// right_word: the big word for what a room may do.
u8 *right_word(u64 i)
{
    if (i == 0) return (u8 *)"INTERNET";
    if (i == 1) return (u8 *)"READ ONLY";
    if (i == 2) return (u8 *)"LETTERS ONLY";
    if (i == 3) return (u8 *)"HIDE DATE";
    if (i == 5) return (u8 *)"SOUND";
    if (i == 6) return (u8 *)"DISK STAYS";
    if (i == 7) return (u8 *)"OLD CHIP";
    if (i == 8) return (u8 *)"PLAIN CPU";
    if (i == RIGHT_SHARED) return (u8 *)"SHARING";
    if (i == RIGHT_SHAPE) return (u8 *)"TRUE SHAPE";
    if (i == RIGHT_SECOND) return (u8 *)"SECOND WALL";
    if (i == RIGHT_REAL) return (u8 *)"REAL SOUND";
    if (i == RIGHT_BIG) return (u8 *)"BIG PICTURE";
    if (i == RIGHT_PICTURED) return (u8 *)"PICTURE KEY";
    if (i == RIGHT_MEMORY) return (u8 *)"MEMORY";
    if (i == RIGHT_SIZE) return (u8 *)"DISK";
    if (i == RIGHT_UEFI) return (u8 *)"UEFI";
    return (u8 *)"USE ONCE";
}
// right_says: the explanation beside it, for how it is now.
u8 *right_says(u64 i, u64 is)
{
    if (i == 0) {
        if (is) return (u8 *)"it may go out, through the door that writes everything down. (Not a room that waits already)";
        return (u8 *)"it can't go out. Enter: let it";
    }
    if (i == 1) {
        if (is) return (u8 *)"it can't write, not even into its own copy of the disk";
        return (u8 *)"it writes into its own copy of the disk. The disk itself is never changed";
    }
    if (i == 2) { if (is) return (u8 *)"it can't draw pictures, only write letters"; return (u8 *)"it may draw pictures too"; }
    if (i == 3) { if (is) return (u8 *)"its clock says 1 January 2020"; return (u8 *)"it sees the real date and time"; }
    if (i == 5) {
        if (is) return (u8 *)"you hear the tones of its old PC loudspeaker, quietly. (Not a room that waits already)";
        return (u8 *)"it's silent. Enter: let it beep, quietly";
    }
    if (i == 6) {
        if (is) return (u8 *)"what it writes goes into the disk itself when the room is switched off, for good. Older saves still work";
        return (u8 *)"what it writes on its disk is gone when it's switched off. Enter: keep it (an installed system needs that)";
    }
    if (i == 7) {
        if (is) return (u8 *)"it isn't told of the newer interrupt chip, and takes the old one. Windows XP: on, before you install it";
        return (u8 *)"it knows the newer interrupt chip, as Linux and Windows 10 want it. Only Windows XP is much faster without";
    }
    if (i == 8) {
        if (is) return (u8 *)"it isn't told how the processor saves power. Windows XP needs that, or it stops with a blue screen";
        return (u8 *)"it knows how the processor saves power. Fine for all but Windows XP";
    }
    if (i == RIGHT_SHARED) {
        if (is) return (u8 *)"it gets files from you on its CD (SHARED ROOM), and sees the one folder that all sharing rooms see. From its next start on";
        return (u8 *)"it shares nothing with anybody. Enter: let it";
    }
    if (i == RIGHT_SHAPE) {
        if (is) return (u8 *)"its picture keeps its shape, with black at the sides";
        return (u8 *)"its picture fills the whole screen";
    }
    if (i == RIGHT_SECOND) {
        if (is == 2)
            return (u8 *)"Mantle answers it from a small room, without any rights. Not ready for a virus. From its next start on";
        if (is) return (u8 *)"Mantle sits in a small room while it answers this one. Enter: FULL, without the processor's rights";
        return (u8 *)"Mantle can reach all of the PC while it answers this room. Enter: put it in a small room";
    }
    if (i == RIGHT_REAL) {
        if (is) return (u8 *)"it has a sound card, but no microphone: it can't hear you. From its next start on";
        return (u8 *)"it has no sound card. Enter: give it one, from its next start on";
    }
    if (i == RIGHT_BIG) {
        if (is) return (u8 *)"its picture card has 16 MB, for pictures up to 1920 by 1200. From its next start on";
        return (u8 *)"its picture card has 4 MB, for pictures up to 1024 by 768 in full colour. Enter: 16 MB, from its next start on";
    }
    if (i == RIGHT_PICTURED) {
        if (is) return (u8 *)"F7 takes a picture of it, from outside: the room can't forbid it, and isn't told. It lies in mantle/pictures";
        return (u8 *)"F7 is the room's own key. Enter: let it take a picture of the room, from outside";
    }
    if (i == RIGHT_UEFI) {
        if (is) return (u8 *)"it starts as a new PC does, for new Windows and new Linux. From its next start on, with 128 MB or more";
        return (u8 *)"it starts as an older PC does, with a BIOS. Enter: as a new one, for new Windows and new Linux";
    }
    if (is) return (u8 *)"no saves, and when you leave it, everything in it is wiped";
    return (u8 *)"it can be saved, and it waits for you when you leave";
}
// right_is: may the room do it, says its script? (The second wall has two strengths: 1 = on, 2 = full.)
u64 right_is(u64 i)
{
    if (i == 0) return next_is(MA_INTERNET) == 1;
    if (i == 1) return next_is(MA_NO_WRITE) == 1;
    if (i == 2) return next_is(MA_NO_DRAW) == 1;
    if (i == 3) return next_is(MA_NO_DATE) == 1;
    if (i == 5) return next_is(MA_SOUND) == 1;
    if (i == 6) return next_is(MA_STAYS) == 1;
    if (i == 7) return next_is(MA_OLD_CHIPS) == 1;
    if (i == 8) return next_is(MA_NO_POWER) == 1;
    if (i == RIGHT_SHARED) { u8 *s = may_next + MA_SHARED; return s[0] != 0; }
    if (i == RIGHT_SHAPE) return next_is(MA_SHAPE) == 1;
    if (i == RIGHT_SECOND) return next_is(MA_SECOND);
    if (i == RIGHT_REAL) return next_is(MA_REAL) == 1;
    if (i == RIGHT_BIG) return next_is(MA_BIG) == 1;
    if (i == RIGHT_PICTURED) return next_is(MA_PICTURED) == 1;
    if (i == RIGHT_UEFI) return next_is(MA_UEFI) == 1;
    return next_is(MA_THROW) == 1;
}
// right_memory: how many MB of memory the room gets. Nothing written: 64.
u64 right_memory() { u64 m = next_is(MA_MEMORY); if (!m) m = 64; return m; }
// memory_next: the next step: 64, 128, 256, 512, 1024, and then 64 again.
u64 memory_next(u64 m) { u64 n = 64; while (n <= m) n = n * 2; if (n > 1024) n = 64; return n; }

// size_next: the next step for the size of a new disk: 2, 4, 8, 16, 32, 64 GB, and then 2 again.
u64 size_next(u64 g) { u64 n = 2; while (n <= g) n = n * 2; if (n > 64) n = 2; return n; }
// rooms_no_disk: is the room's own disk still to be made (the first name in its line "disk" that ends in .img)? Then its size can
// be chosen.
u64 rooms_no_disk()
{
    if (!next_is(MA_GB)) return 0;
    u8 n[60]; u8 *d = may_next + MA_DISK; u64 i = 0; while (d[i] && d[i] != ' ' && i < 50) { n[i] = d[i]; i++; } n[i] = 0;
    for (u64 k = 0; k < 4; k++) {
        u8 p[120]; p[0] = 0; if (k & 1) add(p, (u8 *)"2:\\"); add(p, (u8 *)"mantle\\disks\\"); add(p, n);
        if (k > 1) add(p, (u8 *)".size"); if (exists(p)) return 0;
    }
    return 1;
}
// rooms_firm: can it be chosen whether this room has a UEFI or a BIOS? Not for the two that Mantle makes itself: the small Linux
// always starts the old way, Golem always the new one. (And not for the browser's disk, which is made for a BIOS.)
u64 rooms_firm()
{
    u8 *d = may_next + MA_DISK; return !same(d, (u8 *)"linux") && !same(d, (u8 *)"golem") && !same(d, (u8 *)"browser.img");
}
// right_there: does this right stand there at all, for the room whose settings were read?
u64 right_there(u64 i)
{
    if (i == RIGHT_SIZE) return rooms_no_disk();
    if (i == RIGHT_UEFI) return rooms_firm();
    return 1;
}
// right_at: which right stands at place k? They stand on two pages, or the words would be too small to read: PERMISSIONS has what
// matters for every room (page 0), and MORE the rest (page 1). RIGHTS_ALL = there are no more.
u8 right_row[18] = { 9, 12, 0, 10, 6, 4, 13, 11, 17, 16, 5, 3, 1, 2, 14, 15, 7, 8 };
enum { RIGHTS_FIRST = 6 };
u64 right_at(u64 page_, u64 k)
{
    u64 n = 0; u64 from = page_ * RIGHTS_FIRST; u64 end = RIGHTS_FIRST;
    if (page_) end = RIGHTS_ALL;
    for (u64 i = from; i < end; i++) if (right_there(right_row[i])) { if (n == k) return right_row[i]; n++; }
    return RIGHTS_ALL;
}
// rooms_goes: the command that goes into this room, without its name. (Golem looks at the first word, and fetches the small Linux
// or the UEFI if they aren't here yet.)
u8 *rooms_goes()
{
    u8 *d = may_next + MA_DISK;
    if (same(d, (u8 *)"linux")) return (u8 *)"mantle linux go "; if (same(d, (u8 *)"golem") || next_is(MA_UEFI) == 1)
        return (u8 *)"mantle golem go ";
    return (u8 *)"mantle room go ";
}
// rooms_enter: the word that goes into this room: GO ON or START. If another one waits, it leads to the question first.
void rooms_enter(u8 *name, u64 last, u8 *when)
{
    u8 *w = rooms_waits(); u8 *word = (u8 *)"START"; u8 s[180]; s[0] = 0; add(s, (u8 *)"switch it on: it starts from its disk");
    if (w && same(w, name)) { word = (u8 *)"GO ON"; s[0] = 0; add(s, (u8 *)"it waits, exactly where it was"); }
    else if (last) { word = (u8 *)"GO ON"; s[0] = 0; add(s, (u8 *)"exactly where it was: "); add(s, when); }
    u8 *does = rooms_goes(); u64 other = w && !same(w, name);
    // (the browser's disk isn't here yet: Golem fetches it, and starts the room)
    if (same(name, (u8 *)"browser") && !exists((u8 *)"2:\\mantle\\disks\\browser.img")
        && !exists((u8 *)"mantle\\disks\\browser.img")) {
        rooms_word((u8 *)"START", (u8 *)"", (u8 *)"mantle browser", (u8 *)"", (u8 *)"the first time its disk is fetched, 47 MB");
        return;
    }
    if (other) does = (u8 *)">FIRST ";
    add(s, (u8 *)". In it: hold Esc for Lantern"); rooms_word(word, (u8 *)"", does, name, s);
}
// rooms_first: another room waits, and only one can. The question, as a menu with two words.
void rooms_first(u8 *name)
{
    u8 *w = rooms_waits(); if (!w || same(w, name)) return;
    u8 *who = w; if (!who[0]) who = (u8 *)"a room without a name"; u8 *does = rooms_goes(); u8 d[60]; u8 s[180];
    add(menu_text, (u8 *)"\nmenu FIRST "); txt(name);
    if (w[0]) {
        d[0] = 0; add(d, does); add(d, (u8 *)"save "); s[0] = 0; add(s, who);
        add(s, (u8 *)" waits, and only one room can. Its last moment stays, then you go into ");
        add(s, name);
        rooms_word((u8 *)"SAVE IT", (u8 *)"", d, name, s);
    }
    d[0] = 0; add(d, does); add(d, (u8 *)"throw "); s[0] = 0; add(s, who);
    add(s, (u8 *)" is switched off without asking it, as if you pulled its plug. Then you go into ");
    add(s, name);
    rooms_word((u8 *)"THROW IT AWAY", (u8 *)"", d, name, s);
}
// rooms_rights: a word for each right on this page, with how it is now.
void rooms_rights(u8 *name, u64 page_)
{
    for (u64 k = 0; right_at(page_, k) < RIGHTS_ALL; k++) {
        u64 i = right_at(page_, k); u8 d[12]; copy(d, (u8 *)"@may 0 ", 8); d[5] = (u8)('0' + i);
        u8 m[24]; m[0] = ' '; m[1] = 0;
        if (i == RIGHT_MEMORY) {
            add_number(m, right_memory(), 0); add(m, (u8 *)" MB");
            rooms_word(right_word(i), m, d, name,
                (u8 *)"Enter: 64, 128, 256, 512, 1024. A save with more than this can't be loaded");
            continue;
        }
        if (i == RIGHT_SIZE) {
            add_number(m, next_is(MA_GB), 0); add(m, (u8 *)" GB");
            rooms_word(right_word(i), m, d, name,
                (u8 *)"its own disk, made when it starts for the first time. It takes room only as it's written. Enter: another size");
            continue;
        }
        u64 is = right_is(i); u8 *on_ = (u8 *)" OFF"; if (is) on_ = (u8 *)" ON";
        if (i == RIGHT_SECOND && is == 2) on_ = (u8 *)" FULL";
        rooms_word(right_word(i), on_, d, name, right_says(i, is));
    }
}
// rooms_may: the pages PERMISSIONS and MORE of a room. PERMISSIONS begins with START, so a new room is one key away from running.
void rooms_may(u8 *name, u64 last, u8 *when)
{
    add(menu_text, (u8 *)"\nmenu MAY "); txt(name); rooms_enter(name, last, when); rooms_rights(name, 0);
    rooms_word((u8 *)"MORE", (u8 *)"", (u8 *)">MORE ", name,
        (u8 *)"its picture, sound, its clock, and what old and new systems need");
    add(menu_text, (u8 *)"\nmenu MORE "); txt(name); rooms_rights(name, 1);
}
// rooms_one: the menu of one room. A locked room (one with "virus room yes", from before) only has the way out.
void rooms_one(u8 *name)
{
    u8 *none = (u8 *)""; add(menu_text, (u8 *)"\nmenu ROOM "); txt(name); u64 can = may_read(name); u8 when[32];
    u64 last = rooms_last(name, when); u8 *w = rooms_waits(); u64 here = w && same(w, name);
    u64 locked = can && next_is(MA_VIRUS);
    if (!can) rooms_word((u8 *)"LOOK AT IT", none, (u8 *)"!edit ", may_file(name),
        (u8 *)"its settings can't be read (more than 8 KB?), so it may not start");
    else if (locked) rooms_word((u8 *)"LOCKED", none, (u8 *)"mantle virus", none,
        (u8 *)"its settings say \"virus room yes\": everything is off, and it doesn't start. Enter: why?");
    else {
        rooms_enter(name, last, when);
        if (here && !get64(rooms_note() + NOTE_KEPT_)) rooms_word((u8 *)"SAVE", none, (u8 *)"mantle room keep", none,
            (u8 *)"its last moment isn't on the disk yet: you pressed a key while it was saved, or there was no room");
        if (here || last) rooms_word((u8 *)"THROW AWAY", none, (u8 *)"mantle room throw ", name,
            (u8 *)"its last moment goes, as if you pulled its plug. The next time it starts from its disk");
        rooms_word((u8 *)"PERMISSIONS", none, (u8 *)">MAY ", name, (u8 *)"what it may do, and how much memory it gets");
    }
    if (can && !locked) rooms_word((u8 *)"RENAME", none, (u8 *)"?mantle room name ", name,
        (u8 *)"type the new name behind it. Its saves come along. The file of its disk keeps its name");
    rooms_word((u8 *)"DELETE", none, (u8 *)"@drop ", name,
        (u8 *)"the room is gone: what it may do, and its last moment. The file of its disk, and what you saved with F5, stay");
    if (can && !locked) { rooms_may(name, last, when); rooms_first(name); }
}
// It's made anew each time, so it never goes into your lantern.txt: rooms_cut takes it off again before that file is written
// (lantern/sets/file.c).
u64 rooms_at;                                              // where it begins in the menu's text. 0 = it isn't there
// where the menus of the single rooms begin. The search bar doesn't look there: INTERNET ON eight times would only be in the way
u64 rooms_inner;
// rooms_cut: take the menus of the rooms away again, so they can be made anew.
void rooms_cut() { if (rooms_at) menu_text[rooms_at] = 0; rooms_at = 0; rooms_inner = 0; }
// saves_in: is there a file in this folder whose name ends so? (A save made with F5 is NAME.room, a list of what a room did on
// the internet is DATE.txt.)
u64 saves_in(u8 *folder_, u8 *end)
{
    u64 folder = open(folder_, 1, 0, 0); u64 yes_ = 0; u64 k = length(end); if (!folder) return 0;
    while (!yes_ && next_in(folder)) { u64 n = length(found); yes_ = n > k && rooms_same(found + n - k, end); }
    close(folder); return yes_;
}
// rooms_go_on: the word GO ON: the room that waits; or, after the PC was off, the one with the newest last moment.
void rooms_go_on(u64 mine)
{
    u8 s[180]; s[0] = 0; u8 *w = rooms_waits();
    if (w) {
        if (w[0]) add(s, w); else add(s, (u8 *)"the room that waits");
        add(s, (u8 *)" goes on where it was. (Hold Esc to come back here; a short Esc is the room's own)");
        rooms_word((u8 *)"GO ON", (u8 *)"", (u8 *)"mantle room go", (u8 *)"", s); return;
    }
    u8 best[32]; u64 which = ROOMS_MOST; best[0] = 0;
    for (u64 i = 0; i < mine; i++) {
        u8 when[32]; if (!rooms_last(may_row(i), when)) continue;
        u64 k = 0; while (when[k] && when[k] == best[k]) k++;
        if (which == ROOMS_MOST || when[k] > best[k]) { which = i; copy(best, when, 32); }
    }
    if (which == ROOMS_MOST) return;
    add(s, may_row(which)); add(s, (u8 *)", exactly as it was: "); add(s, best);
    rooms_word((u8 *)"GO ON", (u8 *)"", (u8 *)"mantle room go ", may_row(which), s);
}
// rooms_shared: SHARED ROOM: the files in mantle\shared, on both parts. Enter: the room that waits finds this one on its CD.
void rooms_shared()
{
    txt((u8 *)"\nmenu SHARED ROOM"); u8 *w = rooms_waits(); u8 s[180]; s[0] = 0;
    if (!w) add(s, (u8 *)"no room waits. First go into one, and hold Esc there");
    else {
        u8 *n = w; if (!n[0]) n = (u8 *)"the room that waits"; add(s, n); u8 *box = w + MA_SHARED - MA_NAME;
        if (box[0]) add(s, (u8 *)" finds it on its CD, at once");
        else add(s, (u8 *)" may not share. SAVES, its name, PERMISSIONS, SHARING. It counts from its next start on");
    }
    u64 n = 0;
    for (u64 k = 0; k < 2; k++) {
        u8 *p = (u8 *)"2:\\mantle\\shared"; if (k) p = p + 2; u64 folder = open(p, 1, 0, 0); if (!folder) continue;
        while (n < ROOMS_MOST && next_in(folder)) {
            u64 l = length(found); u64 fine = l < 120 && !(l > 4 && rooms_same(found + l - 4, (u8 *)".img"))
                && !(get64((u64)info + 72) & 16); for (u64 i = 0; i < l; i++) if (found[i] == '|' || found[i] < ' ') fine = 0;
            if (fine) { rooms_word(found, (u8 *)"", (u8 *)"mantle room give ", found, s); n++; }
        }
        close(folder);
    }
    rooms_word((u8 *)"FILES", (u8 *)"", (u8 *)"!files", (u8 *)"",
        (u8 *)"copy a file into the folder shared, in mantle: then it's a word here. Or type: mantle room give, and its name");
}
// rooms_menu: build all of it from the files of the rooms, and the disks there are.
void rooms_menu()
{
    rooms_cut();  // (called twice in a row, it would find its own menu, take it for yours, and never change it again)
    u64 mine = may_list(); if (mine > ROOMS_MOST) mine = ROOMS_MOST;
    // (about 5100 letters for each room. If your own menu is that long, fewer rooms fit)
    u64 used_ = length(menu_text); if (menu_find((u8 *)"ROOMS") != 99 || used_ + 7000 > MENU_ROOM) return;
    while (mine && used_ + 7000 + mine * 5100 > MENU_ROOM) mine--;
    rooms_at = used_; txt((u8 *)"\nmenu ROOMS"); rooms_go_on(mine);
    u64 f5 = saves_in((u8 *)"2:\\mantle\\saves", (u8 *)".room") || saves_in((u8 *)"mantle\\saves", (u8 *)".room");
    u64 out_ = saves_in((u8 *)"mantle\\net", (u8 *)".txt"); u64 any = mine || f5 || out_;
    if (any) txt((u8 *)"word SAVES | >SAVES | your rooms: go on in one, throw it away, decide what it may do");
    txt((u8 *)"word SHARED ROOM | >SHARED ROOM | a file of yours for the room that waits");
    txt((u8 *)"word NEW ROOM | >NEW ROOM | choose a system, decide what it may do, and start it");
    if (any) {
        txt((u8 *)"\nmenu SAVES"); u8 *w = rooms_waits();
        for (u64 i = 0; i < mine; i++) {
            u8 when[32]; u8 s[100]; s[0] = 0;
            if (w && same(w, may_row(i))) add(s, (u8 *)"it waits, exactly where it was");
            else if (rooms_last(may_row(i), when)) { add(s, (u8 *)"its last moment: "); add(s, when); }
            else add(s, (u8 *)"switched off: it starts from its disk");
            rooms_word(may_row(i), (u8 *)"", (u8 *)">ROOM ", may_row(i), s);
        }
        if (f5) txt((u8 *)"word SAVED WITH F5 | %saves | go on from one, rename it, copy it, delete it");
        if (out_) txt((u8 *)"word ON THE INTERNET | mantle net show | where the last room went that was out there, and how much it sent");
    }
    rooms_inner = length(menu_text); rooms_shared();
    txt((u8 *)"\nmenu NEW ROOM"); u64 net = exists(may_file((u8 *)"browser"));
    if (net) txt((u8 *)"word BROWSER | >ROOM browser | the internet with pictures: it's one of your rooms already");
    else txt((u8 *)"word BROWSER | @new browser.img | the internet with pictures and a mouse. The first time its disk is fetched, 47 MB");
    txt((u8 *)"word LINUX | @new linux | a small Linux, where you type");
    txt((u8 *)"word GOLEM | @new golem | Golem itself: try everything there, the real one stays as it is");
    txt((u8 *)"word EMPTY DISK | ?mantle disk new | a new disk, without a CD. Type its name, and how many GB it may get: mine 20");
    u64 n = rooms_disks((u8 *)"2:\\mantle\\disks", 0); rooms_disks((u8 *)"mantle\\disks", n);
    for (u64 i = 0; i < mine; i++) rooms_one(may_row(i));
}

// rooms_do: one of the words with @may, @drop or @new. The answer is the menu to open then (99 = none; "trouble" says why), and
// rooms_on the word in it.
u64 rooms_on;
// may_menu: the number of the page PERMISSIONS that belongs to this room. 99 = there's none. (MORE is the one behind it.)
u64 may_menu(u8 *name) { u8 t[64]; t[0] = 0; add(t, (u8 *)"MAY "); add(t, name); return menu_find(t); }
// rooms_sorry: say why it can't be done. 99 = stay in the menu where you are.
u64 rooms_sorry(u8 *why) { trouble[0] = 0; add(trouble, why); return 99; }
// rooms_new: make a room for a system: its settings, with a free name, and careful: everything is off that isn't needed. "disk":
// linux, golem, a disk (.img), or a CD (.iso): then the room gets an empty disk of its own beside it.
u64 rooms_new(u8 *disk)
{
    if (!may_good_name(disk)) return rooms_sorry((u8 *)"This disk's name has letters that settings can't say.");
    if (may_list() >= ROOMS_MOST) return rooms_sorry((u8 *)"There are eight rooms already, more don't fit here. Delete one first.");
    // the room is called like its disk, without the .img
    u8 name[60]; u64 n = 0; u64 dot = 0; u64 l = length(disk); u64 cd = l > 4 && rooms_same(disk + l - 4, (u8 *)".iso");
    while (disk[n] && n < 20) {
        name[n] = disk[n];
        if (name[n] == ' ') name[n] = '-';
        if (name[n] == '.') dot = n;
        n++;
    }
    if (dot) n = dot;
    name[n] = 0; u64 k = 2; u8 when[32];
    while ((exists(may_file(name)) || rooms_last(name, when)) && k < 99) {
        name[n] = 0; add(name, (u8 *)"-"); add_number(name, k, 0); k++;
    }
    u64 img = !cd && l > 4 && rooms_same(disk + l - 4, (u8 *)".img"); u64 net = rooms_same(disk, (u8 *)"browser.img");
    u8 line[70]; line[0] = 0; if (cd) { add(line, name); add(line, (u8 *)".img "); } add(line, disk);
    may_default(); may_new_wall(); u64 m = (u64)may_next;
    if (!may_good(line, MA_DISKS)) return rooms_sorry((u8 *)"This CD's name is too long. Give it a shorter one.");
    copy(may_next + MA_DISK, line, length(line) + 1);
    // (a system on a disk of its own must be able to keep what it writes there, or it's gone when it's switched off)
    // (and a picture card for big pictures: it only takes 12 MB more)
    put64(m + MA_BIG, 1);
    if (cd) { put64(m + MA_STAYS, 1); put64(m + MA_GB, 8); put64(m + MA_MEMORY, 512); }
    else if (net) { put64(m + MA_INTERNET, 1); put64(m + MA_MEMORY, 512); }
    else if (img) { put64(m + MA_STAYS, 1); put64(m + MA_MEMORY, 256); }
    else if (same(disk, (u8 *)"golem")) put64(m + MA_MEMORY, 128);
    if (!may_good_name(name) || exists(may_file(name))
        || !may_write(name)) return rooms_sorry((u8 *)"The settings couldn't be written: is the disk full?");
    rooms_menu(); rooms_on = 0; return may_menu(name);
}
// rooms_drop: delete this room: its settings, and its last moment (first the list: without it the pages mean nothing).
u64 rooms_drop(u8 *name)
{
    u8 *w = rooms_waits(); if (w && same(w, name)) return rooms_sorry((u8 *)"It waits. THROW AWAY first, then DELETE.");
    if (!may_good_name(name) || !delete(may_file(name))) return rooms_sorry((u8 *)"The settings couldn't be deleted.");
    for (u64 k = 0; k < 8; k++) {
        u8 p[100]; p[0] = 0; if (k & 1) add(p, (u8 *)"2:\\"); add(p, (u8 *)"mantle\\saves\\"); add(p, name);
        if (k < 2) add(p, (u8 *)".last"); else if (k < 4) add(p, (u8 *)".last.new");
        else if (k < 6) add(p, (u8 *)".pages1"); else add(p, (u8 *)".pages2");
        delete(p);
    }
    rooms_menu(); rooms_on = 0; u64 to = menu_find((u8 *)"SAVES"); if (to == 99) to = menu_find((u8 *)"ROOMS"); return to;
}
// rooms_do: do what a word of these menus stands for: a new room, take one away, or change one of its settings.
u64 rooms_do(u8 *does)
{
    if (starts(does, (u8 *)"@new ")) return rooms_new(does + 5);
    if (starts(does, (u8 *)"@drop ")) return rooms_drop(does + 6);
    u64 i = does[5] - '0'; u8 *name = does + 7;
    if (!may_read(name) || next_is(MA_VIRUS)
        || i >= RIGHTS_ALL) return rooms_sorry((u8 *)"This room's settings can't be changed here.");
    u8 how[24]; how[0] = 0; u64 page_ = 0; rooms_on = 0;
    while (right_at(0, rooms_on) != i && right_at(0, rooms_on) < RIGHTS_ALL) rooms_on++;
    if (right_at(0, rooms_on) == RIGHTS_ALL) {
        page_ = 1; rooms_on = 0;
        while (right_at(1, rooms_on) != i && right_at(1, rooms_on) < RIGHTS_ALL) rooms_on++;
    }
    else rooms_on++;                                       // (behind START)
    if (i == RIGHT_MEMORY) add_number(how, memory_next(right_memory()), 0);
    else if (i == RIGHT_SIZE) add_number(how, size_next(next_is(MA_GB)), 0);
    else if (i == RIGHT_SECOND && next_is(MA_SECOND) == 1) add(how, (u8 *)"full");      // (off, on, full)
    else if (right_is(i)) add(how, (u8 *)"no"); else add(how, (u8 *)"yes");
    if (!may_set(name, right_name(i),
        how)) return rooms_sorry((u8 *)"It couldn't be written: is the disk full, or was the file made by an odd editor?");
    rooms_menu(); return may_menu(name) + page_;
}
