// mantle/drives/given.c: a file of yours for the room: on a CD that is put in while it waits
//
// SHARED ROOM in Lantern's menu, or "mantle room give FILE". Nobody can put a file onto a disk that a running system is using:
// that system would mix up what it remembers with what is there now. But every system knows that a CD can be changed at any
// moment. So Mantle burns a pretend CD with the one file on it, while the room stands still, and puts it into its drive. When the
// room goes on, the drive says "there's a new one", and the file is there. The CD lies only in memory: it isn't in a save, and
// the drive is empty then.
//
// Only a room that may share gets one (SHARING in its settings; off at first). It has a CD drive from its start on, an empty one.
// The other direction, out of a room, is the shared folder (mantle/drives/shared.c).
//
// THE CD is cut into sectors of 2048 bytes. Everybody agreed on how a file is found on it (ISO 9660), with short names in capital
// letters; and Microsoft on a second list beside it with long names (Joliet), which Windows and Linux both prefer.
//   16 what this CD is     17 the same for the long names     18 "that's all"     19 to 22 the folders, short and long, each with its numbers in both ways
//   23 the top folder     24 the top folder with the long name     25 the file
enum { G_ABOUT = 16, G_WIDE = 17, G_ENDS = 18, G_ROWS = 19, G_TOP = 23, G_TOP_LONG = 24, G_FILE = 25, G_AFTER = 16 };
// both4: these CDs write numbers twice: small end first, and then big end first. Four bytes each.
void both4(u8 *p, u64 v) { put32((u64)p, v); cd_big_put(p + 4, v); }
// both2: two bytes each.
void both2(u8 *p, u64 v) { put16((u64)p, v); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
// given_line: a line in a folder: which sector, how many bytes, folder (2) or file (0), and its name. The answer: how long the
// line is.
u64 given_line(u8 *p, u64 at, u64 size, u64 kind, u8 *name, u64 n)
{
    u64 l = 33 + n; if (l & 1) l++;
    p[0] = (u8)l; both4(p + 2, at); both4(p + 10, size); p[18] = 120; p[19] = 1; p[20] = 1;      // (1 January 2020)
    p[25] = (u8)kind; both2(p + 28, 1); p[32] = (u8)n; copy(p + 33, name, n); return l;
}
// given_about: the sector that says what this CD is. long_: 1 = the one for long names.
void given_about(u8 *d, u64 all, u64 long_)
{
    u8 *p = d + (G_ABOUT + long_) * CD_SECTOR; u8 zero[2]; zero[0] = 0; p[0] = (u8)(1 + long_);
    copy(p + 1, (u8 *)"CD001", 5); p[6] = 1;
    fill(p + 8, ' ', 64); fill(p + 190, ' ', 623); u8 *name = (u8 *)"FROM GOLEM";
    if (long_) {
        for (u64 i = 0; i < 16; i++) {
            p[40 + i * 2] = 0;
            if (i < 10) p[41 + i * 2] = name[i];
        }
        copy(p + 88, (u8 *)"%/E", 3);
    }
    else copy(p + 40, name, 10);
    both4(p + 80, all); both2(p + 120, 1); both2(p + 124, 1); both2(p + 128, CD_SECTOR); both4(p + 132, 10);
    u64 rows_ = G_ROWS + long_ * 2; put32((u64)p + 140, rows_); cd_big_put(p + 148, rows_ + 1);
    given_line(p + 156, G_TOP + long_, CD_SECTOR, 2, zero, 1); fill(p + 813, '0', 16);
    fill(p + 830, '0', 16); fill(p + 847, '0', 16);
    fill(p + 864, '0', 16); p[881] = 1;
    // the list of folders: only the top one
    for (u64 k = 0; k < 2; k++) {
        u8 *r = d + (rows_ + k) * CD_SECTOR; r[0] = 1;
        if (k) { cd_big_put(r + 2, G_TOP + long_); r[7] = 1; } else { put32((u64)r + 2, G_TOP + long_); r[6] = 1; }
    }
}
// given_short: the short name: at most 8 letters, a point, and at most 3. Everything odd becomes a _.
u64 given_short(u8 *to, u8 *name)
{
    u64 l = length(name); u64 dot_ = l; for (u64 i = 0; i < l; i++) if (name[i] == '.') dot_ = i;
    u64 n = 0;
    for (u64 part_ = 0; part_ < 2; part_++) {
        u64 i = 0; u64 end = dot_; u64 most = 8; if (part_) { i = dot_ + 1; end = l; most = 3; to[n] = '.'; n++; }
        for (u64 k = 0; i < end && k < most; k++) {
            u64 c = name[i]; if (c >= 'a' && c <= 'z') c = c - 32;
            if (!((c >= 'A' && c <= 'Z') || is_number(c))) c = '_';
            to[n] = (u8)c; n++; i++;
        }
    }
    copy(to + n, (u8 *)";1", 2); return n + 2;
}
// given_burn: put the CD together, around the file, which lies at its place already.
void given_burn(u8 *d, u64 all, u8 *name, u64 size)
{
    u8 one[2]; one[0] = 0; one[1] = 1; given_about(d, all, 0); given_about(d, all, 1);
    u8 *e = d + G_ENDS * CD_SECTOR; e[0] = 255; copy(e + 1, (u8 *)"CD001", 5); e[6] = 1;
    for (u64 long_ = 0; long_ < 2; long_++) {
        u8 *p = d + (G_TOP + long_) * CD_SECTOR; u64 at = G_TOP + long_; u8 t[140]; u64 n = 0;
        u64 i = given_line(p, at, CD_SECTOR, 2, one, 1); i = i + given_line(p + i, at, CD_SECTOR, 2, one + 1, 1);
        if (long_) { u64 used = 0; for (u64 k = 0; name[k] && n < 126; k = k + used) {
            // (two bytes for each letter, big end first)
            u64 c = letter_at(name + k, &used); t[n] = (u8)(c >> 8); t[n + 1] = (u8)c; n = n + 2; } }
        else n = given_short(t, name);
        given_line(p + i, G_FILE, size, 0, t, n);
    }
}
// cd_news: what is in the drive is another one now, or it's empty. The room hears of it at its next question.
void cd_news()
{
    if (!drive_(DRIVE_CD, D_AT)) fill((u8 *)drive_note(DRIVE_CD), 0, D_STEP);
    ide_put(1, I_THERE, 1); ide_put(1, I_CHANGED, 1);
}
// given_folder: where the files lie that SHARED ROOM offers.
u8 *given_folder() { return (u8 *)"mantle\\shared\\"; }
// given_find: the file with this name: as you typed it; or in mantle\shared, on either part.
u64 given_find(u8 *name, u8 *path)
{
    if (length(name) > 200) return 0;
    path[0] = 0; add(path, name); if (exists(path)) return 1;
    path[0] = 0; add(path, (u8 *)"2:\\"); add(path, given_folder()); add(path, name); if (exists(path)) return 1;
    path[0] = 0; add(path, given_folder()); add(path, name); return exists(path);
}
// rooms_begin: does this text begin with that one? Big or small letters don't matter.
u64 rooms_begin(u8 *t, u8 *with) { while (*with) { if (lower(*t) != *with) return 0; t++; with++; } return 1; }
// room_give: the room that waits gets this file. 0 = it doesn't, and it's said why.
u64 room_give(u8 *name)
{
    u8 path[260];
    if (!may_shared()) {
        show_line((u8 *)"This room may not share. SAVES, its name, PERMISSIONS, SHARING; it counts from its next start on.");
        return 0;
    }
    if (!ide(1, I_THERE)) { show_line((u8 *)"This room began without a CD drive: that comes with its next start."); return 0; }
    if (!given_find(name, path)) { show((u8 *)"There's no such file: "); show_line(name); return 0; }
    u64 f = open(path, 1, 0, 0); u64 size = 0; u64 fine = f != 0; if (f) fine = get_info(f) && !(get64((u64)info + 72) & 16);
    if (fine) size = get64((u64)info + 8);
    // (your token and what lies in Golem's own folder never go into a room, whoever asks. The file's real name counts, not how it
    // was typed)
    u8 *only = path; for (u64 i = 0; path[i]; i++) if (path[i] == '\\' || path[i] == '/') only = path + i + 1;
    if (fine && get16((u64)info + 80) % 32 == 't' % 32 && get16((u64)info + 82) % 32 == 'o' % 32
        && get16((u64)info + 84) % 32 == 'k' % 32) fine = 0;
    u8 *p = path; if (p[0] == '2' && p[1] == ':') p = p + 2;
    while (*p == '\\' || *p == '/') p++;
    for (u64 i = 0; p[i]; i++) if (p[i] == '.' && (p[i + 1] == '.' || p[i + 1] == '\\' || p[i + 1] == '/')) fine = 0;
    if (rooms_begin(p, (u8 *)"golem\\") || rooms_begin(p, (u8 *)"golem/")) fine = 0;
    if (!fine) { if (f) close(f); show_line((u8 *)"That's no file for a room."); return 0; }
    u64 all = G_FILE + (size + CD_SECTOR - 1) / CD_SECTOR + G_AFTER; drive_wipe(DRIVE_CD); u64 at = 0;
    if (size < DISK_MOST) at = drive_take(DRIVE_CD, all * CD_SECTOR, IS_CD);
    if (at && big_moves(f, 0, (u8 *)at + G_FILE * CD_SECTOR, size, 0) != size) { drive_wipe(DRIVE_CD); at = 0; }
    close(f); cd_news();
    if (!at) {
        show_line((u8 *)"It doesn't fit into memory beside this room, or it can't be read. Its CD drive is empty now.");
        return 0;
    }
    given_burn((u8 *)at, all, only, size); u8 *n = drive_name(DRIVE_CD); n[0] = '+'; ear_text(n + 1, only, 57);
    put64(drive_note(DRIVE_CD) + D_MARK, 1); ear_file((u8 *)"read", path, size); heard_room((u8 *)"was given a file");
    show((u8 *)"The room finds "); show(only); show_line((u8 *)" on its CD.");
    return 1;
}
