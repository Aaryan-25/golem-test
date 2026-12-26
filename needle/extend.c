// needle/extend.c: what Needle and its extensions have in common
// scripts: golem/tools.c golem/play.c golem/screen.c golem/ears.c golem/files.c
//
// An extension is a small program that Needle opens. It gets a copy of this script and of those named above, and
// can use everything in them. If it needs more, it has a line like that too (needle/extensions/build.c). There are two kinds, and
// one script may be both:
//   a command             void extension(u8 *words)            runs when you ask for it, and is gone again
//   one that stays        void touch(u64 when, u64 what)       is there as long as a text is open. Needle calls it at the moments that
//                                                              its first lines name behind "touches:" (see needle/extensions/keys.c)

u8 *text; u64 text_length, text_room;      // the open text: where it is, how long, and how long it may become
u64 at;                                    // where the cursor is in it (0 = at the very start)
u64 editing;                               // 1 = there is an open text, 0 = the extension was started from the command screen

// THE MOMENTS ("when"), and what "what" is then:
//   WHEN_OPEN     a text was opened (or it was changed so much that you'd better start again)
//   WHEN_KEY      a key was pressed: what = the key.            skip() = Needle does nothing with it
//   WHEN_LINE     a line is drawn: what = its number.           margin("...") = this stands to the left of it
//   WHEN_BAR      the bottom line is drawn.                     bar("...") = add this to it
//   WHEN_SAVE     the text has to be saved.                     saved() = it's done
//   WHEN_LEAVE    you leave, and the text isn't saved.          skip() = stay
//   WHEN_CHANGE   the text was changed: see change_at, change_old, change_old_size and change_new_size below
//   WHEN_ACTION   one of its own keys, or its row in the menu: what = 1 for the first "key:" line, 2 for the second ...
//   WHEN_ANSWER   you answered its question: what = the key; or, for words: 1 = they are in answer(), 0 = just Enter, 2 = Esc
//   WHEN_SETTINGS one of its settings was changed
//   WHEN_TICK     ("touches: tick") a second went by without a key: what = how many seconds already
//   WHEN_CLOSE    the text is going to be closed
//   WHEN_END      ("touches: end") it goes out of memory: give back what you took
//   WHEN_LOOK     a line is drawn, and you may say how its letters look: what = where it starts in the text.   paint(3, BOLD) = its fourth letter
//   WHEN_LEFT, WHEN_RIGHT     a panel beside the text: what = 0: how wide should it be?   how_wide(30)   (0 = not there now)
//                 what = 1, 2 ...: what stands in this row of it?   panel("...", TURNED_ROUND)
//   WHEN_DRAWN    ("touches: drawn") the screen was just drawn: what = the first row that is new, + 256 times the row after the last one,
//                 + 65536 if the bottom line is new too. For one that puts something over the letters (crt)
//   WHEN_POINTER  ("touches: pointer") the pointer moves about, or you moved something of yours. About 100 times a second. what = where it points: x, + 65536 times y (in dots),
//                 + 4294967296 if it is on the screen now.   skip() = I draw the pointer myself, and I'm still busy
//                 what = 0: Needle is about to draw. Put everything back as it was. Nothing else may be done at this moment (see needle/own/bigspider.c) before() says whether it's before Needle's own work or after it, for one that wants
//                 both ("touches: key before, key after").
enum { WHEN_NOTHING = 0, WHEN_OPEN = 1, WHEN_KEY = 2, WHEN_LINE = 3, WHEN_BAR = 4, WHEN_SAVE = 5, WHEN_LEAVE = 6, WHEN_CHANGE = 7,
    WHEN_ACTION = 8, WHEN_ANSWER = 9, WHEN_SETTINGS = 10, WHEN_END = 11, WHEN_BEGIN = 12, WHEN_TICK = 13, WHEN_CLOSE = 14,
    WHEN_LOOK = 15, WHEN_LEFT = 16, WHEN_RIGHT = 17, WHEN_DRAWN = 18, WHEN_POINTER = 19 };
enum { PLAIN = 0, BOLD = 1, DIM = 2, TURNED_ROUND = 3 };

