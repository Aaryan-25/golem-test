// golem/files.c: files on the pendrive
// Open, read, write, rename, delete. Writing never leaves half a file behind.

//
// GOLEM ON A PENDRIVE OF ITS OWN ("install pendrive" makes one: carapace/disk/stick.c). Then there are two places:
//   the pendrive   only what Golem is made of: its programs, its scripts, the guides, your extensions, and the secrets. It may be locked
//   the PC         everything of yours, and everything Golem writes while it runs: texts, settings, log, record, rooms and saves
// For you and for every program that's still one tree with the same names as ever: "golem\\log.txt" is on the PC, "golem.c" on
// the pendrive. "route", below, says which name belongs where. "open" asks it, and a folder that is in both places shows both.

u64 root;                    // the top folder of what Golem lives on
u64 root_pc;                 // the top folder of the place on the PC. 0 = there's only one place (golem/keeps/home.c finds it)
u64 file_size;               // how big the last file read was

// Two of the firmware's long names for things (it calls them GUIDs).
u8 name_loaded_image[16] = { 0xa1, 0x31, 0x1b, 0x5b, 0x62, 0x95, 0xd2, 0x11, 0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b };
u8 name_file_system[16]  = { 0x22, 0x5b, 0x4e, 0x96, 0x59, 0x64, 0xd2, 0x11, 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b };
u8 name_file_info[16]    = { 0x92, 0x6e, 0x57, 0x09, 0x3f, 0x6d, 0xd2, 0x11, 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b };

u64 me;                      // the firmware's note about this running program (which disk it came from, its message)

// WHAT YOU CHANGED IN SETTINGS and more than one program needs: golem\settings.txt, lines like "set low-battery 20". wish: the
// number behind this name, or "else_" if there's no such line, or if the number is below "least" or above "most".
void lines_empty();
// wish_file: the file with the settings that more than one program needs.
u8 *wish_file() { return (u8 *)"golem\\settings.txt"; }
// wish: the number behind a name in that file.
u64 wish(u8 *t, u8 *name, u64 else_, u64 least, u64 most)
{
    u64 l = length(name);
    for (u64 i = 0; t && t[i];) {
        u8 *p = t + i; while (t[i] && t[i] != '\n') i++; if (t[i]) i++;
        if (!same_bytes(p, (u8 *)"set ", 4) || !same_bytes(p + 4, name, l) || p[4 + l] != ' ') continue;
        u64 n = 0; p = p + 5 + l; u64 k = 0; while (*p == ' ') p++;
        while (p[k] >= '0' && p[k] <= '9' && k < 9) { n = n * 10 + p[k] - '0'; k++; }
        // (a word instead: off and on are 0 and 1)
        if (same_bytes(p, (u8 *)"off", 3)) return 0;
        if (same_bytes(p, (u8 *)"on", 2)) return 1;
        if (k && n >= least && n <= most) return n;
        return else_;
    }
    return else_;
}
// part_top: the top folder of a part that the firmware can read. It has to be closed again. 0 = it can't be opened.
u64 part_top(u64 handle)
{
    u64 volume = 0; u64 top = 0;
    if (!handle || ask(boot, 152, handle, (u64)name_file_system, (u64)&volume, 0, 0, 0)
        || ask(volume, 8, volume, (u64)&top, 0, 0, 0, 0)) return 0;
    return top;
}
// files_start: open the pendrive. We ask in three steps: what do you know about this running program? Which file system did it
// come from? What is its top folder? From then on every file is opened starting at "root". 0 = it did not work.
u64 files_start()
{
    if (!ears) ears_find();                               // (the ears: golem/ears.c)
    if (ask(boot, 152, self, (u64)name_loaded_image, (u64)&me, 0, 0, 0)) return 0;
    root = part_top(get64(me + 24)); if (!root) return 0;
    if (ears) root_pc = part_top(get64(ears + EAR_PC));     // (Golem found it already, and left its name there)
    lines_empty(); return 1;
}

// ---- Which name belongs where, when there are two places

