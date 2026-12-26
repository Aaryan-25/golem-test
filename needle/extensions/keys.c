// needle/extensions/keys.c: the names of extensions, their settings on the pendrive, and keys by name
// (It goes on in needle/extensions/heads.c, needle/extensions/moments.c.)
//
// What each extension says about itself, and all settings
//
// The first lines of an extension's script are its "head". Needle reads them, and never lets it do more than they say:
//   // find: looks for words in the text              its name, and what it's for
//   // touches: text, key before, save instead        the moments it wants to be called at: open key line bar save leave change tick close end look drawn
//                                                     left right, and
//                                                     text = it may change the text, mark = it may turn letters round, view = it
//                                                     may change how the text is shown. "before" Needle does it, "after", or "instead"
//   // needs: save, undo                              others that must be on too
//   // key: find = Ctrl+F  Look for words             a key of its own: a name, the key, what it does (none = no key yet)
//   // setting: width = 4 [2..7]  How wide it is      a setting: a name, what it is at first, what it can be, what it means
//   // setting: look = plain [plain|turned]  ...
//   // info: a line of its page in Info
// So the menu, the settings, the info and the clash rules all come out of the script itself, and are gone when it's gone.

enum { EXT_MOST = 60, NAME_WIDE = 40 };
u8 ext_names[2400]; u8 *ext_heads[60];                     // their names (40 letters each) and heads. Number 0 is Needle itself
u64 ext_is_on[60]; u64 ext_count;
u64 ext_before[60], ext_instead[60], ext_after[60];        // which moments: one bit for each (1 << WHEN_...)
// 1 = it may change the text, mark letters in it, change how it's shown
u64 ext_text[60], ext_marks[60], ext_views[60];
u64 ext_command[60];                                       // 1 = it's a command: it has "void extension(...)"
u8 *ext_common; u64 ext_common_size;                       // see ext_pack in needle/extensions/build.c
// ext_called: the name of extension i.
u8 *ext_called(u64 i) { return ext_names + i * NAME_WIDE; }

// ends: does this text end with that one? Big or small letters don't matter.
u64 ends(u8 *t, u8 *with)
{
    u64 n = length(t); u64 m = length(with); if (m > n) return 0;
    for (u64 i = 0; i < m; i++) if (lower(t[n - m + i]) != with[i]) return 0; return 1;
}

// Needle's own settings, written the same way.
// needle_head: Needle's own settings, written as an extension writes its own.
u8 *needle_head()
{
    return (u8 *)"// needle: Needle itself\n// key: extensions = Ctrl+E  Open the menu while a text is open\n// setting: tab = 4 [1..8]  How many spaces the Tab key gives\n// setting: bar = on [on|off]  The bottom line with the name of the file and the keys\n// setting: opens = menu [menu|extensions|settings|info]  What Ctrl+E shows first on the command screen\n// setting: guide = menu [menu|last]  Where the guide opens: at its first page, or where you read last\n";
}

// ---- Files with lines like   NAME = VALUE  (extensions\settings.txt and extensions\failed.txt)
u8 *settings_text;                                         // extensions\settings.txt, in memory
// settings_file: the file with the settings of all extensions.   failed_file: the one that says what failed.
u8 *settings_file() { return (u8 *)"extensions\\settings.txt"; }
// failed_file: the names of extensions that couldn't be built or that froze.
u8 *failed_file() { return (u8 *)"extensions\\failed.txt"; }

// value_of: find the line that starts with this name, and give the place where its value starts. 0 = no such line.
u8 *value_of(u8 *t, u8 *name)
{
    u64 n = length(name);
    while (t && *t) {
        if (starts(t, name)) { u8 *p = t + n; while (*p == ' ') p++; if (*p == '=') { p++; while (*p == ' ') p++; return p; } }
        while (*t && *t != '\n') t++;
        if (*t) t++;
    }
    return 0;
}
// line_into: copy from here to the end of the line, without the spaces at its end.
void line_into(u8 *to, u8 *p, u64 most)
{
    u64 n = 0; while (p && p[n] && p[n] != '\n' && p[n] != 13 && n < most) { to[n] = p[n]; n++; }
    while (n > 0 && to[n - 1] == ' ') n--; to[n] = 0;
}
// put_value: change that one line in the file, and leave all others as they are. value 0 = take the line away.
u64 put_value(u8 *file, u8 *name, u8 *value)
{
    u8 *old = read_file(file); u64 n = 0; if (old) n = file_size;
    if (!old && exists(file)) return 0;  // it's there, but can't be read now: writing would lose all its other lines
    u8 *t = take(n + 900); if (!t) { give(old); return 0; }
    u64 i = 0; u64 k = 0;
    while (i < n) {                                        // line by line: copy it, unless it's the one
        u64 j = i; while (j < n && old[j] != '\n') j++;
        if (j < n) j++;
        if (value_of(old + i, name) == 0 || value_of(old + i, name) > old + j) {
            copy(t + k, old + i, j - i); k = k + j - i; if (t[k - 1] != '\n') { t[k] = '\n'; k++; }
        }
        i = j;
    }
    t[k] = 0;
    if (value) { add(t, name); add(t, (u8 *)" = "); u8 v[600]; line_into(v, value, 500); add(t, v); add(t, (u8 *)"\n"); }
    u64 went = write_file(file, t, length(t)); give(t); give(old); return went;
}

// ---- Keys by name
// key_free: can this key belong to an extension? Ctrl with a letter, F1 to F12 (but F4 is always the menu), Insert. Not Ctrl+H,
// I, J, M: for the PC those are Backspace, Tab and Enter.
u64 key_free(u64 k)
{
    return (k > 0 && k < 27 && k != 8 && k != 9 && k != 10 && k != 13) || (k >= 267 && k <= 278 && k != 270) || k == 263;
}
// key_text: its name.   key_number: the other way round. 0 = no key.
void key_text(u8 *to, u64 k)
{
    to[0] = 0;
    if (k > 0 && k < 27) { add(to, (u8 *)"Ctrl+"); to[5] = (u8)('A' + k - 1); to[6] = 0; }
    else if (k >= 267 && k <= 278) { add(to, (u8 *)"F"); add_number(to, k - 266, 0); }
    else if (k == 263) add(to, (u8 *)"Insert"); else add(to, (u8 *)"none");
}
// key_number: a key as it's written in a head (Ctrl+S, F5, Insert) as the number that the editor gets. 0 = that key is taken, or
// there's none like it.
u64 key_number(u8 *t)
{
    u64 k = 0;
    if (starts(t, (u8 *)"Ctrl+")) k = (u64)lower(t[5]) - 'a' + 1;
    else if (t[0] == 'F') k = number_in(t + 1) + 266;
    else if (same(t, (u8 *)"Insert")) k = 263;
    if (key_free(k)) return k;
    return 0;
}
