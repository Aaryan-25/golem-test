// needle/files/pins.c: pins: files and folders you use often, on top of the first page of the file manager

enum { PATH_MOST = 280 };  // the longest name, with its folders, that can be written (golem/files.c adds .new to it)
// Files and folders you use often stand on top of the first page (the pendrive itself): p pins one, and p on a pin takes it off.
// The list is a text, extensions\pins.txt, one name on each line. A pin is only a sign to the file: taking it off changes nothing
// in the file.
enum { PINS_MOST = 12, PINS_ROOM = 6000 };
u64 pin_rows;                                              // so many rows of the list are pins
u8 *pins_text;                                             // the list of pins, read once each time a folder is shown
// pin_file: the file in which the pins are kept.
u8 *pin_file() { return (u8 *)"extensions\\pins.txt"; }
// pin_next: the name on this line of the list goes into "to"; the answer is the next line. 0 = there are no more.
u8 *pin_next(u8 *p, u8 *to)
{
    to[0] = 0; if (!p) return 0;
    while (*p == '\n' || *p == 13) p++;
    if (!*p) return 0;
    u64 n = 0;
    while (*p && *p != '\n' && *p != 13) {
        if (n < PATH_MOST) {
            to[n] = *p; n++;
        }
        p++;
    }
    to[n] = 0;
    return p;
}
// pin_change: write the list anew. "old": this one (and what is in it, if it's a folder) gets the name "new_", or goes if that is
// empty. If "more" isn't empty, it comes at the end.
// 0 = it couldn't be written.
u64 pin_change(u8 *old, u8 *new_, u8 *more)
{
    u8 *f = read_file(pin_file()); if (!f && !more[0]) return 1; if (f && file_size > PINS_ROOM) { give(f); return 0; }
    u8 *t = take(PINS_ROOM * 3); if (!t) { give(f); return 0; }
    u8 one[300]; u64 other = 0; u64 n = length(old);
    for (u8 *p = pin_next(f, one); p; p = pin_next(p, one)) {
        u8 head[300]; copy(head, one, length(one) + 1);
        u64 inside = n && length(one) > n && (one[n] == '\\' || one[n] == '/');
        if (inside) head[n] = 0;
        if (n && same_path(head, old)) {
            other = 1;
            if (!new_[0] || length(new_) + length(one) - n > PATH_MOST) continue;
            add(t, new_); add(t, one + n); add(t, (u8 *)"\n");
        }
        else { add(t, one); add(t, (u8 *)"\n"); }
    }
    if (more[0]) { add(t, more); add(t, (u8 *)"\n"); other = 1; }
    u64 good = 1;
    if (other) {
        make_folder((u8 *)"extensions"); good = write_file(pin_file(), t, length(t));
    }
    give(t); give(f);
    return good;
}
// pin_known: the same question for every row of a folder, so it only looks into the list in memory (pins_text).
u64 pin_known(u8 *path)
{
    u8 one[300]; for (u8 *p = pin_next(pins_text, one); p; p = pin_next(p, one)) if (same_path(one, path)) return 1;
    return 0;
}
// is_pinned: does it have a pin?   pins_count: how many there are.
u64 pins_count;
u64 is_pinned(u8 *path)
{
    u8 *f = read_file(pin_file()); u8 one[300]; u64 yes_ = 0; pins_count = 0;
    for (u8 *p = pin_next(f, one); p; p = pin_next(p, one)) { pins_count++; if (same_path(one, path)) yes_ = 1; }
    give(f); return yes_;
}
// pin_or_not: the key p. pinned: you stand on a pin.
void pin_or_not(u8 *path, u64 pinned)
{
    u8 *none = (u8 *)"";
    if (pinned || is_pinned(path)) {
        if (pin_change(path, none, none)) say_note((u8 *)"not pinned any more: ", path);
        else say_note((u8 *)"COULDN'T write the list of pins", none);
        return;
    }
    if (length(path) > 249) { say_note((u8 *)"that name is too long for a pin", none); return; }
    if (pins_count >= PINS_MOST) { say_note((u8 *)"there are 12 pins already: first take one off (p on it)", none); return; }
    if (pin_change(none, none, path)) say_note((u8 *)"pinned, it stands on top of the first page: ", path);
    else say_note((u8 *)"COULDN'T write the list of pins", none);
}
