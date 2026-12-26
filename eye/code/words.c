// eye/code/words.c: reading the code: its words, and the lists of names and strings
// (It goes on in eye/code/scripts.c, eye/code/names.c, eye/code/strings.c, eye/code/ask.c.)
//
// Reading the code: every name, and who uses it
//
// It reads all scripts on the pendrive twice. The first time it writes down everything that gets a name: functions, shared
// variables, numbers (enum), the scripts themselves. The second time it looks inside each of them: every name in there is a
// string from the one to the other.
// File names between quotes ("golem\\done.txt") count too, so you see which code touches which file.

// A script: 0 its name (100 letters)   104 where its text starts   112 its size   120 which programs use it (one bit each)   128
// its own def 136 it's only a copy: Needle brings its own extensions along (needle/own), and remembers what it gave you
// (extensions/given)
// 144 which extensions use it: one bit each too. An extension is a program of its own, and there are many (each one three times:
// yours, Needle's, and the one it gave you). They're counted before anything is read (eye/code/scripts.c), so there are as many
// numbers of 64 bits as they need: script_long says how long a script's notes are with them.
enum { S_AT = 104, S_SIZE = 112, S_IN = 120, S_DEF = 128, S_COPY = 136, S_EXT = 144 };
// ext_words: how many numbers of 64 bits there are for the extensions.
u64 ext_words() { return (script_long - S_EXT) / 8; }
// script_at: where the notes about script i lie.
u64 script_at(u64 i) { return (u64)scripts_ + i * script_long; }
// same_program: is there a program (or an extension) that both scripts are in? A script is always together with itself, also one
// that belongs to nothing.
u64 same_program(u64 a, u64 b)
{
    if (a == b) return 1;
    a = script_at(a); b = script_at(b); if (get64(a + S_IN) & get64(b + S_IN)) return 1;
    u64 n = ext_words(); for (u64 i = 0; i < n; i++) if (get64(a + S_EXT + i * 8) & get64(b + S_EXT + i * 8)) return 1;
    return 0;
}
// in_extension: does this script belong to any extension?
u64 in_extension(u64 s) { for (u64 i = 0; i < ext_words(); i++) if (get64(script_at(s) + S_EXT + i * 8)) return 1; return 0; }
// A def, nine numbers: what kind, where its name is, how long that is, which script, which line, where it starts and ends in the
// code, the next one with the same hash, how many use it.
enum { D_KIND = 0, D_NAME = 1, D_LONG = 2, D_SCRIPT = 3, D_LINE = 4, D_FROM = 5, D_TO = 6, D_NEXT = 7, D_USERS = 8 };
enum { K_SCRIPT = 1, K_FUNCTION = 2, K_SHARED = 3, K_NUMBER = 4, K_KIND = 5, K_FILE = 6, NONE = 99999999 };
// def_at: where the nine numbers of def i lie.
u64 *def_at(u64 i) { return defs + i * DEF_SIZE; }

// ---- Words of the code
enum { R_END = 0, R_NAME = 1, R_NUMBER = 2, R_TEXT = 3, R_LIST = 4 };  // any other: the sign itself. R_LIST: a line with #include
u64 r_at, r_end, r_line;                                   // where we are in the code, where to stop, and on which line
u64 r_word, r_from, r_long, r_on;                          // the word: which kind, where, how long, on which line
// name_letter: may this letter stand in a name?
u64 name_letter(u64 c) { return (lower(c) >= 'a' && lower(c) <= 'z') || c == '_' || is_number(c); }
// read_word: the next word of the code: a name, a number, a text or a sign. Notes are stepped over.
void read_word()
{
    while (r_at < r_end) {                                 // skip empty space and notes
        u64 c = code[r_at];
        if (c == '\n') { r_line++; r_at++; } else if (c <= ' ') r_at++;
        else if (c == '/' && code[r_at + 1] == '/') { while (r_at < r_end && code[r_at] != '\n') r_at++; }
        else break;
    }
    r_from = r_at; r_on = r_line; r_word = R_END; r_long = 0; if (r_at >= r_end) return;
    u64 c = code[r_at];
    if (is_number(c)) { r_word = R_NUMBER; while (name_letter(code[r_at])) r_at++; }
    else if (name_letter(c)) { r_word = R_NAME; while (name_letter(code[r_at])) r_at++; }
    else if (c == '"' || c == '\'') {
        r_word = R_TEXT; if (c == '\'') r_word = R_NUMBER;
        r_at++; r_from = r_at;
        while (r_at < r_end && code[r_at] != c && code[r_at] != '\n') { if (code[r_at] == '\\') r_at++; r_at++; }
        r_long = r_at - r_from; if (code[r_at] == c) r_at++;
        return;
    }
    else if (c == '#') { r_word = R_LIST; while (r_at < r_end && code[r_at] != '\n') r_at++; }
    else { r_word = c; r_at++; }
    r_long = r_at - r_from;
}
// r_is: is it this word?
u64 r_is(u8 *t) { return r_word == R_NAME && r_long == length(t) && same_bytes(code + r_from, t, r_long); }
// r_type: does it name a type?
u64 r_type() { return r_is((u8 *)"u64") || r_is((u8 *)"u8") || r_is((u8 *)"void") || r_is((u8 *)"firmware_function"); }