// THE NOTE that goes along each time, and comes back with what the extension did. The numbers say how far into it each thing is.
u8 *note;
enum {
    NOTE_SIZE = 4096, NOTE_TEXT = 8, NOTE_LENGTH = 16, NOTE_ROOM = 24, NOTE_AT = 32, NOTE_EDITING = 40, NOTE_PLAY = 48,
        NOTE_WHEN = 56, NOTE_WORDS = 64,
    NOTE_WHAT = 512, NOTE_NAME = 520, NOTE_CHANGED = 528, NOTE_WANT = 536, NOTE_CHANGE_AT = 544, NOTE_OLD = 552,
        NOTE_OLD_SIZE = 560, NOTE_NEW_SIZE = 568,
    NOTE_WAS = 576, NOTE_WAS_SIZE = 584, NOTE_SETTINGS = 592, NOTE_SKIP = 600, NOTE_MARK_FROM = 608, NOTE_MARK_TO = 616,
        NOTE_AFTER = 624, NOTE_BY = 632, NOTE_PEEK = 688, NOTE_PEEK_SIZE = 696, NOTE_PEEK_AT = 704,
    NOTE_MARGIN = 640, NOTE_TELL = 768, NOTE_QUESTION = 1024, NOTE_BAR = 1280,
    NOTE_LOOK = 2048, NOTE_ROW = 3072, NOTE_ROW_LOOK = 3400, NOTE_WIDE = 3408, NOTE_PLAIN = 3416, NOTE_NARROW = 3424,
        NOTE_WRAP = 3432, NOTE_HIDE = 3440, NOTE_HIDE_COUNT = 3448, NOTE_REDRAW = 3456,
    NOTE_LINE = 3464, NOTE_KEYS = 3472, NOTE_KEY_COUNT = 3480, NOTE_MARKED = 3488, NOTE_LINES = 3496, NOTE_LIST = 3504,
        NOTE_HOLD = 3512, NOTE_FROM = 3520, NOTE_TO = 3528, NOTE_AGAIN = 3536,
    // what it shows goes onto a page, for Lantern (golem/screen.c)
    NOTE_PAGE = 3600, NOTE_PAGE_LENGTH = 3608, NOTE_PAGE_KNOWN = 3616
};
// What an extension can ask Needle to do when it's finished: save, ask you for words, ask you for one key, leave the text.
enum { WANT_SAVE = 1, WANT_WORDS = 2, WANT_KEY = 3, WANT_LEAVE = 4, WANT_LIST = 5, WANT_GO = 6, WANT_BUILD = 7, WANT_TRY = 8 };

// note_write: put where the text lies, how long it is and where you are onto the note that Needle and the extension share.
void note_write()
{
    put64((u64)note + NOTE_TEXT, (u64)text); put64((u64)note + NOTE_LENGTH, text_length); put64((u64)note + NOTE_ROOM, text_room);
    put64((u64)note + NOTE_AT, at); put64((u64)note + NOTE_EDITING, editing);
}
// note_read: take the same from the note, because the other side may have changed it.
void note_read()
{
    text = (u8 *)get64((u64)note + NOTE_TEXT); text_length = get64((u64)note + NOTE_LENGTH);
    text_room = get64((u64)note + NOTE_ROOM); at = get64((u64)note + NOTE_AT); editing = get64((u64)note + NOTE_EDITING);
}

// line_start and line_end: from a place in the text, go back to the start of its line, or on to its end.
u64 line_start(u64 p) { while (p > 0 && text[p - 1] != '\n') p--; return p; }
// line_end: where the line ends that p stands in.
u64 line_end(u64 p) { while (p < text_length && text[p] != '\n') p++; return p; }

// put_short: copy a text, but never more than so many letters.
void put_short(u8 *to, u8 *t, u64 most) { u64 n = length(t); if (n > most) n = most; copy(to, t, n); to[n] = 0; }

