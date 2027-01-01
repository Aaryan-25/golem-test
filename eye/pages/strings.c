// eye/pages/strings.c: the page STRINGS: what is attached to what
// At the left everything that has a name, script by script; type, and only what has those letters stays. The one you are on stands in the middle: what
// it is, where it is, and the words written about it. At its left hangs everything that uses it, at its right everything it uses.

// the list at the left: which defs, how many, the one you're on, the first one on the screen
u64 names_list[4]; u64 marks_list[4]; u64 *names_; u64 row_count, name_on, name_top;
u64 *users; u64 users_count; u64 *uses; u64 uses_count;    // the two lists of strings
enum { STRING_MOST = 1500 };
u64 side, side_on[3], side_top[3];                         // where you are: 0 the list, 1 who uses it, 2 what it uses
u64 chosen_falls;  // how many fall with the one in the middle ("chosen": eye/rename/find.c)
u8 search[40];                                             // the letters you typed
u64 way_back[32]; u64 way_count;                           // the ones you came from
// the words about it; and how long it has been there (the strings appear slowly)
u8 *about; u8 *marks; u64 strings_age;

// choose_def: put this one in the middle.
void choose_def(u64 i)
{
    if (!list_fit(marks_list, def_count)) return;          // (no memory left: stay where we are)
    marks = (u8 *)marks_list[LIST_AT]; chosen = i;
    users_count = strings_of(i, 0, users, STRING_MOST);
    uses_count = strings_of(i, 1, uses, STRING_MOST);
    chosen_falls = falls(i, marks); comment_of(i, about, 1800);
    side_on[1] = 0; side_on[2] = 0; side_top[1] = 0; side_top[2] = 0; strings_age = 0;
}
// fits_search: how well does this name fit what you typed? 1 = the same, 2 = it starts like that, 3 = the letters are in it, 0 =
// not.
u64 fits_search(u64 i)
{
    u8 t[100]; def_name(t, i); u64 n = length(search); for (u64 k = 0; t[k]; k++) t[k] = lower(t[k]);
    if (same(t, search)) return 1;
    if (starts(t, search)) return 2;
    for (u64 k = 0; t[k]; k++) if (starts(t + k, search)) return 3;
    return n == 0;
}
// find_names: the names that fit what you typed: first those that are the same, then those that begin like it, then those that
// have it inside.
void find_names()
{
    row_count = 0; name_on = 0; name_top = 0; if (!list_fit(names_list, def_count)) { code_missing++; return; }
    names_ = (u64 *)names_list[LIST_AT];
    if (search[0]) {
        for (u64 round = 1; round < 4; round++) for (u64 i = 0; i < def_count; i++) if (!is_copy_(i) && fits_search(i) == round) {
            names_[row_count] = i; row_count++;
        }
    }
    // everything: each script, and what is in it; then the files the code names
    else {
        for (u64 s = 0; s < script_count; s++) {
            u64 d = get64(script_at(s) + S_DEF); if (d == NONE || get64(script_at(s) + S_COPY)) continue; names_[row_count] = d;
            row_count++;
            for (u64 i = 0; i < def_count; i++) {
                u64 *x = def_at(i); if (x[D_SCRIPT] == s && i != d) { names_[row_count] = i; row_count++; }
            }
        }
        for (u64 i = 0; i < def_count; i++) {
            u64 *x = def_at(i); if (x[D_KIND] == K_FILE) { names_[row_count] = i; row_count++; }
        }
    }
    if (row_count) choose_def(names_[0]);
}
// strings_start: the page opens.
void strings_start()
{
    if (!row_count) { find_names(); return; }
    choose_def(chosen);
}

// wrapped: a text in lines of "most" letters, cut between words. Gives how many lines it took.
u64 wrapped(u64 x, u64 y, u8 *t, u64 most, u64 lines)
{
    u64 p = 0; u64 n = 0; u8 b[200]; if (most > 190) most = 190;
    while (t[p] && n < lines) {
        while (t[p] == ' ') p++;
        u64 k = 0; u64 cut = 0; while (t[p + k] && t[p + k] != '\n' && k < most) { if (t[p + k] == ' ') cut = k; k++; }
        if (k == most && t[p + k] && t[p + k] != ' ' && t[p + k] != '\n' && cut) k = cut;
        copy(b, t + p, k); b[k] = 0; p = p + k; if (t[p] == '\n') p++;
        if (n + 1 == lines && t[p]) add(b, (u8 *)" ..");
        words(x, y + n * 16, b, most + 3); n++;
    }
    return n;
}

