// lines: moves, doubles and deletes whole lines
// touches: text
// key: up = F6  Move this line up
// key: down = F7  Move this line down
// key: double = Ctrl+D  Double this line
// key: delete = none  Delete this line

// swap: the line that starts at a, and the one behind it, change places. "stay" 1 = the cursor stays with the first of them.
void swap(u64 a, u64 stay)
{
    u64 e = line_end(a); if (e >= text_length) return;
    u64 f = line_end(e + 1); u64 n = f - a; u8 *t = take(n + 1); if (!t) return;
    u64 m = f - e - 1; u64 x = at - a; if (!stay) x = at - e - 1;
    copy(t, text + e + 1, m); t[m] = '\n'; copy(t + m + 1, text + a, e - a);      // the second, a line end, the first
    if (change_text(a, n, t, n)) { if (stay) at = a + m + 1 + x; else at = a + x; }
    give(t);
}

// touch: move the line up, down, or make a second one of it.
void touch(u64 when, u64 what)
{
    if (when != WHEN_ACTION) return;
    u64 a = line_start(at); u64 e = line_end(at);
    if (what == 1 && a > 0) swap(line_start(a - 1), 0);
    if (what == 2) swap(a, 1);
    if (what == 3) {
        u8 *t = take(e - a + 2); if (!t) return;
        copy(t, text + a, e - a); t[e - a] = '\n'; u64 was = at; if (change_text(a, 0, t, e - a + 1)) at = was + e - a + 1;
        give(t);
    }
    if (what == 4) { if (e < text_length) e++; else if (a > 0) a--; change_text(a, e - a, (u8 *)"", 0); }
}
