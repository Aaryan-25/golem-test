// mantle/walls/rights.c: the settings file of a room: reading it, writing a new one, and changing one line of it
//
// mantle\rooms\NAME.txt says what a room may do; mantle/walls/may.c explains every line. Two programs need to understand that
// file:
// Mantle, which obeys it, and Lantern, which shows it as words in the menu ROOMS and changes it. Both take this same script, so
// what Lantern shows is always what Mantle does.

enum { MA_KNOWN = 0, MA_MEMORY = 8, MA_INTERNET = 16, MA_SOUND = 24, MA_THROW = 32, MA_VIRUS = 40, MA_UEFI = 56, MA_NAME = 64, MA_DISK = 128,
    MA_SHARED = 192, MA_NO_WRITE = 256, MA_NO_DRAW = 264, MA_NO_DATE = 272, MA_MINUTES = 280, MA_NEW_CARD = 288, MA_STAYS = 296,
    MA_OLD_CHIPS = 304, MA_NO_POWER = 312, MA_SHAPE = 320, MA_GB = 328, MA_BIG = 336, MA_SECOND = 344, MA_REAL = 352,
        MA_PICTURED = 360, MA_SIZE = 368, MA_ROOM = 376,
        MA_LONGEST = 40,
    MA_DISKS = 58 };
u8 may_next[376];                                          // for the room that is made next. All zeros = nothing is allowed
// next_is: one of the rights of the room that is made next.
u64 next_is(u64 what) { return get64((u64)may_next + what); }

// name_is_part: is this file in mantle\disks only a piece of a disk (win.img.2, win.img.size)? Then it isn't shown, and can't be
// started. (mantle/drives/big.c)
u64 name_is_part(u8 *n)
{
    u64 l = length(n); u64 dot = l; while (dot && n[dot - 1] != '.') dot--;
    if (dot < 6 || dot >= l) return 0;
    u8 *a = n + dot - 5;
    if (a[0] != '.' || !((lower(a[1]) == 'i' && lower(a[2]) == 'm' && lower(a[3]) == 'g')
        || (lower(a[1]) == 'i' && lower(a[2]) == 's' && lower(a[3]) == 'o'))) return 0;
    u64 i = dot; while (is_number(n[i])) i++;
    return i == l || same(n + dot, (u8 *)"size");
}

// may_default: nothing is allowed.
void may_default() { fill(may_next, 0, MA_ROOM); }
// may_new_wall: THE SECOND WALL STANDS AROUND EVERY NEW ROOM, and the whole of it ("full"), since 2 January 2027. Whoever makes a
// room says this right after may_default: Lantern's NEW ROOM, "mantle may new", and a room without settings of its own. (Golem
// makes the browser's: carapace/github/get.c.) An older room keeps what its file says, also if that says nothing about it: so
// this must never stand in may_default, or in may_line.
void may_new_wall() { put64((u64)may_next + MA_SECOND, 2); }
// may_good_name: names become names of files. So only letters, digits, space, - _ and dots, but no dot at the start and no two in
// a row: nothing that could lead into another folder.   may_good: the same, with at most so many letters: the line "disk" may
// name a disk and a CD, and those are two names.
u64 may_good(u8 *n, u64 most)
{
    u64 i = 0; if (n[0] == '.' || n[0] == ' ') return 0;
    while (n[i]) {
        u64 c = lower(n[i]);
        if (!((c >= 'a' && c <= 'z') || is_number(c) || c == ' ' || c == '-' || c == '_' || c == '.')) return 0;
        if (c == '.' && n[i + 1] == '.') return 0;
        i++; if (i > most) return 0;
    }
    return i > 0 && n[i - 1] != ' ' && n[i - 1] != '.';
}
u64 may_good_name(u8 *n) { return may_good(n, MA_LONGEST); }
// may_box: SHARING is one yes or no: there's one shared folder for all rooms that may, and this is its name. ("shared NAME" in
// the file still means a folder of its own.)
u8 *may_box() { return (u8 *)"shared"; }
u8 may_file_[100];
// may_file: the script with this room's settings.
u8 *may_file(u8 *name)
{
    may_file_[0] = 0; add(may_file_, (u8 *)"mantle\\rooms\\"); add(may_file_, name);
    add(may_file_, (u8 *)".txt");
    return may_file_;
}