enum { PATH_LONG = 400 };                                  // the longest name
// path_plain: a name as Golem compares it: / becomes \, none at the beginning or end, and no detours. The firmware would follow
// "box\..\golem" to Golem's own folder, and take "golem." for "golem". So here each piece is looked at on its own: "." says
// nothing and is left out, ".." takes the piece before it away, and points and spaces at the end of a piece go (the firmware
// doesn't see them either).
void path_plain(u8 *to, u8 *from)
{
    u64 n = 0; while (*from == ' ') from++;
    while (*from && n < PATH_LONG - 1) {
        while (*from == '\\' || *from == '/') from++;
        u64 k = 0; while (from[k] && from[k] != '\\' && from[k] != '/') k++;
        u64 m = k; while (m && (from[m - 1] == '.' || from[m - 1] == ' ')) m--;
        // back to the folder above
        if (k == 2 && from[0] == '.' && from[1] == '.') { while (n && to[n - 1] != '\\') n--; if (n) n--; }
        else if (m) {
            if (n) { to[n] = '\\'; n++; }
            for (u64 i = 0; i < m && n < PATH_LONG - 1; i++) { to[n] = from[i]; n++; }
        }
        from = from + k;
    }
    to[n] = 0;
}
// data_folder: folders with things of yours or of the rooms. They hold no scripts, and look after themselves.
u64 data_folder(u8 *name)
{
    return same(name, (u8 *)"disks") || same(name, (u8 *)"saves") || same(name, (u8 *)"rooms") || same(name, (u8 *)"net")
        || same(name, (u8 *)"shared") || same(name, (u8 *)"reports");
}
// route_has: is this word (n letters of it) one of those in the row? The row has a space before and behind each.
u64 route_has(u8 *row, u8 *w, u64 n)
{
    for (u64 i = 0; n && row[i]; i++) if (row[i] == ' ' && same_bytes(row + i + 1, w, n) && row[i + 1 + n] == ' ') return 1;
    return 0;
}
// route_ends: does a text end like that?
u64 route_ends(u8 *t, u8 *end) { u64 n = length(t); u64 k = length(end); return n >= k && same(t + n - k, end); }
// row_programs: the six programs. Each has a folder with its name.
u8 *row_programs() { return (u8 *)" golem needle lantern eye spider mantle "; }
// row_golems: the folders that have nothing of yours in them.
u8 *row_golems() { return (u8 *)" efi guides update carapace drivers "; }
// The answers of route: on the PC, on the pendrive, a folder that is in both places, a name without an ending in a program's
// folder (a folder with scripts, or a note: whoever is on the pendrive is a folder with scripts), and the note about a program
// that is being tried. That note gets a folder of its own on the PC: a Golem that lives on the PC's disk has notes with the same
// names, and the one must not set the other aside.
enum { ON_PC = 0, ON_STICK = 1, IN_BOTH = 2, IF_THERE = 3, A_TRIAL = 4 };
u8 route_plain[408];                             // the name as route saw it: plain, and in small letters
// route: where does this name belong?
// Scripts and programs are always the pendrive's, also in the folder extensions: whatever runs inside of Golem must never come
// from the PC, because a virus may have been there. A file while it's being saved (NAME.new, NAME.was) belongs where NAME does.
u64 route(u8 *name)
{
    u8 *p = route_plain; path_plain(p, name); u64 n = 0; while (p[n]) { p[n] = lower(p[n]); n++; }
    if (!n) return IN_BOTH;
    u8 t[408]; copy(t, p, n + 1); if (route_ends(t, (u8 *)".new") || route_ends(t, (u8 *)".was")) t[n - 4] = 0;
    u64 k = 0; while (t[k] && t[k] != '\\') k++;
    u8 *r = t + k; if (*r) r++;
    if (route_has(row_golems(), t, k)) return ON_STICK;
    if (!*r) {                                             // in the first folder of all
        if (route_has(row_programs(), t, k) || same(t, (u8 *)"extensions")) return IN_BOTH;
        if (starts(t, (u8 *)"token") || same(t, (u8 *)"danger.c")) return ON_STICK;
        return k > 2 && route_has(row_programs(), t, k - 2) && route_ends(t, (u8 *)".c");
    }
    u64 code = route_ends(r, (u8 *)".c") || route_ends(r, (u8 *)".efi");
    if (starts(t, (u8 *)"extensions\\")) return code || same(r, (u8 *)"given") || starts(r, (u8 *)"given\\");
    if (!route_has(row_programs(), t, k)) return ON_PC;
    u64 deep = 0; while (r[deep] && r[deep] != '\\') deep++;
    if (r[deep]) { r[deep] = 0; return !data_folder(r); }
    if (code || same(r, (u8 *)"built") || same(r, (u8 *)"halfway") || same(r, (u8 *)"mainframe") || same(r, (u8 *)"tidied") || same(r, (u8 *)"pig.bin")
        || (starts(t, (u8 *)"golem\\token"))) return ON_STICK;
    if (same(r, (u8 *)"trying") || same(r, (u8 *)"failed") || same(r, (u8 *)"broken")) return A_TRIAL;
    if (data_folder(r)) return ON_PC;
    for (u64 i = 0; r[i]; i++) if (r[i] == '.') return ON_PC;
    return IF_THERE;
}

