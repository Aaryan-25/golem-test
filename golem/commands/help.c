// golem/commands/help.c: the command help: every command, in groups
// (It goes on in golem/commands/look.c, golem/commands/run.c.)
//
// The commands Golem itself understands
// Needle is where you type; what Needle doesn't know, it passes on to here. Tasks run here too. And if Needle can't be opened,
// Golem has a small command line of its own, so you are never locked out.

// help: the list of commands: one on each line, in groups. (The words behind it are short, so that a line fits beside Lantern's
// text box too. What each choice of a command does, stands in that box while you type: lantern/box/how.c.)
//   help_line: one command, and what it does.   help_group: the title of a group.
u8 *help_text;                                             // all of it, while it's being made
void help_line(u8 *command, u8 *what)
{
    u64 from = length(help_text); add(help_text, command);
    while (length(help_text) - from < 18) add(help_text, (u8 *)" ");
    add(help_text, what); add(help_text, (u8 *)"\n");
}
// help_group: the title of a group, with an empty line above it.
void help_group(u8 *title)
{
    if (help_text[0]) add(help_text, (u8 *)"\n");
    add(help_text, title); add(help_text, (u8 *)"\n");
}
// help: make the whole list, and show it one screen at a time.
void help()
{
    help_text = take(8000); if (!help_text) { show_line((u8 *)"help: not enough memory"); return; }
    help_group((u8 *)"FILES");
    help_line((u8 *)"list [FOLDER]", (u8 *)"what is in it");
    help_line((u8 *)"show FILE", (u8 *)"read it");
    help_line((u8 *)"copy FROM TO", (u8 *)"a file, or a whole folder");
    help_line((u8 *)"move FROM TO", (u8 *)"the same, the old one goes");
    help_line((u8 *)"delete NAME", (u8 *)"into the bin");
    help_line((u8 *)"bin [empty]", (u8 *)"what you deleted");
    help_line((u8 *)"folder NAME", (u8 *)"make a folder");
    help_line((u8 *)"where WORD", (u8 *)"find it in your files");
    help_line((u8 *)"files [FOLDER]", (u8 *)"the file manager");
    help_line((u8 *)"list 3:", (u8 *)"a second pendrive");
    help_group((u8 *)"WRITING");
    help_line((u8 *)"edit FILE [LINE]", (u8 *)"write in it, or a new one");
    help_line((u8 *)"pdf TEXT.txt", (u8 *)"the text as a PDF");
    help_line((u8 *)"date", (u8 *)"day and time");
    help_group((u8 *)"INTERNET, AND CLAUDE");
    help_line((u8 *)"wifi", (u8 *)"networks: choose, join");
    help_line((u8 *)"net [NAME]", (u8 *)"try the internet");
    help_line((u8 *)"traffic", (u8 *)"what went out, what came in");
    help_line((u8 *)"update", (u8 *)"fetch what is new");
    help_line((u8 *)"report WORDS", (u8 *)"write to Claude");
    help_line((u8 *)"photo", (u8 *)"send a photo of the screen");
    help_line((u8 *)"task", (u8 *)"run Claude's next task");
    help_line((u8 *)"auto [on, off]", (u8 *)"tasks, updates: by itself");
    help_line((u8 *)"log", (u8 *)"what tasks and updates did");
    help_line((u8 *)"token [password]", (u8 *)"the lock on your token");
    help_group((u8 *)"THIS LAPTOP");
    help_line((u8 *)"light 60", (u8 *)"how bright. light up, down");
    help_line((u8 *)"sound loud 40", (u8 *)"how loud. sound FILE.wav");
    help_line((u8 *)"battery", (u8 *)"how full, how worn");
    help_line((u8 *)"touch [on, off]", (u8 *)"the touchpad");
    help_line((u8 *)"sleep", (u8 *)"dark, until a key");
    help_line((u8 *)"speed [on, off]", (u8 *)"the faster mode");
    help_line((u8 *)"crt [on, off]", (u8 *)"an old screen over it all");
    help_line((u8 *)"blue", (u8 *)"Bluetooth");
    help_line((u8 *)"keys", (u8 *)"our own keyboard driver");
    help_line((u8 *)"clock [on, off]", (u8 *)"a finer clock");
    help_line((u8 *)"picture [on, off]", (u8 *)"a quicker way to the screen");
    help_group((u8 *)"IS IT FINE?");
    help_line((u8 *)"check", (u8 *)"PC and programs, quickly");
    help_line((u8 *)"health", (u8 *)"every part, one by one");
    help_line((u8 *)"info", (u8 *)"versions, memory, screen");
    help_line((u8 *)"measure", (u8 *)"how fast this PC is");
    help_line((u8 *)"disk", (u8 *)"the disk inside, a look");
    help_line((u8 *)"usb", (u8 *)"the USB ports, a look");
    help_line((u8 *)"cam", (u8 *)"what the webcam can do");
    help_line((u8 *)"chip [NUMBERS]", (u8 *)"all chips, or one");
    help_line((u8 *)"tables [NAME]", (u8 *)"the firmware's tables");
    help_group((u8 *)"ROOMS: PRETEND PCS");
    help_line((u8 *)"mantle room", (u8 *)"one to type in");
    help_line((u8 *)"mantle linux", (u8 *)"a small Linux");
    help_line((u8 *)"mantle golem", (u8 *)"Golem in a room");
    help_line((u8 *)"mantle browser", (u8 *)"the internet, with pictures");
    help_line((u8 *)"mantle get", (u8 *)"disks that are on GitHub");
    help_line((u8 *)"mantle saves", (u8 *)"every save");
    help_line((u8 *)"mantle check", (u8 *)"can this PC make rooms?");
    help_group((u8 *)"THE DISK, AND COPIES");
    help_line((u8 *)"backup", (u8 *)"your files, 2nd pendrive");
    help_line((u8 *)"install", (u8 *)"a look. (install start)");
    help_line((u8 *)"install pendrive", (u8 *)"Golem onto a pendrive");
    help_line((u8 *)"part", (u8 *)"the 2nd part, for big disks");
    help_group((u8 *)"THE PROGRAMS");
    help_line((u8 *)"needle", (u8 *)"type and write");
    help_line((u8 *)"settings", (u8 *)"everything you can choose");
    help_line((u8 *)"menu", (u8 *)"Needle's menu, or Ctrl+E");
    help_line((u8 *)"guide [WORDS]", (u8 *)"everything, explained");
    help_line((u8 *)"extensions", (u8 *)"Needle's, on and off");
    help_line((u8 *)"lantern", (u8 *)"the menu made of sand");
    help_line((u8 *)"eye", (u8 *)"who talks to whom");
    help_line((u8 *)"spider", (u8 *)"it hunts the pointer");
    help_line((u8 *)"build", (u8 *)"your changed code runs");
    help_group((u8 *)"START AND STOP");
    help_line((u8 *)"clear", (u8 *)"empty the screen");
    help_line((u8 *)"restart", (u8 *)"start again");
    help_line((u8 *)"off", (u8 *)"switch the PC off");
    help_group((u8 *)"THE CODE");
    help_line((u8 *)"show golem.c", (u8 *)"which scripts there are");
    help_line((u8 *)"edit golem.c", (u8 *)"change one. Then: build");
    show_pages(help_text, length(help_text)); give(help_text); help_text = 0;
}
