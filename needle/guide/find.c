// needle/guide/find.c: the guide on the screen: finding a page, searching in all of them, and what is yours
// (It belongs to needle/guide/words.c, which says what all of it is about.)

u8 *gd_text; u64 gd_text_size;                             // guides\guides.txt, all of it
u8 *gd_made; enum { GD_MADE = 200000 };                    // a page that was made just now: the first one, or what a search found
enum { GD_NAME = 260 };                                    // a page's name is shorter than this
u8 gd_page[260];                                           // the name of the open page
// gd_add: add to the page that is being made, if there's still room.
void gd_add(u8 *t) { u64 n = length(gd_made); if (n + length(t) + 2 < GD_MADE) copy(gd_made + n, t, length(t) + 1); }
// gd_page_end: where a page ends: at the next line that begins with "//#".
u8 *gd_page_end(u8 *p)
{
    while (*p && !(p[0] == '/' && p[1] == '/' && p[2] == '#')) p = p + gd_line(p, gd_text + gd_text_size) + 1;
    return p;
}
// gd_title_of: the title behind the | in the first line of a page.
void gd_title_of(u8 *to, u8 *p, u64 most)
{
    u64 n = 0; while (*p && *p != '|' && *p != '\n') p++;
    if (*p == '|') p++;
    while (*p == ' ') p++;
    while (p[n] && p[n] != '\n' && n < most) { to[n] = p[n]; n++; }
    to[n] = 0;
}

// ---- What is yours
// gd_yours_row: one row for a script of yours: a link to it, and what its first line says.
void gd_yours_row(u8 *path)
{
    u8 *t = read_file(path); if (!t) return;
    u8 b[700]; b[0] = 0; add(b, (u8 *)"| ["); add(b, path); add(b, (u8 *)"](code:"); add(b, path);
    add(b, (u8 *)") | "); gd_add(b);
    if (!says_its_job(t, path)) gd_add((u8 *)"its first line doesn't say what it's for");
    else {
        u8 *p = t; while (*p == '/' || *p == ' ') p++;
        line_into(b, p, 160); for (u64 i = 0; b[i]; i++) if (b[i] == '|' || b[i] == '[' || b[i] == ']') b[i] = '/';
        gd_add(b);
    }
    gd_add((u8 *)" |\n"); give(t);
}
// gd_yours: your own extensions, and scripts that you put into a list (golem.c, needle.c ...) yourself.
void gd_yours()
{
    gd_add((u8 *)"\n## Yours\n\nWhat you made yourself. The words come out of the first line of each script.\n\n");
    u64 was = length(gd_made);
    // (first collect the names, then read: the firmware keeps few files open)
    u8 *names_ = take(6000); if (!names_) return;
    u64 many = 0; u64 folder = open((u8 *)"extensions", 1, 0, 0); if (folder) {
        while (many < 100 && next_in(folder)) if (ends(found, (u8 *)".c") && length(found) < 58) {
            copy(names_ + many * 60, found, length(found) + 1); many++;
        }
        close(folder);
    }
    for (u64 i = 0; i < many; i++) {
        u8 *n = names_ + i * 60; u8 given[100]; given[0] = 0; add(given, (u8 *)"extensions\\given\\"); add(given, n);
        if (exists(given)) continue;                       // (it came along: chapter 8 tells about it)
        u8 path[100]; path[0] = 0; add(path, (u8 *)"extensions/"); add(path, n); gd_yours_row(path);
    }
    give(names_);
    for (u64 w = 0; w < PROGRAMS; w++) {
        u8 *t = read_file(list_of(program(w))); if (!t) continue;
        for (u8 *p = t; *p;) {
            if (starts(p, script_line())) {
                u8 name[200]; u64 n = 0; p = p + length(script_line());
                while (*p && *p != '"' && *p != '\n' && n < 190) { name[n] = *p; n++; p++; }
                name[n] = 0; if (!guides_know(gd_text, name)) gd_yours_row(name);
            }
            while (*p && *p != '\n') p++;
            if (*p) p++;
        }
        give(t);
    }
    if (length(gd_made) == was) gd_add((u8 *)"Nothing yet. How to make an extension: [Changing Golem yourself](page:user/18-your-own-code.md).\n");
}