// THE SECOND PART OF THE PENDRIVE (carapace/disk/sectors.c makes it). Golem's own part has only 64 MB, so big disks and saves
// live on a second one. A name that begins with 2: means a file there, as in 2:\mantle\disks\big.img. (No file can have a : in
// its name, so nothing else can be meant.) It may be used in every command, as in "list 2:\". Without a second part there's just
// no such file.
//
// It has to be on the same pendrive or disk as your files, not on any other. The firmware has a "way" for each part: a row of
// steps, like "this chip, this USB socket, this part". Each step is: its kind (2 bytes), how long it is (2 bytes), and then what
// belongs to it. So two parts are on the same pendrive if their ways only differ in the last step.
u8 name_way[16]          = { 0x91, 0x6e, 0x57, 0x09, 0x3f, 0x6d, 0xd2, 0x11, 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b };
// way_of: the firmware's description of the way to a drive.
u64 way_of(u64 handle) { u64 w = 0; if (!handle || ask(boot, 152, handle, (u64)name_way, (u64)&w, 0, 0, 0)) return 0; return w; }
// way_last: how many bytes come before the last step. 0 = there are no two steps, or it's too odd to follow.   way_ends: does the
// way end here?
u64 way_ends(u64 at) { u8 *p = (u8 *)at; return (p[0] & 127) == 127; }
// way_last: a "way" is the firmware's list of steps to a device. Where does its last step begin? For a part of a disk, everything
// before that is the way to the disk itself.
u64 way_last(u64 way)
{
    u64 at = 0; u64 last = 0; if (!way) return 0;
    for (u64 i = 0; i < 40; i++) {
        if (way_ends(way + at)) return last;
        u64 n = get16(way + at + 2);
        if (n < 4 || n > 1000) return 0;
        last = at; at = at + n;
    }
    return 0;
}
// way_is_part: is this step a part of a disk? (kind 4, 1: a piece of a disk. 42 bytes: +4 its number, +8 its first block, +16 how
// many, +24 its own long number, +40 2 = from a list of the new kind, GPT)
u64 way_is_part(u64 at) { return get16(at) == 0x104 && get16(at + 2) == 42; }

