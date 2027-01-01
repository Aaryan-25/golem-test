// lantern/menu/menu.c: the menu: lantern.txt, and how it's read
// (It goes on in lantern/menu/place.c, lantern/menu/face.c.)
//
// The menu: which words there are, what they do, and where their dots are
//
// THE CONFIG FILE. Everything about Lantern stands in one text on the pendrive, lantern\lantern.txt: the menus, the words, what
// each word does, what the text box may run, and how everything looks (the lines with "set"). Its first lines explain how. Change
// it in any editor; Lantern reads it each time it opens. SETTINGS only changes the lines with "set" in this same file. If there
// is no such file, Lantern writes one, as it was made.
//
// A new Lantern can bring new words. So that they reach you too, there is a line "made" with a number, worked out from all the
// words. While you haven't changed a word, the number fits, and the words of the new Lantern are used. As soon as you change one,
// all words are yours, and stay as they are.

u8 *menu_text;                                             // the whole menu text
enum { MENU_ROOM = 60000 };

// built_in_menu: the file as it was made.
// txt: add one line to the menu that is being made.
void txt(u8 *line) { add(menu_text, line); add(menu_text, (u8 *)"\n"); }
// built_in_menu: the menu that Lantern has in itself, as the text of lantern.txt. It's used when you have none, or when yours
// can't be read.
void built_in_menu()
{
    menu_text[0] = 0;
    txt((u8 *)"# lantern.txt: everything about Lantern. Change it as you like and save it; Lantern reads it each time it opens.");
    txt((u8 *)"#");
    txt((u8 *)"# menu NAME            a menu. The first one is where Lantern starts");
    txt((u8 *)"# word WORD | WHAT | EXPLANATION     one big word in it. WORD: capital letters, digits, - and .");
    txt((u8 *)"# word WORD | WHAT | EXPLANATION | FACE   and who stands beside it, also in the menu behind it: circle (the eye), pig, matsya, moon, own, none");
    txt((u8 *)"# WHAT can be:  any command (check)   ?report  asks for the rest first   !files  Needle does it   ! alone  where you type   !last  your last text");
    txt((u8 *)"#               >NAME  another menu   =  the settings   flip  black and white   @auto  auto on or off   @info   @eye   @alert WORDS   @feel WORD   @notice   @turn");
    txt((u8 *)"# bar needle           what the text box can run: needle = everything, golem = only Golem's commands, search = nothing, it only finds");
    txt((u8 *)"# set NAME VALUE       how Lantern looks: at the end of this file");
    txt((u8 *)"");
    txt((u8 *)"bar needle");
    txt((u8 *)"");
    // The three words, and no more (his plan, 26 Dec 2026: notes/PLAN-26DEC.md). Each has a face of its own. What MANTLE OF LIES
    // opens is written by lantern/menu/rooms.c.
    txt((u8 *)"menu MAIN");
    txt((u8 *)"word WHERE IS MY EYE | >WHERE IS MY EYE | who talks to whom, your files and texts, and how this PC is | circle");
    txt((u8 *)"word MANTLE OF LIES | >ROOMS | whole pretend PCs behind walls: start one, save it, throw it away | pig");
    txt((u8 *)"word SIMPLE TRICK | >SIMPLE TRICK | updates, Wi-Fi, settings, and switching off | matsya");
    txt((u8 *)"");
    // (Not words any more since Lantern 34, but you can still type them: task, check, photo, net. Automatic updates: SETTINGS.)
    txt((u8 *)"menu WHERE IS MY EYE");
    txt((u8 *)"word EYE | eye | who talks to whom, and what hangs on what");
    txt((u8 *)"word NEEDLE | ! | type commands, write, build; Esc brings Lantern back");
    txt((u8 *)"word FILES | !files | everything on the pendrive");
    txt((u8 *)"word HEALTH | health | is this PC fine, and Golem too?");
    txt((u8 *)"word LOG | log | what tasks and updates did, and when");
    txt((u8 *)"word INFO | @info | the guide: everything explained, with links");
    txt((u8 *)"");
    txt((u8 *)"menu SIMPLE TRICK");
    txt((u8 *)"word UPDATE | update | fetch what is new, now");
    txt((u8 *)"word WIFI | %wifi | the networks around: choose yours, type its password");
    txt((u8 *)"word BLUETOOTH | %blue | your headphones, and what else is around");
    txt((u8 *)"word SETTINGS | = | Wi-Fi, brightness, sound, how Lantern looks, updates");
    txt((u8 *)"word INSTALL | install pendrive | Golem onto a pendrive of its own. That one is emptied; it asks first");
    txt((u8 *)"word REPORT | ?report  | write something to Claude; it goes to golem-reports");
    txt((u8 *)"word POWER | >POWER | sleep, restart, or switch off");
    txt((u8 *)"");
    txt((u8 *)"menu POWER");
    txt((u8 *)"word SLEEP | sleep | dark and at rest, until you press a key");
    txt((u8 *)"word RESTART | restart | start again");
    txt((u8 *)"word SHUT DOWN | off | switch the laptop off");
}

// menu_file: where your own menu and settings lie.
u8 *menu_file() { return (u8 *)"lantern\\lantern.txt"; }

// line_after: the start of the next line.   word_here: is this line about "what" (menu, word)? Then the place behind it, or 0.
u8 *line_after(u8 *p) { while (*p && *p != '\n') p++; if (*p) p++; return p; }
// word_here: does the line at p begin with this word? Then the answer is the place behind it, else 0.
u8 *word_here(u8 *p, u8 *what)
{
    while (*p == ' ' || *p == 9) p++;
    if (!starts(p, what)) return 0;
    p = p + length(what);
    if (*p != ' ' && *p != 9) return 0;
    while (*p == ' ' || *p == 9) p++;
    return p;
}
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
u64 menu_find(u8 *name)
{
    u64 n = 0; u8 t[64];
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"menu");
        if (w) {
            piece_of(t, w, 60);
            if (same(t, name)) return n;
            n++;
        }
    }
    return 99;
}

