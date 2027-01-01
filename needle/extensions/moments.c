// needle/extensions/moments.c: when an extension gets its turn, their order, and what clashes
// (It belongs to needle/extensions/keys.c, which says what all of it is about.)

// touches_read: what stands behind "touches:". Every word is a moment, with before, after or instead behind it.
// moment: the words, and the number of each (WHEN_...). There can be only one panel on each side, so those always count as
// "instead".
// moment_word: the word for moment k, as it stands behind "touches:".
u8 *moment_word(u64 k)
{
    u8 *t = (u8 *)"open\0\0\0key\0\0\0\0line\0\0\0bar\0\0\0\0save\0\0\0leave\0\0change\0tick\0\0\0close\0\0look\0\0\0left\0\0\0right\0\0end\0\0\0\0drawn\0\0pointer";
    return t + k * 7;
}
enum { MOMENTS = 15 };
// moment_number: the moments in the order of the list, as the numbers that extensions know.
u64 moment_number(u64 k)
{
    if (k < 7) return k + 1;
    if (k == 7) return WHEN_TICK;
    if (k == 12) return WHEN_END;
    if (k == 13) return WHEN_DRAWN;
    if (k == 14) return WHEN_POINTER;
    return k + 6;
}
// moment_name: a moment as a word.
u8 *moment_name(u64 when)
{
    for (u64 k = 0; k < MOMENTS; k++) if (moment_number(k) == when) return moment_word(k); return (u8 *)"";
}
// touches_read: read the line "touches:" of an extension's head: at which moments does it want to be called, and before, after or
// instead of what Needle does?
void touches_read(u64 i)
{
    ext_before[i] = 0; ext_instead[i] = 0; ext_after[i] = 0; ext_text[i] = 0; ext_marks[i] = 0; ext_views[i] = 0;
    u8 *p = field(ext_heads[i], (u8 *)"touches");
    while (p && *p && *p != '\n') {
        while (*p == ' ' || *p == ',') p++;
        u8 w[20]; u64 n = 0; while (lower(*p) >= 'a' && lower(*p) <= 'z') { if (n < 19) { w[n] = *p; n++; } p++; }
        w[n] = 0; if (!n) { if (*p && *p != '\n') p++; continue; }
        while (*p == ' ') p++;
        if (same(w, (u8 *)"text")) ext_text[i] = 1;
        if (same(w, (u8 *)"mark")) ext_marks[i] = 1;
        if (same(w, (u8 *)"view")) ext_views[i] = 1;
        for (u64 k = 0; k < MOMENTS; k++) if (same(w, moment_word(k))) {
            u64 when = moment_number(k); u64 bit = (u64)1 << when;
            if (starts(p, (u8 *)"instead") || when == WHEN_LEFT || when == WHEN_RIGHT) ext_instead[i] = ext_instead[i] | bit;
            else if (starts(p, (u8 *)"before")
                || (!starts(p, (u8 *)"after") && (when == WHEN_KEY || when == WHEN_LEAVE))) ext_before[i] = ext_before[i] | bit;
            else ext_after[i] = ext_after[i] | bit;
            if (starts(p, (u8 *)"instead") || starts(p, (u8 *)"before") || starts(p, (u8 *)"after")) while (lower(*p) >= 'a'
                && lower(*p) <= 'z') p++;
        }
    }
}

// stays: is it one that stays (it has touches or keys)?   has_line: does one of the script's lines start like this?
u64 stays(u64 i)
{
    return ext_before[i] | ext_instead[i] | ext_after[i] || field(ext_heads[i], (u8 *)"key")
        || field(ext_heads[i], (u8 *)"touches");
}

// has_line: does this text have a line that begins like that?
u64 has_line(u8 *t, u8 *with)
{
    while (t && *t) { if (starts(t, with)) return 1; while (*t && *t != '\n') t++; if (*t) t++; } return 0;
}

// ext_path: extensions\NAME.c, or with .efi. (Two can be in use at once.)
u8 ext_paths[600]; u64 ext_turn;
u8 *ext_path(u8 *name, u8 *end)
{
    ext_turn = 1 - ext_turn; u8 *t = ext_paths + ext_turn * 300; t[0] = 0; add(t, (u8 *)"extensions\\"); add(t, name);
    add(t, end); return t;
}

