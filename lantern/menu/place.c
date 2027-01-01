// lantern/menu/place.c: where the words of the menu are, and their dots
// (It belongs to lantern/menu/menu.c, which says what all of it is about.)

// ---- Where the words are
// One column at the left. The word you're on is big, with its explanation under it; the others are half as big. The pages of the
// settings, of the info and of a command (panel) are words in the same column. At the right: a text about the thing you're on, or
// the picture.
u64 menu_now, on;                                          // which menu, and which word of it you are on
u64 panel, line_on;                                        // is a panel open ("on" is its page then)? And the line you're on
enum { PANEL_SETTINGS = 1, PANEL_EYE = 3, PANEL_PAGE = 4 };  // what "panel" can be (0 = a menu)
u64 pages_(); u8 *page_of(u64 p);                          // further down: lantern/start/words.c
// item: word i of what is open: it goes into row_word. 0 = there is none.
u64 item(u64 i)
{
    if (!panel) return menu_row(menu_now, i);
    if (i >= pages_()) return 0;
    u8 *t = page_of(i); u64 n = 0; while (t[n] && n < 20) { row_word[n] = t[n]; n++; } row_word[n] = 0; return 1;
}
// item_count: how many words stand on the screen now.
u64 item_count() { u64 n = 0; while (item(n)) n++; return n; }

// from one word to the next, the first one, where they start at the left, the widest one, and how many
u64 menu_step, menu_top, menu_left, menu_wide, menu_items;
// what stays free at the right for the ring, its names, and a little air (lantern/eye/dial.c: DIAL_OUT, DIAL_EDGE)
enum { DIAL_ROOM = 594 };
enum { BIG_ROOM = 58 };                                    // the word you're on and its explanation need so many cells
// Who can stand at the right. look_choice: the setting "Picture" (FACE_EACH: each big word has its own).
// look_picture: who stands there now (lantern/menu/face.c works it out). From FACE_MATSYA on they are painted, not made of sand.
enum { FACE_NONE = 0, FACE_MOON = 1, FACE_OWN = 2, FACE_EYE = 3, FACE_MATSYA = 4, FACE_PIG = 5, FACE_EACH = 6 };
u64 look_choice, look_picture;
u64 pig_missing;                                           // the pig should stand there, but its file isn't on the disk
u64 face_here();                                           // further down: lantern/menu/face.c
u64 asleep;                                                // the idle screen: the wind has taken the words
u64 gaze_on;                                               // is the eye there now?
u64 gaze_place();                                          // further down: lantern/eye/gaze.c
u64 ring_wide, ring_high;  // the ring of points around the eye: so far to the side, and up and down
u64 picture_size, picture_x, picture_y;                    // how big (0 = none now), and its middle
u64 picture_left;                                          // where it begins at the left (in cells): texts end before it
u64 peek_on;                                               // 1 = at the right is a text now
u64 right_col;                                             // where it starts, in letters
// text_left: where the text of the menu begins, in letters.
u64 text_left() { if (screen_wide > columns * 8) return (screen_wide - columns * 8) / 2; return 0; }
// col_of: which letter of a line stands at this cell?
u64 col_of(u64 cell) { u64 p = left_ + cell * 2 * pair; if (p < text_left()) return 0; return (p - text_left() + 7) / 8; }
// SETTINGS HAS A LAYOUT OF ITS OWN (lantern/sets/board.c): seven tabs on top, and the pages in the column. There the chosen word
// is only half as much bigger as in the menu, because nine words and a table have to fit.
enum { BOARD_TOP = 76, BOARD_BIG = 25, TABS_Y = 23, TABS_GAP = 36 };
// board: is this SETTINGS, which has a layout of its own?
u64 board() { return panel == PANEL_SETTINGS; }
// big_room: so much room the chosen word needs.
u64 big_room() { if (board()) return BOARD_BIG; return BIG_ROOM; }
u64 big_part = 256;                                        // how big the chosen word is, of 256: smaller if a word is very long
// menu_place: work out where everything stands: how wide the words are, how far apart, and how big the picture at the right can
// be.
void menu_place()
{
    if (!panel) look_picture = face_here();                // (first: it reads other words of the menu)
    u64 n = item_count(); u64 most = 0;
    for (u64 i = 0; i < n; i++) {
        item(i); u64 w = word_wide(row_word);
        if (w > most) most = w;
    }
    u64 high_ = floor_line / 2; u64 room_ = high_ - 12; sand_left = 0; menu_items = n; menu_wide = most; menu_step = 24;
    if (n > 1 && (room_ - BIG_ROOM) / (n - 1) < 24) menu_step = (room_ - BIG_ROOM) / (n - 1);
    menu_top = 8; if (n && room_ > menu_step * (n - 1) + BIG_ROOM) menu_top = 8 + (room_ - menu_step * (n - 1) - BIG_ROOM) / 2;
    if (board()) {
        menu_top = BOARD_TOP; menu_step = 21; menu_wide = most * 2 / 3; most = menu_wide;
        if (n > 1 && (high_ - 8 - BOARD_TOP - BOARD_BIG) / (n - 1) < 21) menu_step = (high_ - 8 - BOARD_TOP - BOARD_BIG) / (n - 1);
    }
    // on a page the first word stands level with the first line of the text
    else if (panel) { menu_top = (text_over() + LETTER_HIGH) / 2 / pair; if (menu_top < 8) menu_top = 8; }
    menu_left = wide_ * 9 / 100; if (menu_left < 34) menu_left = 34;
    // WHERE IS MY EYE is long: all words of such a menu get so much smaller that the longest one ends before the ring. (The
    // measure is the ring, whoever stands there now, or the words would change their size with each face.)
    big_part = 256; if (!panel && fine_wide >= 1200) {
        u64 free_ = (fine_wide - DIAL_ROOM) / 2 - menu_left; if (most > free_) big_part = free_ * 256 / most;
    }
    picture_size = 0; right_col = col_of(menu_left + most + 14);
    if (board() && right_col < 53 && columns > 150) right_col = 53;
    if (right_col + 40 > columns) right_col = columns - 40;
    picture_left = wide_; if (panel != PANEL_EYE) eye_part = 0;
    // the eye always stays; the text at the right stands between it and the menu
    if (gaze_place()) picture_left = (eye_x - ring_wide) / 2 - 8;
    else if (!panel && !peek_on && look_picture && look_picture < 3 && menu_left + most + 300 < wide_ && high_ > 200) {
        picture_size = 230;
        if (high_ - 44 < 230) picture_size = high_ - 44;
        picture_x = (menu_left + most + wide_) / 2; picture_y = high_ / 2;
        picture_left = picture_x - picture_size * 58 / 100;
    }
    // Gather's line goes through the middle of its picture, and half the picture's height is its measure. Without a picture it's
    // far away, and nothing drifts.
    unit = high_; line_x = fine_wide * 4; line_y = 0;
    if (picture_size) {
        unit = picture_size * 100 / 64; line_x = picture_x * 2; line_y = picture_y * 2;
    }
    // the wind takes the eye's far corner
    if (gaze_on) { unit = floor_line / 2; line_x = eye_x + eye_wide * 60 / 100; line_y = eye_y; }
}
// word_x: where a word begins, from the left.
u64 word_x(u64 i) { return menu_left + i * 0; }
// word_y: how high a word stands. The chosen one is bigger, so those below it stand lower.
u64 word_y(u64 i)
{
    if (i == on && i) return menu_top + i * menu_step + 4 - 2 * board();
    if (i > on) return menu_top + (i - 1) * menu_step + big_room();
    return menu_top + i * menu_step;
}