// menu_row: get row i of menu m into these four. 0 = there is no such row.
u8 row_word[64]; u8 row_does[200]; u8 row_says[200]; u8 row_face[24];
// auto_is_off: did you switch auto off? (carapace/updates/auto.c leaves this note.)
u64 auto_is_off() { return exists((u8 *)"golem\\auto-off"); }
// menu_row: read the i-th word of menu number m into row_word, row_does, row_says and row_face. 0 = there's no such word.
u64 menu_row(u64 m, u64 i)
{
    u64 menu_ = 0; u64 seen = 0; row_word[0] = 0; row_does[0] = 0; row_says[0] = 0; row_face[0] = 0;
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        if (word_here(p, (u8 *)"menu")) { menu_++; if (menu_ > m + 1) return 0; continue; }
        u8 *w = word_here(p, (u8 *)"word"); if (!w || menu_ != m + 1) continue;
        if (seen < i) { seen++; continue; }
        w = piece_of(row_word, w, 20); w = piece_of(row_does, w, 180); w = piece_of(row_says, w, 180);
        piece_of(row_face, w, 20);
        for (u64 k = 0; row_word[k]; k++) if (row_word[k] >= 'a' && row_word[k] <= 'z') row_word[k] = (u8)(row_word[k] - 32);
        if (starts(row_does, (u8 *)"?")) add(row_does, (u8 *)" ");       // room between the command and what you type
        if (same(row_does, (u8 *)"@auto")) {
            if (auto_is_off()) add(row_word, (u8 *)" IS OFF"); else add(row_word, (u8 *)" IS ON");
        }
        return 1;
    }
    return 0;
}
// menu_count: how many words this menu has.
u64 menu_count(u64 m) { u64 n = 0; while (menu_row(m, n)) n++; return n; }

// menu_load: your file, or the built-in one. If your file has a line Lantern doesn't understand, "trouble" says which; if there
// is no menu with a word in it at all, the built-in one is used. (Lines with "key" did something in Lantern 16 and older. Now
// every letter goes to the search bar.)
u8 trouble[200];
// words_number: a number worked out from all the lines with menu, word and bar: it's another one as soon as one letter is
// different.
u64 words_number(u8 *t)
{
    u64 h = 7;
    for (u8 *p = t; *p; p = line_after(p)) if (word_here(p, (u8 *)"menu") || word_here(p, (u8 *)"word")
        || word_here(p, (u8 *)"bar")) {
        u8 *q = p;
        while (*q && *q != '\n' && *q != 13) {
            h = (h ^ *q) * 0x100000001b3; q++;
        }
        h = h + 1;
    }
    return h >> 20;
}
// made_number: for which version of the menu a lantern.txt was written. A smaller number means: the built-in one has changed
// since.
u64 made_number(u8 *t)
{
    u64 n = 0;
    for (u8 *p = t; *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"made");
        if (w) while (is_number(*w)) {
            n = n * 10 + *w - '0'; w++;
        }
    }
    return n;
}
u64 words_yours;                                           // 1 = you changed the words
u64 fell_back;                                             // 1 = there is a file of yours, but it couldn't be used
u8 *set_lines;  // the file as it was read, for its lines with "set" (settings.c takes them from here)
void rooms_menu();                                         // further down: lantern/menu/rooms.c
u64 menu_read();
void rooms_cut();
u64 menu_load() { rooms_cut(); u64 went = menu_read(); if (went) rooms_menu(); return went; }
// menu_read: read lantern.txt. If it's missing, broken or too big, the built-in menu comes instead, and Lantern says so.
u64 menu_read()
{
    trouble[0] = 0; words_yours = 0; if (!menu_text) menu_text = take(MENU_ROOM);
    if (!menu_text) return 0;
    give(set_lines); set_lines = read_file(menu_file()); u8 *t = set_lines; fell_back = 0;
    // (some editors on Windows put three odd letters in front)
    if (t && t[0] == 0xef && t[1] == 0xbb && t[2] == 0xbf) { t[0] = ' '; t[1] = ' '; t[2] = ' '; }
    if (t && file_size > MENU_ROOM - 4000) {
        copy(trouble, (u8 *)"lantern.txt is too long, so the built-in one is used", 53);
        words_yours = 1; fell_back = 1; built_in_menu();
        return 1;
    }
    built_in_menu(); if (!t) return 1;
    // you changed no word, and this Lantern brings others: use those
    words_yours = made_number(t) != words_number(t); if (!words_yours && words_number(menu_text) != words_number(t)) return 1;
    copy(menu_text, t, length(t) + 1); u64 line = 0;
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        line++; u8 *q = p; while (*q == ' ' || *q == 9) q++;
        if (*q == '#' || *q == '\n' || *q == 13 || !*q || word_here(p, (u8 *)"menu") || word_here(p, (u8 *)"word")
            || word_here(p, (u8 *)"key") || word_here(p, (u8 *)"bar") || word_here(p, (u8 *)"set") || word_here(p, (u8 *)"made")
            || trouble[0]) continue;
        add(trouble, (u8 *)"lantern.txt, line "); add_number(trouble, line, 0);
        add(trouble, (u8 *)": it must begin with menu, word, bar, set or #");
    }
    if (!menu_row(0, 0)) {
        copy(trouble, (u8 *)"lantern.txt has no menu with a word in it, so the built-in one is used", 71);
        fell_back = 1; built_in_menu();
    }
    return 1;
}