// ext_name: can an extension have this name? Only letters, digits and _ , and not a word that means something already.
u64 ext_name(u8 *t)
{
    u64 n = length(t); if (n == 0 || n > 30) return 0;
    for (u64 i = 0; i < n; i++) if (!((lower(t[i]) >= 'a' && lower(t[i]) <= 'z') || is_number(t[i]) || t[i] == '_')) return 0;
    u8 *taken = (u8 *)" help list show edit info check photo task report update auto log net build clear restart off play files menu extensions settings needle lantern golem eye health chip light tables sound battery touch measure blue disk part wifi speed picture cam usb sleep keys carapace ";
    for (u64 i = 0; taken[i]; i++) if (taken[i] == ' ' && starts(taken + i + 1, t) && taken[i + 1 + n] == ' ') return 0;
    return 1;
}
// ext_on: is this extension built and switched on?
u64 ext_on(u8 *name) { return ext_name(name) && exists(ext_path(name, (u8 *)".efi")); }

// heads_read: look in the folder: which extensions are there, which are on, and what do they say? They come in the order that is
// kept in settings.txt (needle.order), and the others behind those, by name. That is also the order in which they get their turn.
// order_of: the place of this extension in the order you chose. 1000 = it isn't on that list.
u64 order_of(u8 *name)
{
    u8 *p = value_of(settings_text, (u8 *)"needle.order"); u64 k = 0; u64 n = length(name);
    while (p && *p && *p != '\n') {
        while (*p == ' ') p++; if (starts(p, name) && (p[n] == ' ' || p[n] == '\n' || p[n] == 13 || !p[n])) return k;
        while (*p && *p != ' ' && *p != '\n') p++; k++;
    }
    return 1000;
}
// comes_first: which of two extensions is called first: the one with the smaller order, else by name.
u64 comes_first(u8 *a, u8 *b)
{
    u64 x = order_of(a); u64 y = order_of(b); if (x != y) return x < y; while (*a && lower(*a) == lower(*b)) { a++; b++; }
    return lower(*a) < lower(*b);
}
// heads_end: give all of it back (Needle does that before it closes)
void heads_end()
{
    for (u64 i = 1; i < ext_count; i++) { give(ext_heads[i]); ext_heads[i] = 0; }
    give(settings_text); settings_text = 0; give(ext_common); ext_common = 0; ext_count = 0;
}
// heads_read: read the heads of all scripts in extensions\ : name, keys, settings, moments. Number 0 is Needle itself.
void heads_read()
{
    ear_hush++; heads_end(); settings_text = read_file(settings_file());
    copy(ext_names, (u8 *)"needle", 7); ext_heads[0] = needle_head(); ext_is_on[0] = 1; ext_count = 1;
    u64 folder = open((u8 *)"extensions", 1, 0, 0); if (!folder) { ear_hush--; return; }
    while (next_in(folder) && ext_count < EXT_MOST) {
        u64 n = length(found); if (n < 3 || n > 32 || !ends(found, (u8 *)".c")) continue;
        found[n - 2] = 0; if (!ext_name(found)) continue;
        u64 i = ext_count;
        while (i > 1 && comes_first(found, ext_called(i - 1))) { copy(ext_called(i), ext_called(i - 1), NAME_WIDE); i--; }
        copy(ext_called(i), found, n - 1); ext_count++;
    }
    close(folder);
    for (u64 i = 1; i < ext_count; i++) {                  // only the first lines: as long as they start with //
        u8 *t = read_file(ext_path(ext_called(i), (u8 *)".c")); u64 n = 0; u8 *h = 0;
        if (t) {
            while (t[n] == '/' && t[n + 1] == '/') { while (t[n] && t[n] != '\n') n++; if (t[n]) n++; } h = take(n + 1);
            if (h) copy(h, t, n); ext_command[i] = has_line(t, (u8 *)"void extension(");
        }
        give(t); if (!h) h = take(8);
        ext_heads[i] = h; ext_is_on[i] = ext_on(ext_called(i)); touches_read(i);
    }
    // (the ears hear what an extension does, not that its first lines are read)
    ear_hush--;
}
// ext_find: its number. 0 = there's no such extension.
u64 ext_find(u8 *name) { for (u64 i = 1; i < ext_count; i++) if (same(ext_called(i), name)) return i; return 0; }
// ext_says: what it's for: its first line, without the // and the name.
void ext_says(u8 *to, u64 i)
{
    u8 *t = ext_heads[i]; u64 n = length(ext_called(i)); if (starts(t, (u8 *)"//")) t = t + 2;
    while (*t == ' ') t++;
    if (starts(t, ext_called(i)) && t[n] == ':') t = t + n + 1;
    while (*t == ' ') t++;
    line_into(to, t, 180);
}
// next_word: the next name in a list like "save, undo". It gives the place behind it, 0 = no more.
u8 *next_word(u8 *p, u8 *to)
{
    while (p && (*p == ' ' || *p == ',')) p++;
    u64 n = 0;
    while (p && (is_number(*p) || *p == '_' || (lower(*p) >= 'a' && lower(*p) <= 'z'))) { if (n < 38) { to[n] = *p; n++; } p++; }
    to[n] = 0; if (n) return p;
    return 0;
}

