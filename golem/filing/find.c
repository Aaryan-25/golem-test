// golem/filing/find.c: where: finding a word in your files; the date; and which command is which
// (It belongs to golem/filing/paths.c, which says what all of it is about.)

// holds: is the word in this text? Big and small letters count as the same. The answer is the line, 0 = no.
u64 holds(u8 *t, u64 n, u8 *word)
{
    u64 l = length(word); u64 line_ = 1;
    for (u64 i = 0; i + l <= n; i++) {
        if (t[i] == '\n') line_++;
        u64 k = 0;
        while (k < l && lower(t[i + k]) == lower(word[k])) k++;
        if (k == l) return line_;
    }
    return 0;
}
u64 find_many;
// find_in: look through one folder and all folders in it, for a word in names and in texts. The names are collected first,
// because the firmware can't keep many folders open.
void find_in(u8 *folder, u8 *word, u64 deep)
{
    // Collect all names of this folder first.
    u64 f = open(folder, 1, 0, 0); u8 *names_ = take(65536);
    if (!f || !names_) {
        if (f) close(f);
        give(names_);
        return;
    }
    u64 at = 0;
    while (next_in(f)) {
        u64 n = length(found);
        if (same(found, (u8 *)".") || same(found, (u8 *)"..") || at + n + 2 > 65000) continue;
        copy(names_ + at, found, n + 1); at = at + n + 1;
    }
    close(f); u64 i = 0;
    // One name after the other. Golem's own files are left out.
    while (i < at && find_many < 200) {
        u8 *n = names_ + i; i = i + length(n) + 1;
        if (length(folder) + length(n) > PATH_LONG - 4) continue;
        u8 a[400]; path_join(a, folder, n); u8 *p = a;
        if (*p == '\\') p++;
        u64 folder_ = is_folder(a); u64 yours = filing_yours(p) || in_bin(p);
        if (!yours && !(folder_ && same(p, (u8 *)"bin"))) continue;
        // Is the word in the name?
        if (holds(n, length(n), word)) { show((u8 *)"  "); show_line(p); find_many++; }
        if (folder_) { if (deep < FILING_DEEP) find_in(a, word, deep + 1); continue; }
        u64 l = length(n); u64 size = 0; u64 g = open(a, 1, 0, 0);
        if (g) {
            if (get_info(g)) size = get64((u64)info + 8);
            close(g);
        }
        // Is it in the text? Only small texts are read.
        if (l < 4 || size > 1000000 || (!same(n + l - 4, (u8 *)".txt") && !same(n + l - 3, (u8 *)".md"))) continue;
        u8 *t = read_file(a);
        if (!t) continue;
        u64 where = holds(t, file_size, word); give(t);
        if (where) {
            show((u8 *)"  "); show(p); show((u8 *)", line "); show_number(where); show((u8 *)"\n");
            find_many++;
        }
    }
    give(names_);
}
// find_command: the command where: which of your files have this word in their name or text?
void find_command(u8 *word)
{
    if (!*word) {
        show_line((u8 *)"where: which word?");
        return;
    }
    find_many = 0; find_in((u8 *)"\\", word, 0);
    if (!find_many) show_line((u8 *)"found nowhere in your files");
}
// day_name: a day of the week. The count begins at Saturday, because the sum that finds the day does.
u8 *day_name(u64 d)
{
    if (d == 0) return (u8 *)"Saturday";
    if (d == 1) return (u8 *)"Sunday";
    if (d == 2) return (u8 *)"Monday";
    if (d == 3) return (u8 *)"Tuesday";
    if (d == 4) return (u8 *)"Wednesday";
    if (d == 5) return (u8 *)"Thursday";
    return (u8 *)"Friday";
}
// date_command: the command date: the day of the week, the date and the time.
void date_command()  // (the day of the week by Zeller's old sum: January and February count to the year before)
{
    u8 t[16];
    if (ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0)) {
        show_line((u8 *)"date: the clock doesn't answer");
        return;
    }
    u64 y = get16((u64)t); u64 m = t[2]; u64 d = t[3]; u8 b[60]; b[0] = 0;
    u64 a = m; u64 c = y;
    if (a < 3) {
        a = a + 12; c--;
    }
    add(b, day_name((d + 13 * (a + 1) / 5 + c + c / 4 - c / 100 + c / 400) % 7));
    add(b, (u8 *)", "); add_number(b, d, 0); add(b, (u8 *)"."); add_number(b, m, 0);
    add(b, (u8 *)"."); add_number(b, y, 0);
    add(b, (u8 *)", "); add_number(b, t[4], 2); add(b, (u8 *)":"); add_number(b, t[5], 2); show_line(b);
}
// filing: is this one of the words here? Then do it. 1 = it was.
u64 filing(u8 *word, u8 *rest)
{
    if (same(word, (u8 *)"copy")) copy_or_move(rest, 0);
    else if (same(word, (u8 *)"move")) copy_or_move(rest, 1);
    else if (same(word, (u8 *)"delete")) into_bin(rest);
    else if (same(word, (u8 *)"bin")) bin_command(rest);
    else if (same(word, (u8 *)"where")) find_command(rest);
    else if (same(word, (u8 *)"date")) date_command();
    else if (same(word, (u8 *)"folder")) {
        u8 a[400]; path_plain(a, rest);
        if (!a[0]) show_line((u8 *)"folder: which name?");
        else if (exists(a)) show_line((u8 *)"folder: that name is there already"); else {
            make_folder(a);
            if (exists(a)) show_line((u8 *)"made");
            else show_line((u8 *)"folder: it couldn't be made");
        }
    }
    else return 0;
    return 1;
}
