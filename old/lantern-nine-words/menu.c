// lantern/menu.c: the menu: which words there are, what they do, and where their dots are
//
// THE CONFIG FILE. Everything about Lantern stands in one text on the pendrive, lantern\lantern.txt: the menus, the words, what each word does, what the text box may run, and how
// everything looks (the lines with "set"). Its first lines explain how. Change it in any editor; Lantern reads it each time it opens. SETTINGS only changes the
// lines with "set" in this same file. If there is no such file, Lantern writes one, as it was made.
//
// A new Lantern can bring new words. So that they reach you too, there is a line "made" with a number, worked out from all the words. While you haven't changed a word, the number fits, and
// the words of the new Lantern are used. As soon as you change one, all words are yours, and stay as they are.

u8 *menu_text;                                             // the whole menu text
enum { MENU_ROOM = 60000 };

// built_in_menu: the file as it was made.
void txt(u8 *line) { add(menu_text, line); add(menu_text, (u8 *)"\n"); }
void built_in_menu()
{
    menu_text[0] = 0;
    txt((u8 *)"# lantern.txt: everything about Lantern. Change it as you like and save it; Lantern reads it each time it opens.");
    txt((u8 *)"#");
    txt((u8 *)"# menu NAME            a menu. The first one is where Lantern starts");
    txt((u8 *)"# word WORD | WHAT | EXPLANATION     one big word in it. WORD: capital letters, digits, - and .");
    txt((u8 *)"# WHAT can be:  any command (check)   ?report  asks for the rest first   !files  Needle does it   ! alone  your last text");
    txt((u8 *)"#               >NAME  another menu   =  the settings   flip  black and white   @auto  auto on or off   @info   @eye   @alert WORDS   @notice   @turn");
    txt((u8 *)"# bar needle           what the text box can run: needle = everything, golem = only Golem's commands, search = nothing, it only finds");
    txt((u8 *)"# set NAME VALUE       how Lantern looks: at the end of this file");
    txt((u8 *)"");
    txt((u8 *)"bar needle");
    txt((u8 *)"");
    txt((u8 *)"menu MAIN");
    txt((u8 *)"word NEEDLE | ! | type commands, write, build; Esc brings Lantern back");
    txt((u8 *)"word FILES | !files | everything on the pendrive");
    txt((u8 *)"word EYE | eye | where is my eye: who talks to whom");
    txt((u8 *)"word HEALTH | health | is every part of this PC fine?");
    txt((u8 *)"word ROOMS | >ROOMS | whole pretend PCs behind walls: start one, save it, throw it away");
    txt((u8 *)"word SYSTEM | >SYSTEM | updates, tasks, reports, the log");
    txt((u8 *)"word SETTINGS | = | how Lantern looks");
    txt((u8 *)"word INFO | @info | how it all works");
    txt((u8 *)"word POWER | >POWER | restart, or switch off");
    txt((u8 *)"");
    txt((u8 *)"menu SYSTEM");
    txt((u8 *)"word UPDATE | update | fetch what is new, now");
    txt((u8 *)"word TASK | task | run Claude's next task, now");
    txt((u8 *)"word CHECK | check | is everything fine with this PC?");
    txt((u8 *)"word REPORT | ?report  | write something to Claude; it goes to golem-reports");
    txt((u8 *)"word PHOTO | photo | send a photo of this screen to golem-reports");
    txt((u8 *)"word LOG | log | what tasks and updates did, and when");
    txt((u8 *)"word INTERNET | net | try it, step by step");
    txt((u8 *)"word AUTO | @auto | tasks and updates come by themselves, or not");
    txt((u8 *)"");
    txt((u8 *)"menu POWER");
    txt((u8 *)"word RESTART | restart | start again");
    txt((u8 *)"word SHUT DOWN | off | switch the laptop off");
}

u8 *menu_file() { return (u8 *)"lantern\\lantern.txt"; }

// line_after: the start of the next line.   word_here: is this line about "what" (menu, word)? Then the place behind it, or 0.
u8 *line_after(u8 *p) { while (*p && *p != '\n') p++; if (*p) p++; return p; }
u8 *word_here(u8 *p, u8 *what) { while (*p == ' ' || *p == 9) p++; if (!starts(p, what)) return 0; p = p + length(what); if (*p != ' ' && *p != 9) return 0; while (*p == ' ' || *p == 9) p++; return p; }
// piece_of: copy up to a | or the end of the line, without the spaces at the end. Gives the place behind the |.
u8 *piece_of(u8 *to, u8 *p, u64 most)
{
    while (*p == ' ') p++;
    u64 n = 0; while (*p && *p != '\n' && *p != 13 && *p != '|') { if (n < most) { to[n] = *p; n++; } p++; }
    while (n > 0 && to[n - 1] == ' ') n--;
    to[n] = 0; if (*p == '|') p++;
    return p;
}