u64 root_two, two_looked;  // the second part's top folder (0 = there is none), and whether we looked for it
u64 open(u8 *name, u64 mode, u64 make, u64 folder);
// two_find: look for the pendrive's second part, once. The answer is its top folder, 0 = there's none.
u64 two_find()
{
    if (two_looked || !me) return root_two;
    // (two places: then it's the second part of the PC's disk)
    u64 lives = get64(me + 24); if (root_pc) lives = get64(ears + EAR_PC);
    two_looked = 1; u64 mine = way_of(lives); u64 n = way_last(mine); if (!n || !way_is_part(mine + n)) return 0;
    u64 count = 0; u64 all = 0; if (ask(boot, 312, 2, (u64)name_file_system, 0, (u64)&count, (u64)&all, 0)) return 0;
    for (u64 i = 0; i < count && !root_two; i++) {
        u64 way = way_of(get64(all + i * 8));
        if (way_last(way) != n || !way_is_part(way + n) || !same_bytes((u8 *)way, (u8 *)mine, n)
            || same_bytes((u8 *)way + n, (u8 *)mine + n, 42)) continue;
        u64 volume = 0;
        if (ask(boot, 152, get64(all + i * 8), (u64)name_file_system, (u64)&volume, 0, 0, 0)
            || ask(volume, 8, volume, (u64)&root_two, 0, 0, 0, 0)) {
            root_two = 0; continue;
        }
        // (another part than ours: leave it alone)
        u64 f = open((u8 *)"2:\\mantle\\disks", 1, 0, 1);
        if (f) ask(f, 16, f, 0, 0, 0, 0, 0); else {
            ask(root_two, 16, root_two, 0, 0, 0, 0, 0); root_two = 0;
        }
    }
    ask(boot, 72, all, 0, 0, 0, 0, 0); return root_two;
}
// ANOTHER PENDRIVE: a name that begins with 3: means a file on a second pendrive, as in 3:\\photos. It can be pulled out at any
// moment, so it is looked for anew each time, and nothing of it is kept.
// Which one? The first one at a USB socket that isn't the one Golem runs from, and that the firmware can read (FAT; not NTFS or
// exFAT). The answer is its top folder, to be closed again. 0 = there is none.
// three_look: is there a second pendrive now? If yes, open its top folder.
u64 three_look()
{
    if (!me) return 0;
    u64 mine = way_of(get64(me + 24)); u64 n = way_last(mine); u64 count = 0; u64 all = 0;
    u64 top = 0;
    if (ask(boot, 312, 2, (u64)name_file_system, 0, (u64)&count, (u64)&all, 0)) return 0;
    for (u64 i = 0; i < count && !top; i++) {
        u64 h = get64(all + i * 8); u64 w = way_of(h); u64 usb_ = 0;
        if (!w || h == get64(me + 24) || (n && way_last(w) == n && same_bytes((u8 *)w, (u8 *)mine, n))) continue;
        for (u64 at = 0; at < 1000 && !way_ends(w + at); at = at + get16(w + at + 2)) {
            if (get16(w + at) == 0x503) usb_ = 1;
            if (get16(w + at + 2) < 4) break;
        }
        u64 volume = 0;
        if (!usb_ || ask(boot, 152, h, (u64)name_file_system, (u64)&volume, 0, 0, 0)
            || ask(volume, 8, volume, (u64)&top, 0, 0, 0, 0)) top = 0;
    }
    ask(boot, 72, all, 0, 0, 0, 0, 0); return top;
}
// three_open: look; and if there's nothing, ask the firmware to look into everything that is plugged in (at a quick start it only
// wakes what it needs), and look once more.
u64 three_open()
{
    u64 top = three_look(); if (top || !me) return top;
    u64 count = 0; u64 all = 0; if (ask(boot, 312, 0, 0, 0, (u64)&count, (u64)&all, 0)) return 0;
    for (u64 i = 0; i < count; i++) ask(boot, 264, get64(all + i * 8), 0, 0, 1, 0, 0);
    ask(boot, 72, all, 0, 0, 0, 0, 0); return three_look();
}
// on_disk: does Golem live on the disk inside this PC (since it was installed), or on a pendrive? The way to where it came from
// says so: if it leads over a USB socket (kind 3, 5), it's a pendrive.
u64 on_disk()
{
    if (!me) return 0; u64 w = way_of(get64(me + 24)); if (!w) return 0;
    for (u64 at = 0; at < 1000 && !way_ends(w + at);) {
        if (get16(w + at) == 0x503) return 0;
        u64 n = get16(w + at + 2);
        if (n < 4) return 0;
        at = at + n;
    }
    return 1;
}
// lives_on: where your files are, in a word, for what is shown.
u8 *lives_on()
{
    if (root_pc && get64(ears + EAR_PC_KIND) == PC_MEMORY) return (u8 *)"this PC's memory";
    if (root_pc || on_disk()) return (u8 *)"Golem's disk";
    return (u8 *)"pendrive";
}
// files_end: a program closes: give both parts back.
void files_end()
{
    if (root_two) ask(root_two, 16, root_two, 0, 0, 0, 0, 0);
    if (root_pc) ask(root_pc, 16, root_pc, 0, 0, 0, 0, 0);
    if (root) ask(root, 16, root, 0, 0, 0, 0, 0);
    root = 0; root_pc = 0; root_two = 0;
}