// yes_no: 1 = yes, 2 = no, or something that isn't clear. was: what an earlier line said. Once no is always no.
u64 yes_no(u8 *t, u64 was) { if (same(t, (u8 *)"yes") && was != 2) return 1; return 2; }
// may_line: one line of the file, already without spaces around it.
void may_line(u8 *t)
{
    u64 m = (u64)may_next;
    if (starts(t, (u8 *)"disk ") && !starts(t, (u8 *)"disk read only") && !starts(t, (u8 *)"disk stays ")) {
        if (may_good(t + 5, MA_DISKS)) copy(may_next + MA_DISK, t + 5, length(t + 5) + 1);
    }
    if (starts(t, (u8 *)"memory ")) {
        u8 *d = t + 7; u64 n = 0;
        while (is_number(*d) && n < 10000) {
            n = n * 10 + *d - '0'; d++;
        }
        if (!*d && n >= 4 && n <= 2048) put64(m + MA_MEMORY, n);
    }
    // (its own disk isn't there yet: this many GB, when it starts for the first time)
    if (starts(t, (u8 *)"new disk ")) {
        u8 *d = t + 9; u64 n = 0;
        while (is_number(*d) && n < 100) { n = n * 10 + *d - '0'; d++; }
        if (!*d && n && n <= 64) put64(m + MA_GB, n);
    }
    if (starts(t, (u8 *)"internet ")) put64(m + MA_INTERNET, yes_no(t + 9, get64(m + MA_INTERNET)));
    if (starts(t, (u8 *)"sound ")) put64(m + MA_SOUND, yes_no(t + 6, get64(m + MA_SOUND)));
    if (starts(t, (u8 *)"real sound ")) put64(m + MA_REAL, yes_no(t + 11, get64(m + MA_REAL)));
    if (starts(t, (u8 *)"disk stays ")) put64(m + MA_STAYS, yes_no(t + 11, get64(m + MA_STAYS)));
    // (not clear: then one minute. Said twice: the shorter one)
    if (starts(t, (u8 *)"minutes ")) {
        u8 *d = t + 8; u64 n = 0;
        while (is_number(*d) && n < 100000) {
            n = n * 10 + *d - '0'; d++;
        }
        if (*d || !n || n > 100000) n = 1;
        if (!get64(m + MA_MINUTES) || n < get64(m + MA_MINUTES)) put64(m + MA_MINUTES, n);
    }
    // (the others are promises, not rights: here it's safer to take anything but a clear "no" as yes. Said twice, once yes and
    // once no: it's promised)
    if (starts(t, (u8 *)"throw away afterwards")) put64(m + MA_THROW, get64(m + MA_THROW) || !same(t + 21, (u8 *)" no"));
    if (starts(t, (u8 *)"virus room")) put64(m + MA_VIRUS, get64(m + MA_VIRUS) || !same(t + 10, (u8 *)" no"));
    if (starts(t, (u8 *)"disk read only")) put64(m + MA_NO_WRITE, get64(m + MA_NO_WRITE) || !same(t + 14, (u8 *)" no"));
    if (starts(t, (u8 *)"letters only")) put64(m + MA_NO_DRAW, get64(m + MA_NO_DRAW) || !same(t + 12, (u8 *)" no"));
    if (starts(t, (u8 *)"hide the date")) put64(m + MA_NO_DATE, get64(m + MA_NO_DATE) || !same(t + 13, (u8 *)" no"));
    if (starts(t, (u8 *)"second wall")) {                  // (1 = yes, 2 = full. Said twice: the stronger one)
        u64 v = !same(t + 11, (u8 *)" no"); if (same(t + 11, (u8 *)" full")) v = 2;
        if (v > get64(m + MA_SECOND)) put64(m + MA_SECOND, v);
    }
    if (starts(t, (u8 *)"newer network card")) put64(m + MA_NEW_CARD, same(t + 18, (u8 *)" yes"));
    // (these two only say how the pretend PC is made. Nothing gets more or less safe by them, so only a clear yes counts)
    if (starts(t, (u8 *)"hide the newer interrupt chip")) put64(m + MA_OLD_CHIPS, same(t + 29, (u8 *)" yes"));
    if (starts(t, (u8 *)"hide the power saving")) put64(m + MA_NO_POWER, same(t + 21, (u8 *)" yes"));
    // (yours, not the room's: may you take pictures of it with F7?)
    if (starts(t, (u8 *)"picture key ")) put64(m + MA_PICTURED, yes_no(t + 12, get64(m + MA_PICTURED)));
    if (starts(t, (u8 *)"uefi")) put64(m + MA_UEFI, same(t + 4, (u8 *)" yes"));
    if (starts(t, (u8 *)"true shape")) put64(m + MA_SHAPE, same(t + 10, (u8 *)" yes"));
    if (starts(t, (u8 *)"big picture")) {                  // (said twice, once yes and once no: no)
        u64 no = get64(m + MA_BIG) == 2; put64(m + MA_BIG, same(t + 11, (u8 *)" yes") && !no);
        if (!get64(m + MA_BIG)) put64(m + MA_BIG, 2);
    }
    if (starts(t, (u8 *)"shared ")) {                      // two different folders = none; and "no" stays no
        u8 *s = may_next + MA_SHARED; u8 *n = t + 7; if (same(n, (u8 *)"yes")) n = may_box();
        if (same(n, (u8 *)"no") || !may_good_name(n) || (s[0] && !same(s, n))) { s[0] = 0; put64(m + 48, 1); }
        if (!get64(m + 48)) copy(s, n, length(n) + 1);
    }
}
// may_lines: all lines of such a file, n bytes long.
void may_lines(u8 *f, u64 n)
{
    u64 i = 0;
    while (i < n) {                                        // line by line; tabs count as spaces, and spaces around it don't count
        u8 t[100]; u64 k = 0; u64 long_ = 0;
        while (i < n && f[i] != '\n' && f[i] != 13) {
            u64 c = f[i];
            if (c == 9) c = ' ';
            if (c >= ' ' && (c != ' ' || k)) {
                if (k < 90) {
                    t[k] = (u8)c; k++;
                } else long_ = 1;
            }
            i++;
        }
        i++; while (k && t[k - 1] == ' ') k--; t[k] = 0;
        if (long_) t[40] = 0;                              // (a line this long is broken: what it is about, it turns off)
        may_line(t);
    }
}
// may_read: read the settings of this room, for the next room that is made. 0 = there's no such file (then nothing is allowed).
u64 may_read(u8 *name)
{
    may_default(); if (!may_good_name(name)) return 0;
    u8 *f = read_file(may_file(name)); u64 n = file_size; if (!f) return 0;
    if (n > 8192) { give(f); return 0; }
    put64((u64)may_next + MA_KNOWN, 1); copy(may_next + MA_NAME, name, length(name) + 1);
    may_lines(f, n); give(f);
    // (a room with a UEFI gets 128 MB at least: mantle/making/golem.c. So that is said here too, or its own saves would look too
    // big for it, and couldn't be loaded)
    u64 m = (u64)may_next; u64 new_ = get64(m + MA_UEFI) == 1 || same(may_next + MA_DISK, (u8 *)"golem");
    if (new_ && get64(m + MA_MEMORY) < 128) put64(m + MA_MEMORY, 128);
    return 1;
}
// may_list: which rooms are there? The answer is how many, and may_row(0), may_row(1) ... are their names. For a menu page.
enum { ROWS_MOST = 40, ROW_SIZE = 48 };
u8 may_rows[1920];
// may_row: the name of room i on that list.
u8 *may_row(u64 i) { return may_rows + i * ROW_SIZE; }
// may_before: does name a come before b, by the alphabet? (The pendrive's own order changes each time a file is written.)
u64 may_before(u8 *a, u8 *b) { while (*a && lower(*a) == lower(*b)) { a++; b++; } return lower(*a) < lower(*b); }
// may_list: which rooms are there?
u64 may_list()
{
    u64 n = 0; u64 folder = open((u8 *)"mantle\\rooms", 1, 0, 0); if (!folder) return 0;
    while (n < ROWS_MOST && next_in(folder)) {
        u64 k = length(found); if (k < 5 || !same(found + k - 4, (u8 *)".txt")) continue;
        found[k - 4] = 0; if (!may_good_name(found)) continue;
        u64 at_ = n; while (at_ && may_before(found, may_row(at_ - 1))) { copy(may_row(at_), may_row(at_ - 1), ROW_SIZE); at_--; }
        copy(may_row(at_), found, length(found) + 1); n++;
    }
    close(folder); return n;
}