// ---- What an extension can do
//
// change_text: at
// "place", take "remove" letters away, and put n letters of t there. The cursor moves along. 0 = there's no room.
// Always change the text with this one (or put_in_text): it keeps the text as it was for a moment, so Needle can see what
// changed, and put it back if this extension never said that it touches the text.
u64 change_text(u64 place_, u64 remove, u8 *t, u64 n)
{
    if (!editing || place_ + remove > text_length || text_length - remove + n + 8 > text_room) return 0;
    if (!get64((u64)note + NOTE_WAS)) {
        u8 *was = take(text_length + 1); if (!was) return 0;
        copy(was, text, text_length); put64((u64)note + NOTE_WAS, (u64)was); put64((u64)note + NOTE_WAS_SIZE, text_length);
    }
    copy(text + place_ + n, text + place_ + remove, text_length - place_ - remove); copy(text + place_, t, n);
    text_length = text_length - remove + n;
    if (at >= place_ + remove) at = at - remove + n; else if (at > place_) at = place_ + n;
    return 1;
}
// put_in_text: put a text in at the cursor, as if you had typed it.
u64 put_in_text(u8 *t) { return change_text(at, 0, t, length(t)); }

// WHEN_CHANGE: at which place, which letters were there (and how many), and how many are there now.
// change_at: at which place the text was changed.
u64 change_at() { return get64((u64)note + NOTE_CHANGE_AT); }
// change_old: what stood there before the change.
u8 *change_old() { return (u8 *)get64((u64)note + NOTE_OLD); }
// change_old_size: how many letters that were.
u64 change_old_size() { return get64((u64)note + NOTE_OLD_SIZE); }
// change_new_size: how many letters stand there now.
u64 change_new_size() { return get64((u64)note + NOTE_NEW_SIZE); }
// change_by: which extension did it ("needle" = you typed it)
u8 *change_by() { return (u8 *)get64((u64)note + NOTE_BY); }

// mark: show the letters from one place up to another turned round, dark on light ("touches: mark"). mark(0, 0) = nothing any
// more.
void mark(u64 from, u64 to) { put64((u64)note + NOTE_MARK_FROM, from); put64((u64)note + NOTE_MARK_TO, to); }
// peek: while a question for one key is open, show another text instead of the open one, from this place on. Nothing is changed
// by it.
void peek(u8 *t, u64 n, u64 from)
{
    put64((u64)note + NOTE_PEEK, (u64)t); put64((u64)note + NOTE_PEEK_SIZE, n); put64((u64)note + NOTE_PEEK_AT, from);
}

