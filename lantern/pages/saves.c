// lantern/pages/saves.c: the page SAVED WITH F5: every save is a line. Enter on it: go on from there, rename it, copy it, delete it
//
// F5 in a room writes the room as it is now into one file: mantle\saves\NAME.room (mantle/keeping/saves.c). MANTLE OF LIES,
// SAVES, SAVED WITH F5 opens this page; its word in the menu does
// %saves
// Made like the pages WI-FI and BLUETOOTH: lines to go through, and what Enter would do stands at the bottom.
// Enter on a save opens it: right under it come four lines, what can be done with it. Enter or Esc closes it again.
// Who does what: going on and copying is Mantle's work, with the same words you can type (mantle save load, mantle save copy).
// Another name, and deleting, is only one question to the firmware, so Lantern does it itself and the page stays.
//
// WHAT STANDS IN A SAVE IS A STRANGER'S WORD. The file may come from somewhere else, and a name with a line end in it could look
// like a line, or an answer, of ours. So each letter is looked at before it's shown (saved_plain), and nothing of it ever goes
// into the text of the menu.

enum { PANEL_SAVES = 7, SAVED_MOST = 100, SAVED_EACH = 560, SAVED_LONGEST = 45 };
// for each save: 0 the name of its file without .room, as it is; then the date, what ran in it, its size in bytes, 1 = Mantle
// can go on from it, and 1 = it lies on the second part
enum { SAVED_DATE = 256, SAVED_KIND = 280, SAVED_SIZE = 536, SAVED_FINE = 544, SAVED_TWO = 552 };
// The same places as in Mantle (mantle/drives/disk.c, mantle/keeping/note.c): the room's note is the first page of a save.
enum { NOTE_KIND_ = 32, NOTE_DRIVES_ = 1536, DRIVE_STEP_ = 160, DRIVE_NAME_ = 32, NOTE_DATE_ = 2016, NOTE_PAGE_ = 4096,
    SAVE_LINE_ = 4104 };
u8 *saved_all; u64 saved_many;                             // the list, the newest first, and how many there are
u64 saved_more;                                            // 1 = there are more than fit into the list
u64 saved_open_;                                           // which one is open, counted from 1. 0 = none
u64 saved_asks;                                            // 1 = "go on from it?" was asked, 2 = "delete it?"
u64 saved_types; u8 saved_name[60];                        // 1 = you're typing another name, 2 = the name of a copy; and it
u8 saved_says[260];                                        // the line at the bottom, for the one you're on
// what can be done with a save
enum { SAVED_GO = 0, SAVED_RENAME = 1, SAVED_COPY = 2, SAVED_DELETE = 3 };