// THE NAME A ROOM HAD BEFORE. If a room gets another name (mantle/making/name.c), its settings remember the old one, in a line
// "was OLD". Its older saves still say OLD inside.
// may_was: does this file of settings say that the room was called so?
u64 may_was(u8 *path, u8 *name)
{
    u8 *f = read_file(path); u64 n = file_size; if (!f) return 0; u64 l = length(name); u64 yes_ = 0; u64 i = 0;
    while (i < n && n <= 8192 && !yes_) {
        u64 k = 0; if (i + 4 + l <= n && same_bytes(f + i, (u8 *)"was ", 4)) {
            while (k < l && lower(f[i + 4 + k]) == lower(name[k])) k++;
            yes_ = l && k == l && (i + 4 + l == n || f[i + 4 + l] < ' ');
        }
        while (i < n && f[i] != '\n') i++;
        i++;
    }
    give(f); return yes_;
}
// may_today: a save says it belongs to the room "was": what is that room called today? If there's a room of that name, it's that
// one. Else the one that remembers the name. Nobody does: the name stays as it is (and then nothing is allowed).
// This gives nobody more: a save could name any room itself, and it never gets more than both allow (may_both).
void may_today(u8 *was, u8 *to)
{
    u8 name[60]; copy(name, was, 59); name[59] = 0; copy(to, name, 60);
    if (!may_good_name(name) || exists(may_file(name))) return;
    u64 many = may_list();
    for (u64 i = 0; i < many; i++) if (may_was(may_file(may_row(i)), name)) { copy(to, may_row(i), ROW_SIZE); return; }
}

