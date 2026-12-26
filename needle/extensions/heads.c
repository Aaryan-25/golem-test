// needle/extensions/heads.c: reading what an extension says about itself in its first lines
// (It belongs to needle/extensions/keys.c, which says what all of it is about.)

// ---- Reading a head
// field: the next line of a head that starts with "// WORD: ", from p on. It gives the place behind that. 0 = there is none.
u8 *field(u8 *p, u8 *word_)
{
    u64 n = length(word_);
    while (p && *p) {
        if (starts(p, (u8 *)"// ") && starts(p + 3, word_) && p[3 + n] == ':') { p = p + 4 + n; while (*p == ' ') p++; return p; }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    return 0;
}

// set_read: take a "setting:" or "key:" line apart: NAME = FIRST [CHOICES]  MEANING
u8 set_name[40], set_first[60], set_choices[120], set_means[200];
u64 set_read(u8 *p)                                        // 0 = the line isn't right
{
    u64 n = 0; set_choices[0] = 0; while (*p && *p != '\n' && *p != '=' && n < 38) { set_name[n] = *p; n++; p++; }
    while (n > 0 && set_name[n - 1] == ' ') n--;
    set_name[n] = 0; if (*p != '=' || !n) return 0;
    p++; while (*p == ' ') p++;
    n = 0; while (*p && *p != '\n' && *p != '[' && !(p[0] == ' ' && p[1] == ' ') && n < 58) { set_first[n] = *p; n++; p++; }
    while (n > 0 && set_first[n - 1] == ' ') n--;
    set_first[n] = 0; while (*p == ' ') p++;
    if (*p == '[') {
        p++; n = 0; while (*p && *p != '\n' && *p != ']' && n < 118) { set_choices[n] = *p; n++; p++; } set_choices[n] = 0;
        if (*p == ']') p++;
    }
    while (*p == ' ') p++;
    line_into(set_means, p, 190); return 1;
}
// set_range: is it a number from .. to? Then range_from and range_to.
u64 range_from, range_to;
u64 set_range()
{
    u8 *p = set_choices; if (!is_number(*p)) return 0; range_from = number_in(p); while (is_number(*p)) p++;
    if (!starts(p, (u8 *)"..")) return 0; range_to = number_in(p + 2); return 1;
}
// set_good: can the setting be this? (For a key: is it a key's name?)
u64 set_good(u8 *v, u64 is_key)
{
    if (is_key) return key_number(v) || same(v, (u8 *)"none");
    if (set_range()) { u64 n = number_in(v); return is_number(v[0]) && n >= range_from && n <= range_to; }
    u64 n = length(v); u8 *p = set_choices; if (!n) return 0;
    while (*p) { if (starts(p, v) && (p[n] == '|' || !p[n])) return 1; while (*p && *p != '|') p++; if (*p) p++; }
    return 0;
}
// set_now: what the setting that was just read is now: the line in settings.txt, if there is a good one, or what it is at first.
u8 set_full[90];
// set_whole: the whole name of the setting that was just read: extension.setting.
u8 *set_whole(u64 i)
{
    set_full[0] = 0; add(set_full, ext_called(i)); add(set_full, (u8 *)"."); add(set_full, set_name); return set_full;
}
// set_now: how a setting stands now: yours if it's allowed, else the one it came with.
void set_now(u8 *to, u64 i, u64 is_key)
{
    u8 *v = value_of(settings_text, set_whole(i)); to[0] = 0; if (v) line_into(to, v, 58);
    if (!v || !set_good(to, is_key)) copy(to, set_first, length(set_first) + 1);
}
// set_put: write a setting of yours into the file.
u64 set_put(u64 i, u8 *value)
{
    make_folder((u8 *)"extensions"); u64 went = put_value(settings_file(), set_whole(i), value); give(settings_text);
    settings_text = read_file(settings_file());
    if (!went) say_note((u8 *)"that could NOT be written into ", settings_file());
    return went;
}
// needle_set: one of Needle's own settings, by name.
u8 needle_value[60];
u8 *needle_set(u8 *name)
{
    needle_value[0] = 0;
    for (u8 *p = field(needle_head(), (u8 *)"setting"); p; p = field(p, (u8 *)"setting")) if (set_read(p)
        && same(set_name, name)) {
        set_now(needle_value, 0, 0); break;
    }
    return needle_value;
}

// key_count_and_find: key number "which" (1, 2 ...) of extension i. It reads the line into set_..., and gives the key it has now
// (0 = none). key_line_there = was there such a line at all?
u64 key_line_there;
// key_of: the key that thing number "which" of extension i has now. 0 = none.
u64 key_of(u64 i, u64 which)
{
    u8 now[60]; key_line_there = 0; u8 *p = field(ext_heads[i], (u8 *)"key");
    while (p && which > 1) { p = field(p, (u8 *)"key"); which--; }
    if (!p || !set_read(p)) return 0;
    key_line_there = 1; set_now(now, i, 1); return key_number(now);
}
