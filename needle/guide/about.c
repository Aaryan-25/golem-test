// needle/guide/about.c: the guide on the screen: a page about one thing: what the guide says, and what it's connected to
// (It belongs to needle/guide/words.c, which says what all of it is about.)
//
// The left button asks for it (needle/guide/buttons.c), or you type guide about:word wifi. The page is made at that moment, out
// of two
// things: the piece of the guide that tells about it, and right under that everything it hangs on in the code. That comes out of
// the map in the guide, and out of Eye's strings (eye/code/).
// What stands behind "about:"
//   word LINE     a word of a menu, or a command: what stands behind it in lantern.txt (health, >ROOMS, !files, %wifi, =)
//   set KEY       a setting, by its short name
//   ext NAME      an extension
//   file PATH     a file, a folder or a script
//   name SCRIPT NAME     a piece of the code
//   part NAME     a part of the PC, from the page HEALTH
//   page HEADLINE a tab or a page of SETTINGS: its headline in the guide

u64 gd_says;                                               // 1 = the guide had something to say
// gd_put: add n letters to the page that is being made.
void gd_put(u8 *p, u64 n)
{
    u64 m = length(gd_made); if (m + n + 2 >= GD_MADE) return;
    copy(gd_made + m, p, n); gd_made[m + n] = 0;
}
// gd_has: the first place between p and end where these letters stand. 0 = nowhere.
u8 *gd_has(u8 *p, u8 *end, u8 *t)
{
    u64 n = length(t); if (!p || !n) return 0;
    while (p + n <= end) { if (*p == *t && same_bytes(p, t, n)) return p; p++; }
    return 0;
}
// gd_text_of: where the text of a page begins. 0 = there is no such page.
u8 *gd_text_of(u8 *name)
{
    u8 *p = guides_line(gd_text, (u8 *)"page ", name); if (!p) return 0;
    return p + gd_line(p, gd_text + gd_text_size) + 1;
}
// gd_headline: does a headline begin here? (p isn't the very first letter of the text.)
u64 gd_headline(u8 *p) { return p[0] == '#' && p[0 - 1] == '\n'; }
// gd_piece: copy the piece of this page that "at_" lies in, from its headline to the next one, with a link to the page.
void gd_piece(u8 *name, u8 *p, u8 *at_, u8 *end)
{
    u8 *a = at_; while (a > p && !gd_headline(a)) a--;
    u8 *z = at_ + 1; while (z < end && !gd_headline(z)) z++;
    // (a very long piece ends after so many letters, at the end of a line: the link leads to the rest)
    u64 cut = z > a + 6000; if (cut) { z = a + 6000; while (z > a && *z != '\n') z--; }
    u8 title[100]; gd_title_of(title, guides_line(gd_text, (u8 *)"page ", name), 90);
    u8 *h = a; while (*h == '#' || *h == ' ') h++;
    u8 head[60]; u64 n = 0; while (h + n < end && n < 56 && h[n] != '\n' && h[n] != '(' && h[n] != '`' && h[n] != '[') {
        head[n] = h[n]; n++;
    }
    while (n && head[n - 1] == ' ') n--;
    head[n] = 0; gd_says = 1; gd_add((u8 *)"\nFrom the guide: ["); gd_add(title); gd_add((u8 *)"](page:"); gd_add(name);
    if (a[0] == '#' && a[1] == '#') {
        gd_add((u8 *)"#"); gd_add(head); gd_add((u8 *)")\n\n### "); gd_put(h, gd_line(h, end)); gd_add((u8 *)"\n");
    } else gd_add((u8 *)")\n");
    if (a[0] == '#') a = a + gd_line(a, end) + 1;
    if (a < z) gd_put(a, z - a);
    if (cut) gd_add((u8 *)"\n\nIt goes on there.\n"); else gd_add((u8 *)"\n");
}
// gd_piece_with: the piece of this page where these letters stand. 0 = they don't.
u64 gd_piece_with(u8 *name, u8 *t)
{
    u8 *p = gd_text_of(name); if (!p) return 0;
    u8 *end = gd_page_end(p); u8 *at_ = gd_has(p, end, t); if (!at_) return 0;
    gd_piece(name, p, at_, end); return 1;
}
// gd_any_with: the same, in the first page of this kind (user/ or developer/) that has them.
u64 gd_any_with(u8 *kind, u8 *t)
{
    u8 *p = gd_text; u8 *end = gd_text + gd_text_size; while (p < end && *p) {
        if (starts(p, (u8 *)"//#page ") && starts(p + 8, kind)) {
            u8 name[90]; u64 n = 0; while (p[8 + n] && p[8 + n] != ' ' && n < 85) { name[n] = p[8 + n]; n++; }
            name[n] = 0; if (gd_piece_with(name, t)) return 1;
        }
        p = p + gd_line(p, end) + 1;
    }
    return 0;
}
// gd_row_with: the row of a table where these letters stand, with the names of its columns, out of the first page of this kind.
// (For a
// script: the developer's guide has long tables, and only its own row counts.) 0 = there's none.
u64 gd_row_with(u8 *kind, u8 *t)
{
    u8 *p = gd_text; u8 *end = gd_text + gd_text_size; while (p < end && *p) {
        u8 *next_ = p + gd_line(p, end) + 1;
        if (!starts(p, (u8 *)"//#page ") || !starts(p + 8, kind)) { p = next_; continue; }
        u8 *z = gd_page_end(next_); u8 *at_ = gd_has(next_, z, t); if (!at_) { p = next_; continue; }
        while (at_ > next_ && at_[0 - 1] != '\n') at_--;
        if (*at_ != '|') { p = next_; continue; }
        u8 *top = at_; while (top > next_ && !starts(top, (u8 *)"\n|--")) top--;
        u8 *head = top; while (head > next_ && head[0 - 1] != '\n') head--;
        u8 name[90]; u8 title[100]; u64 n = 0; while (p[8 + n] && p[8 + n] != ' ' && n < 85) { name[n] = p[8 + n]; n++; }
        name[n] = 0; gd_title_of(title, p, 90); gd_says = 1; gd_add((u8 *)"\nFrom the guide: ["); gd_add(title);
        gd_add((u8 *)"](page:"); gd_add(name); gd_add((u8 *)")\n\n"); gd_put(head, top + 1 - head);
        gd_put(top + 1, gd_line(top + 1, end) + 1); gd_put(at_, gd_line(at_, end) + 1); return 1;
    }
    return 0;
}
// gd_next_head: the next headline behind p, or the end of the page.
u8 *gd_next_head(u8 *p, u8 *end) { p++; while (p < end && !gd_headline(p)) p++; return p; }
// gd_begins: how a page begins: its first piece, and if that is only a line or two, the next one too.
void gd_begins(u8 *name)
{
    u8 *p = gd_text_of(name); if (!p) return;
    u8 *end = gd_page_end(p); gd_piece(name, p, p, end); u8 *z = gd_next_head(p, end);
    if (z < p + 400 && z < end) gd_piece(name, p, z, end);
}
// gd_heads_under: the headlines of the pieces under this one, as links. (A tab of SETTINGS: its pages.)
void gd_heads_under(u8 *name, u8 *t)
{
    u8 *p = gd_text_of(name); if (!p) return;
    u8 *end = gd_page_end(p); p = gd_has(p, end, t); if (!p) return;
    p = gd_next_head(p, end); while (p < end && starts(p, (u8 *)"### ")) {
        u64 n = gd_line(p, end) - 4; gd_add((u8 *)"- ["); gd_put(p + 4, n); gd_add((u8 *)"](page:");
        gd_add(name); gd_add((u8 *)"#");
        gd_put(p + 4, n); gd_add((u8 *)")\n"); p = gd_next_head(p, end);
    }
}
// gd_chapter: the name of the user's chapter with this number. "" = there is none.
void gd_chapter(u8 *to, u64 number)
{
    u8 t[24]; t[0] = 0; add(t, (u8 *)"//#page user/"); add_number(t, number, 2); add(t, (u8 *)"-");
    u8 *p = gd_has(gd_text, gd_text + gd_text_size, t); u64 n = 0; to[0] = 0; if (!p) return;
    p = p + 8; while (p[n] && p[n] != ' ' && n < 85) { to[n] = p[n]; n++; }
    to[n] = 0;
}