// menu_find: the number of the menu with this name (0, 1, 2 ...), or 99.
u64 menu_find(u8 *name) { u64 n = 0; u8 t[64]; for (u8 *p = menu_text; *p; p = line_after(p)) { u8 *w = word_here(p, (u8 *)"menu"); if (w) { piece_of(t, w, 60); if (same(t, name)) return n; n++; } } return 99; }

// menu_row: get row i of menu m into these three. 0 = there is no such row.
u8 row_word[64]; u8 row_does[200]; u8 row_says[200];
u64 auto_is_off() { return exists((u8 *)"golem\\auto-off"); }
u64 menu_row(u64 m, u64 i)
{
    u64 menu_ = 0; u64 seen = 0; row_word[0] = 0; row_does[0] = 0; row_says[0] = 0;
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        if (word_here(p, (u8 *)"menu")) { menu_++; if (menu_ > m + 1) return 0; continue; }
        u8 *w = word_here(p, (u8 *)"word"); if (!w || menu_ != m + 1) continue;
        if (seen < i) { seen++; continue; }
        w = piece_of(row_word, w, 20); w = piece_of(row_does, w, 180); piece_of(row_says, w, 180);
        for (u64 k = 0; row_word[k]; k++) if (row_word[k] >= 'a' && row_word[k] <= 'z') row_word[k] = (u8)(row_word[k] - 32);
        if (starts(row_does, (u8 *)"?")) add(row_does, (u8 *)" ");       // room between the command and what you type
        if (same(row_does, (u8 *)"@auto")) { if (auto_is_off()) add(row_word, (u8 *)" IS OFF"); else add(row_word, (u8 *)" IS ON"); }
        return 1;
    }
    return 0;
}
u64 menu_count(u64 m) { u64 n = 0; while (menu_row(m, n)) n++; return n; }

// menu_load: your file, or the built-in one. If your file has a line Lantern doesn't understand, "trouble" says which; if there is no
// menu with a word in it at all, the built-in one is used. (Lines with "key" did something in Lantern 16 and older. Now every letter goes to the search bar.)
u8 trouble[200];
// words_number: a number worked out from all the lines with menu, word and bar: it's another one as soon as one letter is different.
u64 words_number(u8 *t)
{
    u64 h = 7; for (u8 *p = t; *p; p = line_after(p)) if (word_here(p, (u8 *)"menu") || word_here(p, (u8 *)"word") || word_here(p, (u8 *)"bar")) { u8 *q = p; while (*q && *q != '\n' && *q != 13) { h = (h ^ *q) * 0x100000001b3; q++; } h = h + 1; }
    return h >> 20;
}
u64 made_number(u8 *t) { u64 n = 0; for (u8 *p = t; *p; p = line_after(p)) { u8 *w = word_here(p, (u8 *)"made"); if (w) while (is_number(*w)) { n = n * 10 + *w - '0'; w++; } } return n; }
u64 words_yours;                                           // 1 = you changed the words
u64 fell_back;                                             // 1 = there is a file of yours, but it couldn't be used
u8 *set_lines;                                             // the file as it was read, for its lines with "set" (settings.c takes them from here)
void rooms_menu();                                         // further down: lantern/rooms.c
u64 menu_read();
void rooms_cut();
u64 menu_load() { rooms_cut(); u64 went = menu_read(); if (went) rooms_menu(); return went; }
u64 menu_read()
{
    trouble[0] = 0; words_yours = 0; if (!menu_text) menu_text = take(MENU_ROOM);
    if (!menu_text) return 0;
    give(set_lines); set_lines = read_file(menu_file()); u8 *t = set_lines; fell_back = 0;
    if (t && t[0] == 0xef && t[1] == 0xbb && t[2] == 0xbf) { t[0] = ' '; t[1] = ' '; t[2] = ' '; }     // (some editors on Windows put three odd letters in front)
    if (t && file_size > MENU_ROOM - 4000) { copy(trouble, (u8 *)"lantern.txt is too long, so the built-in one is used", 53); words_yours = 1; fell_back = 1; built_in_menu(); return 1; }
    built_in_menu(); if (!t) return 1;
    words_yours = made_number(t) != words_number(t); if (!words_yours && words_number(menu_text) != words_number(t)) return 1;      // you changed no word, and this Lantern brings others: use those
    copy(menu_text, t, length(t) + 1); u64 line = 0;
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        line++; u8 *q = p; while (*q == ' ' || *q == 9) q++;
        if (*q == '#' || *q == '\n' || *q == 13 || !*q || word_here(p, (u8 *)"menu") || word_here(p, (u8 *)"word") || word_here(p, (u8 *)"key") || word_here(p, (u8 *)"bar") || word_here(p, (u8 *)"set") || word_here(p, (u8 *)"made") || trouble[0]) continue;
        add(trouble, (u8 *)"lantern.txt, line "); add_number(trouble, line, 0); add(trouble, (u8 *)": it must begin with menu, word, bar, set or #");
    }
    if (!menu_row(0, 0)) { copy(trouble, (u8 *)"lantern.txt has no menu with a word in it, so the built-in one is used", 71); fell_back = 1; built_in_menu(); }
    return 1;
}