// open_in: open a file or folder below this top folder. mode 1 = read, 3 = read and write, 3 with make = make it if it isn't
// there.
// The firmware wants names with two bytes per letter and with \ between folders, so the name is rewritten first.
// What comes back is the firmware's number for the open file; it must be closed again. 0 = there is no such file.
u8 wide_name[1024];
u64 open_in(u64 top, u8 *name, u64 mode, u64 make, u64 folder)
{
    u64 f = 0; u64 i = 0; u64 at = 0; u64 used = 0;
    while (name[at] && i < 500) {
        u64 c = letter_at(name + at, &used); if (c == '/') c = '\\';
        put16((u64)wide_name + i * 2, c); i++; at = at + used;
    }
    if (name[at]) return 0;                                // (too long: cut off, it would be another file)
    put16((u64)wide_name + i * 2, 0); if (make) mode = mode | 0x8000000000000000;
    if (ask(top, 8, top, (u64)&f, (u64)wide_name, mode, folder * 16, 0)) return 0;
    return f;
}

// A FOLDER THAT IS IN BOTH PLACES: whoever opens it gets the pendrive's half, and the PC's half is remembered with it here.
// next_in goes through the one and then the other, and close closes both. At most eight at once.
enum { PAIRS = 8, PAIR_NAME = 400 };
u64 pair_one[8]; u64 pair_other[8]; u64 pair_second[8];      // the two halves; 1 = we are in the second one now
u8 *pair_names;                                            // which folder it is
// pair_of: which pair is this open folder? PAIRS = none.
u64 pair_of(u64 f) { u64 i = 0; while (i < PAIRS && (!f || pair_one[i] != f)) i++; return i; }
// open_both: such a folder. When only one half can be opened, that one is all there is.
u64 open_both(u8 *name)
{
    u8 *in = name; if (!in[0]) in = (u8 *)"\\";
    u64 a = open_in(root, in, 1, 0, 0); u64 b = open_in(root_pc, in, 1, 0, 0);
    if (!a) return b;
    if (!b) return a;
    u64 i = 0; while (i < PAIRS && pair_one[i]) i++;
    if (!pair_names) pair_names = take(PAIRS * PAIR_NAME);
    if (i == PAIRS || !pair_names || length(route_plain) >= PAIR_NAME) { ask(b, 16, b, 0, 0, 0, 0, 0); return a; }
    pair_one[i] = a; pair_other[i] = b; pair_second[i] = 0;
    copy(pair_names + i * PAIR_NAME, route_plain, length(route_plain) + 1);
    return a;
}
// route_trial: the note about a program that is being tried: golem\trying is pendrive\golem\trying on the PC.
u8 *route_trial(u8 *to) { to[0] = 0; add(to, (u8 *)"pendrive\\"); add(to, route_plain); return to; }
// route_open: there are two places: find out which one is meant, and open it there.
u64 route_open(u8 *name, u64 mode, u64 make, u64 folder)
{
    u64 where_ = route(name); if (where_ == ON_STICK) return open_in(root, name, mode, make, folder);
    if (where_ == A_TRIAL) { u8 t[420]; return open_in(root_pc, route_trial(t), mode, make, folder); }
    if (where_ == IN_BOTH && mode == 1 && !make) return open_both(name);
    if (where_ == IF_THERE) {
        if (make && folder) return open_in(root, name, mode, make, folder);      // (a new folder for scripts)
        u64 f = open_in(root, name, 1, 0, 0);
        if (f && mode == 1) return f;
        if (f) { ask(f, 16, f, 0, 0, 0, 0, 0); return open_in(root, name, mode, make, folder); }
    }
    return open_in(root_pc, name, mode, make, folder);
}
// open: a file or folder, wherever it belongs. mode, make and folder are the same as in open_in.
u64 open(u8 *name, u64 mode, u64 make, u64 folder)
{
    u64 top = root; u64 three = 0; if (!name[0] || name[1] != ':') {
        if (root_pc) return route_open(name, mode, make, folder);
        return open_in(top, name, mode, make, folder);
    }
    if (name[0] == '2') { top = two_find(); name = name + 2; }
    else if (name[0] == '3') { three = three_open(); top = three; name = name + 2; }
    if (!top) return 0;
    if (!name[0]) name = (u8 *)"\\";
    u64 f = open_in(top, name, mode, make, folder); if (three) ask(three, 16, three, 0, 0, 0, 0, 0);
    return f;
}