u64 golem_does(u8 *what, u64 short_); void open_menu(u64 m, u64 at_);      // further down: lantern/start/
// saved_at: save number i of the list.
u8 *saved_at(u64 i) { return saved_all + i * SAVED_EACH; }
// saved_plain: a stranger's words, made harmless: a space becomes -, and everything that isn't an ordinary letter or sign a ?.
void saved_plain(u8 *to, u8 *from, u64 most)
{
    u64 i = 0; while (i < most && from[i]) {
        to[i] = from[i]; if (to[i] == ' ') to[i] = '-';
        if (to[i] < 33 || to[i] > 126 || to[i] == '|') to[i] = '?';
        i++;
    }
    to[i] = 0;
}
// saved_letter: may this letter stand in a save's name? As in Mantle (name_fine): letters, digits, - _ and points.
u64 saved_letter(u64 c) { c = lower(c); return (c >= 'a' && c <= 'z') || is_number(c) || c == '-' || c == '_' || c == '.'; }
// saved_good: can Mantle be told this name? (Without .room.)
u64 saved_good(u8 *n)
{
    u64 l = length(n); if (!l || l > SAVED_LONGEST || n[0] == '.') return 0;
    for (u64 i = 0; i < l; i++) if (!saved_letter(n[i])) return 0;
    return 1;
}
// saved_path: where the save of this name lies. two: on the second part.
u8 saved_path_[340];
u8 *saved_path(u8 *name, u64 two)
{
    saved_path_[0] = 0; if (two) add(saved_path_, (u8 *)"2:\\");
    add(saved_path_, (u8 *)"mantle\\saves\\"); add(saved_path_, name); add(saved_path_, (u8 *)".room"); return saved_path_;
}
// saved_there: is there a save of that name already, on any part?
u64 saved_there(u8 *name) { return exists(saved_path(name, 0)) || exists(saved_path(name, 1)); }
// saved_reads: look into a save: when was it made, and what ran in it? Only its first page is read. Whether the rest is whole,
// Mantle sees when it goes on from there; but one that was cut off shows by its length.
void saved_reads(u8 *s, u8 *n)
{
    u8 *what = s + SAVED_KIND; u64 f = open(saved_path(s, get64((u64)s + SAVED_TWO)), 1, 0, 0);
    u8 size[8]; put64((u64)size, NOTE_PAGE_); fill(n, 0, NOTE_PAGE_);
    u64 read = f && !ask(f, 32, f, (u64)size, (u64)n, 0, 0, 0) && get64((u64)size) == NOTE_PAGE_; if (f) close(f);
    u64 all = get64((u64)s + SAVED_SIZE); what[0] = 0; s[SAVED_DATE] = 0;
    if (!read || !same_bytes(n, (u8 *)"GOLEMROOM-2", 12) || all < NOTE_PAGE_ + 8 || (all - NOTE_PAGE_ - 8) % SAVE_LINE_) {
        if (read && same_bytes(n, (u8 *)"GOLEMROOM-", 10) && n[10] != '2') add(what, (u8 *)"from an older Mantle");
        else add(what, (u8 *)"damaged");
        return;
    }
    // the date, 2026-12-26_1705-33, as a person writes it: 2026-12-26 17:05. Anything else in that place is no date.
    u8 *d = n + NOTE_DATE_; u8 *t = s + SAVED_DATE; u64 k = 0;
    while (k < 15 && (is_number(d[k]) || (k == 4 && d[k] == '-') || (k == 7 && d[k] == '-') || (k == 10 && d[k] == '_'))) k++;
    if (k == 15) { copy(t, d, 13); t[10] = ' '; t[13] = ':'; t[14] = d[13]; t[15] = d[14]; t[16] = 0; }
    u64 kind = get64((u64)n + NOTE_KIND_); if (!kind) add(what, (u8 *)"the little typing program");
    if (kind == 1) add(what, (u8 *)"the small Linux");
    if (kind == 2) for (u64 i = 0; i < 3; i++) {
        u8 one[64]; saved_plain(one, n + NOTE_DRIVES_ + i * DRIVE_STEP_ + DRIVE_NAME_, 59); if (!one[0]) continue;
        if (what[0]) add(what, (u8 *)" + ");
        if (i == 0) add(what, (u8 *)"disk "); else if (i == 1) add(what, (u8 *)"shared "); else add(what, (u8 *)"CD ");
        add(what, one);
    }
    put64((u64)s + SAVED_FINE, 1);
}
// saved_list: make the list: both parts of the disk, the newest save first. 0 = there isn't enough memory.
u64 saved_list()
{
    if (!saved_all) saved_all = take(SAVED_MOST * SAVED_EACH);
    u8 *n = take(NOTE_PAGE_); saved_many = 0; saved_more = 0; saved_open_ = 0; saved_asks = 0; saved_types = 0;
    if (!saved_all || !n) { give(n); return 0; }
    // first only the names: looking into a file would lose the place in the folder
    for (u64 part_ = 0; part_ < 2; part_++) {
        u64 two = 1 - part_;  // (the second part first)
        u8 *p = (u8 *)"2:\\mantle\\saves"; if (!two) p = p + 3;
        u64 folder = open(p, 1, 0, 0); if (!folder) continue;
        while (next_in(folder)) {
            u64 l = length(found); if (l < 6 || !rooms_same(found + l - 5, (u8 *)".room")) continue;
            if (saved_many == SAVED_MOST) { saved_more = 1; break; }
            u8 *s = saved_at(saved_many); fill(s, 0, SAVED_EACH); copy(s, found, l - 5);
            put64((u64)s + SAVED_TWO, two); put64((u64)s + SAVED_SIZE, get64((u64)info + 8)); saved_many++;
        }
        close(folder);
    }
    // (the same name on both parts: the second part's counts, as in Mantle)
    u64 k = 0; for (u64 i = 0; i < saved_many; i++) {
        u8 *s = saved_at(i); u64 two = get64((u64)s + SAVED_TWO); if (!two && exists(saved_path(s, 1))) continue;
        u8 one[SAVED_EACH]; copy(one, s, SAVED_EACH); saved_reads(one, n);
        // (put it where its date belongs. One without a date comes last)
        u64 to = k; while (to) {
            u8 *before = saved_at(to - 1) + SAVED_DATE; u64 j = 0; while (before[j] && before[j] == one[SAVED_DATE + j]) j++;
            if (before[j] >= one[SAVED_DATE + j]) break;
            copy(saved_at(to), saved_at(to - 1), SAVED_EACH); to--;
        }
        copy(saved_at(to), one, SAVED_EACH); k++;
    }
    saved_many = k; give(n); return 1;
}