// ---- Where the words are ----------------------------------------------------------------------------------------------------------------
// One column at the left. The word you're on is big, with its explanation under it; the others are half as big. The pages of the settings, of the info
// and of a command (panel) are words in the same column. At the right: a text about the thing you're on, or the picture.
u64 menu_now, on;                                          // which menu, and which word of it you are on
u64 panel, line_on;                                        // is a panel open ("on" is its page then)? And the line you're on
enum { PANEL_SETTINGS = 1, PANEL_INFO = 2, PANEL_EYE = 3, PANEL_PAGE = 4 };  // what "panel" can be (0 = a menu)
u64 pages_(); u8 *page_of(u64 p);                          // further down: lantern/start.c
// item: word i of what is open: it goes into row_word. 0 = there is none.
u64 item(u64 i)
{
    if (!panel) return menu_row(menu_now, i);
    if (i >= pages_()) return 0;
    u8 *t = page_of(i); u64 n = 0; while (t[n] && n < 20) { row_word[n] = t[n]; n++; } row_word[n] = 0; return 1;
}
u64 item_count() { u64 n = 0; while (item(n)) n++; return n; }

u64 menu_step, menu_top, menu_left, menu_wide, menu_items; // from one word to the next, the first one, where they start at the left, the widest one, and how many
enum { BIG_ROOM = 58 };                                    // the word you're on and its explanation need so many cells
u64 look_picture;                                          // a setting: 0 none, 1 the moon, 2 your own, 3 the eye
u64 asleep;                                                // the idle screen: the wind has taken the words
u64 gaze_on;                                               // is the eye there now?
u64 gaze_place();                                          // further down: lantern/gaze.c
u64 ring_wide, ring_high;                                  // the ring of points around the eye: so far to the side, and up and down
u64 picture_size, picture_x, picture_y;                    // how big (0 = none now), and its middle
u64 picture_left;                                          // where it begins at the left (in cells): texts end before it
u64 peek_on;                                               // 1 = at the right is a text now
u64 right_col;                                             // where it starts, in letters
u64 text_left() { if (screen_wide > columns * 8) return (screen_wide - columns * 8) / 2; return 0; }
u64 col_of(u64 cell) { u64 p = left_ + cell * 2 * pair; if (p < text_left()) return 0; return (p - text_left() + 7) / 8; }      // which letter of a line stands at this cell?
void menu_place()
{
    u64 n = item_count(); u64 most = 0; for (u64 i = 0; i < n; i++) { item(i); u64 w = word_wide(row_word); if (w > most) most = w; }
    u64 high_ = floor_line / 2; u64 room_ = high_ - 12; sand_left = 0; menu_items = n; menu_wide = most; menu_step = 24;
    if (n > 1 && (room_ - BIG_ROOM) / (n - 1) < 24) menu_step = (room_ - BIG_ROOM) / (n - 1);
    menu_top = 8; if (n && room_ > menu_step * (n - 1) + BIG_ROOM) menu_top = 8 + (room_ - menu_step * (n - 1) - BIG_ROOM) / 2;
    if (panel) { menu_top = (text_over() + LETTER_HIGH) / 2 / pair; if (menu_top < 8) menu_top = 8; }       // on a page the first word stands level with the first line of the text
    menu_left = wide_ * 9 / 100; if (menu_left < 34) menu_left = 34; picture_size = 0; right_col = col_of(menu_left + most + 14);
    if (right_col + 40 > columns) right_col = columns - 40;
    picture_left = wide_; if (panel != PANEL_EYE) eye_part = 0;
    if (gaze_place()) picture_left = (eye_x - ring_wide) / 2 - 8;      // the eye always stays; the text at the right stands between it and the menu
    else if (!panel && !peek_on && look_picture && look_picture < 3 && menu_left + most + 300 < wide_ && high_ > 200) { picture_size = 230; if (high_ - 44 < 230) picture_size = high_ - 44; picture_x = (menu_left + most + wide_) / 2; picture_y = high_ / 2; picture_left = picture_x - picture_size * 58 / 100; }
    // Gather's line goes through the middle of its picture, and half the picture's height is its measure. Without a picture it's far away, and nothing drifts.
    unit = high_; line_x = fine_wide * 4; line_y = 0; if (picture_size) { unit = picture_size * 100 / 64; line_x = picture_x * 2; line_y = picture_y * 2; }
    if (gaze_on) { unit = floor_line / 2; line_x = eye_x + eye_wide * 60 / 100; line_y = eye_y; }      // the wind takes the eye's far corner
}
u64 word_x(u64 i) { return menu_left + i * 0; }
u64 word_y(u64 i) { if (i == on && i) return menu_top + i * menu_step + 4; if (i > on) return menu_top + (i - 1) * menu_step + BIG_ROOM; return menu_top + i * menu_step; }