// ---- The lists
// hash_of: a number made out of the letters of a name: where to look for it in the list.
u64 hash_of(u64 from, u64 n)
{
    u64 h = 7; for (u64 i = 0; i < n; i++) h = (h ^ code[from + i]) * 0x100000001b3; return (h ^ (h >> 20)) % HASHES;
}
// new_def: write down that something gets a name here: what kind, where the name stands, how long it is, which script, which
// line. It also goes to the front of the row of names with the same hash (hashes[h] is the first one, D_NEXT the one after it;
// both count from 1, so 0 can mean "no more"). The answer: its number.
u64 new_def(u64 kind, u64 name, u64 n, u64 script, u64 on)
{
    if (!grow(IN_DEFS, def_count + 1)) { code_missing++; return NONE; }
    u64 *d = def_at(def_count); u64 h = hash_of(name, n); d[D_KIND] = kind; d[D_NAME] = name; d[D_LONG] = n; d[D_SCRIPT] = script;
    d[D_LINE] = on; d[D_FROM] = name; d[D_TO] = name + n;
    d[D_NEXT] = hashes[h]; d[D_USERS] = 0; hashes[h] = def_count + 1; def_count++; return def_count - 1;
}
// find_from: which def does this name mean, when it stands in that script? Two programs may both have a "desk": it's the one that
// is in the same program as the script. i: where to go on (counted from 1): the row of names with this hash, or the rest of it.
u64 find_from(u64 i, u64 name, u64 n, u64 script, u64 file)
{
    while (i > 0) {
        u64 *d = def_at(i - 1); u64 good = d[D_LONG] == n && same_bytes(code + d[D_NAME], code + name, n);
        if (good && file && d[D_KIND] == K_FILE) return i - 1;
        if (good && !file && d[D_KIND] != K_FILE && d[D_KIND] != K_SCRIPT && same_program(d[D_SCRIPT], script)) return i - 1;
        i = d[D_NEXT];
    }
    return NONE;
}
// find_def: the first one that it can mean.
u64 find_def(u64 name, u64 n, u64 script, u64 file) { return find_from(hashes[hash_of(name, n)], name, n, script, file); }
// find_more: a script can be in several programs, and each of them may have its own "desk". Then it means all of these: the next
// one after f.
u64 find_more(u64 f, u64 name, u64 n, u64 script) { u64 *d = def_at(f); return find_from(d[D_NEXT], name, n, script, 0); }
// tie: one more string. The ones of the same user come one after the other, so a double one is close by.
void tie(u64 from, u64 to)
{
    if (from == to || from == NONE || to == NONE) return;
    for (u64 i = tie_count; i > 0;) {
        i--; if (ties[i * 3] != from) break; if (ties[i * 3 + 1] == to) { ties[i * 3 + 2] = ties[i * 3 + 2] + 1; return; }
    }
    if (!grow(IN_TIES, tie_count + 1)) { code_missing++; return; }
    ties[tie_count * 3] = from; ties[tie_count * 3 + 1] = to; ties[tie_count * 3 + 2] = 1; tie_count++; u64 *d = def_at(to);
    d[D_USERS] = d[D_USERS] + 1;
}
