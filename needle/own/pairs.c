// pairs: closes brackets and quotes by itself, and keeps a new line as far to the right as the one before
// touches: text, key before
// setting: brackets = on [on|off]  ( gives ( ), and the same for [ and {
// setting: quotes = off [on|off]  " gives " "
// setting: indent = on [on|off]  Enter: the new line starts under the one before
// setting: step = 4 [1..8]  After a { the new line goes so many further to the right
// info: Typing the closing one yourself just goes over the one that is there. Backspace between the two takes both away.

// closes: what closes this bracket or quote. 0 = nothing does.
u64 closes(u64 c)
{
    if (c == '(') return ')'; if (c == '[') return ']'; if (c == '{') return '}'; if (c == '"') return '"'; return 0;
}
// wanted: did you switch it on for this one?
u64 wanted(u64 c)
{
    if (c == '"') return setting_is((u8 *)"quotes", (u8 *)"on"); return closes(c) && setting_is((u8 *)"brackets", (u8 *)"on");
}
// next_one: the letter behind you. At the end of the text it counts as the end of a line.
u64 next_one() { if (at < text_length) return text[at]; return '\n'; }

// touch: you type an opening one: its partner comes too. You type the closing one where it already stands: you only step over it.
void touch(u64 when, u64 what)
{
    if (when != WHEN_KEY || marked()) return;              // something is marked: that is for the extension select
    u64 n = next_one(); u64 before_ = 0; if (at > 0) before_ = text[at - 1];
    // The closing one is there already: go over it.
    if ((what == ')' || what == ']' || what == '}' || what == '"') && n == what
        && ((what == '"' && wanted('"')) || (what != '"' && setting_is((u8 *)"brackets", (u8 *)"on")))) {
        at++; skip(); return;
    }
    // only when nothing stands right behind it
    if (what < 128 && wanted(what) && (n <= ' ' || n == ')' || n == ']' || n == '}' || n == ',' || n == ';')) {
        u8 t[3]; t[0] = (u8)what; t[1] = (u8)closes(what); t[2] = 0; if (put_in_text(t)) at--;
        skip(); return;
    }
    if (what == 8 && before_ && closes(before_) == n && wanted(before_)) {
        u64 p = at - 1; change_text(p, 2, (u8 *)"", 0); at = p; skip(); return;
    }
    if (what == 13 && setting_is((u8 *)"indent", (u8 *)"on")) {
        u64 a = line_start(at); u64 spaces = 0; while (a + spaces < at && text[a + spaces] == ' ') spaces++;
        u64 more = 0; if (before_ == '{') more = setting_number((u8 *)"step");
        if (!spaces && !more) return;                      // an ordinary Enter: that is Needle's own
        u8 t[700]; if (spaces > 300) spaces = 300;
        t[0] = '\n'; fill(t + 1, ' ', spaces + more); u64 k = 1 + spaces + more; t[k] = 0; u64 to = at + k;
        // { } : the } goes to a line of its own
        if (before_ == '{' && n == '}') { t[k] = '\n'; fill(t + k + 1, ' ', spaces); t[k + 1 + spaces] = 0; }
        if (put_in_text(t)) at = to;
        skip();
    }
}
