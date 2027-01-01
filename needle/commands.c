// needle/commands.c: the screen where you type, and the start of Needle
// Reads a line. Needle's own commands and your extensions are done here; everything else is passed on to Golem.

// The desk: the piece of memory that Golem and Needle share. (golem/open/program.c has the other half; the numbers must be the
// same.)
enum { DESK_WANTS = 8, DESK_WAIT = 16, DESK_TYPED = 24, DESK_DO = 32, DESK_LINE = 64, DESK_HISTORY = 512, DESK_PLAY = 5200,
    DESK_PAGE = 5400, DESK_PAGE_SIZE = 5408, DESK_BACK = 5496, DESK_HAND = 5504 };
enum { WANTS_RUN = 1, WANTS_LOOK = 2, WANTS_NEW = 3, WANTS_LOOK_LATER = 7 };     // (7: nothing, only open the next program)
u8 *desk;

// open_place: menu, extensions, settings or info. If you chose something there that is a line to type, it's done as if you had
// typed it.
u64 own_command(u8 *line);
// after_files: was a command chosen in the menu while the files were open? Then it's done now, as if it had been typed.
u64 after_files(u8 *line)
{
    if (!files_line[0]) return 1;
    copy(line, files_line, length(files_line) + 1); files_line[0] = 0; return own_command(line);
}
// open_place: open one of the four pages behind Ctrl+E. If a command was chosen there, it's shown, and done as if it had been
// typed.
u64 open_place(u64 tab, u8 *line) { if (open_tabs(tab, line)) { prompt(); show_line(line); return own_command(line); } return 1; }

// own_command: is this line for Needle itself? Then do it. 0 = it's for Golem (also help, info and settings: one word leads to
// one page, wherever you type it). 1 = done. 2 = done, and there is a newer Needle
// now.
u64 own_command(u8 *line)
{
    u8 *from = line; while (*from == ' ') from++;
    // (EDIT is edit. An extension of yours may have big letters in its name, so for those it counts as you typed it)
    u8 word[256]; u8 raw[256]; u64 n = 0;
    while (from[n] && from[n] != ' ' && n < 255) { raw[n] = from[n]; word[n] = lower(from[n]); n++; }
    word[n] = 0; raw[n] = 0; u8 *rest = from + n; while (*rest == ' ') rest++;
    if (!word[0]) return 1;
    if (same(word, (u8 *)"menu")) {                        // (menu keys, menu guide: that tab)
        u64 tab = TAB_MENU; if (same(rest, (u8 *)"keys")) tab = TAB_KEYS;
        if (same(rest, (u8 *)"guide")) tab = TAB_GUIDE;    // (the chapters. guide itself opens them)
        return open_place(tab, line);
    }
    if (same(word, (u8 *)"files")) { bare_name(rest); files(rest); return after_files(line); }
    // guide: read it. A link there may ask for a command: that one is done now, as if it had been typed
    if (same(word, (u8 *)"guide")) {
        u8 words[256]; put_short(words, rest, 250); line[0] = 0;
        // (Eye asked for a page about something: afterwards it opens again, where it was)
        u64 eye_ = starts(words, (u8 *)"eye:"); if (eye_) copy(words, words + 4, length(words + 4) + 1);
        if (guide(words, line)) { prompt(); show_line(line); return own_command(line); }
        // (2: and under Eye, Lantern is open, as before: golem/open/round.c)
        if (eye_) { copy(line, (u8 *)"eye", 4); put64((u64)desk + DESK_BACK, 2); return 0; }
        return 1;
    }
    // (a group or a name behind it: it opens there)
    if (same(word, (u8 *)"extensions")) { put_short(menu_want, rest, 38); return open_place(TAB_EXTENSIONS, line); }
    if (same(word, (u8 *)"edit")) {
        if (!*rest) { files((u8 *)""); return after_files(line); }
        // "edit golem/screen.c 120" starts at line 120: is there a number behind the last space?
        u64 k = length(rest); while (k > 0 && is_number(rest[k - 1])) k--;
        u64 to = 0;
        if (k > 1 && rest[k - 1] == ' ') { for (u64 i = k; rest[i]; i++) to = to * 10 + rest[i] - '0'; rest[k - 1] = 0; }
        bare_name(rest); edit(rest, to); if (live_built) { live_built = 0; return 2; } return 1;
    }
    if (same(word, (u8 *)"build")) { if (build(rest)) return 2; return 1; }
    // (crt only works inside a text. Typed here, it's a command of Golem's)
    if (ext_on(raw) && !same(word, (u8 *)"crt")) {
        editing = 0; heads_read(); ext_run(raw, rest);
        if (go_name[0]) { page_end(); u8 to[210]; put_short(to, go_name, 200); edit(to, go_line); } return 1;
    }
    return 0;
}