// may_write: write the settings for the next room into the file of this name. 1 = done.
// may_say: one line of a settings file: the right, and yes or no.
void may_say(u8 *t, u8 *what, u64 yes_) { add(t, what); if (yes_) add(t, (u8 *)" yes\r\n"); else add(t, (u8 *)" no\r\n"); }
// may_text: the settings as text.
void may_text(u8 *t, u64 m)
{
    u8 *d = (u8 *)m + MA_DISK; if (d[0]) { add(t, (u8 *)"disk "); add(t, d); add(t, (u8 *)"\r\n"); }
    u64 mb = get64(m + MA_MEMORY); if (!mb) mb = 64;
    add(t, (u8 *)"memory "); add_number(t, mb, 0); add(t, (u8 *)"\r\n");
    may_say(t, (u8 *)"internet", get64(m + MA_INTERNET) == 1);
    d = (u8 *)m + MA_SHARED; add(t, (u8 *)"shared ");
    if (same(d, may_box())) add(t, (u8 *)"yes"); else if (d[0]) add(t, d); else add(t, (u8 *)"no"); add(t, (u8 *)"\r\n");
    may_say(t, (u8 *)"sound", get64(m + MA_SOUND) == 1);
    may_say(t, (u8 *)"real sound", get64(m + MA_REAL) == 1);
    may_say(t, (u8 *)"throw away afterwards", get64(m + MA_THROW) == 1);
    if (get64(m + MA_VIRUS) == 1) may_say(t, (u8 *)"virus room", 1);
    may_say(t, (u8 *)"disk read only", get64(m + MA_NO_WRITE) == 1);
    may_say(t, (u8 *)"disk stays", get64(m + MA_STAYS) == 1);
    may_say(t, (u8 *)"letters only", get64(m + MA_NO_DRAW) == 1);
    may_say(t, (u8 *)"hide the date", get64(m + MA_NO_DATE) == 1);
    may_say(t, (u8 *)"hide the newer interrupt chip", get64(m + MA_OLD_CHIPS) == 1);
    may_say(t, (u8 *)"hide the power saving", get64(m + MA_NO_POWER) == 1);
    may_say(t, (u8 *)"true shape", get64(m + MA_SHAPE) == 1);
    if (get64(m + MA_SECOND) > 1) add(t, (u8 *)"second wall full\r\n");
    else may_say(t, (u8 *)"second wall", get64(m + MA_SECOND) == 1);
    may_say(t, (u8 *)"big picture", get64(m + MA_BIG) == 1);
    may_say(t, (u8 *)"picture key", get64(m + MA_PICTURED) == 1);
    if (get64(m + MA_UEFI) == 1) add(t, (u8 *)"uefi yes\r\n");
    if (get64(m + MA_GB)) { add(t, (u8 *)"new disk "); add_number(t, get64(m + MA_GB), 0); add(t, (u8 *)"\r\n"); }
    if (get64(m + MA_NEW_CARD) == 1) add(t, (u8 *)"newer network card yes\r\n");
    if (get64(m + MA_MINUTES)) { add(t, (u8 *)"minutes "); add_number(t, get64(m + MA_MINUTES), 0); add(t, (u8 *)"\r\n"); }
}
// may_write: write such a script, with an explanation in it.
u64 may_write(u8 *name)
{
    if (!may_good_name(name)) return 0;
    u8 t[1200]; t[0] = 0;
    add(t, (u8 *)"# What this room may do. Everything that isn't clearly a yes, is a no. (mantle\\may.c explains each line.)\r\n");
    may_text(t, (u64)may_next); make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\rooms");
    return write_file(may_file(name), t, length(t));
}

