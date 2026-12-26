// line: marks the line you are on, and shows how far to the right you are
// touches: line, bar, key after, open
// setting: sign = arrow [arrow|bar|none]  What stands in front of your line
// setting: column = on [on|off]  How far to the right you are, on the bottom line
// info: The sign isn't part of the text: it's never saved.

u64 was_line;                                              // where the line you were on begins
u64 known_at, known_long, known_number;                    // the number of your line, so it's counted only once for each picture
// my_number: the number of the line you're on. It's only counted anew when you moved or typed.
u64 my_number()
{
    if (known_number && known_at == at && known_long == text_length) return known_number;
    u64 n = 1; for (u64 i = 0; i < at; i++) if (text[i] == '\n') n++;
    known_at = at; known_long = text_length; known_number = n; return n;
}
// touch: the line in which you stand looks different. When you leave it, it's drawn again as it was.
void touch(u64 when, u64 what)
{
    if (when == WHEN_OPEN) { known_number = 0; was_line = line_start(at); }
    // You went to another line: the sign in front of the old one has to go. (Needle draws the new one anyway.)
    if (when == WHEN_KEY) {
        u64 now = line_start(at);
        if (now != was_line && was_line <= text_length) draw_again(was_line);
        was_line = now;
    }
    if (when == WHEN_LINE) {
        if (setting_is((u8 *)"sign", (u8 *)"none")) return;
        if (what != my_number()) margin((u8 *)"  ");
        else if (setting_is((u8 *)"sign", (u8 *)"bar")) margin((u8 *)"| "); else margin((u8 *)"> ");
    }
    if (when == WHEN_BAR && setting_is((u8 *)"column", (u8 *)"on")) {
        u8 b[40]; b[0] = 0; add(b, (u8 *)"column "); add_number(b, at - line_start(at) + 1, 0); bar(b);
    }
}
