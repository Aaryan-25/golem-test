// search: looks for words in all files
// touches: end
// key: search = Ctrl+U  Look in all files
// setting: letters = same [same|differ]  Are big and small letters the same?
// setting: old = off [off|on]  Also look in versions and mine (older copies)
// info: It shows every line that has the words in it. Enter opens that text at that line. To come back: Ctrl+N (the extension texts).
// info: On the command screen: search WORDS shows them, and edit FILE LINE opens one.
// info: Files bigger than 2 MB, programs and pictures are left out. So is the token.

u8 want[210]; u8 *rows_; u64 rows_size; u64 count; u64 waiting; u64 differ;
enum { ROWS_ROOM = 200000, MOST = 900 };
u64 name_long[900];  // for each row: how many letters of it are the file's name (a name can have a space and a digit in it)

// fits: do these letters fit what is looked for?
u64 fits(u8 *t, u64 n)
{
    for (u64 i = 0; i < n; i++) if (t[i] != want[i] && (differ || lower(t[i]) != lower(want[i]))) return 0; return 1;
}
// look_in: look through one file. What isn't a text, or is very big, is left out.
void look_in(u8 *name)
{
    u8 *t = read_file(name); u64 size = file_size; if (!t) return;
    u64 n = length(want); u64 line = 1; u64 first = lower(want[0]); if (size > 2000000) size = 0;
    for (u64 i = 0; i < size && i < 1000; i++) if (!t[i]) size = 0;                 // a 0 in it: not a text
    for (u64 p = 0; p + n <= size && count < MOST; p++) {
        if (t[p] == '\n') { line++; continue; }
        if (lower(t[p]) != first || !fits(t + p, n)) continue;
        u64 a = p; while (a > 0 && t[a - 1] != '\n') a--;
        u64 e = p; while (e < size && t[e] != '\n') e++;
        u8 r[420]; r[0] = 0; add(r, name); add(r, (u8 *)" "); add_number(r, line, 0); while (length(r) < 34) add(r, (u8 *)" ");
        add(r, (u8 *)"  "); while (a < p && t[a] == ' ') a++;
        u64 m = e - a; if (m > 130) m = 130;
        u64 l = length(r); copy(r + l, t + a, m); r[l + m] = 0; for (u64 i = l; r[i]; i++) if (r[i] < 32) r[i] = ' ';
        if (rows_size + l + m + 4 > ROWS_ROOM) break;
        // one row for each line
        copy(rows_ + rows_size, r, l + m); rows_size = rows_size + l + m; rows_[rows_size] = '\n'; rows_size++;
        rows_[rows_size] = 0; name_long[count] = length(name); count++; p = e - 1;
    }
    give(t);
}
// text_file: by its name: can this be a text? The token is never looked into.
u64 text_file(u8 *t)
{
    u64 n = length(t); u8 *no = (u8 *)".efi.png.bmp.new.jpg.zip"; if (n < 4) return 1;
    for (u64 i = 0; i < 24; i = i + 4) { u64 k = 0; while (k < 4 && lower(t[n - 4 + k]) == no[i + k]) k++; if (k == 4) return 0; }
    return !(lower(t[0]) == 't' && lower(t[1]) == 'o' && lower(t[2]) == 'k');
}
// walk: through a folder, and the folders in it, but not deeper than 6.
void walk(u8 *folder, u64 deep)
{
    u8 *f = folder; if (!f[0]) f = (u8 *)"\\";
    u64 d = open(f, 1, 0, 0); if (!d) return;
    while (next_in(d) && count < MOST) {
        u64 is_folder = get64((u64)info + 72) & 16; u8 name[400]; if (length(folder) + length(found) > 180) continue;
        name[0] = 0; add(name, folder); if (folder[0]) add(name, (u8 *)"\\");
        add(name, found); if (!is_folder) { if (text_file(found)) look_in(name); continue; }
        if (deep < 6 && (setting_is((u8 *)"old", (u8 *)"on")
            || !(same_path(name, (u8 *)"versions") || same_path(name, (u8 *)"mine") || same_path(name, (u8 *)"extensions\\given")
            || same_path(name, (u8 *)"needle\\own")))) walk(name, deep + 1);
    }
    close(d);
}
// do_it: begin with an empty list, and go through all folders.
void do_it()
{
    if (!rows_) rows_ = take(ROWS_ROOM + 8);
    count = 0; rows_size = 0; differ = setting_is((u8 *)"letters", (u8 *)"differ"); if (!rows_) return;
    rows_[0] = 0; walk((u8 *)"", 0);
}

// extension: as a command: search WORDS.
void extension(u8 *words)
{
    put_short(want, words, 200); if (!want[0]) { show_line((u8 *)"search WORDS"); return; }
    do_it(); if (!count) show_line((u8 *)"found nowhere"); else show_pages(rows_, rows_size);
}
// touch: as a key in a text: asks for the words, shows the places, and goes to the one you choose.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(rows_); rows_ = 0; return; }
    if (when == WHEN_ACTION && what) { waiting = 1; ask_words((u8 *)"Look in all files for: "); return; }
    if (when != WHEN_ANSWER) return;
    if (waiting == 1) {
        waiting = 0; if (what != 1) return;
        put_short(want, answer(), 200); do_it(); if (!count) { tell((u8 *)"found nowhere"); return; }
        waiting = 2; ask_list((u8 *)" Found", rows_);
    }
    else if (waiting == 2 && what) {                       // go to that row, and take the name and the line out of it
        waiting = 0; if (what > count) return;
        u64 i = name_long[what - 1]; u8 *p = rows_; while (what > 1) { while (*p != '\n') p++; p++; what--; }
        u8 name[210]; u64 n = 0; while (p[n] != '\n' && n < 200) { name[n] = p[n]; n++; }
        name[n] = 0;                                       // the name, a space, and the line's number
        u64 line = number_in(name + i + 1); name[i] = 0; please_go(name, line);
    }
}
