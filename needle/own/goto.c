// goto: goes to a line by its number
// key: go = Ctrl+G  Go to a line
// info: A number goes to that line. end goes to the last one. +20 and -20 go so many lines on or back.

// number_here: in which line you are.
u64 number_here() { u64 n = 1; for (u64 i = 0; i < at; i++) if (text[i] == '\n') n++; return n; }
// touch: asks for the number, and goes there.
void touch(u64 when, u64 what)
{
    if (when == WHEN_ACTION) {
        u64 all = 1; for (u64 i = 0; i < text_length; i++) if (text[i] == '\n') all++; u8 q[80]; q[0] = 0;
        add(q, (u8 *)"Go to line (1 to "); add_number(q, all, 0); add(q, (u8 *)", or end): "); ask_words(q);
    }
    if (when != WHEN_ANSWER || what != 1) return;
    u8 *a = answer(); u64 n = number_in(a); u64 now = number_here();
    if (lower(a[0]) == 'e') { at = line_start(text_length); return; }
    if (a[0] == '+') n = now + number_in(a + 1);
    if (a[0] == '-') { n = number_in(a + 1); if (n < now) n = now - n; else n = 1; }
    if (!n) { tell((u8 *)"that isn't a line's number"); return; }
    at = 0; while (n > 1 && line_end(at) < text_length) { at = line_end(at) + 1; n--; }
}
