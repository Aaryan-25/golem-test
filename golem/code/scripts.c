// golem/code/scripts.c: the scripts, all in one text
//
// On the pendrive the raw code is a small tree of scripts, and golem.c says which ones belong to Golem, and in which order
// (needle.c does the same for Needle). Inside golem.efi and needle.efi, and for the compiler, they are one long text, "packed":
// before each script there is a line   //#script NAME
//   In golem.c the lines that name the scripts (#include "...") get // in front, so the packed text can be read by any C compiler.
enum { PACK_ROOM = 2097152 };
// script_mark: the line that stands before each script in a packed text.
u8 *script_mark() { return (u8 *)"//#script "; }
// script_line: the line with which a list (golem.c, needle.c ...) names a script.
u8 *script_line() { return (u8 *)"#include \""; }

// WHICH OTHERS IT USES. A program has a list (golem.c). Any other script can say it in its first notes, in a line of its own:
//   // scripts: golem/tools.c eye/draw.c
// Eye, Needle and the compiler all read this same line, so none of them has a list of its own that could be forgotten.
// uses_line: the place behind "// scripts:" in the first notes of a script. 0 = there is no such line.
u8 *uses_line(u8 *t)
{
    while (starts(t, (u8 *)"//")) {
        if (starts(t, (u8 *)"// scripts:")) return t + 11;
        while (*t && *t != '\n') t++;
        if (*t) t++;
    }
    return 0;
}
// uses_next: the next name from p on, into "name" (100 letters). The answer: the place behind it. 0 = the line ends.
u8 *uses_next(u8 *p, u8 *name)
{
    u64 n = 0; while (*p == ' ') p++;
    while (*p > ' ') { if (n < 99) { name[n] = *p; n++; } p++; }
    name[n] = 0; if (n) return p;
    return 0;
}
enum { USES_DEEP = 8 };                                    // one uses another, that one uses a third ... at most so many

// next_script: the script that starts at p in a packed text. Leaves its name in script_name and its text in script_text (that one
// must be given back), and gives the place where the next one starts. 0 = there is none, or its name is not one of ours.
u8 script_name[200]; u8 *script_text; u64 script_size;
u8 *next_script(u8 *p, u8 *end)
{
    script_text = 0; script_size = 0; if (p >= end || !starts(p, script_mark())) return 0;
    p = p + 10; u64 n = 0; u64 good = 1;
    // a name has only letters, digits and _ . / so it can't lead anywhere else
    while (p < end && *p != '\n') {
        u64 c = *p;
        if (!((lower(c) >= 'a' && lower(c) <= 'z') || is_number(c) || c == '_' || c == '.' || c == '/')
            || (c == '.' && p[1] == '.')) good = 0;
        if (n < 199) { script_name[n] = (u8)c; n++; } p++;
    }
    script_name[n] = 0; p++; if (!good || n < 3 || p > end || !same(script_name + n - 2, (u8 *)".c")) return 0;
    u8 *stop_ = p;                                         // it ends where the next mark begins, always at the start of a line
    while (stop_ < end && !starts(stop_, script_mark())) { while (stop_ < end && *stop_ != '\n') stop_++; stop_++; }
    if (stop_ > end) stop_ = end;
    script_text = take(stop_ - p + 1); if (!script_text) return 0;
    while (p < stop_) {                                    // line by line: take the // away again before #include
        if (starts(p, (u8 *)"//#include \"")) p = p + 2;
        u64 k = 0; while (p + k < stop_ && p[k] != '\n') k++;
        if (p + k < stop_) k++;
        copy(script_text + script_size, p, k); script_size = script_size + k; p = p + k;
    }
    return stop_;
}

// pack_all, pack_scripts: read golem.c (or needle.c: "list_") and every script it names from the pendrive, and put them together.
// 0 = one is not there (its name is left in script_missing). The size is left in packed_size.
u64 packed_size; u8 script_missing[200];
// pack_one: put one more script behind the packed ones. 1 = it fitted.
u64 pack_one(u8 *to, u8 *name, u8 *t, u64 n)
{
    if (packed_size + n * 2 + 300 > PACK_ROOM) return 0;
    copy(to + packed_size, script_mark(), 10); packed_size = packed_size + 10; copy(to + packed_size, name, length(name));
    packed_size = packed_size + length(name);
    to[packed_size] = '\n'; packed_size++;
    for (u64 i = 0; i < n; i++) {
        if ((i == 0 || t[i - 1] == '\n') && starts(t + i, script_line())) {      // a line that names a script: // in front of it
            to[packed_size] = '/'; to[packed_size + 1] = '/'; packed_size = packed_size + 2;
        }
        to[packed_size] = t[i]; packed_size++;
    }
    if (n && t[n - 1] != '\n') { to[packed_size] = '\n'; packed_size++; }
    return 1;
}
// pack_all: read a list and every script it names, and put them behind each other into one text. If one is missing, its name
// stays in script_missing.
u8 *pack_all(u8 *list_)
{
    packed_size = 0; copy(script_missing, list_, length(list_) + 1); u8 *main_ = read_file(list_); u64 n = file_size;
    if (!main_) return 0;
    // an older Golem left it here packed: then it is all there
    if (starts(main_, script_mark())) { packed_size = n; return main_; }
    u8 *all = take(PACK_ROOM); u64 good = all != 0; if (good) good = pack_one(all, list_, main_, n);
    for (u64 i = 0; i < n && good; i++) {
        if (!(i == 0 || main_[i - 1] == '\n') || !starts(main_ + i, script_line())) continue;
        i = i + 10; u64 k = 0;
        while (main_[i] && main_[i] != '"' && main_[i] != '\n' && k < 199) { script_missing[k] = main_[i]; k++; i++; }
        script_missing[k] = 0; u8 *t = read_file(script_missing); u64 m = file_size;
        if (t) good = pack_one(all, script_missing, t, m); else good = 0;
        give(t);
    }
    give(main_); if (good) return all;
    give(all); return 0;
}
// (the ears hear it as one thing, not every script)
u8 *pack_scripts(u8 *list_)
{
    ear_hush++; u8 *all = pack_all(list_); ear_hush--; ear_file((u8 *)"read all of", list_, packed_size); return all;
}

// find_line: line number "line" of a packed text: in which script is that, and which line there? The name goes into script_name.
u64 find_line(u8 *p, u64 n, u64 line)
{
    u64 i = 0; u64 here = 0; script_name[0] = 0;
    while (line > 0 && i < n) {
        if (starts(p + i, script_mark())) {
            u64 k = 0; while (p[i + 10 + k] != '\n' && k < 199) { script_name[k] = p[i + 10 + k]; k++; } script_name[k] = 0;
            here = 0;
        }
        else here++;
        while (i < n && p[i] != '\n') i++;
        i++; line--;
    }
    return here;
}
