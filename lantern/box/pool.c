// lantern/box/pool.c: all that can be found from the text box
// (It goes on in lantern/box/find.c, lantern/box/box.c.)
//
// The text box under the menu: a command line
//
// Type anything, and it stands in the box. It works like the command line of Minecraft: the menu stays where it is, and a small
// list above the box shows what fits.
// Up and down go through that list, Tab fills in, faint words behind the cursor say what comes next, and Enter does it. In an
// empty box, up brings back older lines.
// The answer stands at the right of the box (lantern/box/answer.c). Golem does its own commands while Lantern stays
// open; Needle's, and your extensions, go to Needle and come back.

// ---- What can be found
// The pool: one text, a line for each thing. A command: cmd NAME | WHO DOES IT | WHAT COMES BEHIND IT | EXPLANATION. (Who: g = Golem, meanwhile Lantern
// stays open. c = Golem, but it needs the whole screen, so Lantern closes. n = Needle.) All other things are written like the menu: word WORD | WHAT |
// EXPLANATION. It's made when you open the bar for the first time, and again after Needle did something.
// piece_line: one line of a text.
void piece_line(u8 *to, u8 *p, u64 most)
{
    u64 n = 0;
    while (*p && *p != '\n' && *p != 13) {
        if (n < most) {
            to[n] = *p; n++;
        }
        p++;
    }
    to[n] = 0;
}
// has: is this in that text? Big and small letters are the same.
u64 has(u8 *t, u8 *what)
{
    for (u64 i = 0; t[i]; i++) {
        u64 k = 0;
        while (what[k] && lower(t[i + k]) == lower(what[k])) k++;
        if (!what[k]) return 1;
    }
    return !what[0];
}
// begins: does t begin with these letters? Capitals or not is the same.
u64 begins(u8 *t, u8 *what) { u64 k = 0; while (what[k] && lower(t[k]) == lower(what[k])) k++; return !what[k]; }
u8 *pool; enum { POOL_ROOM = 130000 }; u64 pool_size;
// pool_text: add to the big text in which all that can be found stands.
void pool_text(u8 *t)
{
    u64 n = length(t);
    if (pool_size + n + 10 > POOL_ROOM) return;
    copy(pool + pool_size, t, n + 1); pool_size = pool_size + n;
}
// further down: lantern/box/how.c: what each command and each of its choices does
void how_pc(); void how_rest(); u64 how_find(u8 *line); u8 *how_short();
// pool_line: the same for one word: what it's called, what it does, what it says.
void pool_line(u8 *word, u8 *does, u8 *says)
{
    pool_text((u8 *)"word "); pool_text(word); pool_text((u8 *)" | "); pool_text(does);
    pool_text((u8 *)" | "); pool_text(says); pool_text((u8 *)"\n");
}
// pool_folder: the texts in a folder. Enter on one opens it in the editor.
void pool_folder(u8 *name)
{
    u64 f = open(name, 1, 0, 0); if (!f) return;
    if (!get_info(f) || !(get64((u64)info + 72) & 16)) { close(f); return; }
    while (next_in(f)) {
        u64 n = length(found); if (n < 3 || n > 60 || get64((u64)info + 72) & 16) continue;
        if (!same(found + n - 2, (u8 *)".c") && !same(found + n - 3, (u8 *)".md")
            && !(n > 4 && same(found + n - 4, (u8 *)".txt"))) continue;
        if (starts(found, (u8 *)"token")) continue;
        u8 p[200]; p[0] = 0;
        if (name[0] != '\\') {
            add(p, name); add(p, (u8 *)"\\");
        }
        add(p, found); u8 d[220]; d[0] = 0; add(d, (u8 *)"!edit "); add(d, p);
        pool_line(found, d, p);
    }
    close(f);
}
// cmd: the same for one command.
void cmd(u8 *line) { pool_text((u8 *)"cmd "); pool_text(line); pool_text((u8 *)"\n"); }
// pool_commands: every command that Lantern can offer: its name, who runs it (g: Golem, n: Needle, c: Lantern closes first), what
// may follow, and what it does. A new command needs a line here.
void pool_commands()
{
    cmd((u8 *)"update | g | | fetch what is new, now");
    cmd((u8 *)"task | g | | run Claude's next task, now");
    cmd((u8 *)"check | g | | is everything fine with this PC?");
    cmd((u8 *)"report | g | WORDS | write something to Claude; it goes to golem-reports");
    cmd((u8 *)"photo | g | | send a photo of this screen");
    cmd((u8 *)"log | g | | what tasks and updates did, and when");
    cmd((u8 *)"net | g | [NAME] | try the internet, step by step");
    cmd((u8 *)"traffic | g | | what left this PC and what came in, and who did it");
    cmd((u8 *)"auto | g | [on, off, now] | tasks and updates by themselves");
    cmd((u8 *)"list | g | [FOLDER] | what is on the pendrive");
    cmd((u8 *)"show | g | FILE | read a file");
    cmd((u8 *)"info | g | | versions, memory, screen, clock");
    cmd((u8 *)"help | g | | all commands"); cmd((u8 *)"clear | g | | the answer goes away");
    cmd((u8 *)"health | c | [test, history] | how healthy every part of this PC is");
    cmd((u8 *)"eye | c | | who talks to whom, what hangs on what");
    cmd((u8 *)"spider | c | | it hunts the pointer. W A S D: run");
    cmd((u8 *)"mantle | c | [room, room go, room keep, watch] | rooms"); cmd((u8 *)"restart | c | | start again");
    cmd((u8 *)"off | c | | switch the laptop off");
    cmd((u8 *)"feel | l | WORD | Matsya feels this: happy, sad, angry, teaching ...");
    cmd((u8 *)"alert | l | WORDS | the spider brings these words");
    cmd((u8 *)"needle | l | | Needle's own command screen, as it was before");
    cmd((u8 *)"edit | n | FILE [LINE] | open a text, or a new one");
    cmd((u8 *)"files | n | [FOLDER] | the file manager");
    cmd((u8 *)"guide | n | [WORDS] | everything explained, with links");
    cmd((u8 *)"build | n | [golem, needle, lantern, eye, spider, mantle] | your changed code runs");
    cmd((u8 *)"extensions | n | | your extensions, on and off"); cmd((u8 *)"menu | n | | Needle's menu"); 
    cmd((u8 *)"wifi | c | [list, join, kept, on, off, forget] | the networks around, and joining one");
    cmd((u8 *)"light | g | [up, down] | how bright the screen is");
    cmd((u8 *)"sound | g | [tone, loud] | a tone, a file, how loud");
    cmd((u8 *)"copy | g | FROM TO | a file or a whole folder");
    cmd((u8 *)"move | g | FROM TO | the same, and the old one goes");
    cmd((u8 *)"delete | g | NAME | into the bin");
    cmd((u8 *)"bin | g | [empty] | what you deleted");
    cmd((u8 *)"folder | g | NAME | make a folder");
    cmd((u8 *)"where | g | WORD | in the names and texts of your files");
    cmd((u8 *)"token | c | [password, new, close] | the lock on your token");
    cmd((u8 *)"install | g | [pendrive, start] | look: how Golem would go onto the disk inside");
    cmd((u8 *)"backup | g | | your files onto a second pendrive");
    cmd((u8 *)"pdf | g | TEXT.txt | a text as a PDF"); cmd((u8 *)"date | g | | day and time");
    cmd((u8 *)"battery | g | | how full, how worn, charging or not");
    cmd((u8 *)"clock | g | [on, off] | a finer clock, so the processor rests more");
    cmd((u8 *)"touch | g | [on, off, try] | the touchpad");
    cmd((u8 *)"sleep | c | [look, test, again] | dark and at rest, until a key");
    cmd((u8 *)"keys | c | [try] | the keyboard with our own driver");
    cmd((u8 *)"chip | g | [NUMBERS] | all chips in this PC");
    cmd((u8 *)"tables | g | [NAME] | the firmware's tables");
    cmd((u8 *)"measure | g | | how fast this PC is");
    cmd((u8 *)"crt | g | [on, off, try] | the CRT over everything");
    cmd((u8 *)"disk | g | | what is on the disk inside (only looks)");
    cmd((u8 *)"part | g | [look|make] | a second part on the pendrive, for big disks and saves");
    cmd((u8 *)"usb | g | | the USB ports (only looks)");
    cmd((u8 *)"cam | g | | what the webcam can do");
    cmd((u8 *)"blue | g | [start, list, pair, tone, forget, again] | Bluetooth");
    cmd((u8 *)"speed | g | [on, off] | the processor's faster mode");
    cmd((u8 *)"picture | g | [on, off] | the quick way to the screen");
    // Your extensions: every one that is switched on (it has an .efi) and is a command. Its first line says what it's for.
    u64 f = open((u8 *)"extensions", 1, 0, 0); if (!f) return;
    while (next_in(f)) {
        u64 n = length(found); if (n < 6 || n > 40 || !same(found + n - 4, (u8 *)".efi")) continue;
        u8 name[60]; copy(name, found, n - 4); name[n - 4] = 0; u8 p[100]; p[0] = 0;
        add(p, (u8 *)"extensions\\"); add(p, name); add(p, (u8 *)".c");
        u8 *t = read_file(p); if (!t) continue;
        if (has(t, (u8 *)"void extension(")) {
            u8 *q = t;
            while (*q && *q != ':' && *q != '\n') q++;
            if (*q == ':') q++;
            u8 b[200]; piece_of(b, q, 120); pool_text((u8 *)"cmd "); pool_text(name);
            pool_text((u8 *)" | n | [WORDS] | "); pool_text(b); pool_text((u8 *)"\n");
        }
        give(t);
    }
    close(f);
}
// pool_make: collect all of it once: commands, the words of all menus, settings, info pages and files.
u64 pool_make()
{
    if (!pool) pool = take(POOL_ROOM);
    if (!pool) return 0;
    if (pool_size) return 1;
    pool[0] = 0; how_pc(); how_rest(); pool_commands(); u8 inner = 0;
    if (rooms_inner) {
        inner = menu_text[rooms_inner]; menu_text[rooms_inner] = 0;
    }
    pool_text(menu_text);
    if (rooms_inner) menu_text[rooms_inner] = inner;
    pool_text((u8 *)"\n");
    // Every setting (lantern/sets/list.c), by its key: brightness, low-battery ... Not the ones of the single rooms: six times
    // "internet" would only be in the way.
    for (u64 i = 0; i < sets_many; i++) {
        u8 k[260]; u8 d[270]; u8 s[260]; set_piece(k, i, 1);
        if (same(k, (u8 *)"room-right") || same(k, (u8 *)"room-start")) continue;
        d[0] = '='; copy(d + 1, k, length(k) + 1); set_piece(s, i, 5); pool_line(k, d, s);
    }
        pool_line((u8 *)"BLACK AND WHITE", (u8 *)"flip", (u8 *)"turn the paper over");
        pool_line((u8 *)"NOTICE", (u8 *)"@notice", (u8 *)"only one leg, for small things");
    pool_folder((u8 *)"\\"); for (u64 i = 0; i < PROGRAMS; i++) pool_folder(program(i));
    pool_folder((u8 *)"carapace"); pool_folder((u8 *)"drivers"); pool_folder((u8 *)"extensions");
    pool_folder((u8 *)"notes"); pool_folder((u8 *)"mine");
    return 1;
}