// close: done with this file. (A folder that is in both places: with both halves.)
void close(u64 f)
{
    u64 i = pair_of(f); if (i < PAIRS) { u64 b = pair_other[i]; ask(b, 16, b, 0, 0, 0, 0, 0); pair_one[i] = 0; }
    ask(f, 16, f, 0, 0, 0, 0, 0);
}
// exists: is there a file or folder with this name? Just try to open it.
u64 exists(u8 *name) { u64 f = open(name, 1, 0, 0); if (f) close(f); return f != 0; }
// make_folder: make it, if it is not there yet.
void make_folder(u8 *name) { u64 f = open(name, 3, 1, 1); if (f) close(f); }
// delete: take a file away. 1 = it is gone.
u64 delete(u8 *name)
{
    u64 f = open(name, 3, 0, 0); if (!f) return 0; if (ask(f, 24, f, 0, 0, 0, 0, 0)) return 0; ear_file((u8 *)"deleted", name, 0);
    return 1;
}

// The firmware's note about an open file: +8 its size, +72 what kind (16 = folder), +80 its name.
u8 info[1200];
// get_info: get the note about an open file into "info".
u64 get_info(u64 f)
{
    u8 size[8]; put64((u64)size, 1200); return ask(f, 64, f, (u64)name_file_info, (u64)size, (u64)info, 0, 0) == 0;
}

u64 mend_one(u8 *name);                                    // further down
// read_file: the whole file into memory, with a 0 after it. 0 = it can't be read. Its size is left in file_size.
u8 *read_file(u8 *name)
{
    u64 f = open(name, 1, 0, 0); u8 size[8];
    if (!f && mend_one(name)) f = open(name, 1, 0, 0);     // a power cut took it away in the middle of saving: it's back
    if (!f) return 0;
    if (!get_info(f) || get64((u64)info + 72) & 16) { close(f); return 0; }
    // A task may never read the token: what it shows goes into a report.
    if ((record || play) && get16((u64)info + 80) % 32 == 't' % 32 && get16((u64)info + 82) % 32 == 'o' % 32
        && get16((u64)info + 84) % 32 == 'k' % 32) {
        close(f); return 0;
    }
    u64 all = get64((u64)info + 8); u8 *to = take(all + 1); u64 have = 0;
    while (to && have < all) {
        put64((u64)size, all - have);
        if (ask(f, 32, f, (u64)size, (u64)to + have, 0, 0, 0) || get64((u64)size) == 0) { give(to); to = 0; }
        else have = have + get64((u64)size);
    }
    close(f); file_size = all; if (to) ear_file((u8 *)"read", name, all);
    return to;
}
// lines_empty: how many lines at the bottom of the screen stay empty (golem/screen.c)? Every program asks when it opens the
// pendrive.
// wish_empty: read that number out of the settings, without the ears noting it, and without losing file_size.
u64 wish_empty()
{
    u64 was = file_size; ear_hush++; u8 *t = read_file(wish_file()); ear_hush--; u64 n = wish(t, (u8 *)"empty-lines", 4, 0, 10);
    give(t); file_size = was; return n;
}
// lines_empty: use that number.
void lines_empty() { lines_free = wish_empty(); if (all_rows > lines_free + 14) rows = all_rows - lines_free; }

