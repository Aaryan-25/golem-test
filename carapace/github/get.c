// carapace/github/get.c: mantle get: big disks for Mantle's rooms, from GitHub
//
//   mantle get            which disks are there?
//   mantle get ubuntu     bring this one: onto the second part (2:\mantle\disks) if there is one, or else into mantle\disks, if there's room
//   mantle browser        the word BROWSER in Lantern: bring the disk "browser", if it isn't here yet, and start a room from it
//
// GitHub sends a file in one go, and the memory for its answers has 4 MB. So a disk lies there in pieces of 3 MB, on a branch of
// its own called "disks" (builder/pieces.sh makes them):
//   disks/ubuntu/list.txt       its name (ubuntu.img), its size in bytes, the number of pieces, and then a line for each piece: its fingerprint (SHA-256). "zeros" behind it: there's nothing
//                               but zeros in it, so it isn't on GitHub at all
//   disks/ubuntu/00, 01, ...    the pieces
// They are put together in ubuntu.img.part. Each one is checked when it comes, and once more when it has been read back from the
// pendrive. Only when all are there it gets its real name, so there's never half a disk called ubuntu.img. If something stops it
// (the phone, the power, Esc), the next mantle get ubuntu looks at what is there already, and only brings the rest.
enum { GET_PIECE = 3145728, GET_MOST = 4095 };  // a piece; and the biggest disk, in MB: FAT32 can't have a file of 4 GB

// get_good: may this be the name of a file? It comes from GitHub, or from you, and must not lead to another folder.
u64 get_good(u8 *t)
{
    u64 n = length(t);
    if (!n || n > 40 || t[0] == '.') return 0;
    for (u64 i = 0; i < n; i++) if (!token_letter(t[i])) return 0;
    return 1;
}
// get_line: the next line of a text (at most 99 letters of it) into "to". The answer: where the one after it begins.
u8 *get_line(u8 *p, u8 *to)
{
    u64 n = 0; while (*p && *p != '\n') { if (*p != 13 && n < 99) { to[n] = *p; n++; } p++; }
    to[n] = 0; if (*p) p++;
    return p;
}
// get_count: a line that is a number, and nothing else. 0 = it isn't.
u64 get_count(u8 *t)
{
    u64 v = 0; u64 i = 0;
    while (is_number(t[i]) && i < 11) {
        v = v * 10 + t[i] - '0'; i++;
    }
    if (t[i]) return 0;
    return v;
}
// get_right: do these bytes have the fingerprint that this line begins with?
u64 get_right(u8 *p, u64 n, u8 *line)
{
    u8 h[32]; sha256(h, p, n); if (length(line) < 64) return 0;
    u8 *hex = (u8 *)"0123456789abcdef";
    for (u64 i = 0; i < 32; i++) if (line[i * 2] != hex[h[i] >> 4] || line[i * 2 + 1] != hex[h[i] & 15]) return 0;
    return 1;
}
// get_place: the name of this disk's file: on the second part (two = 1), or on Golem's own.
u8 *get_place(u8 *t, u64 two, u8 *name, u8 *more)
{
    t[0] = 0;
    if (two) add(t, (u8 *)"2:\\");
    add(t, (u8 *)"mantle\\disks\\"); add(t, name); add(t, more);
    return t;
}
// get_room: how many bytes are free there?
u64 get_room(u64 two)
{
    u64 top = root; if (root_pc) top = root_pc;
    if (two) top = two_find();
    u8 size[8]; put64((u64)size, 1200); if (!top || ask(top, 64, top, (u64)name_file_room, (u64)size, (u64)info, 0, 0)) return 0;
    return get64((u64)info + 24);
}
// get_size: how many bytes a file has. 0 = it isn't there.
u64 get_size(u8 *name)
{
    u64 f = open(name, 1, 0, 0); u64 n = 0;
    if (f) {
        if (get_info(f)) n = get64((u64)info + 8);
        close(f);
    }
    return n;
}

// get_read, get_write: one piece, at its place in the open file.
u64 get_read(u64 f, u64 at, u8 *to, u64 n)
{
    u8 size[8]; u64 have = 0; if (ask(f, 56, f, at, 0, 0, 0, 0)) return 0;
    while (have < n) {
        put64((u64)size, n - have);
        if (ask(f, 32, f, (u64)size, (u64)to + have, 0, 0, 0) || !get64((u64)size)) return 0;
        have = have + get64((u64)size);
    }
    return 1;
}
// get_write: write one piece at its own place in a big file. In bites of 64 KB, because the firmware is slow or fails with bigger
// ones. 1 = all of it is on the disk.
u64 get_write(u64 f, u64 at, u8 *from, u64 n)
{
    u8 size[8]; u64 done = 0; if (ask(f, 56, f, at, 0, 0, 0, 0)) return 0;
    while (done < n) {
        u64 k = n - done; if (k > 65536) k = 65536;
        // (a sign of life, as in write_safe)
        put64((u64)size, k); if (ears) put64(ears + EAR_WROTE, get64(ears + EAR_WROTE) + 1);
        if (ask(f, 40, f, (u64)size, (u64)from + done, 0, 0, 0) || get64((u64)size) != k) return 0;
        done = done + k;
    }
    return ask(f, 80, f, 0, 0, 0, 0, 0) == 0;
}