// word_part: a big word, "big_part" of its full size: each dot asks the letter's picture what stands there. Its foot stays where
// it would be.
void word_part(u8 *t, u64 x, u64 y, u64 word)
{
    x = x * 2; y = y * 2 + (56 * (256 - big_part) >> 8);
    for (u64 k = 0; t[k]; k++) {
        u64 letter = letter_of(t[k]); if (letter == length(letter_names())) { x = x + 28 * big_part / 256; continue; }
        u64 w = letter_wide[letter] * 2 * big_part / 256;
        for (u64 b = 0; b < LETTER_ROWS * 2 * big_part / 256; b++) for (u64 a = 0; a < w; a++)
            if (glyph_half(letter, a * 256 / big_part, b * 256 / big_part)) form_grain((x + a) * 16 + 8, (y + b) * 16 + 8, word,
                128);
        x = x + w + 8 * big_part / 256;
    }
}
// word_dots: one big word at x, y, as homes for grains.   word_small: the same, half as big: one grain for each dot of a letter.
void word_dots(u8 *t, u64 x, u64 y, u64 word)
{
    for (u64 k = 0; t[k]; k++) {
        u64 letter = letter_of(t[k]);
        if (letter == length(letter_names())) {
            x = x + 14; continue;
        }
        glyph(letter, x, y, word, 256); x = x + letter_wide[letter] + 4;
    }
}
// word_small: a word that isn't chosen, in small letters of sand.
void word_small(u8 *t, u64 x, u64 y, u64 word)
{
    x = x * 2; y = y * 2;
    for (u64 k = 0; t[k]; k++) {
        u64 letter = letter_of(t[k]); if (letter == length(letter_names())) { x = x + 14; continue; }
        for (u64 b = 0; b < LETTER_ROWS; b++) for (u64 a = 0; a < letter_wide[letter]; a++) if (letter_dot(letter, a,
            b)) form_grain((x + a) * 16 + 8, (y + b) * 16 + 8, word, 128);
        x = x + letter_wide[letter] + 5;
    }
}
// word_middle: a word in between: each dot of a letter is one and a third dots wide. For the page you're on, in SETTINGS.
void word_middle(u8 *t, u64 x, u64 y, u64 word)
{
    x = x * 2; y = y * 2;
    for (u64 k = 0; t[k]; k++) {
        u64 letter = letter_of(t[k]); if (letter == length(letter_names())) { x = x + 18; continue; }
        u64 w = letter_wide[letter] * 4 / 3;
        for (u64 b = 0; b < LETTER_ROWS * 4 / 3; b++) for (u64 a = 0; a < w; a++)
            if (glyph_half(letter, a * 3 / 2, b * 3 / 2)) form_grain((x + a) * 16 + 8, (y + b) * 16 + 8, word, 128);
        x = x + w + 6;
    }
}
// diamond_dots: the small diamond in front of the word you are on. Its grains belong to "word" 200.
void diamond_dots()
{
    u64 x = word_x(on) - 24; u64 y = word_y(on) + 14 - 4 * board();
    for (u64 b = 0; b < 15; b++) for (u64 a = 0; a < 15; a++) {
        u64 da = 7 - a;
        if (a > 7) da = a - 7;
        u64 db = 7 - b;
        if (b > 7) db = b - 7;
        if (da + db < 8 && da + db != 5) form_dot(x + a - 7, y + b - 7, DIAMOND);
    }
}
// menu_dots: the homes of all words, and of the diamond. word_from: where the homes of each word begin in the list.
enum { WORDS_MOST = 32 };
u64 tabs_dots(u64 n);                                      // further down: lantern/sets/board.c
u64 word_from[42];
u64 menu_dots(u64 mark)
{
    if (!form_start()) return 0;
    for (u64 i = 0; i < menu_items && i < WORDS_MOST; i++) {
        item(i); word_from[i] = new_count;
        if (i == on && board()) word_middle(row_word, word_x(i), word_y(i), i);
        else if (i == on && big_part < 256) word_part(row_word, word_x(i), word_y(i), i);
        else if (i == on) word_dots(row_word, word_x(i), word_y(i), i);
        else word_small(row_word, word_x(i), word_y(i), i);
    }
    u64 n = menu_items; if (n > WORDS_MOST) n = WORDS_MOST;
    if (board()) n = tabs_dots(n);                         // (the tabs are words too, behind the pages)
    word_from[n] = new_count; if (mark && n) diamond_dots();
    word_from[n + 1] = new_count; shadow_words(); return n + 1;
}
// words_move: you went to another word. Only the words and the diamond move, quickly and without a hit; the picture stays. Each
// word keeps its own grains.
// The one that gets bigger takes some from the spare ones, the one that gets smaller gives some back.
void words_move(u64 mark)
{
    u64 n = menu_dots(mark); if (!n) return;
    fly_start(1, flight_time * 2 / 5); words_fly = 1; u64 next_[42]; for (u64 i = 0; i < n; i++) next_[i] = word_from[i];
    for (u64 i = 0; i < grains; i++) {
        u64 w = grain_word[i]; if (w > DIAMOND || !grain_tone[i]) continue;
        if (w == DIAMOND) w = n - 1;
        if (w < n && next_[w] < word_from[w + 1]) {
            u64 k = next_[w]; next_[w] = next_[w] + 1;
            send(i, new_x[k], new_y[k], new_word[k], 255, 128, 0);
            grain_limit[i] = (u8)even(new_x[k] >> 4, new_y[k] >> 4);
        }
        else grain_tone[i] = 0;                            // spare now
    }
    u64 w = 0; for (u64 i = 0; i < grains && w < n; i++) {
        while (w < n && next_[w] >= word_from[w + 1]) w++;
        if (w < n && !grain_tone[i]) {
            u64 k = next_[w]; next_[w] = next_[w] + 1;
            send(i, new_x[k], new_y[k], new_word[k], 255, 128, 0);
            grain_limit[i] = (u8)even(new_x[k] >> 4, new_y[k] >> 4);
        }
    }
}