// route_side: on which side does this file lie, when there are two places?
u64 route_side(u8 *name)
{
    u64 r = route(name); if (r != IF_THERE) return r;
    u64 f = open_in(root, name, 1, 0, 0); if (f) ask(f, 16, f, 0, 0, 0, 0, 0);
    if (f) return ON_STICK;
    return ON_PC;
}
// route_same: would it still lie on the same side with this other name?
u64 route_same(u8 *name, u8 *to)
{
    u64 k = 0; for (u64 i = 0; name[i]; i++) if (name[i] == '\\' || name[i] == '/') k = i + 1;
    u64 last = 0; for (u64 i = 0; to[i]; i++) if (to[i] == '\\' || to[i] == '/') last = i + 1;
    u8 t[1000]; if (k + length(to + last) > 900) return 0;
    copy(t, name, k); t[k] = 0; add(t, to + last); return route_side(name) == route_side(t);
}
// rename: only the name changes, inside the same folder. (When there are two places: a name that would belong into the other one
// isn't given. The file would seem to be gone.)
u64 rename(u8 *name, u8 *to)
{
    if (root_pc && name[0] && name[1] != ':' && !route_same(name, to)) return 0;
    u64 f = open(name, 3, 0, 0); if (!f) return 0;
    u64 went = 0;
    // (a task may not give the token another name)
    if (get_info(f) && !((record || play) && get16((u64)info + 80) % 32 == 't' % 32 && get16((u64)info + 82) % 32 == 'o' % 32
        && get16((u64)info + 84) % 32 == 'k' % 32)) {
        u64 last = 0; for (u64 i = 0; to[i]; i++) if (to[i] == '\\' || to[i] == '/') last = i + 1;
        u64 n = 0; u64 used = 0;
        while (to[last] && n < 255) {
            put16((u64)info + 80 + n * 2, letter_at(to + last, &used)); last = last + used; n++;
        }
        put16((u64)info + 80 + n * 2, 0);
        put64((u64)info, 80 + n * 2 + 2);
        went = ask(f, 72, f, (u64)name_file_info, 80 + n * 2 + 2, (u64)info, 0, 0) == 0;
    }
    close(f);
    if (went) {
        u8 t[600]; ear_text(t, name, 250); add(t, (u8 *)" > "); ear_text(t + length(t), to, 250);
        ear_file((u8 *)"renamed", t, 0);
    }
    return went;
}

// write_safe: never leaves half a file, and never none. The steps:
//   1. write the new text as NAME.new, and read it back to be sure
//   2. the old one becomes NAME.was      3. the new one becomes NAME      4. NAME.was goes
// The PC can lose its power between any two steps. Then either NAME is there, or NAME.was is. In Golem's own folders mend_files
// (golem/start.c) puts it right at the next start. In yours it happens as soon as somebody reads that file, or looks into that
// folder: mend_one and mend_own, below.
u64 write_safe(u8 *name, u8 *from, u64 n)
{
    if (length(name) > 290) return 0;                      // (no room for .new behind it)
    mend_one(name); u8 fresh[300]; u8 size[8]; fresh[0] = 0; add(fresh, name); add(fresh, (u8 *)".new");
    delete(fresh);
    u64 f = open(fresh, 3, 1, 0); if (!f) return 0;
    u64 done = 0; u64 bad = 0;
    while (done < n && !bad) {
        u64 part = n - done; if (part > 65536) part = 65536;
        // (a sign of life, for needle/extensions/live.c)
        put64((u64)size, part); if (ears) put64(ears + EAR_WROTE, get64(ears + EAR_WROTE) + 1);
        if (ask(f, 40, f, (u64)size, (u64)from + done, 0, 0, 0) || get64((u64)size) != part) bad = 1;
        done = done + part;
    }
    if (ask(f, 80, f, 0, 0, 0, 0, 0)) bad = 1;
    close(f);
    u8 *back = read_file(fresh);
    if (!back || file_size != n || !same_bytes(back, from, n)) bad = 1;
    if (back) fill(back, 0, file_size);                    // (it may have been your token)
    give(back);
    if (bad) { delete(fresh); return 0; }
    u8 was[300]; was[0] = 0; add(was, name); add(was, (u8 *)".was"); u64 old = exists(name);
    if (old) { delete(was); if (!rename(name, was)) { delete(fresh); return 0; } }
    if (!rename(fresh, name)) { if (old) rename(was, name); return 0; }      // it didn't work: the old one comes back
    if (old) delete(was);
    return 1;
}
// write_file: the same, and the ears hear it as one thing, not as all its steps.
u64 write_file(u8 *name, u8 *from, u64 n)
{
    ear_hush++; u64 went = write_safe(name, from, n); ear_hush--; if (went) ear_file((u8 *)"wrote", name, n);
    return went;
}

