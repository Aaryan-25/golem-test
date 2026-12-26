// eye/code/scripts.c: getting the scripts from the pendrive
// (It belongs to eye/code/words.c, which says what all of it is about.)

// ---- Getting the scripts from the pendrive
//
// Being there is enough: every script on the pendrive is read, whether something names it or not. Which program or extension it
// belongs to is said by the lists (golem.c ...) and by the lines "// scripts:" (golem/code/scripts.c). One that nothing leads to
// belongs to nothing, and is shown like that. So nothing can be left out because somebody forgot to write it down here.

// The lists: the six programs, and danger mode, which is made with the same scripts but isn't a program that Golem opens.
enum { LISTS = 7, DANGER = 6 };
// list_name: what list i is called.
u8 *list_name(u64 i) { if (i == DANGER) return (u8 *)"danger"; return program(i); }

// add_script: read this one, unless we have it. "bit": the program that uses it.
u64 add_script(u8 *name, u64 bit)
{
    for (u64 i = 0; i < script_count; i++) if (same((u8 *)script_at(i), name)) {
        put64(script_at(i) + S_IN, get64(script_at(i) + S_IN) | bit); return i;
    }
    if (length(name) > 99 || !grow(IN_SCRIPTS, script_count + 1)) { code_missing++; return NONE; }
    u8 *t = read_file(name); u64 n = file_size;
    if (!t || !grow(IN_CODE, code_used + n + 200)) { give(t); code_missing++; return NONE; }
    u64 s = script_at(script_count); fill((u8 *)s, 0, script_long); ear_text((u8 *)s, name, 99);
    copy(code + code_used, name, length(name) + 1); u64 at_ = code_used; code_used = code_used + length(name) + 1;
    put64(s + S_AT, code_used); put64(s + S_SIZE, n); put64(s + S_IN, bit);
    copy(code + code_used, t, n); code_used = code_used + n; fill(code + code_used, 0, 8); code_used = code_used + 8; give(t);
    u64 d = new_def(K_SCRIPT, at_, length(name), script_count, 1); put64(s + S_DEF, d);
    if (d != NONE) { u64 *x = def_at(d); x[D_FROM] = get64(s + S_AT); x[D_TO] = x[D_FROM] + n; }
    script_count++; return script_count - 1;
}
u64 ext_number;                                            // how many extensions there are so far
// add_for: this script belongs to the extension that is being added, and so do those that it uses.
void add_for(u8 *name, u64 deep)
{
    u64 i = add_script(name, 0); if (i == NONE) return;
    u64 s = script_at(i) + S_EXT + ext_number / 64 * 8; u64 bit = (u64)1 << ext_number % 64; if (get64(s) & bit) return;
    put64(s, get64(s) | bit); if (deep >= USES_DEEP) { code_missing++; return; }
    // (the code can move while others are read, so remember how far we are, and not the place)
    u8 w[100]; u64 from = get64(script_at(i) + S_AT); u8 *p = uses_line(code + from);
    while (p) {
        p = uses_next(p, w); if (!p) break;
        u64 far = (u64)p - (u64)code; add_for(w, deep + 1); p = code + far;
    }
}
// add_extension: an extension. It's a program of its own, made of needle/extend.c, its own script, and what both of them name.
void add_extension(u8 *name, u64 is_copy)
{
    if (ext_number >= ext_words() * 64) { code_missing++; return; }
    u64 s = add_script(name, 0); if (s == NONE) return;
    put64(script_at(s) + S_COPY, is_copy); add_for((u8 *)"needle/extend.c", 0); add_for(name, 0); ext_number++;
}
// add_program: a list (golem.c), and every script it names. must: 0 = one that isn't there is left out: the laptop gets danger
// mode's own scripts only from the first image.
void add_program(u8 *list_, u64 bit, u64 must)
{
    if (!must && !exists(list_)) return;
    u64 s = add_script(list_, bit); if (s == NONE) return;
    u64 p = get64(script_at(s) + S_AT); u64 end = p + get64(script_at(s) + S_SIZE);
    while (p < end) {
        if (starts(code + p, script_line())) {
            u8 name[100]; u64 n = 0; p = p + 10;
            while (p < end && code[p] != '"' && code[p] != '\n' && n < 99) { name[n] = code[p]; n++; p++; }
            name[n] = 0; if (starts(name, (u8 *)"needle/own/")) add_extension(name, 1);
            else if (must || exists(name)) add_script(name, bit);
        }
        while (p < end && code[p] != '\n') p++;
        p++;
    }
}

u64 there[4]; u64 there_count; enum { THERE_LONG = 104 };  // every script on the pendrive: 100 letters each
// there_at: the name of number i of them.
u8 *there_at(u64 i) { return (u8 *)(there[LIST_AT] + i * THERE_LONG); }
// not_here: folders where no living script lies: what is kept, thrown away, fetched, or belongs to a room.
u64 not_here(u8 *path)
{
    u8 *t = (u8 *)"|mine|versions|old|bin|update|reports|tasks|guides|efi|system volume information|$recycle.bin|mantle/disks|mantle/saves|mantle/rooms|mantle/net|mantle/shared|mantle/reports|";
    u8 b[110]; u64 n = length(path); if (n > 100) return 0;
    for (u64 i = 0; i <= n; i++) b[i] = lower(path[i]);
    for (u64 i = 0; t[i]; i++) if (t[i] == '|' && starts(t + i + 1, b) && t[i + 1 + n] == '|') return 1;
    return 0;
}
// scripts_there: write down every script in this folder, and in the folders inside it.
void scripts_there(u8 *path, u64 deep)
{
    u8 *in = path; if (!*path) in = (u8 *)"\\";
    u64 folder = open(in, 1, 0, 0); if (!folder) return;
    while (next_in(folder)) {
        u64 n = length(found); u64 inside = get64((u64)info + 72) & 16;
        if (!inside && (n < 3 || !same(found + n - 2, (u8 *)".c"))) continue;
        if (length(path) + n > 98) { if (!inside) code_missing++; continue; }
        u8 t[110]; t[0] = 0; if (*path) { add(t, path); add(t, (u8 *)"/"); }
        add(t, found);
        if (inside) { if (!not_here(t)) { if (deep < 6) scripts_there(t, deep + 1); else code_missing++; } continue; }
        if (!list_fit(there, there_count + 1)) { code_missing++; continue; }
        copy(there_at(there_count), t, length(t) + 1); there_count++;
    }
    close(folder);
}
// is_extension: does it lie where extensions lie? 1 = one of yours, 2 = a copy: Needle's own, or one that it gave you.
u64 is_extension(u8 *name)
{
    if (starts(name, (u8 *)"extensions/given/") || starts(name, (u8 *)"needle/own/")) return 2;
    if (!starts(name, (u8 *)"extensions/")) return 0;
    for (u64 i = 11; name[i]; i++) if (name[i] == '/') return 0;                           // (deeper in: that isn't one)
    return 1;
}
// belongs: does a program or an extension have this script?
u64 belongs(u64 s) { return get64(script_at(s) + S_IN) || in_extension(s); }