// may_set: change one line of this room's file: "what" (as it stands in the file: internet, disk read only ...) becomes "how". 1
// = done.
// Everything else stays as it is, letter by letter: other lines, notes, and lines that nobody understands. If the same thing was
// said more than once, one line is left, or the old one would still count. A note behind the thing itself gets a line of its own,
// because "internet yes # my note" isn't a clear yes.
// may_line_is: is this line about this right?
u64 may_line_is(u8 *t, u8 *what)
{
    if (!starts(t, what)) return 0;
    // (as in may_line)
    if (same(what, (u8 *)"internet") || same(what, (u8 *)"sound") || same(what, (u8 *)"memory")
        || same(what, (u8 *)"real sound") || same(what, (u8 *)"disk stays")) return t[length(what)] == ' ';
    return 1;
}
// may_set: change one line of it. Everything else stays as you wrote it.
u64 may_set(u8 *name, u8 *what, u8 *how)
{
    if (!may_good_name(name)) return 0;
    u8 *f = read_file(may_file(name)); u64 n = file_size; if (!f) return 0;
    // (zeros in it: an editor wrote two bytes for each letter. Mixing that with ours would spoil it)
    u64 fine = n <= 8192; for (u64 i = 0; i < n && fine; i++) if (!f[i]) fine = 0;
    u8 *t = 0; if (fine) t = take(n * 2 + 300); if (!t) { give(f); return 0; }
    u64 i = 0; u64 k = 0; u64 done = 0;
    while (i < n) {
        u64 from = i; u64 note = 0; while (i < n && f[i] != '\n' && f[i] != 13) { if (f[i] == '#' && !note) note = i; i++; }
        u64 end = i; while (i < n && (f[i] == '\n' || f[i] == 13)) i++;      // (the empty lines behind it come along)
        u8 l[60]; u64 m = 0;
        for (u64 j = from; j < end && m < 50; j++) {
            u64 c = f[j];
            if (c == 9) c = ' ';
            if (c >= ' ' && (c != ' ' || m)) {
                l[m] = (u8)c; m++;
            }
        }
        while (m && l[m - 1] == ' ') m--;
        l[m] = 0;
        if (may_line_is(l, what)) {
            if (note) {
                copy(t + k, f + note, end - note); k = k + end - note;
                if (!done) {
                    copy(t + k, (u8 *)"\r\n", 2); k = k + 2;
                }
            }
            if (!done) {
                copy(t + k, what, length(what)); k = k + length(what); t[k] = ' '; k++;
                copy(t + k, how, length(how)); k = k + length(how);
            }
            else if (!note) continue;
            done = 1; from = end;
        }
        copy(t + k, f + from, i - from); k = k + i - from;
    }
    if (!done) {
        if (k && t[k - 1] != '\n') { copy(t + k, (u8 *)"\r\n", 2); k = k + 2; }
        t[k] = 0; add(t + k, what); add(t + k, (u8 *)" "); add(t + k, how); add(t + k, (u8 *)"\r\n"); k = k + length(t + k);
    }
    u64 went = k <= 8192 && write_file(may_file(name), t, k); give(t); give(f); return went;
}
