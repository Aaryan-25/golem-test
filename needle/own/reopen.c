// reopen: opens a text again where you left it, and remembers which texts you had open
// touches: open, close
// setting: most = 30 [5..100]  How many texts it remembers
// info: The list is extensions\places.txt. The extensions texts, start and beside use it too.

u64 looked;                                                // only the first time: later the cursor must stay where you are
// touch: a text opens: go to the line it was left at. It closes: write down where you are.
void touch(u64 when, u64 what)
{
    u8 *old = read_file(recent_file()); u8 *name = file_name(); u8 *p = old;
    if (when == WHEN_OPEN && !looked && at == 0) {
        while (p && *p) {                                  // find its line: the name, a |, and the place
            u8 one[210]; u64 n = 0; while (p[n] && p[n] != '|' && p[n] != '\n' && n < 200) { one[n] = p[n]; n++; }
            one[n] = 0;
            if (p[n] == '|' && same_path(one, name)) { at = number_in(p + n + 1); if (at > text_length) at = text_length; break; }
            while (*p && *p != '\n') p++;
            if (*p) p++;
        }
    }
    looked = 1;
    if (when == WHEN_CLOSE && length(name) < 200) {        // this one comes first, then all others, without its old line
        u64 size = 0; if (old) size = file_size;
        u8 *t = take(size + 300); u64 left = setting_number((u8 *)"most") - 1;
        if (t) {
            add(t, name); add(t, (u8 *)"|"); add_number(t, at, 0); add(t, (u8 *)"\n"); u64 k = length(t);
            while (p && *p && left) {
                u8 one[210]; u64 n = 0; while (p[n] && p[n] != '|' && p[n] != '\n' && n < 200) { one[n] = p[n]; n++; }
                one[n] = 0; u64 e = 0; while (p[e] && p[e] != '\n') e++;
                if (n && !same_path(one, name)) { copy(t + k, p, e); k = k + e; t[k] = '\n'; k++; left--; }
                p = p + e; if (*p) p++;
            }
            write_file(recent_file(), t, k); give(t);
        }
    }
    give(old);
}