// ---- The code
// gd_code_head: the headline of the second half of the page.
void gd_code_head() { gd_add((u8 *)"\n## What it's connected to in the code\n"); }
// gd_map: what the map says about a script: what it uses, who uses it, its files and its pieces. 0 = it isn't in the map.
u64 gd_map(u8 *script)
{
    u8 t[250]; t[0] = 0; add(t, (u8 *)"\n## `"); add(t, script); add(t, (u8 *)"`\n"); u8 *end = gd_text + gd_text_size;
    u8 *p = gd_has(gd_text, end, t); if (!p) return 0;
    u8 *z = p + length(t); while (z < end && !starts(z, (u8 *)"\n## ") && !starts(z, (u8 *)"\n//#")) z++;
    gd_add((u8 *)"\n### `"); gd_add(script); gd_add((u8 *)"`\n"); gd_put(p + length(t), z - p - length(t)); gd_add((u8 *)"\n");
    return 1;
}
// gd_def_link: one piece of the code, as a link to where it's written.
void gd_def_link(u64 i)
{
    u8 name[100]; def_name(name, i); u64 *d = def_at(i);
    if (d[D_KIND] == K_FILE) {
        gd_add((u8 *)"`"); gd_add(name); gd_add((u8 *)"`");
        return;
    }
    gd_add((u8 *)"[`"); gd_add(name); gd_add((u8 *)"`](code:"); gd_add((u8 *)script_at(d[D_SCRIPT]));
    if (d[D_KIND] != K_SCRIPT) { gd_add((u8 *)"#"); gd_add(name); }
    gd_add((u8 *)")");
}
// gd_row_of: a row with such links.
enum { GD_TIES = 400, GD_SHOWN = 60 };
void gd_row_of(u8 *title, u64 *l, u64 n)
{
    gd_add((u8 *)"- **"); gd_add(title); gd_add((u8 *)"** "); if (!n) gd_add((u8 *)"nothing");
    for (u64 i = 0; i < n && i < GD_SHOWN; i++) { if (i) gd_add((u8 *)", "); gd_def_link(l[i]); }
    if (n > GD_SHOWN) gd_add((u8 *)" and more");
    gd_add((u8 *)"\n");
}
// gd_strings: a piece of the code: what is written about it, who uses it, and what it uses. (Eye's page STRINGS knows the same.)
void gd_strings(u64 i)
{
    u64 *l = (u64 *)take(GD_TIES * 8); u8 *t = take(2000); if (!l || !t) { give((u8 *)l); give(t); return; }
    u64 *d = def_at(i); gd_add((u8 *)"\n"); gd_def_link(i); gd_add((u8 *)": a ");
    gd_add(kind_name(d[D_KIND])); gd_add((u8 *)" in `");
    gd_add((u8 *)script_at(d[D_SCRIPT])); gd_add((u8 *)"`. "); comment_of(i, t, 1800);
    for (u64 k = 0; t[k]; k++) if (t[k] == '\n' || t[k] == '[' || t[k] == ']') t[k] = ' ';
    // (a note in brackets above a shared variable is about others)
    if (t[0] != '(') gd_add(t);
    gd_add((u8 *)"\n\n"); u64 n = strings_of(i, 0, l, GD_TIES); gd_row_of((u8 *)"Used by:", l, n);
    n = strings_of(i, 1, l, GD_TIES); gd_row_of((u8 *)"It uses:", l, n); give((u8 *)l); give(t);
}
// gd_def: the piece with this name (n letters). script: "" any, but not a small tool that everybody uses; else only there.
// NONE = there's none.
u64 gd_def(u8 *name, u64 n, u8 *script)
{
    for (u64 i = 0; i < def_count; i++) {
        u64 *d = def_at(i);
        if (d[D_KIND] == K_FILE || d[D_LONG] != n || is_copy_(i) || !same_bytes(code + d[D_NAME], name, n)) continue;
        u8 *s = (u8 *)script_at(d[D_SCRIPT]); if (script[0]) { if (same(s, script)) return i; continue; }
        if (same(s, (u8 *)"golem/tools.c") || same(s, (u8 *)"golem/screen.c") || same(s, (u8 *)"golem/files.c")
            || same(s, (u8 *)"golem/ears.c") || same(s, (u8 *)"golem/play.c")) continue;
        return i;
    }
    return NONE;
}
// gd_script: the number of the script with this name. NONE = there's none.
u64 gd_script(u8 *name) { for (u64 s = 0; s < script_count; s++) if (same((u8 *)script_at(s), name)) return s; return NONE; }
// gd_quoted: the first place in this script, behind "from", where this word stands in quotes. 0 = nowhere.
u64 gd_quoted(u64 s, u64 from, u8 *word)
{
    u8 q[120]; q[0] = '"'; put_short(q + 1, word, 100); add(q, (u8 *)"\""); u64 a = get64(script_at(s) + S_AT);
    u64 z = a + get64(script_at(s) + S_SIZE); if (from > a) a = from;
    u8 *p = gd_has(code + a, code + z, q); if (!p) return 0;
    return p - code;
}
// gd_asks: which pieces of the code ask for this word: every place where it stands in quotes.
void gd_asks(u8 *word)
{
    u64 many = 0; u64 last = NONE; for (u64 s = 0; s < script_count; s++) {
        if (get64(script_at(s) + S_COPY)) continue;
        u64 p = 0; while (many < GD_SHOWN) {
            p = gd_quoted(s, p + 1, word); if (!p) break;
            for (u64 i = 0; i < def_count; i++) {
                u64 *d = def_at(i);
                if (d[D_SCRIPT] != s || d[D_KIND] != K_FUNCTION || d[D_FROM] > p || d[D_TO] < p || i == last) continue;
                if (!many) gd_add((u8 *)"\n- **Who asks for this word:** "); else gd_add((u8 *)", ");
                gd_def_link(i); gd_add((u8 *)" in `"); gd_add((u8 *)script_at(s)); gd_add((u8 *)"`"); many++; last = i; break;
            }
        }
    }
    if (many) gd_add((u8 *)"\n");
}
// gd_worker_: which piece does the work of a command? Behind the place where the command is asked for, it's the first piece that
// is called and isn't one of the small tools. NONE = none is found.
u64 gd_worker_(u8 *word, u64 any)
{
    u8 *first = (u8 *)"golem/commands/run.c golem/filing/find.c needle/commands.c "; while (*first) {
        u8 name[60]; u64 n = 0; while (*first != ' ') { name[n] = *first; n++; first++; }
        name[n] = 0; first++; u64 s = gd_script(name); if (s == NONE) continue;
        u64 p = 0; while (1) {
            p = gd_quoted(s, p + 1, word); if (!p) break;
            // (health screen, health keys: these are asked for first, but health alone is what is meant)
            if (!any && gd_has(code + p, code + p + length(word) + 24, (u8 *)"same(rest")) continue;
            for (u8 *q = code + p; q < code + p + 400; q++) {
                if (starts(q, (u8 *)"else if")) break;
                if (!name_letter(*q) || name_letter(q[0 - 1])) continue;
                n = 0; while (name_letter(q[n])) n++;
                if (q[n] == '(') { u64 i = gd_def(q, n, (u8 *)""); if (i != NONE && def_at(i)[D_KIND] == K_FUNCTION) return i; }
                q = q + n - 1;
            }
        }
    }
    return NONE;
}
// gd_worker: the same; a place that also asks for a second word only counts if there's no other.
u64 gd_worker(u8 *word) { u64 i = gd_worker_(word, 0); if (i == NONE) i = gd_worker_(word, 1); return i; }
// gd_program: what a program is connected to: the list of its scripts, and where it begins. 0 = there's no program with this
// name.
u64 gd_program(u8 *name)
{
    u64 i = 0; while (i < PROGRAMS && !same(name, program(i))) i++;
    if (i == PROGRAMS) return 0;
    gd_add((u8 *)"\nA program of its own. All its scripts stand in [`"); gd_add(list_of(name));
    gd_add((u8 *)"`](code:"); gd_add(list_of(name));
    gd_add((u8 *)").\n"); u8 t[60]; t[0] = 0; add(t, name); add(t, (u8 *)"/start"); 
    if (same(name, (u8 *)"needle")) { gd_map((u8 *)"needle/commands.c"); return 1; }
    if (same(name, (u8 *)"lantern")) add(t, (u8 *)"/start");
    add(t, (u8 *)".c"); gd_map(t); return 1;
}
// gd_touched: which pieces of the code name this file, or something in this folder. The answer: how many.
u64 gd_touched(u8 *path)
{
    u64 many = 0; for (u64 i = 0; i < def_count && many < GD_SHOWN; i++) {
        u64 *d = def_at(i); if (d[D_KIND] != K_FILE) continue;
        u8 b[100]; def_name(b, i); if (!is_it(b, path)) continue;
        for (u64 k = 0; k < tie_count && many < GD_SHOWN; k++) if (ties[k * 3 + 1] == i) {
            if (!many) gd_add((u8 *)"\n| Piece | reads or writes |\n|---|---|\n");
            gd_add((u8 *)"| "); gd_def_link(ties[k * 3]); gd_add((u8 *)" in `");
            gd_add((u8 *)script_at(def_at(ties[k * 3])[D_SCRIPT])); gd_add((u8 *)"` | `");
            gd_add(b); gd_add((u8 *)"` |\n"); many++;
        }
    }
    return many;
}

