// functions: a list of all functions, and a jump to where one is written
// touches: end
// key: list = Ctrl+L  All functions in this text
// key: jump = Ctrl+P  To where the function under the cursor is written
// info: jump looks in this text first, then in all scripts of Golem. To come back: the extension texts (Ctrl+N).
// info: It finds functions in C (a name and a ( at the start of a line, and no ; behind it), and def and function in others.

u8 *rows_; u64 *starts_; u64 count; u64 waiting;           // the list, where each one starts, how many; waiting: did we ask?
// in_word: may this letter stand in a name?
u64 in_word(u64 c) { return (lower(c) >= 'a' && lower(c) <= 'z') || is_number(c) || c == '_'; }

// name_at: does a function start in the line from p up to e? Then where its name is, and how long. (t: the text it's in)
u64 name_from, name_size;
u64 name_at(u8 *t, u64 p, u64 e)
{
    u64 c = lower(t[p]);
    if (!(c >= 'a' && c <= 'z')) {
        while (p < e && t[p] == ' ') p++; if (!starts(t + p, (u8 *)"def ") && !starts(t + p, (u8 *)"function ")) return 0;
    }
    if (starts(t + p, (u8 *)"typedef")) return 0;
    u64 k = p; while (k < e && t[k] != '(' && t[k] != '=' && t[k] != '"' && t[k] != ';') k++;
    if (k >= e || t[k] != '(') return 0;
    u64 z = k; while (z > p && t[z - 1] == ' ') z--;
    u64 a = z; while (a > p && in_word(t[a - 1])) a--;
    if (a == z || a == p) return 0;                        // one word alone: that calls a function, it doesn't make one
    u64 l = e; while (l > p && t[l - 1] <= ' ') l--;
    u64 q = k; while (q < l && t[q] != ')') q++;
    if (q + 1 < l && t[q + 1] == ';') return 0;            // only announced
    if (q + 1 == l && t[l - 1] == ';') return 0;
    name_from = a; name_size = z - a; return 1;
}
// make_list: find the line where each function begins, and collect name and line.
void make_list()
{
    if (!rows_) { rows_ = take(400000); starts_ = (u64 *)take(16000); }
    count = 0; u64 n = 0; u64 line = 1; if (!rows_ || !starts_) return;
    for (u64 p = 0; p < text_length && count < 1990; line++) {
        u64 e = line_end(p);
        if (name_at(text, p, e)) {
            u8 r[300]; r[0] = 0; put_short(r, text + name_from, 0); u64 m = name_size; if (m > 60) m = 60;
            copy(r, text + name_from, m); r[m] = 0; while (length(r) < 24) add(r, (u8 *)" ");
            add(r, (u8 *)"line "); add_number(r, line, 0); while (length(r) < 36) add(r, (u8 *)" ");
            u64 l = length(r); m = e - p; if (m > 110) m = 110; copy(r + l, text + p, m); r[l + m] = 0;
            copy(rows_ + n, r, l + m); n = n + l + m; rows_[n] = '\n'; n++; starts_[count] = p; count++;
        }
        p = e + 1;
    }
    rows_[n] = 0;
}

// look_in: is the function w written in this script? Then its line, else 0.
u64 look_in(u8 *name, u8 *w)
{
    u8 *t = read_file(name); u64 size = file_size; if (!t) return 0;
    u64 line = 1; u64 got = 0; u64 m = length(w);
    for (u64 p = 0; p < size && !got; line++) {
        u64 e = p; while (e < size && t[e] != '\n') e++;
        if (name_at(t, p, e) && name_size == m && same_bytes(t + name_from, w, m)) got = line; p = e + 1;
    }
    give(t); return got;
}
// jump: to the function on whose name you stand.
void jump()
{
    u64 a = at; while (a > 0 && in_word(text[a - 1])) a--;
    u64 z = at; while (z < text_length && in_word(text[z])) z++;
    if (a == z || z - a > 60) { tell((u8 *)"stand on a function's name first"); return; }
    u8 w[64]; copy(w, text + a, z - a); w[z - a] = 0;
    for (u64 p = 0; p < text_length;) {
        u64 e = line_end(p);
        if (name_at(text, p, e) && name_size == z - a && same_bytes(text + name_from, w, z - a)) { at = name_from; return; }
        p = e + 1;
    }
    u8 *folders = (u8 *)"golem\0\0\0\0\0carapace\0\0needle\0\0\0\0lantern\0\0\0eye\0\0\0\0\0\0\0extensions";
    for (u64 k = 0; k < 6; k++) {
        u64 f = open(folders + k * 10, 1, 0, 0); if (!f) continue;
        u8 name[300]; u64 line = 0;
        while (!line && next_in(f)) {
            u64 n = length(found); if (n < 3 || found[n - 1] != 'c' || found[n - 2] != '.') continue; name[0] = 0;
            put_short(name, folders + k * 10, 10); add(name, (u8 *)"\\"); add(name, found); line = look_in(name, w);
        }
        close(f); if (line) { please_go(name, line); return; }
    }
    u8 b[120]; b[0] = 0; add(b, (u8 *)"written nowhere that I know: "); add(b, w); tell(b);
}

// touch: the first key shows the list, the second one jumps.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(rows_); give((u8 *)starts_); rows_ = 0; starts_ = 0; return; }
    if (when == WHEN_ACTION && what == 1) {
        make_list();
        if (count) { waiting = 1; ask_list((u8 *)" Functions", rows_); } else tell((u8 *)"no functions in this text");
    }
    if (when == WHEN_ACTION && what == 2) jump();
    if (when == WHEN_ANSWER && waiting) { waiting = 0; if (what && what <= count) at = starts_[what - 1]; }
}