// file_name: the open file
u8 *file_name() { return (u8 *)get64((u64)note + NOTE_NAME); }
// is_changed: is there something that isn't saved yet? 1 = yes.
u64 is_changed() { return get64((u64)note + NOTE_CHANGED); }
// saved: say that the text is saved, so nobody asks when you leave.
void saved() { put64((u64)note + NOTE_CHANGED, 0); }
// before: is it called before the thing happens (or after it)?
u64 before() { return !get64((u64)note + NOTE_AFTER); }
// hold_keys(1): from now on every key comes to you first, and the others only get what you don't skip. hold_keys(0): that's over.
// hold_keys: 1 = from now on every key comes to you first. 0 = that's over.
void hold_keys(u64 on) { put64((u64)note + NOTE_HOLD, on); }
// skip: Needle itself shouldn't do its own part this time: the extension did it.
void skip() { put64((u64)note + NOTE_SKIP, 1); }
// tell: a few words on the bottom line
void tell(u8 *t) { put_short(note + NOTE_TELL, t, 200); }
// margin: what stands in front of this line, such as its number.
void margin(u8 *t) { put_short(note + NOTE_MARGIN, t, 40); }
// bar: add something to the line at the bottom.
void bar(u8 *t) { put_short(note + NOTE_BAR, t, 200); }
// Ask Needle for something. It's done after "touch" has ended. A touch may never wait for a key itself: ask, and the answer comes
// with WHEN_ANSWER. One that doesn't come back within about 10 seconds counts as frozen.
// please_save: ask Needle to save this text.
void please_save() { put64((u64)note + NOTE_WANT, WANT_SAVE); }
// please_leave: ask Needle to close the text, as with Esc.
void please_leave() { put64((u64)note + NOTE_WANT, WANT_LEAVE); }
// ask_words: ask you for some words. The answer comes later, with the moment WHEN_ANSWER.
void ask_words(u8 *question) { put_short(note + NOTE_QUESTION, question, 200); put64((u64)note + NOTE_WANT, WANT_WORDS); }
// ask_key: ask you for one key.
void ask_key(u8 *question) { put_short(note + NOTE_QUESTION, question, 200); put64((u64)note + NOTE_WANT, WANT_KEY); }
// ask_list: a list to choose from, one row for each line of t. You can type to search in it. The answer is the number of the row
// (0 = none).
// t has to stay in memory until the answer has come.
void ask_list(u8 *title, u8 *t)
{
    put_short(note + NOTE_QUESTION, title, 200); put64((u64)note + NOTE_LIST, (u64)t); put64((u64)note + NOTE_WANT, WANT_LIST);
}
// please_go: leave this text (it asks if it isn't saved), and open that one, at this line (0 = where it opens by itself). If it's
// this same text, only the cursor goes there.   please_build: save, and build what was changed.
void please_go(u8 *name, u64 line)
{
    put_short(note + NOTE_QUESTION, name, 200); put64((u64)note + NOTE_LINE, line); put64((u64)note + NOTE_WANT, WANT_GO);
}
// please_build: ask Needle to build the script that is open.
void please_build() { put64((u64)note + NOTE_WANT, WANT_BUILD); }
// please_try: is the open text an extension that is switched on? Then build it and run it, without showing anything. What it said
// comes with WHEN_ANSWER, in tried() (what = 1). The text is only there until you come back, so copy it.
void please_try() { put64((u64)note + NOTE_WANT, WANT_TRY); }
// tried: what came out of trying a script (live).
u8 *tried() { return (u8 *)get64((u64)note + NOTE_LIST); }
// press: press these keys, one after the other, as if you did it (numbers, as in golem/screen.c).
void press(u64 *t, u64 n) { put64((u64)note + NOTE_KEYS, (u64)t); put64((u64)note + NOTE_KEY_COUNT, n); }
// paint: how letter number i of this line is to look: plain, bold, dim or marked.
void paint(u64 i, u64 how) { if (i < 1000) note[NOTE_LOOK + i] = (u8)how; }
// panel: this row of the strip beside the text.
void panel(u8 *t, u64 how) { put_short(note + NOTE_ROW, t, 300); put64((u64)note + NOTE_ROW_LOOK, how); }
// how_wide: how many letters wide that strip should be.
void how_wide(u64 n) { put64((u64)note + NOTE_WIDE, n); }
// redraw: draw everything again: something in a panel changed
void redraw() { put64((u64)note + NOTE_REDRAW, 1); }
// marked: 1 = some letters are marked now
u64 marked() { return get64((u64)note + NOTE_MARKED); }
// marked_from: which letters are marked: from here ...
u64 marked_from() { return get64((u64)note + NOTE_FROM); }
// marked_to: which letters are marked: ... up to there.
u64 marked_to() { return get64((u64)note + NOTE_TO); }
// draw_again: draw the line with this place in it once more (what stands to the left of it has changed).
void draw_again(u64 place_) { put64((u64)note + NOTE_AGAIN, place_ + 1); }
// lines_shown: how many lines of the screen the text has
u64 lines_shown() { return get64((u64)note + NOTE_LINES); }
// How the text is shown ("touches: view"). It stays like that until you say something else.
//   only_text(1): nothing but the text, no bar and no panels.   narrow(70): so many letters wide, in the middle (0 = all of it)
//   wrap(1): long lines go on in the next row, at a word; wrap(2): at any letter; wrap(0): they run off the screen
//   hide(t, n): don't show these lines. t has two numbers for each piece: where it starts (a line's start), and the start of the line after it
// only_text: show nothing but the text.
void only_text(u64 on) { put64((u64)note + NOTE_PLAIN, on); }
// narrow: make the text itself narrower (writing).
void narrow(u64 n) { put64((u64)note + NOTE_NARROW, n); }
// wrap: what to do with long lines: 0 nothing, 1 break between words, 2 break anywhere.
void wrap(u64 how) { put64((u64)note + NOTE_WRAP, how); }
// hide: which pieces of the text aren't shown (fold): a list of beginnings and ends.
void hide(u64 *t, u64 n) { put64((u64)note + NOTE_HIDE, (u64)t); put64((u64)note + NOTE_HIDE_COUNT, n); redraw(); }
// answer: the words you gave as an answer.
u8 *answer() { return note + NOTE_WORDS; }