// ---- Clashes
// key_owner: which other extension that is on has this key already? (0 = Needle itself, 999 = nobody.) Not counting "but".
u64 key_owner(u64 k, u64 but, u64 but_which)
{
    if (!k) return 999;
    for (u64 i = 0; i < ext_count; i++) {
        if (!ext_is_on[i] && i != but) continue;
        for (u64 w = 1; w < 40; w++) {
            u64 its = key_of(i, w); if (!key_line_there) break; if (its == k && !(i == but && w == but_which)) return i;
        }
    }
    return 999;
}
// instead_owner: which other one that is on does this moment instead of Needle?
// (A panel beside the text may belong to several: the first one that wants to be there is shown. See panel_wide in
// needle/editor/lines.c.)
u64 instead_owner(u64 when, u64 but)
{
    if (when == WHEN_LEFT || when == WHEN_RIGHT) return 0;
    for (u64 i = 1; i < ext_count; i++) if (i != but && ext_is_on[i] && ext_instead[i] >> when & 1) return i; return 0;
}
// clashes: write down everything that isn't right with the ones that are on. The answer is how many.
u64 clashes(u8 *to)
{
    u64 count = 0; u8 w[40]; to[0] = 0;
    for (u64 i = 0; i < ext_count && length(to) < 6000; i++) {
        if (!ext_is_on[i]) continue;
        for (u64 k = 1; k < 40; k++) {
            u64 its = key_of(i, k); if (!key_line_there) break;
            u64 o = key_owner(its, i, k); if (o == 999 || o > i) continue;
            count++; add(to, (u8 *)"  "); key_text(w, its); add(to, w); add(to, (u8 *)" belongs to two: ");
            add(to, ext_called(o)); add(to, (u8 *)" and "); add(to, ext_called(i)); add(to, (u8 *)"\n");
        }
        for (u64 m = 1; m < 18; m++) if (ext_instead[i] >> m & 1) {
            u64 o = instead_owner(m, i);
            if (o && o < i) {
                count++; add(to, (u8 *)"  two do this instead of Needle: "); add(to, moment_name(m)); add(to, (u8 *)": ");
                add(to, ext_called(o)); add(to, (u8 *)" and "); add(to, ext_called(i)); add(to, (u8 *)"\n");
            }
        }
        for (u8 *p = next_word(field(ext_heads[i], (u8 *)"needs"), w); p; p = next_word(p, w)) {
            u64 o = ext_find(w);
            if (!o || !ext_is_on[o]) {
                count++; add(to, (u8 *)"  "); add(to, ext_called(i)); add(to, (u8 *)" needs "); add(to, w);
                add(to, (u8 *)", and that isn't on\n");
            }
        }
    }
    return count;
}
