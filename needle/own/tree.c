// tree: a list of folders and files on the left
// touches: left, key before, end
// key: show = Ctrl+T  Show the folders, or put them away
// setting: wide = 28 [15..60]  How many letters wide it is
// info: While the list has the keys: up and down move, Enter or right opens, left or Backspace goes up a folder, Esc goes back
// info: to the text and puts the list away. Opening a file leaves this text (it asks if it isn't saved).

// the folder; what is in it (100 letters each, the first is f for a folder)
u8 here_[300]; u8 *names_; u64 count; u64 on; u64 at_, top_;
enum { MOST = 500 };
// one: name number i of the list.
u8 *one(u64 i) { return names_ + i * 100; }
// goes_first: folders before files, then by name.
u64 goes_first(u8 *a, u8 *b)
{
    if (a[0] != b[0]) return a[0] == 'f'; u64 i = 1; while (a[i] && lower(a[i]) == lower(b[i])) i++;
    return lower(a[i]) < lower(b[i]);
}
// read_it: read the folder that is shown.
void read_it()
{
    if (!names_) names_ = take((MOST + 1) * 100);
    count = 0; at_ = 0; top_ = 0; if (!names_) return;
    u8 *f = here_; if (!f[0]) f = (u8 *)"\\";
    mend_own(here_); u64 folder = open(f, 1, 0, 0); if (!folder) return;
    while (next_in(folder) && count < MOST) {
        u8 n[100]; n[0] = '-'; if (get64((u64)info + 72) & 16) n[0] = 'f';
        put_short(n + 1, found, 97); u64 i = count; while (i > 0 && goes_first(n, one(i - 1))) i--;
        copy(one(i + 1), one(i), (count - i) * 100); copy(one(i), n, 100); count++;
    }
    close(folder);
}
// path_to: the whole path of a name in this folder.
void path_to(u8 *to, u8 *n) { to[0] = 0; add(to, here_); if (here_[0]) add(to, (u8 *)"\\"); add(to, n); }

// touch: draws the strip at the left, row by row, and has keys to move in it, open, and go up.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(names_); names_ = 0; return; }
    if (when == WHEN_LEFT) {
        if (!on) return;
        if (what == 0) { how_wide(setting_number((u8 *)"wide")); return; }
        if (what == 1) { u8 t[310]; t[0] = 0; add(t, (u8 *)"\\"); add(t, here_); panel(t, BOLD); return; }
        u64 i = top_ + what - 2; if (i >= count) return;
        u8 t[110]; t[0] = 0; add(t, (u8 *)" "); add(t, one(i) + 1); if (one(i)[0] == 'f') add(t, (u8 *)"\\");
        if (i == at_) panel(t, TURNED_ROUND); else panel(t, PLAIN);
        return;
    }
    if (when == WHEN_ACTION) {
        if (on) { on = 0; hold_keys(0); redraw(); return; }
        put_short(here_, file_name(), 290); u64 last = 0;
        for (u64 i = 0; here_[i]; i++) { if (here_[i] == '/') here_[i] = '\\'; if (here_[i] == '\\') last = i; }
        u8 mine[100]; if (last) put_short(mine, here_ + last + 1, 97); else put_short(mine, here_, 97);
        // it starts at the open file
        here_[last] = 0; read_it(); for (u64 i = 0; i < count; i++) if (same_path(one(i) + 1, mine)) at_ = i;
        on = 1; hold_keys(1); redraw();                    // (so that select and pairs don't take its keys first)
    }
    if (when == WHEN_KEY && on) {
        u64 shown = lines_shown() - 1; if (what < 27 && what != 8 && what != 13) return;      // Ctrl and a letter still work
        if (what >= 267 && what != ESC) return;
        skip(); redraw();
        if (what == ESC) { on = 0; hold_keys(0); }
        if (what == UP && at_ > 0) at_--;
        if (what == DOWN && at_ + 1 < count) at_++;
        if (what == PAGE_UP) { if (at_ > shown) at_ = at_ - shown; else at_ = 0; }
        if (what == PAGE_DOWN) { at_ = at_ + shown; if (at_ >= count) at_ = count - (count > 0); }
        if ((what == LEFT || what == 8) && here_[0]) {
            u64 i = length(here_); while (i > 0 && here_[i - 1] != '\\') i--;
            u8 was[100]; put_short(was, here_ + i, 97); if (i > 0) i--;
            here_[i] = 0; read_it(); for (u64 k = 0; k < count; k++) if (same_path(one(k) + 1, was)) at_ = k;
        }
        if ((what == 13 || what == RIGHT) && at_ < count) {
            u8 to[400]; path_to(to, one(at_) + 1);
            if (one(at_)[0] == 'f') { if (length(to) < 280) { copy(here_, to, length(to) + 1); read_it(); } }
            else {
                u8 *t = read_file(to); u64 n = file_size; u64 is = t != 0; for (u64 i = 0; i < n && is; i++) if (!t[i]) is = 0;
                give(t); if (is && length(to) < 200) please_go(to, 0); else tell((u8 *)"this isn't text, so it can't be opened");
            }
        }
        if (at_ < top_) top_ = at_;
        if (at_ >= top_ + shown) top_ = at_ - shown + 1;
        // a letter: the next name that starts with it
        if (what >= 32 && what < 127) for (u64 i = 1; i <= count; i++) {
            u64 k = (at_ + i) % count;
            if (lower(one(k)[1]) == lower(what)) { at_ = k; if (at_ < top_ || at_ >= top_ + shown) top_ = at_; break; }
        }
    }
}