// get_far: how far it is: on the screen a number now and then, and on Lantern's picture one line at the bottom.
void get_far(u8 *name, u64 i, u64 count, u64 all)
{
    u64 mb = (i + 1) * 3; if (i + 1 == count) mb = (all + 1048575) / 1048576;
    if ((i + 1) * 8 / count != i * 8 / count) { show((u8 *)" "); show_number(mb); }
    if (page_text && !quiet) {
        u8 t[120]; t[0] = 0; add(t, name); add(t, (u8 *)": "); add_number(t, mb, 0);
        add(t, (u8 *)" of "); add_number(t, (all + 1048575) / 1048576, 0);
        add(t, (u8 *)" MB (Esc: stop)"); page_tell(t);
    }
}
// get_pieces: bring all pieces that aren't there yet into the open file f. have = how long it was. 0 = all is well, or else what
// isn't.
u8 *get_pieces(u64 f, u64 have, u8 *what, u8 *name, u64 all, u64 count, u8 *lines, u8 *box)
{
    u8 line[100]; u64 kept = 0;
    for (u64 i = 0; i < count; i++) {
        u64 at = i * GET_PIECE; u64 n = all - at; if (n > GET_PIECE) n = GET_PIECE;
        lines = get_line(lines, line); alarm_clock(1800);  // (half an hour for each piece, not for all of them)
        // This piece is here already, and right: go on.
        if (at + n <= have && get_read(f, at, box, n) && get_right(box, n, line)) {
            kept++; get_far(name, i, count, all); continue;
        }
        if (!record && !play && key_now() == ESC) return (u8 *)"stopped by Esc";
        // A piece of zeros isn't fetched at all.
        if (same(line + 64, (u8 *)" zeros")) fill(box, 0, n);
        else {
            // Else fetch it, and try a second time if it comes wrong.
            u8 path[120]; path[0] = 0; add(path, (u8 *)"disks/"); add(path, what);
            add(path, (u8 *)"/"); add_number(path, i, 2); add(path, (u8 *)"?ref=disks");
            u64 good_ = 0;
            for (u64 tries = 0; tries < 2 && !good_; tries++) {
                if (!github((u8 *)"GET", golem_repo(), path, (u8 *)".raw", 0, 0)) return (u8 *)"a piece couldn't be fetched";
                good_ = answer_size == n && get_right(answer, n, line);
            }
            if (!good_) return (u8 *)"a piece came twice with a wrong fingerprint";
            copy(box, answer, n);
        }
        // Write it, wipe our copy, read it back, and compare: only then does it count.
        if (!get_right(box, n, line)) return (u8 *)"its list is wrong";
        if (!get_write(f, at, box, n)) return (u8 *)"the pendrive didn't take a piece (full?)";
        fill(box, 1, n);
        if (!get_read(f, at, box, n) || !get_right(box, n, line)) return (u8 *)"a piece came back from the pendrive wrong";
        get_far(name, i, count, all);
    }
    if (kept) {
        show((u8 *)"   ("); show_number(kept); show((u8 *)" of "); show_number(count);
        show((u8 *)" pieces were here already)");
    }
    return 0;
}

// get_names: which disks are there on GitHub?
void get_names()
{
    if (!github((u8 *)"GET", golem_repo(), (u8 *)"disks?ref=disks", (u8 *)"+json", 0, 0)) {
        show_line((u8 *)"mantle get: the list of disks couldn't be fetched (or there are none yet)");
        return;
    }
    u8 *p = answer; u64 n = 0; show_line((u8 *)"Disks on GitHub (mantle get NAME brings one):");
    while (*p) {                                           // (the list has   "name": "ubuntu"   for each folder)
        if (!starts(p, (u8 *)"\"name\":")) { p++; continue; }
        p = p + 7; while (*p == ' ') p++;
        if (*p != '"') continue;
        p++; u8 t[100]; u64 k = 0; while (*p && *p != '"') { if (k < 99) { t[k] = *p; k++; } p++; }
        t[k] = 0; if (get_good(t)) { show((u8 *)"    "); show_line(t); n++; }
    }
    if (!n) show_line((u8 *)"    none yet");
}

