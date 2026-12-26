// needle/menu/info.c: info: short pages about everything
// These pages are about Needle itself. Each extension has a page of its own, that comes out of its script (ext_page in needle/menu/does.c).
// To change a page here, change its text, and type build.

// info_page: show page number n. (Page 0 is about this PC: Golem knows that, so it's passed on.)
void info_page(u64 n)
{
    if (n == 1) {
        color(BRIGHT); show_line((u8 *)"\n  Where you type: the command screen\n"); color(NORMAL);
        show_line((u8 *)"  You type a line, and Enter runs it. help shows all commands.");
        show_line((u8 *)"");
        show_line((u8 *)"    up, down     lines you typed before");
        show_line((u8 *)"    Ctrl+E       menu, extensions, settings, info      Esc       back to Lantern");
        show_line((u8 *)"    eye          what is attached to what, who talks to whom, whose file is it");
        show_line((u8 *)"");
        show_line((u8 *)"  When you don't type for a minute, Golem looks on GitHub for tasks and");
        show_line((u8 *)"  updates. The line above golem> says what it found.");
    }
    else if (n == 2) {
        color(BRIGHT); show_line((u8 *)"\n  Files: the file manager: files\n"); color(NORMAL);
        show_line((u8 *)"  files         opens it. files golem opens that folder");
        show_line((u8 *)"");
        show_line((u8 *)"    up, down     move           Enter          open a folder or a text");
        show_line((u8 *)"    Backspace    one folder up  left           the tree of folders");
        show_line((u8 *)"    n            new file       f   new folder");
        show_line((u8 *)"    c            copy           x   move          then go somewhere, and v puts it there");
        show_line((u8 *)"    r            rename         d   into the bin (it asks first)");
        show_line((u8 *)"    space        choose several /   search         p   pin to the first page");
        show_line((u8 *)"    Esc          leave");
        show_line((u8 *)"");
        show_line((u8 *)"  What Golem needs to start can't be deleted, moved or renamed.");
        show_line((u8 *)"  Files that aren't text (programs, pictures) can't be opened.");
    }
    else if (n == 3) {
        color(BRIGHT); show_line((u8 *)"\n  The notepad: edit FILE, or edit FILE LINE\n"); color(NORMAL);
        show_line((u8 *)"  edit golem/screen.c 120       opens it at line 120");
        show_line((u8 *)"");
        show_line((u8 *)"  By itself it only types, deletes and moves: arrows, Home, End, Page up,");
        show_line((u8 *)"  Page down. Everything else is an extension, also saving. So which other");
        show_line((u8 *)"  keys there are, depends on which extensions are on: see All keys.");
        show_line((u8 *)"");
        show_line((u8 *)"    Ctrl+E or F4      menu, extensions, settings and info");
        show_line((u8 *)"    Esc               leave (it asks if the text isn't saved)");
        show_line((u8 *)"");
        show_line((u8 *)"  On many laptops the F keys only work together with the Fn key.");
    }
    else if (n == 4) {
        color(BRIGHT); show_line((u8 *)"\n  Building: build: your changed code runs\n"); color(NORMAL);
        show_line((u8 *)"  The whole system lies on the pendrive as raw code. golem.c and needle.c");
        show_line((u8 *)"  say which scripts there are. Change one with edit, and type:");
        show_line((u8 *)"");
        show_line((u8 *)"    build            builds what you changed");
        show_line((u8 *)"    build golem      builds Golem in any case (then: restart)");
        show_line((u8 *)"    build needle     builds Needle in any case (no restart needed)");
        show_line((u8 *)"");
        show_line((u8 *)"  If there is a mistake in the code, it says in which script and line, and");
        show_line((u8 *)"  nothing changes. After a build of your own, updates wait until you type");
        show_line((u8 *)"  update. Your changed scripts are then kept in the folder mine.");
    }
    else if (n == 5) {
        color(BRIGHT); show_line((u8 *)"\n  Extensions: small scripts that change what Needle does\n"); color(NORMAL);
        show_line((u8 *)"  Some are commands: type their name. Others are there all the time while a");
        show_line((u8 *)"  text is open: save, undo, find, numbers. Ctrl+E, then Extensions shows them all.");
        show_line((u8 *)"");
        show_line((u8 *)"  They can't get in each other's way:");
        show_line((u8 *)"    - each says in its first lines which keys it has, what it touches and");
        show_line((u8 *)"      what it needs. It only gets those");
        show_line((u8 *)"    - a key that is taken: you choose another one");
        show_line((u8 *)"    - two that want to do the same thing instead of Needle: you choose one");
        show_line((u8 *)"    - what it needs is switched on with it, if you say yes");
        show_line((u8 *)"    - they get their turn in the order of the list. - and + change that");
        show_line((u8 *)"");
        show_line((u8 *)"  One that freezes is noticed after about 10 seconds: your text is kept in the");
        show_line((u8 *)"  folder mine, the laptop restarts, and it's off. If that doesn't happen,");
        show_line((u8 *)"  switch the laptop off and on yourself.");
        show_line((u8 *)"  An update never changes one that you changed.");
    }
    else if (n == 6) {
        color(BRIGHT); show_line((u8 *)"\n  Write your own: how to make an extension\n"); color(NORMAL);
        show_line((u8 *)"  1. Extensions, then n, and give it a name. It asks which kind you want.");
        show_line((u8 *)"  2. You get a small script that works, for you to change.");
        show_line((u8 *)"  3. Save it, leave with Esc. Enter switches it on: Golem's compiler builds it.");
        show_line((u8 *)"     After a change it's built again by itself.");
        show_line((u8 *)"");
        show_line((u8 *)"  Its first lines say what it is, and Needle makes the rest out of them:");
        show_line((u8 *)"    // stars: puts stars into the text");
        show_line((u8 *)"    // touches: text                          (what it may do)");
        show_line((u8 *)"    // needs: save                            (others it can't do without)");
        show_line((u8 *)"    // key: put = Ctrl+T  Put stars here      (a row in Menu and Settings)");
        show_line((u8 *)"    // setting: many = 4 [1..9]  How many     (a row in Settings)");
        show_line((u8 *)"    // info: Any words for its page here.");
        show_line((u8 *)"");
        show_line((u8 *)"  All it can do is explained in needle/extend.c. Good ones to learn from:");
        show_line((u8 *)"  extensions/numbers.c is the shortest, then extensions/save.c.");
    }
    else if (n == 7) {
        color(BRIGHT); show_line((u8 *)"\n  Tasks and updates: what comes by itself\n"); color(NORMAL);
        show_line((u8 *)"  Claude puts a task into golem-reports on GitHub. Golem runs it, and sends");
        show_line((u8 *)"  back what happened, with a photo of the screen.");
        show_line((u8 *)"  A new Needle is put in while you go on. A new Golem restarts the laptop");
        show_line((u8 *)"  after 10 seconds, unless you press a key.");
        show_line((u8 *)"");
        show_line((u8 *)"    task, update     look right now       log        what happened, and when");
        show_line((u8 *)"    auto off         nothing comes by itself           auto on    it does again");
    }
    else if (n == 8) {
        color(BRIGHT); show_line((u8 *)"\n  If something breaks: the fallbacks\n"); color(NORMAL);
        show_line((u8 *)"  A new Golem that doesn't start: after a minute the laptop restarts, and");
        show_line((u8 *)"  the one before comes back. To choose yourself, press any key in the first");
        show_line((u8 *)"  second after switching on.");
        show_line((u8 *)"  A new Needle that doesn't open: the one before opens.");
        show_line((u8 *)"  No Needle at all: Golem has a small command line of its own. update");
        show_line((u8 *)"  brings a new Needle.");
        show_line((u8 *)"  The very first Golem, in EFI/BOOT, is never changed by anything.");
    }
    else if (n == 9) {
        color(BRIGHT); show_line((u8 *)"\n  All keys while a text is open, as they are now\n"); color(NORMAL); u8 w[40];
        for (u64 i = 0; i < ext_count; i++) if (ext_is_on[i]) for (u64 k = 1; k < 40; k++) {
            u64 its = key_of(i, k); if (!key_line_there) break;
            key_text(w, its); show((u8 *)"    "); show(w); for (u64 x = length(w); x < 10; x++) show((u8 *)" ");
            show(ext_called(i)); for (u64 x = length(ext_called(i)); x < 14; x++) show((u8 *)" ");
            show_line(set_means);
        }
        show_line((u8 *)"\n    Always there: arrows, Home, End, Page up, Page down, Enter, Tab, Backspace,");
        show_line((u8 *)"    Delete, Esc, and F4 for the menu. To change a key: Settings.");
    }
    show((u8 *)"\n  "); wait_key();
}