// saved_can: what can be done with save s, as its k-th line: SAVED_GO and so on. 9 = there are no more. A damaged one, or one
// whose name Mantle can't be told, can only get another name, or go.
u64 saved_can(u8 *s, u64 k)
{
    if (get64((u64)s + SAVED_FINE) && saved_good(s)) { if (k < 4) return k; return 9; }
    if (!k) return SAVED_RENAME;
    if (k == 1) return SAVED_DELETE;
    return 9;
}
// saved_cans: how many such lines it has.
u64 saved_cans(u8 *s) { u64 n = 0; while (saved_can(s, n) != 9) n++; return n; }
// saved_line: which save is line i of the page? saved_does: and if it's one of the lines under an open one, what it does; else
// 9. SAVED_MOST = there's no such line.
u64 saved_does;
u64 saved_line(u64 i)
{
    saved_does = 9; if (!saved_open_ || i < saved_open_) { if (i < saved_many) return i; return SAVED_MOST; }
    u8 *s = saved_at(saved_open_ - 1); u64 n = saved_cans(s);
    if (i < saved_open_ + n) { saved_does = saved_can(s, i - saved_open_); return saved_open_ - 1; }
    if (i - n < saved_many) return i - n;
    return SAVED_MOST;
}
// saved_what: the line at the bottom for a save that isn't open.
void saved_what(u8 *s)
{
    u8 *t = saved_says; t[0] = 0; u64 fine = get64((u64)s + SAVED_FINE);
    if (!fine) add(t, (u8 *)"Mantle can't go on from it. Enter: rename or delete it");
    else if (!saved_good(s)) add(t, (u8 *)"Mantle can't be told this name. Enter: give it another one, or delete it");
    else add(t, (u8 *)"Enter: go on from it, rename, copy or delete it");
    if (saved_more) add(t, (u8 *)"     (there are more: only 100 are shown)");
}
// saved_goes: the line at the bottom for "go on". Only one room can be there, so it says what happens with the one that waits.
void saved_goes()
{
    u8 *t = saved_says; t[0] = 0; u8 *w = rooms_waits();
    if (!w) { add(t, (u8 *)"everything in the room is as it was then. What happened in it since is left behind"); return; }
    u8 *n = w; if (!n[0]) n = (u8 *)"the room that waits"; add(t, n);
    if (get64(rooms_note() + NOTE_KEPT_)) add(t, (u8 *)" makes room for it. Its last moment is saved");
    else add(t, (u8 *)" is thrown away for it: its last moment ISN'T saved");
}
// saves_row: line i of the page (set_row, lantern/sets/change.c).
u64 saves_row(u64 i)
{
    u64 which = saved_line(i); if (which == SAVED_MOST) return 0;
    u8 *s = saved_at(which); u8 name[60]; u8 t[260]; t[0] = 0; u8 *does = (u8 *)"%saves";
    if (saved_does == 9) {
        // a save: its name, when, how big, and what ran in it
        saved_plain(name, s, SAVED_LONGEST); if (length(s) > SAVED_LONGEST) copy(name + SAVED_LONGEST - 3, (u8 *)"...", 4);
        add(t, s + SAVED_DATE); while (length(t) < 18) add(t, (u8 *)" ");
        u64 mb = (get64((u64)s + SAVED_SIZE) + 1048575) / 1048576; u8 b[24]; b[0] = 0; add_number(b, mb, 0); add(b, (u8 *)" MB");
        for (u64 k = length(b); k < 8; k++) add(t, (u8 *)" ");
        add(t, b); add(t, (u8 *)"   "); add(t, s + SAVED_KIND);
        if (i == line_on) saved_what(s);
        row_put(name, t, saved_says, does); return 1;
    }
    u8 *word = (u8 *)"   Go on"; u8 *says = (u8 *)"Enter: the room, exactly as it was then"; u64 here = i == line_on;
    if (saved_does == SAVED_RENAME) { word = (u8 *)"   Rename"; says = (u8 *)"Enter: type another name"; }
    if (saved_does == SAVED_COPY) { word = (u8 *)"   Copy"; says = (u8 *)"Enter: type a name for the copy"; }
    if (saved_does == SAVED_DELETE) { word = (u8 *)"   Delete"; says = (u8 *)"Enter: it's gone for good"; }
    add(t, says); if (here) {
        u8 *b = saved_says; b[0] = 0; if (saved_does == SAVED_GO) saved_goes();
        if (saved_does == SAVED_RENAME) add(b, (u8 *)"F9 in a room only finds saves whose names begin as it gave them");
        if (saved_does == SAVED_COPY) add(b, (u8 *)"a second file, as big as this one");
        if (saved_does == SAVED_DELETE) add(b, (u8 *)"it doesn't go into the bin. The room and its disk stay as they are");
        if (saved_types) {
            t[0] = 0; add(t, (u8 *)"name: "); add(t, saved_name); add(t, (u8 *)"_"); b[0] = 0;
            add(b, (u8 *)"Enter: do it     Esc: stop     (letters, numbers, - _ and points)");
        }
        if (saved_asks == 1) {
            u8 w[260]; copy(w, b, length(b) + 1); b[0] = 0; add(b, (u8 *)"Go on from it?   y: yes     n: no     ("); add(b, w);
            add(b, (u8 *)")");
        }
        if (saved_asks == 2) { b[0] = 0; add(b, (u8 *)"Delete this save for good?   y: yes     n: no"); }
        says = b;
    }
    row_put(word, t, says, does); return 1;
}

