// tidy: puts the lines of code neatly under each other
// touches: text, save before
// key: tidy = none  Tidy this text
// setting: step = 4 [2..8]  How far each { moves the lines to the right
// setting: empty = 1 [0..5]  At most so many empty lines behind each other
// setting: saving = off [off|on]  Tidy code by itself, each time you save it
// info: For code with { and }. It only changes the space at the start and end of lines, and empty lines. Undo takes it back.
// info: A line that goes on from the one before (no ; { or } at its end) keeps its own extra space.

// is_code: a file with { and } in it, by the end of its name. (Only those are tidied by themselves: a letter or a list never is.)
u64 is_code()
{
    u8 *t = file_name(); u64 n = length(t); u64 k = n; while (k > 0 && t[k - 1] != '.') k--;
    if (!k) return 0; u8 e[8]; put_short(e, t + k, 6); for (u64 i = 0; e[i]; i++) e[i] = lower(e[i]);
    return same(e, (u8 *)"c") || same(e, (u8 *)"h") || same(e, (u8 *)"cpp") || same(e, (u8 *)"js") || same(e, (u8 *)"css")
        || same(e, (u8 *)"java");
}
// touch: puts the code in order: how far each line stands in, by its brackets, and not too many empty lines. By its key, or by
// itself when you save.
void touch(u64 when, u64 what)
{
    u64 by_itself = when == WHEN_SAVE && before() && setting_is((u8 *)"saving", (u8 *)"on") && is_code();
    if (!by_itself && (when != WHEN_ACTION || !what)) return;
    u64 step = setting_number((u8 *)"step"); u64 most = setting_number((u8 *)"empty"); u64 lines = 1;
    for (u64 i = 0; i < text_length; i++) if (text[i] == '\n') lines++;
    u8 *out = take(text_length + lines * 160 + 8); if (!out) { tell((u8 *)"not enough memory"); return; }
    u64 n = 0; u64 p = 0; u64 deep = 0; u64 empties = 0; u64 goes_on = 0; u64 old_first = 0; u64 new_first = 0; u64 to = 0;
    while (p <= text_length) {
        u64 e = line_end(p); u64 a = p; while (a < e && (text[a] == ' ' || text[a] == 9)) a++;
        u64 z = e; while (z > a && (text[z - 1] == ' ' || text[z - 1] == 9)) z--;
        if (at >= p && at <= e) to = n;                    // the cursor stays in its line
        if (a == z) { empties++; if (empties <= most || p == 0 || e == text_length) { out[n] = '\n'; n++; } p = e + 1; continue; }
        empties = 0; u64 now = deep; for (u64 k = a; k < z && text[k] == '}'; k++) if (now) now--;
        u64 spaces = now * step; if (spaces > 120) spaces = 120;
        // as far from the line it belongs to as it was
        if (goes_on) {
            spaces = new_first; if (a - p > old_first) spaces = spaces + a - p - old_first; if (spaces > 150) spaces = 150;
        }
        else { old_first = a - p; new_first = spaces; }
        if (text[a] == '#') spaces = 0;
        fill(out + n, ' ', spaces); n = n + spaces; copy(out + n, text + a, z - a); n = n + z - a; out[n] = '\n'; n++;
        // How deep are we now? Brackets in texts and notes don't count.
        u64 last = 0; u64 quote = 0;
        for (u64 k = a; k < z; k++) {
            u64 c = text[k]; if (quote) { if (c == '\\') k++; else if (c == quote) quote = 0; last = c; continue; }
            if (c == '"' || c == '\'') { quote = c; continue; }
            if (c == '/' && k + 1 < z && text[k + 1] == '/') break;
            if (c == '{') deep++;
            if (c == '}' && deep) deep--;
            if (c > ' ') last = c;
        }
        goes_on = last && last != ';' && last != '{' && last != '}' && last != ':' && deep > 0;
        p = e + 1;
    }
    if (n) n--;                                            // the last line has no line end of its own
    if (n == text_length && same_bytes(out, text, n)) { if (!by_itself) tell((u8 *)"it was tidy already"); }
    else if (change_text(0, text_length, out, n)) { at = to; tell((u8 *)"tidied. Undo takes it back"); }
    else tell((u8 *)"there's no room for it");
    give(out);
}
