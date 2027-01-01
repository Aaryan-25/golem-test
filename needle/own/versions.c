// versions: keeps older versions of every text, and shows them
// needs: save
// touches: text, open, save before
// key: look = Ctrl+O  Look at the older versions of this text
// setting: keep = 10 [1..50]  How many it keeps of each text
// setting: every = 5 [0..60]  At most one new version in so many minutes
// info: Just before a text is saved, the file as it was until then goes into the folder versions.
// info: Left and right go to an older or a newer one, up and down move through it. Enter takes it, Esc goes back to yours.
// info: Taking one changes only the open text, and undo takes that back. A token file is never kept.

// where the versions of this text are: versions\ and its name, with _ for every \ in it
u8 folder_[300];
// the minute in which the last one was kept. 0 = none since the text was opened
u64 kept_when;
u8 names_[4000]; u64 count;                                // the versions there are, oldest first, 40 letters for each
u8 *shown; u64 shown_size; u64 which; u64 from;            // the one on the screen, and which line is at the top

// secret: is this the token? Then no older copy of it is ever kept.
u64 secret()
{
    u8 *t = file_name(); u64 last = 0; for (u64 i = 0; t[i]; i++) if (t[i] == '\\' || t[i] == '/') last = i + 1; t = t + last;
    return lower(t[0]) == 't' && lower(t[1]) == 'o' && lower(t[2]) == 'k';
}
// minute_now: the time as one number of minutes. Months count as 31 days: it's only used to see how long ago something was.
u64 minute_now()
{
    u8 t[16]; u64 r = (u64)t; if (ask(runtime, 24, r, 0, 0, 0, 0, 0)) return 1;
    return ((get16(r) * 12 + t[2]) * 31 + t[3]) * 1440 + t[4] * 60 + t[5];
}

// folder_name: in which folder the older copies of this text lie.
void folder_name()
{
    folder_[0] = 0; add(folder_, (u8 *)"versions\\"); u64 k = length(folder_); put_short(folder_ + k, file_name(), 200);
    while (folder_[k]) { if (folder_[k] == '\\' || folder_[k] == '/' || folder_[k] == ':') folder_[k] = '_'; k++; }
}
// path_to: the whole path of one of them.
void path_to(u8 *to, u8 *name) { to[0] = 0; add(to, folder_); add(to, (u8 *)"\\"); add(to, name); }

// read_names: which versions are there? Their names are dates, so putting them in order by name puts them in order of time.
void read_names()
{
    count = 0; u64 f = open(folder_, 1, 0, 0); if (!f) return;
    while (next_in(f) && count < 99) {
        if (length(found) > 38) continue;
        u64 i = count;
        while (i > 0) {
            u8 *a = names_ + (i - 1) * 40; u64 k = 0; while (a[k] && a[k] == found[k]) k++; if (a[k] <= found[k]) break;
            copy(a + 40, a, 40); i--;
        }
        copy(names_ + i * 40, found, length(found) + 1); count++;
    }
    close(f);
}

// keep_one: put this text into the folder, unless the newest one there is the same. Then throw the oldest away, if there are too
// many.
void keep_one(u8 *t, u64 n)
{
    folder_name(); read_names(); u8 path[400];
    if (count) {
        path_to(path, names_ + (count - 1) * 40); u8 *old = read_file(path);
        u64 is = old && file_size == n && same_bytes(old, t, n); give(old); if (is) return;
    }
    make_folder((u8 *)"versions"); make_folder(folder_); u8 name[40]; name[0] = 0; add_date(name); add(name, (u8 *)".txt");
    path_to(path, name);
    if (!write_file(path, t, n)) { tell((u8 *)"the older version could NOT be kept: is the pendrive full?"); return; }
    kept_when = minute_now(); u64 most = setting_number((u8 *)"keep"); read_names();
    for (u64 i = 0; i + most < count; i++) { path_to(path, names_ + i * 40); delete(path); }
}

// show_one: read version number "which", and ask Needle to show it with the question underneath.
void show_one()
{
    u8 path[400]; path_to(path, names_ + which * 40); u8 *t = read_file(path);
    if (!t) { tell((u8 *)"that version can't be read"); return; }
    give(shown); shown = t; shown_size = 0;
    for (u64 i = 0; i < file_size; i++) if (t[i] != 13) { t[shown_size] = t[i]; shown_size++; }
    from = 0;
}
// question: the line at the bottom while you look through them.
void question()
{
    u8 q[210]; q[0] = 0; add(q, (u8 *)" "); put_short(q + 1, names_ + which * 40, 15); add(q, (u8 *)"  (");
    add_number(q, which + 1, 0); add(q, (u8 *)" of "); add_number(q, count, 0);
    add(q, (u8 *)")   left: older   right: newer   up, down: move   Enter: take it   Esc: back "); peek(shown, shown_size, from);
    ask_key(q);
}
// move: scroll in the older copy.
void move(u64 down, u64 lines)
{
    while (lines > 0) {
        if (down) { u64 e = from; while (e < shown_size && shown[e] != '\n') e++; if (e >= shown_size) return; from = e + 1; }
        else { if (from == 0) return; from--; while (from > 0 && shown[from - 1] != '\n') from--; }
        lines--;
    }
}

// touch: keeps a copy when you save, if the last one is old enough. Its key lets you look through them and take one back.
void touch(u64 when, u64 what)
{
    if (when == WHEN_OPEN) kept_when = 0;
    if (when == WHEN_SAVE && !secret()) {
        u64 every = setting_number((u8 *)"every"); u64 now = minute_now();
        if (kept_when && now >= kept_when && now - kept_when < every) return;
        // no file yet? Then there's nothing to keep
        u8 *t = read_file(file_name()); u64 n = file_size; if (t && n < 4000000) keep_one(t, n);
        give(t);
    }
    if (when == WHEN_ACTION && what == 1) {
        folder_name(); read_names(); if (!count) { tell((u8 *)"there are no older versions of this text yet"); return; }
        which = count - 1; show_one(); if (shown) question();
    }
    if (when == WHEN_ANSWER) {
        if (what == LEFT && which > 0) { which--; show_one(); }
        if (what == RIGHT && which + 1 < count) { which++; show_one(); }
        if (what == UP) move(0, 1);
        if (what == DOWN) move(1, 1);
        if (what == PAGE_UP) move(0, rows - 5);
        if (what == PAGE_DOWN) move(1, rows - 5);
        if (what == 13) { if (!secret()) keep_one(text, text_length);      // yours, as it is now, is kept first
            if (change_text(0, text_length, shown, shown_size)) {
                at = 0; tell((u8 *)"this is the older version now. Undo brings yours back");
            } else tell((u8 *)"there's no room for it");
            }
        if (what == 13 || what == ESC) { give(shown); shown = 0; } else question();
    }
}