// mend_one: was the power cut while exactly this file was saved? Then NAME is gone, and NAME.was and NAME.new are both there.
// Only then: the new one becomes NAME (it was checked before the old one moved), and the old one goes. If that can't be done, the
// old one comes back. 1 = NAME is there again.
// (If only one of the two is there, it's no trace of ours: it may be a file of yours that just has such a name. Then nothing is
// touched.)
u64 mend_one(u8 *name)
{
    u64 n = length(name); if (n > 290) return 0;
    u8 was[300]; copy(was, name, n + 1); add(was, (u8 *)".was"); u8 fresh[300];
    copy(fresh, name, n + 1); add(fresh, (u8 *)".new");
    if (!exists(was) || !exists(fresh) || exists(name)) return 0;
    if (rename(fresh, name)) { delete(was); return 1; }
    return rename(was, name);
}

// next_in: go through a folder. Each call leaves the next name in "found"; 0 = no more.
u8 found[256];
// pair_shows: this name was found in one half of a folder that is in both places. Does it belong to that half? What doesn't,
// isn't
// shown: it's another one with the same name, such as the scripts of a Golem that lives on the PC's disk.
u64 pair_shows(u64 i)
{
    u8 t[700]; t[0] = 0; add(t, pair_names + i * PAIR_NAME); if (t[0]) add(t, (u8 *)"\\"); add(t, found);
    u64 r = route(t); u64 second = pair_second[i];
    if (r == IN_BOTH || r == IF_THERE) {
        if (!second) return 1;
        u64 f = open_in(root, t, 1, 0, 0); if (f) ask(f, 16, f, 0, 0, 0, 0, 0);
        return !f;
    }
    if (second) return r == ON_PC;
    return r == ON_STICK;
}
// Names starting with a dot (the folder itself, and the one above it) are left out.
u64 next_in(u64 folder)
{
    u8 size[8]; u64 pair = pair_of(folder);
    while (1) {
        u64 in = folder; if (pair < PAIRS && pair_second[pair]) in = pair_other[pair];
        put64((u64)size, 1200);
        if (ask(in, 32, in, (u64)size, (u64)info, 0, 0, 0) || get64((u64)size) == 0) {
            if (pair < PAIRS && !pair_second[pair]) { pair_second[pair] = 1; continue; }
            return 0;
        }
        u64 i = 0;
        u64 k = 0;
        while (i < 252 && get16((u64)info + 80 + k * 2)) { i = i + letter_put(found + i, get16((u64)info + 80 + k * 2)); k++; }
        found[i] = 0;
        if (found[0] != '.' && (pair == PAIRS || pair_shows(pair))) return 1;
    }
}

// mend_own: the same for everything in one folder: called when you look into it. After each one the folder is opened again,
// because its list has changed. (At most 50, so it always ends.)
void mend_own(u8 *folder)
{
    for (u64 i = 0; i < 50; i++) {
        u8 *in = folder; if (!in[0]) in = (u8 *)"\\"; u64 f = open(in, 1, 0, 0); if (!f) return;
        u8 name[600]; u64 left = 0;
        while (!left && next_in(f)) {
            u64 n = length(found); if (n < 5 || !same(found + n - 4, (u8 *)".was") || length(folder) + n > 280) continue;
            name[0] = 0; if (in[0] != '\\') { add(name, folder); add(name, (u8 *)"\\"); } add(name, found);
            n = length(name) - 4; copy(name + n, (u8 *)".new", 5); left = exists(name); name[n] = 0;
            if (left && exists(name)) left = 0;
        }
        close(f); if (!left || !mend_one(name)) return;
    }
}