// word_dots: one big word at x, y, as homes for grains.   word_small: the same, half as big: one grain for each dot of a letter.
void word_dots(u8 *t, u64 x, u64 y, u64 word)
{
    for (u64 k = 0; t[k]; k++) { u64 letter = letter_of(t[k]); if (letter == length(letter_names())) { x = x + 14; continue; } glyph(letter, x, y, word, 256); x = x + letter_wide[letter] + 4; }
}
void word_small(u8 *t, u64 x, u64 y, u64 word)
{
    x = x * 2; y = y * 2;
    for (u64 k = 0; t[k]; k++) {
        u64 letter = letter_of(t[k]); if (letter == length(letter_names())) { x = x + 14; continue; }
        for (u64 b = 0; b < LETTER_ROWS; b++) for (u64 a = 0; a < letter_wide[letter]; a++) if (letter_dot(letter, a, b)) form_grain((x + a) * 16 + 8, (y + b) * 16 + 8, word, 128);
        x = x + letter_wide[letter] + 5;
    }
}
// diamond_dots: the small diamond in front of the word you are on. Its grains belong to "word" 200.
void diamond_dots()
{
    u64 x = word_x(on) - 24; u64 y = word_y(on) + 14;
    for (u64 b = 0; b < 15; b++) for (u64 a = 0; a < 15; a++) { u64 da = 7 - a; if (a > 7) da = a - 7; u64 db = 7 - b; if (b > 7) db = b - 7; if (da + db < 8 && da + db != 5) form_dot(x + a - 7, y + b - 7, DIAMOND); }
}
// menu_dots: the homes of all words, and of the diamond. word_from: where the homes of each word begin in the list.
enum { WORDS_MOST = 40 };
u64 word_from[42];
u64 menu_dots(u64 mark)
{
    if (!form_start()) return 0;
    for (u64 i = 0; i < menu_items && i < WORDS_MOST; i++) { item(i); word_from[i] = new_count; if (i == on) word_dots(row_word, word_x(i), word_y(i), i); else word_small(row_word, word_x(i), word_y(i), i); }
    u64 n = menu_items; if (n > WORDS_MOST) n = WORDS_MOST;
    word_from[n] = new_count; if (mark && n) diamond_dots();
    word_from[n + 1] = new_count; shadow_words(); return n + 1;
}
// words_move: you went to another word. Only the words and the diamond move, quickly and without a hit; the picture stays. Each word keeps its own grains.
// The one that gets bigger takes some from the spare ones, the one that gets smaller gives some back.
void words_move(u64 mark)
{
    u64 n = menu_dots(mark); if (!n) return;
    fly_start(1, flight_time * 2 / 5); words_fly = 1; u64 next_[42]; for (u64 i = 0; i < n; i++) next_[i] = word_from[i];
    for (u64 i = 0; i < grains; i++) {
        u64 w = grain_word[i]; if (w > DIAMOND || !grain_tone[i]) continue;
        if (w == DIAMOND) w = n - 1;
        if (w < n && next_[w] < word_from[w + 1]) { u64 k = next_[w]; next_[w] = next_[w] + 1; send(i, new_x[k], new_y[k], new_word[k], 255, 128, 0); grain_limit[i] = (u8)even(new_x[k] >> 4, new_y[k] >> 4); }
        else grain_tone[i] = 0;                            // spare now
    }
    u64 w = 0; for (u64 i = 0; i < grains && w < n; i++) {
        while (w < n && next_[w] >= word_from[w + 1]) w++;
        if (w < n && !grain_tone[i]) { u64 k = next_[w]; next_[w] = next_[w] + 1; send(i, new_x[k], new_y[k], new_word[k], 255, 128, 0); grain_limit[i] = (u8)even(new_x[k] >> 4, new_y[k] >> 4); }
    }
}