// open_saves: the page. None is there: say so.
u64 open_saves()
{
    look_keep(); say(rows - 1, (u8 *)"one moment ...", ink_plain());
    if (!saved_list()) { air_tell((u8 *)"not enough memory for the list"); say_all(); return 0; }
    if (!saved_many) { air_tell((u8 *)"Nothing saved yet: F5 in a room does it."); say_all(); return 0; }
    open_panel(PANEL_SAVES, 0); return 0;
}
// saves_back: back to the menu, onto the word that opens this page. The last save is gone: then that word is too.
void saves_back()
{
    u64 m = 0; rooms_menu(); m = menu_find((u8 *)"SAVES"); if (m == 99) m = menu_find((u8 *)"ROOMS"); if (m == 99) m = 0;
    if (saved_many || m == 0) open_home((u8 *)"%saves"); else open_menu(m, 0);
}
// saves_again: read the list anew, and stand on the save with this name, or on the one in its place.
void saves_again(u8 *name)
{
    u64 was = line_on; if (!saved_list() || !saved_many) { saves_back(); return; }
    line_on = was; if (line_on >= saved_many) line_on = saved_many - 1;
    for (u64 i = 0; name && i < saved_many; i++) if (rooms_same(saved_at(i), name)) line_on = i;
}
// saves_golem: this one Mantle does. Lantern has to close for it. Afterwards he's back at the word in the menu: with the room
// that was brought back waiting, or with Mantle's answer beside the box. 1 = Lantern closes.
u64 saves_golem(u8 *what, u8 *name, u8 *new_)
{
    u8 l[160]; l[0] = 0; add(l, what); add(l, name); if (new_) { add(l, (u8 *)" "); add(l, new_); }
    open_home((u8 *)"%saves"); return golem_does(l, new_ != 0);
}
// saves_types: a key, while you type a name. 1 = Lantern has to close now.
u64 saves_types(u64 k)
{
    u64 l = length(saved_name); u8 *s = saved_at(saved_open_ - 1);
    if (k == ESC) { saved_types = 0; return 0; }
    if (k == 8) { if (l) saved_name[l - 1] = 0; return 0; }
    if (k >= 32 && k < 127) {
        if (!saved_letter(k)) air_tell((u8 *)"a name has only letters, numbers, - _ and points in it");
        else if (l == SAVED_LONGEST) air_tell((u8 *)"it can't be longer");
        else { saved_name[l] = (u8)k; saved_name[l + 1] = 0; }
        return 0;
    }
    if (k != 13) return 0;
    if (!saved_good(saved_name)) { air_tell((u8 *)"a name needs a letter, and can't begin with a point"); return 0; }
    if (saved_there(saved_name)) { air_tell((u8 *)"there's a save of that name already"); return 0; }
    u64 copies = saved_types == 2; saved_types = 0;
    if (copies) return saves_golem((u8 *)"mantle save copy ", s, saved_name);
    u8 from[340]; from[0] = 0; u8 to[60]; add(from, saved_path(s, get64((u64)s + SAVED_TWO)));
    to[0] = 0; add(to, saved_name); add(to, (u8 *)".room");
    if (!rename(from, to)) { air_tell((u8 *)"That didn't work: is the disk full, or locked? Nothing was changed."); return 0; }
    saves_again(saved_name); return 0;
}
// saves_begin_name: begin to type: with the name it has, as far as its letters are allowed; for a copy with -2 behind it.
void saves_begin_name(u8 *s, u64 which)
{
    u64 n = 0; for (u64 i = 0; s[i] && n < SAVED_LONGEST - 2; i++) if (saved_letter(s[i]) && (n || s[i] != '.')) {
        saved_name[n] = s[i]; n++;
    }
    saved_name[n] = 0; if (which == 2) add(saved_name, (u8 *)"-2");
    saved_types = which;
}
// saves_key: a key on this page. 1 = Lantern has to close now.
u64 saves_key(u64 k)
{
    u64 all = set_count(5); u64 which = saved_line(line_on); if (which == SAVED_MOST) { saves_back(); return 0; }
    u8 *s = saved_at(which); u64 does = saved_does;
    if (saved_types) { if (saves_types(k)) return 1; if (panel == PANEL_SAVES) say_all(); return 0; }
    // You were asked. Only y does it.
    if (saved_asks) {
        u64 asked = saved_asks; saved_asks = 0; if (lower(k) != 'y') { say_all(); return 0; }
        if (asked == 1) { u8 n[60]; copy(n, s, length(s) + 1); return saves_golem((u8 *)"mantle save load ", n, 0); }
        if (!delete(saved_path(s, get64((u64)s + SAVED_TWO)))) air_tell((u8 *)"That didn't work: is the disk locked?");
        else { line_on = which; saves_again(0); if (panel == PANEL_SAVES) air_tell((u8 *)"Deleted."); }
        say_all(); return 0;
    }
    // Esc closes the one that's open; else it goes back.
    if (k == ESC || k == 8 || k == LEFT) {
        if (!saved_open_) { saves_back(); return 0; }
        line_on = saved_open_ - 1; saved_open_ = 0; say_all(); return 0;
    }
    if (k == UP) { if (line_on) line_on--; else line_on = all - 1; }
    if (k == DOWN) { line_on++; if (line_on >= all) line_on = 0; }
    if (k == PAGE_UP) { if (line_on > 10) line_on = line_on - 10; else line_on = 0; }
    if (k == PAGE_DOWN) { line_on = line_on + 10; if (line_on >= all) line_on = all - 1; }
    if (k == HOME) line_on = 0;
    if (k == END) line_on = all - 1;
    // Delete, as in the page WI-FI: it opens the save, stands on its line Delete, and asks.
    if (k == DELETE) {
        saved_open_ = which + 1; u64 n = 0;
        while (saved_can(s, n) != SAVED_DELETE) n++;
        line_on = saved_open_ + n; saved_asks = 2;
    }
    if (k == 13 || k == RIGHT) {
        if (does == 9) { u64 was = saved_open_ == which + 1; saved_open_ = which + 1; line_on = which; if (was) saved_open_ = 0;
            else line_on++; }
        if (does == SAVED_GO) saved_asks = 1;
        if (does == SAVED_RENAME) saves_begin_name(s, 1);
        if (does == SAVED_COPY) saves_begin_name(s, 2);
        if (does == SAVED_DELETE) saved_asks = 2;
    }
    say_all(); return 0;
}