// for_lantern: Lantern's search bar sent this line. Do it, and go back to Lantern. What build or an extension shows goes onto a
// page for Lantern; a text, the files and the menus need the whole screen, as always. 1 = done, and the desk says the rest. 0 =
// the line isn't for Needle.
void needle_says(u64 wants);
u64 for_lantern(u8 *line)
{
    u8 word[256]; u64 n = 0; while (line[n] && line[n] != ' ' && n < 255) { word[n] = line[n]; n++; } word[n] = 0;
    clear(); if (same(word, (u8 *)"build") || ext_on(word)) page_begin();
    u64 mine = own_command(line); if (!mine) { page_end(); return 0; }
    if (page_text && page_length) {
        put64((u64)desk + DESK_PAGE, (u64)page_text); put64((u64)desk + DESK_PAGE_SIZE, page_length);
        put64((u64)desk + DESK_HAND, 1); page_text = 0; page_on = 0;
    }
    // it had to use the plain screen
    // (start and view show a page of their own, and Esc there is enough)
    else if (page_on && !page_text && !same(word, (u8 *)"start") && !same(word, (u8 *)"view")) {
        color(TURNED); show((u8 *)" any key: back to Lantern "); color(NORMAL); key(); page_on = 0;
    }
    page_on = 0; page_end(); line[0] = 0; put64((u64)desk + DESK_BACK, 2);
    if (mine == 2) needle_says(WANTS_NEW); else needle_says(WANTS_LOOK_LATER);
    return 1;
}

// needle_says: write on the desk what we want from Golem, and tidy up. (Memory and files that we don't give back would be lost
// each time Needle closes, and it closes often.) The firmware goes back to Golem when efi_main ends.
void needle_says(u64 wants)
{
    put64((u64)desk + DESK_WANTS, wants); put64((u64)desk + DESK_TYPED, typed); live_end(); heads_end();
    give(guide_pages); guide_pages = 0;
    if (key_timer) ask(boot, 112, key_timer, 0, 0, 0, 0, 0);
    pointer_end(); rest_end();
    files_end();                                          // (both parts of the pendrive)
}

// efi_main: here Needle begins, each time it is opened. First: is there really a desk? If somebody starts needle.efi by itself,
// there is none, and it stops at once. Then: a line, and either do it or pass it on.
u64 efi_main(u64 handle, u64 table)
{
    // not a start at all: the timer of needle/extensions/live.c rings here too
    if (live_timer && handle == live_timer) { live_watch(); return 0; }
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88); screen_join();
    if (!files_start()) return 1;
    desk = (u8 *)get64(me + 56); if (get32(me + 48) < 8192 || !desk || !same_bytes(desk, (u8 *)"NEEDLE-1", 8)) return 1;
    u8 *line = desk + DESK_LINE; history = desk + DESK_HISTORY; if (get64((u64)desk + DESK_PLAY)) play = (u64)desk + DESK_PLAY;
    // it works: the note may go, and the alarm clock too
    p_looks = P_SPIDER; esc_leaves = 1; ext_check(); delete((u8 *)"needle\\trying"); alarm_clock(0);
    own_look(); prompt();
    while (1) {
        u64 how = 1;                                       // Lantern may have left a line to do at once
        if (get64((u64)desk + DESK_DO)) {
            put64((u64)desk + DESK_DO, 0); if (get64((u64)desk + DESK_BACK) && for_lantern(line)) return 0; show_line(line);
        }
        else how = read_line(line, 256, get64((u64)desk + DESK_WAIT));
        if (!how) { needle_says(WANTS_LOOK); return 0; }
        if (how == 2) { copy(line, (u8 *)"lantern", 8); show((u8 *)"\n"); }                  // Esc: back to Lantern
        // Ctrl+E: the menu
        if (how == 3) {
            esc_leaves = 0; menu_open(line); esc_leaves = 1; if (line[0]) { prompt(); show_line(line); }
        }
        u64 mine = own_command(line); if (!mine) { needle_says(WANTS_RUN); return 0; }
        line[0] = 0; if (mine == 2) { needle_says(WANTS_NEW); return 0; }
        prompt();
    }
}