// string_list: one of the two lists beside the middle. "strings": draw its strings to the pupil of the eye, and the beads on
// them, instead of the rows.
// The beads run the way it goes: from what uses it to it, and from it to what it uses.
void string_list(u64 which, u64 *l, u64 n, u64 x, u64 most, u64 from_x, u8 *title, u64 strings)
{
    u8 t[260]; u64 rows_ = (high - 100) / 16; u64 first = side_top[which]; u64 light = strings_age * 8 + 10;
    if (light > 110) light = 110;
    if (!strings) {
        t[0] = 0; add_number(t, n, 0); if (n == STRING_MOST) add(t, (u8 *)"+"); panel_title(x, 52, title, t, most * 8 + 8);
    }
    if (side_on[which] < first) first = side_on[which];
    if (side_on[which] >= first + rows_) first = side_on[which] - rows_ + 1;
    side_top[which] = first; u64 y = 76;                          // both lists begin under their titles
    for (u64 i = first; i < n && i < first + rows_; i++) {
        u64 here = side == which && i == side_on[which];
        if (strings) {
            u64 bright = light; if (here) bright = 256; u64 px = pupil_x(); u64 py = pupil_y();
            if (which == 1) {
                thread(from_x, y + 8, px, py, bright); if (strings_age > 9) thread_beads(from_x, y + 8, px, py, i);
            }
            else { thread(px, py, from_x, y + 8, bright); if (strings_age > 9) thread_beads(px, py, from_x, y + 8, i); }
            if (here) thread(from_x, y + 9, px, py, 256);
        } else {
            u64 *d = def_at(l[i]); def_name(t, l[i]); if (d[D_KIND] == K_FUNCTION) add(t, (u8 *)"()");
            if (has_twin(l[i])) { add(t, (u8 *)" "); add(t, (u8 *)script_at(d[D_SCRIPT])); }
            row(x, y, t, most, here); spot(S_LIST + which, i, x, y, most * 8 + 8, 16); if (here) gaze_at(from_x, y + 8);
        }
        y = y + 16;
    }
    if (!n && !strings) words(x + 4, y - 8, (u8 *)"nothing", most);
}
// what_falls: the line that matters most: what breaks without it?
void what_falls(u8 *t)
{
    u64 *d = def_at(chosen); u8 b[100]; def_name(b, chosen); t[0] = 0;
    if (d[D_KIND] == K_FILE) { add_number(t, users_count, 0); add(t, (u8 *)" places in the code use this file."); return; }
    if (same(b, (u8 *)"efi_main")) { add(t, (u8 *)"The PC starts here. Without it nothing runs."); return; }
    if (d[D_KIND] == K_FUNCTION && same(b, (u8 *)"extension")) { add(t, (u8 *)"Needle starts your extension here."); return; }
    if (d[D_KIND] == K_SCRIPT && (get64(script_at(d[D_SCRIPT]) + S_IN) & 1) && same(b, (u8 *)"golem.c")) {
        add(t, (u8 *)"The list of Golem's scripts. Without it nothing runs."); return;
    }
    if (same(b, (u8 *)"VERSION")) { add(t, (u8 *)"Update reads this number. Every program needs one."); return; }
    if (!belongs(d[D_SCRIPT])) { add(t, (u8 *)"Belongs to nothing: no program and no extension has this script."); return; }
    if (!users_count && code_missing) { add(t, (u8 *)"I couldn't read everything, so I don't know who uses this."); return; }
    if (!users_count) { add(t, (u8 *)"Nothing in the code uses this."); return; }
    add(t, (u8 *)"Without it "); add_number(t, users_count, 0);
    if (d[D_KIND] == K_SCRIPT) add(t, (u8 *)" other scripts break");
    else if (users_count == 1) add(t, (u8 *)" thing breaks");
    else add(t, (u8 *)" things break");
    if (d[D_KIND] != K_SCRIPT && chosen_falls > users_count) {
        add(t, (u8 *)", and through them "); add_number(t, chosen_falls - users_count, 0); add(t, (u8 *)" more");
    }
    if (code_missing) add(t, (u8 *)", or more: I couldn't read everything");
    add(t, (u8 *)".");
}
// middle: the box about the chosen one, under the eye.
void middle(u64 x, u64 y, u64 w, u64 tall)
{
    u8 t[300]; u8 b[100]; u64 *d = def_at(chosen); u64 most = w / 8 - 3;
    box_empty(x, y, w, tall); edge(x, y, w, tall, 256); def_name(b, chosen); u64 n = length(b); ink = 255; box(x, y, w, 40);
    ink = 0; if (n * 16 + 16 < w) words_big(x + 8, y + 4, b, 60); else words(x + 8, y + 12, b, most + 1); ink = 255;
    t[0] = 0; add(t, kind_name(d[D_KIND]));
    if (d[D_KIND] != K_FILE && d[D_KIND] != K_SCRIPT) {
        add(t, (u8 *)", in "); add(t, (u8 *)script_at(d[D_SCRIPT])); add(t, (u8 *)" line "); add_number(t, d[D_LINE], 0);
    }
    words(x + 8, y + 48, t, most + 1);
    t[0] = 0;
    if (d[D_KIND] != K_FILE) {
        u64 in = get64(script_at(d[D_SCRIPT]) + S_IN); add(t, (u8 *)"part of");
        for (u64 i = 0; i < LISTS; i++) if (in >> i & 1) { add(t, (u8 *)" "); add(t, list_name(i)); }
        if (in_extension(d[D_SCRIPT])) add(t, (u8 *)" extensions"); if (!belongs(d[D_SCRIPT])) add(t, (u8 *)" nothing");
    }
    words(x + 8, y + 64, t, most + 1); what_falls(t); u64 k = wrapped(x + 8, y + 88, t, most, 3);
    line(x + 8, y + 94 + k * 16, x + w - 8, y + 94 + k * 16, 128);
    u8 *say_ = about;
    if (!about[0]) {
        say_ = (u8 *)"(no words were written about this one)";
        if (d[D_KIND] == K_FILE) say_ = (u8 *)"A file on the pendrive that the code reads or writes. More about it: on the page FILES.";
    }
    wrapped(x + 8, y + 102 + k * 16, say_, most, (tall - 110) / 16 - k);
}
// strings_draw: everything that stands still. Then strings_move, for every picture: the strings and their beads.
u64 s_x, s_most, s_x2;                                     // where the two lists are
// strings_move: the part of the page that moves: the strings, their beads, and the eye.
void strings_move()
{
    if (!row_count) return; hide_x = eye_x - hide_w / 2;
    string_list(1, users, users_count, s_x, s_most, s_x + s_most * 8 + 10, 0, 1);
    string_list(2, uses, uses_count, s_x2, s_most, s_x2 - 2, 0, 1);
}
// strings_draw: draw it: the names at the left, and for the chosen one who uses it and what it uses.
void strings_draw()
{
    // At the left: the search, and the names that fit. How many use each one stands behind it.
    hide_w = 0; empty_page(); ink = 255; top_line(); u8 t[140]; u8 b[110];
    u64 left = 36; if (wide_ < 1200) left = 26;
    u64 rows_ = (high - 100) / 16; u64 list_x = 4; t[0] = 0;
    if (!search[0]) add(t, (u8 *)"(type to search)"); else { add(t, search); add(t, (u8 *)"_"); }
    panel_title(list_x + 4, 52, (u8 *)"FIND:", t, left * 8);
    if (name_on < name_top) name_top = name_on;
    if (name_on >= name_top + rows_) name_top = name_on - rows_ + 1;
    for (u64 i = name_top; i < row_count && i < name_top + rows_; i++) {
        u64 *d = def_at(names_[i]); u64 y = 76 + (i - name_top) * 16; b[0] = 0; def_name(b, names_[i]); t[0] = 0;
        if (d[D_KIND] != K_SCRIPT && !search[0]) add(t, (u8 *)"  "); add(t, b); if (d[D_KIND] == K_FUNCTION) add(t, (u8 *)"()");
        if (length(t) > left - 6) { t[left - 8] = '.'; t[left - 7] = '.'; t[left - 6] = 0; }
        spaces(t, left - 5); u8 c[24]; c[0] = 0; if (d[D_KIND] != K_SCRIPT) add_number(c, d[D_USERS], 0);
        while (length(t) + length(c) < left) add(t, (u8 *)" "); add(t, c);
        if (i == name_on && side != 0) { edge(list_x, y, left * 8 + 8, 15, 256); }
        row(list_x, y, t, left, i == name_on && side == 0); spot(S_LIST, i, list_x, y, left * 8 + 8, 16);
        if (d[D_KIND] == K_SCRIPT && !(i == name_on && side == 0)) line(list_x + 4, y + 15, list_x + left * 8, y + 15, 90);
    }
    // Nothing was found.
    if (!row_count) {
        words(8, 76, (u8 *)"no name has these letters", left);
        bottom_line((u8 *)"Backspace: take a letter away   Tab: files   Esc: empty the search"); return;
    }
    // Who has how much room: a list, the box in the middle, and another list, with the eye above.
    u64 x = list_x + left * 8 + 28; u64 w = wide_ - x - 8; u64 gap = w / 12; u64 most = (w - gap * 2) * 27 / 800;
    u64 box_w = w - gap * 2 - most * 16 - 16; u64 box_x = x + most * 8 + 8 + gap;
    s_x = x; s_most = most; s_x2 = box_x + box_w + gap; u64 ew = box_w / 2 - 24; if (ew > 175) ew = 175;
    gaze_place(box_x + box_w / 2, 84 + ew * 42 / 100, ew); gaze_at(4 + left * 8, 84 + (name_on - name_top) * 16);
    // The two lists with their strings, and in the middle what the chosen name is.
    string_list(1, users, users_count, s_x, most, s_x + most * 8, (u8 *)"USES IT", 0);
    string_list(2, uses, uses_count, s_x2, most, s_x2, (u8 *)"IT USES", 0);
    u64 y = eye_y + ew * 42 / 100 + 34; u64 tall = high - 30 - y; if (tall > 330) tall = 330; hide_y = y; hide_w = box_w + 1;
    hide_h = tall + 1;
    u64 h = hide_w; hide_w = 0; middle(box_x, y, box_w, tall); hide_w = h;
    // (the map isn't whole: say it on the page itself)
    if (code_missing) words(8, high - 33, (u8 *)"I couldn't read everything: something may be missing here.", 60);
    bottom_line((u8 *)"type: search   up, down   left, right: list   Enter: go to it   Backspace: back   F2: open in Needle   Ctrl+R: another name   Tab: files   Esc: leave");
}
// strings_key: 0 = it was for us.   1 = leave.   3 = open the chosen one in Needle.
u64 strings_key(u64 k, u64 rows_)
{
    // Moving up and down works in the list where you are.
    u64 n = row_count; if (side == 1) n = users_count; if (side == 2) n = uses_count;
    u64 at_ = name_on; if (side) at_ = side_on[side]; u64 was = at_;
    if (k == UP && at_ > 0) at_--;
    if (k == DOWN && at_ + 1 < n) at_++;
    if (k == PAGE_UP) { if (at_ > rows_) at_ = at_ - rows_; else at_ = 0; }
    if (k == PAGE_DOWN && n) { at_ = at_ + rows_; if (at_ >= n) at_ = n - 1; }
    if (k == HOME) at_ = 0;
    if (k == END && n) at_ = n - 1;
    if (at_ != was) {
        if (side) side_on[side] = at_; else { name_on = at_; way_count = 0; choose_def(names_[name_on]); } return 0;
    }
    // Left and right go from list to list. An empty one is jumped over.
    if (k == RIGHT) {
        if (side == 0) { side = 1; if (!users_count) side = 2; } else if (side == 1) side = 2;
        if (side == 2 && !uses_count) side = users_count > 0; return 0;
    }
    if (k == LEFT) { if (side == 2 && users_count) side = 1; else side = 0; return 0; }
    // Enter goes to the name you're on, and remembers the way back.
    if (k == 13) {
        if (side == 0) return strings_key(RIGHT, rows_);
        u64 to = 0; if (side == 1) to = users[side_on[1]]; else to = uses[side_on[2]];
        if (way_count == 32) { for (u64 i = 1; i < 32; i++) way_back[i - 1] = way_back[i]; way_count--; }
        way_back[way_count] = chosen; way_count++; choose_def(to); if (side == 1 && !users_count) side = 2 * (uses_count > 0);
        if (side == 2 && !uses_count) side = users_count > 0; return 0;
    }
    // Backspace and Esc: first the way back, then the letters of the search, and only then out.
    u64 l = length(search);
    if (k == 8 || k == ESC) {
        if (way_count) { way_count--; choose_def(way_back[way_count]); return 0; }
        if (k == 8 && l) { search[l - 1] = 0; side = 0; find_names(); return 0; }
        if (k == ESC && l) { search[0] = 0; side = 0; find_names(); return 0; }
        if (k == ESC) return 1;
    }
    // F2 opens it in Needle, Ctrl+R gives it another name, and a letter goes on with the search.
    if (k == F2 && row_count) return 3;
    if (k == 18 && row_count) { rename_start(); return 0; }
    if (k > 32 && k < 127 && l < 38) { search[l] = lower(k); search[l + 1] = 0; side = 0; way_count = 0; find_names(); }
    return 0;
}