// ---- Where you were
// gd_place_file: a small note: the page you read last, and the row.
u8 *gd_place_file() { return (u8 *)"needle\\guide.txt"; }
// gd_keep: write it down. (Not for a page that was made just now: that one is gone.)
void gd_keep()
{
    if (!gd_page[0] || same(gd_page, (u8 *)"start") || same(gd_page, (u8 *)"find") || starts(gd_page, (u8 *)"about:")) return;
    u8 b[140]; b[0] = 0; add(b, gd_page); add(b, (u8 *)" "); add_number(b, gd_row, 0);
    add(b, (u8 *)"\n"); write_file(gd_place_file(), b, length(b));
}
// gd_kept: read it: the name of the page, and the row as the answer. An empty name: there is none.
u64 gd_kept(u8 *name)
{
    name[0] = 0; u8 *t = read_file(gd_place_file()); if (!t) return 0;
    u64 n = 0; while (t[n] && t[n] != ' ' && t[n] != '\n' && n < 85) { name[n] = t[n]; n++; }
    name[n] = 0; u64 r = 0; if (t[n] == ' ') r = number_in(t + n + 1);
    give(t); if (!guides_line(gd_text, (u8 *)"page ", name)) name[0] = 0;
    return r;
}
// gd_start_page: the first page: the chapters, as they stand in the file, the page you read last, and what is yours.
void gd_start_page()
{
    gd_made[0] = 0; u8 *p = guides_line(gd_text, (u8 *)"page ", (u8 *)"start"); if (!p) return;
    p = p + gd_line(p, gd_text + gd_text_size) + 1; u8 *end = gd_page_end(p); u64 n = end - p;
    if (n > GD_MADE / 2) n = GD_MADE / 2;
    u8 name[90]; gd_kept(name); u8 *q = p + gd_line(p, end) + 1;      // (its headline first, then the page you read last)
    copy(gd_made, p, q - p); gd_made[q - p] = 0; if (name[0]) {
        u8 t[100]; gd_title_of(t, guides_line(gd_text, (u8 *)"page ", name), 90); gd_add((u8 *)"\nGo on reading: ["); gd_add(t);
        gd_add((u8 *)"](last:)\n");
    }
    u64 m = length(gd_made); copy(gd_made + m, q, p + n - q); gd_made[m + (p + n - q)] = 0; gd_yours();
}

// ---- Searching
// gd_line_has: does this line (n letters) hold all of these words? Big and small letters are the same.
u64 gd_line_has(u8 *p, u64 n, u8 *words)
{
    while (*words) {
        while (*words == ' ') words++;
        u64 k = 0; while (words[k] && words[k] != ' ') k++;
        if (!k) return 1;
        u64 there = 0; for (u64 i = 0; i + k <= n && !there; i++) {
            u64 a = 0; while (a < k && lower(p[i + a]) == lower(words[a])) a++;
            there = a == k;
        }
        if (!there) return 0;
        words = words + k;
    }
    return 1;
}
// gd_search: make a page of all lines that hold these words: where each stands, as a link, and the line. At most a few from each
// page, and so many together that you can still look through them.
u8 gd_words[100];                                          // the words of the last search
enum { GD_EACH = 12, GD_FOUND = 150 };
void gd_search(u8 *words)
{
    put_short(gd_words, words, 98); while (gd_words[0] == ' ') copy(gd_words, gd_words + 1, length(gd_words));
    gd_made[0] = 0; gd_add((u8 *)"# Search\n\nThese words: **"); gd_add(words); gd_add((u8 *)"**\n\n"); u64 all = 0;
    u8 *end = gd_text + gd_text_size; u8 name[90]; u8 title[100]; u8 head[100]; u64 each = 0; u64 in_ = 0; u8 *p = gd_text;
    while (p < end && *p && all < GD_FOUND) {
        u64 n = gd_line(p, end); if (starts(p, (u8 *)"//#")) {
            in_ = starts(p, (u8 *)"//#page ") && !starts(p, (u8 *)"//#page start "); each = 0; head[0] = 0; if (in_) {
                u64 k = 0; while (p[8 + k] && p[8 + k] != ' ' && k < 85) { name[k] = p[8 + k]; k++; }
                name[k] = 0; gd_title_of(title, p, 60);
            }
            p = p + n + 1; continue;
        }
        if (in_ && *p == '#') {                            // (up to a bracket: links end there)
            u64 a = 0; while (p[a] == '#' || p[a] == ' ' || p[a] == '`') a++;
            u64 k = 0;
            while (a + k < n && k < 56 && p[a + k] != '(' && p[a + k] != '`' && p[a + k] != '[') {
                head[k] = p[a + k]; k++;
            }
            while (k && head[k - 1] == ' ') k--;
            head[k] = 0; if (p[1] == ' ') head[0] = 0;     // (the title of the page isn't one of its headlines)
        }
        if (in_ && each < GD_EACH && n > 2 && gd_line_has(p, n, words)) {
            each++; all++; gd_add((u8 *)"| ["); gd_add(title); if (head[0]) { gd_add((u8 *)": "); gd_add(head); }
            gd_add((u8 *)"](page:"); gd_add(name); if (head[0]) { gd_add((u8 *)"#"); gd_add(head); }
            gd_add((u8 *)") | "); gd_flatten(p, n); u8 b[170]; u64 k = 0; u64 i = 0;
            // the line without its signs, borders and links
            while (i < gd_long && (gd_flat[i] == ' ' || gd_flat[i] == '|' || gd_flat[i] == '#')) i++;
            while (i < gd_long && k < 150) {
                u8 c = gd_flat[i]; if (c == '|' || c == '[' || c == ']') c = ' ';
                if (!(c == ' ' && k && b[k - 1] == ' ')) { b[k] = c; k++; }
                i++;
            }
            b[k] = 0; gd_add(b); gd_add((u8 *)" |\n");
        }
        p = p + n + 1;
    }
    if (!all) gd_add((u8 *)"Nothing found. Try one word, or a part of it.\n");
    if (all >= GD_FOUND) gd_add((u8 *)"\nThere is more. Another word makes it shorter.\n");
}
