// todo: things to do, with a box to tick, and one text for your notes
// touches: text, end
// key: tick = none  Put a box in front of this line, tick it, or take the tick away
// key: all = none  All open boxes in this text
// key: notes = none  Open your notes (or go back)
// setting: file = notes.txt [notes.txt|todo.txt]  The name of your notes
// info: A box looks like [ ], and [x] when it's done. Typing todo on the command screen shows what is still open in your notes.

u8 *rows_; u64 *starts_; u64 count; u64 waiting;
// extension: as a command: every line of your notes that still has an open box.
void extension(u8 *words)
{
    u8 *t = read_file(setting((u8 *)"file"));
    if (!t) { show_line((u8 *)"You have no notes yet. To begin: edit notes.txt"); return; }
    u64 n = 0; u64 p = 0;
    while (t[p]) {
        u64 e = p; u64 is = 0; while (t[e] && t[e] != '\n') { if (starts(t + e, (u8 *)"[ ]")) is = 1; e++; }
        if (is) { show_n(t + p, e - p); show((u8 *)"\n"); n++; } p = e; if (t[p]) p++;
    }
    show_number(n); show_line((u8 *)" to do"); give(t);
}
// touch: makes a box in this line, ticks it, or shows all that's open.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(rows_); give((u8 *)starts_); rows_ = 0; starts_ = 0; return; }
    u64 a = line_start(at); while (a < text_length && text[a] == ' ') a++;
    if (when == WHEN_ACTION && what == 1) {
        if (a + 3 <= text_length && starts(text + a, (u8 *)"[ ]")) change_text(a + 1, 1, (u8 *)"x", 1);
        else if (a + 3 <= text_length && starts(text + a, (u8 *)"[x]")) change_text(a + 1, 1, (u8 *)" ", 1);
        else { u64 was = at; if (change_text(a, 0, (u8 *)"[ ] ", 4)) at = was + 4; }
    }
    if (when == WHEN_ACTION && what == 2) {
        if (!rows_) { rows_ = take(100000); starts_ = (u64 *)take(4000); }
        count = 0; u64 k = 0; if (!rows_ || !starts_) return;
        for (u64 p = 0; p < text_length && count < 400;) {
            u64 e = line_end(p); u64 b = p; while (b < e && text[b] == ' ') b++;
            if (b + 3 <= e && starts(text + b, (u8 *)"[ ]")) {
                u64 m = e - b; if (m > 200) m = 200; copy(rows_ + k, text + b, m); k = k + m; rows_[k] = '\n'; k++;
                starts_[count] = p; count++;
            }
            p = e + 1;
        }
        rows_[k] = 0; if (count) { waiting = 1; ask_list((u8 *)" To do", rows_); } else tell((u8 *)"nothing left to do here");
    }
    if (when == WHEN_ACTION && what == 3) {
        u8 n[210];
        if (same_path(file_name(), setting((u8 *)"file"))) { if (recent(n, 0)) please_go(n, 0); }
        else please_go(setting((u8 *)"file"), 0);
    }
    if (when == WHEN_ANSWER && waiting) { waiting = 0; if (what && what <= count) at = starts_[what - 1]; }
}