// disk_get: bring this disk. Without a name: which ones are there?
void disk_get(u8 *what)
{
    if (!*what) { get_names(); return; }
    if (!get_good(what)) { show_line((u8 *)"mantle get: that can't be the name of a disk"); return; }
    u8 t[120]; t[0] = 0; add(t, (u8 *)"disks/"); add(t, what); add(t, (u8 *)"/list.txt?ref=disks");
    if (!github((u8 *)"GET", golem_repo(), t, (u8 *)".raw", 0, 0)) {
        show_line((u8 *)"mantle get: its list couldn't be fetched. mantle get says which disks there are.");
        return;
    }
    u8 name[100]; u8 line[100]; u8 *p = get_line(answer, name); p = get_line(p, line);
    u64 all = get_count(line); p = get_line(p, line); u64 count = get_count(line);
    if (!get_good(name) || !all || all / 1048576 >= GET_MOST || count != (all + GET_PIECE - 1) / GET_PIECE) {
        show_line((u8 *)"mantle get: its list is wrong");
        return;
    }
    for (u64 two = 0; two < 2; two++) if (exists(get_place(t, two, name, (u8 *)""))) {
        show((u8 *)"It's here already: "); show_line(t);
        return;
    }
    // Where to? 8 MB stay free on Golem's own part, for its updates.
    // Is there room for it? First on the second part of the pendrive, else on the first.
    u64 two = two_find() != 0; if (!two) { make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\disks"); }
    u64 have = 0; u64 fits = 0;
    while (1) {
        get_place(t, two, name, (u8 *)".part"); have = get_size(t); if (have > all) { delete(t); have = 0; }
        u64 spare = 8388608; if (two) spare = 1048576;
        fits = get_room(two) >= all - have + spare; if (fits || !two) break;
        two = 0; make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\disks");
    }
    if (!fits) {
        show((u8 *)"mantle get: there's no room for it on the pendrive: it has ");
        show_number(all / 1048576); show((u8 *)" MB.");
        if (!two_find()) show((u8 *)" A second part has plenty: part look");
        show((u8 *)"\n");
        return;
    }
    // Fetch all pieces into a file that ends in .part.
    u8 *lines = take(length(p)); u8 *box = take(GET_PIECE); u64 f = 0; if (lines && box) f = open(t, 3, 1, 0);
    if (!f) {
        give(lines); give(box);
        show_line((u8 *)"mantle get: not enough memory, or the pendrive can't be written to");
        return;
    }
    copy(lines, p, length(p)); show(t); show((u8 *)", MB of "); show_number((all + 1048575) / 1048576); show((u8 *)":");
    u8 *no = get_pieces(f, have, what, name, all, count, lines, box); close(f); give(lines); give(box);
    alarm_clock(0); if (record && !play) alarm_clock(1800);
    show((u8 *)"\n");
    // Only when every piece is there does it get its real name. So a half one can never be started.
    if (!no && (get_size(t) != all || !rename(t, name))) no = (u8 *)"all pieces are there, but it couldn't get its name";
    if (no) {
        show((u8 *)"mantle get: "); show(no);
        show_line((u8 *)". What came stays; the same command goes on from there.");
        return;
    }
    get_place(t, two, name, (u8 *)""); ear_file((u8 *)"wrote", t, all); show((u8 *)"It's whole: ");
    show(t); show((u8 *)". Start it: mantle disk "); show_line(name);
}

// browser_ready: is everything there for the room with the browser? What's missing is made: its disk comes from GitHub, once, and
// it gets settings of its own (mantle/walls/may.c explains such a file).
// If you changed those settings, yours count: only a file that isn't there is written. 1 = it can start.
// (test/rooms/browser/make.sh made the disk.)
// browser_disk: is the browser's disk on the pendrive, on its second part or on Golem's?
u64 browser_disk()
{
    u8 t[120];
    return exists(get_place(t, 1, (u8 *)"browser.img", (u8 *)"")) || exists(get_place(t, 0, (u8 *)"browser.img", (u8 *)""));
}
// browser_ready: is all there for the room with the browser: its disk, and the script with its settings? What is missing is
// fetched or written. 1 = the room can start.
u64 browser_ready()
{
    if (!browser_disk()) {
        show_line((u8 *)"The browser's room isn't here yet. It comes from GitHub, once. Esc stops it; the next time it goes on from there.");
        disk_get((u8 *)"browser"); if (!browser_disk()) return 0;
    }
    if (exists((u8 *)"mantle\\rooms\\browser.txt")) return 1;
    u8 *t = (u8 *)"# The room with the browser. mantle start browser starts it.\r\ndisk browser.img\r\nmemory 512\r\ninternet yes\r\nsecond wall full\r\n";
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\rooms");
    if (write_file((u8 *)"mantle\\rooms\\browser.txt", t, length(t))) return 1;
    show_line((u8 *)"The browser's settings couldn't be written: is the pendrive full?"); return 0;
}
