// lantern/sets/more.c: the list goes on: Needle, updates, and the rooms
// (It belongs to lantern/sets/list.c, which says what all of it is about.)

// ext_row: one extension as a row. It says whether it's on (then its program lies there). Enter opens Needle's menu at this one:
// there it's switched, because switching it on means building it, and there its own settings and keys stand.
void ext_row(u8 *name, u8 *says)
{
    u8 t[500]; t[0] = 0; add(t, name); add(t, (u8 *)" | ext-"); add(t, name); add(t, (u8 *)" | f | off on | on | "); add(t, says);
    add(t, (u8 *)" Enter: change it in Needle's menu, where its own settings and keys stand too. | extensions\\"); add(t, name);
    add(t, (u8 *)".efi | !extensions "); add(t, name); row(t);
}
// sets_needle: the tab NEEDLE: a page for each group of extensions, as in Needle's own menu (needle/menu/groups.c).
void sets_needle()
{
    page((u8 *)"4 WRITE");
    ext_row((u8 *)"again", (u8 *)"Remembers keys while you press them, and presses them again.");
    ext_row((u8 *)"count", (u8 *)"Counts words, letters or lines, always there on the bottom line.");
    ext_row((u8 *)"indent", (u8 *)"Moves the marked lines to the right or to the left, all at once.");
    ext_row((u8 *)"lines", (u8 *)"Moves, doubles and deletes whole lines.");
    ext_row((u8 *)"pairs", (u8 *)"Closes brackets and quotes by itself, and keeps a new line as far to the right as the one before.");
    ext_row((u8 *)"redo", (u8 *)"Brings back what undo took away.");
    ext_row((u8 *)"select", (u8 *)"Marks a piece of text, to copy, cut and paste it.");
    ext_row((u8 *)"sums", (u8 *)"Works out a sum in the text.");
    ext_row((u8 *)"todo", (u8 *)"Things to do, with a box to tick, and one text for your notes.");
    ext_row((u8 *)"undo", (u8 *)"Takes back what you changed.");
    page((u8 *)"4 FIND");
    ext_row((u8 *)"find", (u8 *)"Looks for words in the text.");
    ext_row((u8 *)"replace", (u8 *)"Finds words and puts others in their place.");
    ext_row((u8 *)"search", (u8 *)"Looks for words in all files.");
    page((u8 *)"4 MOVE");
    ext_row((u8 *)"beside", (u8 *)"Shows a second text next to this one.");
    ext_row((u8 *)"goto", (u8 *)"Goes to a line by its number.");
    ext_row((u8 *)"reopen", (u8 *)"Opens a text again where you left it, and remembers which texts you had open.");
    ext_row((u8 *)"start", (u8 *)"A page to begin with: the texts you had open last.");
    ext_row((u8 *)"texts", (u8 *)"Goes from one text to another.");
    ext_row((u8 *)"tree", (u8 *)"A list of folders and files on the left.");
    ext_row((u8 *)"words", (u8 *)"Moves by whole words, and deletes them.");
    page((u8 *)"4 LOOK");
    ext_row((u8 *)"bigspider", (u8 *)"The big spider walks over your text, and hunts the pointer.");
    ext_row((u8 *)"brackets", (u8 *)"Shows which bracket belongs to the one you are on.");
    ext_row((u8 *)"colours", (u8 *)"Makes code easier to read, only with bright, normal and dim letters.");
    ext_row((u8 *)"crt", (u8 *)"Hides the CRT for a moment, and brings it back.");
    ext_row((u8 *)"line", (u8 *)"Marks the line you are on, and shows how far to the right you are.");
    ext_row((u8 *)"numbers", (u8 *)"Shows the number of each line on the left.");
    ext_row((u8 *)"view", (u8 *)"Shows a picture on the whole screen, in pure black and white.");
    ext_row((u8 *)"wrap", (u8 *)"Long lines go on in the next row, instead of running off the screen.");
    ext_row((u8 *)"writing", (u8 *)"Only your text, nothing else on the screen.");
    page((u8 *)"4 CODE");
    ext_row((u8 *)"builder", (u8 *)"Builds what you changed, without leaving the text.");
    ext_row((u8 *)"compare", (u8 *)"Shows what is different between two texts.");
    ext_row((u8 *)"fold", (u8 *)"Hides the inside of a function, and shows it again.");
    ext_row((u8 *)"functions", (u8 *)"A list of all functions, and a jump to where one is written.");
    ext_row((u8 *)"live", (u8 *)"Runs the extension you are writing each time you save it, and shows what it says beside it.");
    ext_row((u8 *)"tidy", (u8 *)"Puts the lines of code neatly under each other.");
    page((u8 *)"4 SAVE");
    ext_row((u8 *)"autosave", (u8 *)"Saves by itself when you stop typing for a moment.");
    ext_row((u8 *)"save", (u8 *)"Writes the text to the pendrive.");
    ext_row((u8 *)"versions", (u8 *)"Keeps older versions of every text, and shows them.");
    page((u8 *)"4 MINE");
    row((u8 *)"Your own | my-extensions | d | | | The extensions you made yourself, making a new one, and looking whether all of them work. | | !extensions mine");
    page((u8 *)"4 NEEDLE");
    row((u8 *)"Needle's own | needle-settings | d | | | How wide a Tab is, the bottom line, and what Ctrl+E shows first. | | !extensions needle");
    row((u8 *)"All keys | needle-keys | d | | | Every key of every extension, and choosing another one. | | !menu keys");
    row((u8 *)"Needle's menu | needle-menu | d | | | Everything about Needle in one place. Ctrl+E opens it everywhere. | | !menu");
}
// sets_updates: what comes by itself, and what is remembered about it.
void sets_updates()
{
    page((u8 *)"6 BY THEMSELVES");
    row((u8 *)"Updates and tasks | auto | h | off on | on | They come by themselves when nobody types. Off: only when you choose UPDATE. | golem\\auto-off | @auto");
    row((u8 *)"On at every start | auto-at-start | g | off on | on | Even if you switched it off, it's on again after a restart. |");
    row((u8 *)"First look after | look-first | g | # 5 600 5 s | 10 | So long after your last key it looks on GitHub. |");
    row((u8 *)"Then every | look-again | g | # 10 600 10 s | 20 | And again so often. While Lantern is open: at least 30 seconds. |");
    row((u8 *)"Later every | look-later | g | # 30 3600 30 s | 120 | When it has looked 30 times and you're still away. |");
    row((u8 *)"Restart by itself | restart-by-itself | g | off on | on | A new Golem needs a restart. It waits ten seconds for a key that says no. |");
    row((u8 *)"Look now | update-now | d | | | Fetch what is new, now. | | update");
    page((u8 *)"6 RECORD");
    row((u8 *)"How much | record | g | # 64 4096 64 KB | 512 | Eye's record of who talked to whom may get so big. Then it begins a new one, and keeps the one before. With a time limit all are kept until they are too old. |");
    row((u8 *)"Keep it for | record-keep | g | # 1 999 1 | 1 | So many of what the next line says, such as 30 minutes (it needs a unit there). Older things are wiped, from Eye and from the disk. |");
    row((u8 *)"Counted in | record-unit | g | by-size seconds minutes hours days weeks months years forever | by-size | By size: no time limit, only the size above counts. Forever: nothing is ever thrown away. Ten minutes or less: nothing is written to the disk. |");
    row((u8 *)"Count the traffic | traffic | g | off on | off | Every byte that leaves this PC or comes in, with its place on the internet and who it was. EYE gets the page TRAFFIC. Off: nothing is counted. | | traffic");
    row((u8 *)"On photos | eye-photos | l | off on | on | On a photo that a task takes, the words inside the eye name what was touched. Off: they don't. |");
    page((u8 *)"6 ABOUT");
    row((u8 *)"Golem | about-golem | i | | | The one on this disk or pendrive now. | 0");
    row((u8 *)"Needle | about-needle | i | | | The one on this disk or pendrive now. | 1");
    row((u8 *)"Lantern | about-lantern | i | | | The one on this disk or pendrive now. | 2");
    row((u8 *)"Eye | about-eye | i | | | The one on this disk or pendrive now. | 3");
    row((u8 *)"Spider | about-spider | i | | | The one on this disk or pendrive now. | 4");
    row((u8 *)"Mantle | about-mantle | i | | | The one on this disk or pendrive now. | 5");
    row((u8 *)"Firmware | about-firmware | i | | | The maker of the small program inside the laptop that starts Golem. | 6");
    row((u8 *)"Screen | about-screen | i | | | The sand's part of it. The lowest lines stay empty. | 7");
    row((u8 *)"Speed | about-speed | i | | | Measured when Lantern was opened for the first time. | 8");
    row((u8 *)"Clock | about-clock | i | | | The laptop's own clock. | 9");
}
// sets_room: one room of yours as a page: what it may do (lantern/menu/rooms.c). Its rows are made here, because nobody knows
// before how many rooms you have.
void sets_room(u8 *name)
{
    if (!may_read(name) || next_is(MA_VIRUS)) return;      // (a locked room has nothing to change)
    u8 b[60]; b[0] = 0; add(b, (u8 *)"5 "); add(b, name); page(b);
    add(sets, (u8 *)"row Start it | room-start | d | | | Hold Esc for Lantern, F5: save, F9: back, F10: throw away. | | ");
    // (rooms_goes: Golem fetches the UEFI or the small Linux first, if this room needs it and it isn't here yet)
    add(sets, rooms_goes()); add(sets, name); add(sets, (u8 *)"\n");
    // (the numbers of the rights: lantern/menu/rooms.c. The size of its disk only as long as that disk isn't made yet)
    for (u64 i = 0; i < RIGHTS_ALL; i++) {
        if (!right_there(i)) continue;
        u8 *none = (u8 *)""; add(sets, (u8 *)"row ");
        if (i == RIGHT_MEMORY) add(sets, (u8 *)"Memory");
        else if (i == RIGHT_SHARED) add(sets, (u8 *)"Sharing");
        else if (i == RIGHT_SIZE) add(sets, (u8 *)"Its new disk");
        else {
            u8 w[40]; copy(w, right_name(i), length(right_name(i)) + 1); w[0] = (u8)(w[0] - 32);
            // (names that are too long here: they'd run into the values, and out of the big words at the right)
            if (i == 4) copy(w, (u8 *)"Throw away after", 17);
            if (i == 7) copy(w, (u8 *)"Old chip", 9);
            if (i == 8) copy(w, (u8 *)"Plain CPU", 10);
            if (i == RIGHT_UEFI) copy(w, (u8 *)"UEFI", 5);
            add(sets, w);
        }
        add(sets, (u8 *)" | room-right | r | ");
        if (i == RIGHT_MEMORY) add(sets, (u8 *)"64-MB 128-MB 256-MB 512-MB 1024-MB | 64-MB | ");
        else if (i == RIGHT_SIZE) add(sets, (u8 *)"2-GB 4-GB 8-GB 16-GB 32-GB 64-GB | 8-GB | ");
        else if (i == RIGHT_SECOND) add(sets, (u8 *)"no yes full | full | ");
        else add(sets, (u8 *)"no yes | no | ");
        // (one letter, as behind @may: 10 is :, 11 is ;, 12 is <, 13 is =, 14 is >, 15 is ?, 16 is @, 17 is A)
        u8 one[2]; one[0] = (u8)('0' + i); one[1] = 0;
        add(sets, none); add(sets, (u8 *)" | "); add(sets, one); add(sets, (u8 *)" ");
        add(sets, name); add(sets, (u8 *)"\n");
    }
}
// sets_rooms: the tab ROOMS.
void sets_rooms()
{
    page((u8 *)"5 ALL ROOMS");
    row((u8 *)"Every room | rooms | d | | | Start one, go on with the one that waits, look at the saves. | | >ROOMS");
    row((u8 *)"A new room | room-new | d | | | Choose a disk. The room gets settings of its own, with everything off but the second wall, and a page here. | | >NEW ROOM");
    row((u8 *)"Watch the rooms | watch-rooms | g | off on | off | EYE gets the page WATCH: what a program changed on a room's disk, and which files start with the PC. Golem compares the disk with how it was before. When a room is switched off, it's looked at once more by itself; with a big disk that takes some seconds. | | watch");
    // The tests of Mantle, as you can type them. Nobody is asked anything meanwhile, and what they say comes as a page.
    page((u8 *)"5 TESTS");
    row((u8 *)"A room | test-room | d | | | Makes a room, types in it, saves it, goes back to the save, and throws it away. About five seconds. | | mantle room test");
    row((u8 *)"Linux | test-linux | d | | | Starts the small Linux in a room, and types in it. Less than a minute. The first time it's fetched, 3 MB. | | mantle linux test");
    row((u8 *)"The internet | test-net | d | | | One room goes out through the door that writes everything down, another one can't. About a minute. It needs the internet. | | mantle net test");
    row((u8 *)"The shared folder | test-shared | d | | | A file goes from one room to another, and a third one can't see it. About a minute. | | mantle shared test");
    row((u8 *)"Real sound | test-sound | d | | | A small program in a room plays three notes on its sound card, and what comes out is compared. Another room, without the right, finds no card. A few seconds. | | mantle sound test");
    row((u8 *)"The walls | test-walls | d | | | Everything on the list before the first virus: nasty programs run against the walls. About four minutes. At the end stands OK or NO for each line. | | mantle attack all");
    u64 n = may_list(); if (n > ROOMS_MOST) n = ROOMS_MOST;
    for (u64 i = 0; i < n; i++) sets_room(may_row(i));
}