// ---- The different things
// gd_about_ext: an extension.
void gd_about_ext(u8 *name)
{
    u8 t[80]; t[0] = 0; add(t, (u8 *)"### "); add(t, name); add(t, (u8 *)"\n"); gd_piece_with((u8 *)"user/08-extensions.md", t);
    gd_code_head(); t[0] = 0; add(t, (u8 *)"needle/own/"); add(t, name); add(t, (u8 *)".c"); if (gd_map(t)) return;
    gd_add((u8 *)"\nIt's one of yours: [its script](code:extensions/"); gd_add(name); gd_add((u8 *)".c)\n");
}
// gd_about_command: a command, by its first word.
void gd_about_command(u8 *word)
{
    // its row in the list of all commands. The last number in it is its chapter
    u8 a[80]; a[0] = '`'; put_short(a + 1, word, 60); add(a, (u8 *)"`"); u8 b[80]; b[0] = '`'; put_short(b + 1, word, 60);
    add(b, (u8 *)" "); u8 *p = gd_text_of((u8 *)"user/19-every-command.md"); u8 chapter[90]; chapter[0] = 0; if (p) {
        u8 *end = gd_page_end(p); u8 *at_ = gd_has(p, end, a); if (!at_) at_ = gd_has(p, end, b);
        if (at_) {
            while (at_[0 - 1] != '\n') at_--;
            u64 n = gd_line(at_, end); gd_add((u8 *)"\n| Command | What it does | Chapter |\n|---|---|---|\n"); gd_put(at_, n);
            gd_add((u8 *)"\n"); u64 k = n; while (k && !is_number(at_[k - 1])) k--;
            while (k && is_number(at_[k - 1])) k--;
            gd_chapter(chapter, number_in(at_ + k)); gd_says = 1;
        }
    }
    if (chapter[0] && !gd_piece_with(chapter, a) && !gd_piece_with(chapter, b)) gd_begins(chapter);
    u8 own[90]; own[0] = 0; add(own, (u8 *)"needle/own/"); add(own, word); add(own, (u8 *)".c");
    if (guides_know(gd_text, own) && !same(word, (u8 *)"crt")) { gd_about_ext(word); return; }
    gd_code_head(); if (gd_program(word)) { gd_asks(word); return; }
    u64 i = gd_worker(word); if (i != NONE) { gd_strings(i); gd_map((u8 *)script_at(def_at(i)[D_SCRIPT])); }
    gd_asks(word);
}
// gd_about_set: a setting. All about it stands in Lantern's list (lantern/sets/list.c): the row
// NAME | KEY | KIND | VALUES | AS IT CAME | WHAT IT MEANS | WHERE | COMMAND, and its page above it.
void gd_about_set(u8 *key_)
{
    if (starts(key_, (u8 *)"ext-")) { gd_about_ext(key_ + 4); return; }
    u8 t[120]; t[0] = 0; add(t, (u8 *)" | "); put_short(t + 3, key_, 60); add(t, (u8 *)" | "); u8 *row_ = 0; u8 *top = 0;
    for (u64 s = 0; s < script_count && !row_; s++) if (starts((u8 *)script_at(s), (u8 *)"lantern/sets/")) {
        top = code + get64(script_at(s) + S_AT); row_ = gd_has(top, top + get64(script_at(s) + S_SIZE), t);
    }
    if (!row_) return;
    while (row_[0 - 1] != '"') row_--;
    u8 piece[8 * 60]; u8 *p = row_; for (u64 k = 0; k < 8; k++) {      // its eight pieces (of the long ones only the beginning)
        u64 n = 0; while (*p == ' ') p++;
        while (*p != '|' && *p != '"') { if (n < 58) { piece[k * 60 + n] = *p; n++; if (*p == '\\') p++; } p++; }
        while (n && piece[k * 60 + n - 1] == ' ') n--;
        piece[k * 60 + n] = 0; if (*p == '|') p++;
    }
    // the page it stands on: the last line page((u8 *)"1 SAND") above it
    u8 head[60]; head[0] = 0; add(head, (u8 *)"\n### "); u8 *q = row_; while (q > top && !starts(q, (u8 *)"page((u8 *)\"")) q--;
    if (q > top) {
        q = q + 13; u64 n = 5;
        while (*q != '"' && n < 50) {
            head[n] = *q; n++; q++;
        }
        head[n] = 0; add(head, (u8 *)"\n");
    }
    t[0] = 0; add(t, (u8 *)"| "); add(t, piece); add(t, (u8 *)" |");
    u8 *name = (u8 *)"user/03-settings.md"; p = gd_text_of(name);
    if (p) {
        // (two tabs may have a page with the same name: the right one has the row too)
        u8 *end = gd_page_end(p); u8 *at_ = p; u64 found_ = 0; while (!found_) {
            at_ = gd_has(at_, end, t); if (!at_) break;
            u8 *h = at_; while (h > p && !gd_headline(h)) h--;
            found_ = same_bytes(h - 1, head, length(head)); if (!found_) at_++;
        }
        if (found_) gd_piece(name, p, at_, end); else gd_piece_with(name, t);
    }
    gd_code_head(); u8 *where_ = piece + 360; u8 *does = piece + 420; u64 told = 0;
    // the number in the code that holds it: "look_dust = set_num((u8 *)"dust")": the name in front of the =
    for (u64 s = 0; s < script_count && !told; s++) {
        if (get64(script_at(s) + S_COPY)) continue;
        u64 a = gd_quoted(s, 0, key_); if (!a) continue;
        u64 z = a; while (z > a - 60 && code[z] != '=' && code[z] != ';' && code[z] != '{') z--;
        if (code[z] != '=') continue;
        while (code[z] == '=' || code[z] == ' ') z--;
        if (code[z] == ']') { while (code[z] != '[') z--; z--; }
        a = z; while (name_letter(code[a - 1])) a--;
        u64 i = gd_def(code + a, z + 1 - a, (u8 *)""); if (i != NONE) { gd_strings(i); told = 1; }
    }
    if (where_[0] && !is_number(where_[0])) gd_touched(where_);
    if (does[0] == '%') does++;
    if (does[0] == '?') does++;
    if (lower(does[0]) >= 'a' && lower(does[0]) <= 'z') {
        for (u64 k = 0; does[k]; k++) if (does[k] == ' ') does[k] = 0;
        u64 i = gd_worker(does); if (i != NONE) gd_strings(i);
    }
    gd_asks(key_);
}
// gd_about_file: a file, a folder or a script.
void gd_about_file(u8 *path)
{
    u8 s[260]; put_short(s, path, 250); for (u64 i = 0; s[i]; i++) if (s[i] == '\\') s[i] = '/';
    u64 n = length(s); u8 t[270]; if (guides_know(gd_text, s)) {
        t[0] = 0; add(t, (u8 *)"`"); add(t, s); add(t, (u8 *)"`");
        gd_row_with((u8 *)"developer/", t); gd_code_head(); gd_map(s);
        return;
    }
    // a program: the list of its scripts
    for (u64 i = 0; i < PROGRAMS; i++) if (n > 4 && same(s + n - 4, (u8 *)".efi") && starts(s, program(i))) {
        gd_piece_with((u8 *)"user/01-first-minutes.md", (u8 *)"## The six programs");
        gd_code_head(); gd_program(program(i));
        return;
    }
    // any other file: first its whole name, then only the last part of it
    u8 b[260]; put_short(b, path, 250); for (u64 i = 0; b[i]; i++) if (b[i] == '/') b[i] = '\\';
    u64 last = 0; for (u64 i = 0; b[i]; i++) if (b[i] == '\\' && b[i + 1]) last = i + 1;
    t[0] = 0; add(t, (u8 *)"`"); add(t, b); if (!gd_any_with((u8 *)"user/", t) && last) {
        t[1] = 0; add(t, b + last); add(t, (u8 *)"`"); gd_any_with((u8 *)"user/", t);
    }
    gd_code_head(); if (!gd_touched(b)) gd_add((u8 *)"\nNothing in the code names it.\n");
}
// gd_about_word: a word of a menu: what stands behind it says what it is.
void gd_about_word(u8 *does)
{
    u8 w[64]; u8 c = does[0]; if (c == '>') {
        u8 t[80]; t[0] = 0; add(t, (u8 *)"| "); put_short(t + 2, does + 1, 60); add(t, (u8 *)" |");
        u64 rooms_ = starts(does, (u8 *)">ROOM") || starts(does, (u8 *)">NEW ROOM");
        if (rooms_) gd_begins((u8 *)"user/14-rooms.md");
        else if (!gd_piece_with((u8 *)"user/02-lantern.md", t)) gd_piece_with((u8 *)"user/02-lantern.md", (u8 *)"## The words");
        gd_code_head();
        if (rooms_) {
            gd_map((u8 *)"lantern/menu/rooms.c"); gd_program((u8 *)"mantle");
        } else gd_map((u8 *)"lantern/menu/menu.c");
        return;
    }
    if (c == '=' && does[1]) { gd_about_set(does + 1); return; }
    if (c == '=') {
        gd_about_command((u8 *)"settings"); gd_map((u8 *)"lantern/sets/list.c");
        gd_map((u8 *)"lantern/sets/board.c");
        return;
    }
    if (starts(does, (u8 *)"@may") || starts(does, (u8 *)"@new") || starts(does, (u8 *)"@drop")
        || same(does, (u8 *)"%saves")) {
        gd_begins((u8 *)"user/14-rooms.md"); gd_code_head(); gd_map((u8 *)"mantle/walls/rights.c");
        gd_map((u8 *)"lantern/menu/rooms.c");
        return;
    }
    if (starts(does, (u8 *)"@info")) { gd_about_command((u8 *)"guide"); return; }
    if (same(does, (u8 *)"flip") || same(does, (u8 *)"@turn")) {
        gd_piece_with((u8 *)"user/02-lantern.md", (u8 *)"## Black and white"); gd_code_head();
        gd_map((u8 *)"lantern/start/news.c");
        return;
    }
    if (same(does, (u8 *)"@notice")) does = (u8 *)"alert";
    if (same(does, (u8 *)"!")) {                           // the screen where you type
        gd_begins((u8 *)"user/04-typing.md"); gd_code_head(); gd_map((u8 *)"needle/commands.c"); return;
    }
    while (*does == '!' || *does == '?' || *does == '%' || *does == '@' || *does == ' ') does++;
    u64 n = 0; while (does[n] && does[n] != ' ' && n < 60) { w[n] = lower(does[n]); n++; }
    w[n] = 0;
    // (a text to open: that's about the text. An extension's page in the menu: about the extension)
    if (same(w, (u8 *)"edit") && does[n] == ' ' && does[n + 1]) { gd_about_file(does + n + 1); return; }
    if (same(w, (u8 *)"extensions") && does[n] == ' ' && gd_text_of((u8 *)"user/08-extensions.md")) {
        u8 t[80]; t[0] = 0; add(t, (u8 *)"needle/own/"); put_short(t + 11, does + n + 1, 40); add(t, (u8 *)".c");
        if (guides_know(gd_text, t)) { gd_about_ext(does + n + 1); return; }
    }
    if (w[0]) gd_about_command(w);
}
// gd_about: make the page about this thing.
void gd_about(u8 *what)
{
    gd_made[0] = 0; gd_says = 0; u8 b[260]; put_short(b, what, 250); u8 *rest = b; while (*rest && *rest != ' ') rest++;
    if (*rest) { *rest = 0; rest++; }
    // Its title: the last word of a path, a menu's word without its sign.
    u8 *t = rest; if (same(b, (u8 *)"file") || same(b, (u8 *)"name")) for (u64 i = 0; rest[i]; i++)
        if ((rest[i] == '\\' || rest[i] == '/' || rest[i] == ' ') && rest[i + 1]) t = rest + i + 1;
    if (same(b, (u8 *)"word")) {
        while (*t == '>' || *t == '!' || *t == '?' || *t == '%' || *t == '@' || *t == '=' || *t == ' ') t++;
        if (!*t && rest[0] == '=') t = (u8 *)"settings";
        if (!*t) t = (u8 *)"needle";
    }
    if (same(b, (u8 *)"page")) { while (*t == '#' || *t == ' ') t++; if (starts(t, (u8 *)"The tab ")) t = t + 8; }
    gd_add((u8 *)"# "); gd_add(t); gd_add((u8 *)"\n"); u8 *was = gd_made + length(gd_made);
    u64 map_ = map_ready();
    if (!map_) gd_add((u8 *)"\nThere isn't enough memory to read the code, so what stands here isn't all.\n");
    if (same(b, (u8 *)"word")) gd_about_word(rest);
    if (same(b, (u8 *)"set")) gd_about_set(rest);
    if (same(b, (u8 *)"ext")) gd_about_ext(rest);
    if (same(b, (u8 *)"file")) gd_about_file(rest);
    if (same(b, (u8 *)"page")) {
        add(rest, (u8 *)"\n"); gd_piece_with((u8 *)"user/03-settings.md", rest);
        if (starts(rest, (u8 *)"## ")) gd_heads_under((u8 *)"user/03-settings.md", rest);
        gd_code_head(); gd_map((u8 *)"lantern/sets/list.c"); gd_map((u8 *)"lantern/sets/board.c");
    }
    if (same(b, (u8 *)"part")) {
        for (u64 i = 0; rest[i]; i++) rest[i] = lower(rest[i]);
        if (!gd_piece_with((u8 *)"user/13-laptop.md", rest)
            && !gd_piece_with((u8 *)"user/12-health.md", rest)) gd_begins((u8 *)"user/12-health.md");
        gd_code_head(); gd_map((u8 *)"carapace/health/parts.c"); gd_map((u8 *)"carapace/health/hands.c");
    }
    if (same(b, (u8 *)"name")) {
        u64 n = 0; while (rest[n] && rest[n] != ' ') n++;
        u8 *name = rest + n; if (*name) { *name = 0; name++; }
        u64 i = gd_def(name, length(name), rest); u8 q[270]; q[0] = 0; add(q, (u8 *)"`"); add(q, rest); add(q, (u8 *)"`");
        gd_row_with((u8 *)"developer/", q); gd_code_head(); if (i != NONE) gd_strings(i);
        gd_map(rest);
    }
    if (!gd_says && was[0]) {                              // (say so, on top, and not only by leaving it out)
        u8 *say_ = (u8 *)"\nThe guide says nothing about this by itself.\n"; u64 n = length(say_); u64 all = length(was);
        if (length(gd_made) + n + 2 < GD_MADE) {
            for (u64 i = all + 1; i > 0; i--) was[i - 1 + n] = was[i - 1];
            copy(was, say_, n);
        }
    }
    if (!was[0]) gd_add((u8 *)"\nNeither the guide nor the code knows this.\n");
}