// setting: what one of its settings is now. They lie in the note's text as lines NAME = VALUE.
u8 setting_now[80];
u8 *setting(u8 *name)
{
    u8 *p = (u8 *)get64((u64)note + NOTE_SETTINGS); u64 n = length(name); setting_now[0] = 0;
    while (p && *p) {
        if (starts(p, name) && starts(p + n, (u8 *)" = ")) {
            p = p + n + 3; u64 k = 0; while (p[k] && p[k] != '\n' && k < 79) { setting_now[k] = p[k]; k++; } setting_now[k] = 0;
            return setting_now;
        }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    return setting_now;
}
// setting_is: does this setting have that value?
u64 setting_is(u8 *name, u8 *value) { return same(setting(name), value); }
// number_in: the number at the beginning of a text.
u64 number_in(u8 *t) { u64 n = 0; while (is_number(*t)) { n = n * 10 + *t - '0'; t++; } return n; }
// setting_number: a setting that is a number.
u64 setting_number(u8 *name) { return number_in(setting(name)); }

// recent: the texts you had open last: number 0 is the last one, 1 the one before ... (not the one that is open now). The
// extension reopen writes them down, each line a name, a | and where the cursor was. 0 = there are no more.
// recent_file: the file with that list.
u8 *recent_file() { return (u8 *)"extensions\\places.txt"; }
// same_path: the same file? Capitals don't matter, and / is the same as \.
u64 same_path(u8 *a, u8 *b)
{
    while (*a && *b) {
        u64 x = lower(*a); u64 y = lower(*b); if (x == '/') x = '\\'; if (y == '/') y = '\\'; if (x != y) return 0; a++; b++;
    }
    return *a == *b;
}
// recent: the text you had open so many texts ago. 0 = there's none.
u64 recent(u8 *to, u64 number)
{
    u8 *t = read_file(recent_file()); u8 *p = t; to[0] = 0;
    while (p && *p) {
        u64 n = 0; while (p[n] && p[n] != '|' && p[n] != '\n') { if (n < 200) to[n] = p[n]; n++; }
        if (n > 200) n = 200;
        to[n] = 0; while (*p && *p != '\n') p++;
        if (*p) p++;
        if (!n || (editing && file_name() && same_path(to, file_name()))) continue;
        if (!number) { give(t); return 1; }
        number--;
    }
    give(t); to[0] = 0; return 0;
}

// ---- Around every extension
// extension_begin and extension_end: find the screen, the files and the note; and at the end, tidy up. (Needle adds the few lines
// that call them: see "the ends" in needle/extensions/build.c.)
u64 extension_begin(u64 handle, u64 table)
{
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88); screen_join();
    if (!files_start()) return 0;
    note = (u8 *)get64(me + 56); if (get32(me + 48) != NOTE_SIZE || !note || !same_bytes(note, (u8 *)"NEEDLE-Y", 8)) return 0;
    play = get64((u64)note + NOTE_PLAY);
    page_text = (u8 *)get64((u64)note + NOTE_PAGE);
    if (page_text) { page_length = get64((u64)note + NOTE_PAGE_LENGTH); page_on = 1; put64((u64)note + NOTE_PAGE_KNOWN, 1); }
    return 1;
}
// extension_words: what you typed behind the extension's command.
u8 *extension_words() { return note + NOTE_WORDS; }
// extension_end: give everything back that the extension took from the firmware. The page it wrote goes back to Needle.
u64 extension_end()
{
    // (0 = it needed the plain screen)
    put64((u64)note + NOTE_PAGE, (u64)page_text); put64((u64)note + NOTE_PAGE_LENGTH, page_length);
    if (key_timer) ask(boot, 112, key_timer, 0, 0, 0, 0, 0);
    rest_end();
    files_end();                                          // (both parts of the pendrive)
    return 0;
}
