// eye/known/owners.c: every file on the pendrive, and whose it is
//
// WHOSE IS IT? In this order: it's one of the pieces that others made (eye/known/borrowed.c). The folder says it (golem\, needle\
// ...). Or the code names it. Or it was heard who wrote it. If none of those knows, it belongs to nobody, and it gets a list of
// its own, so nothing hides.

// A file: 0 its name with its folders (120 letters)   120 its size   128 whose   136 how often it was touched   144 the last time
// (which one of the heard, plus 1)   152 the next one with the same hash
enum { F_SIZE = 120, F_OWNER = 128, F_TIMES = 136, F_LAST = 144, F_NEXT = 152 };
// file_at: where the notes about file i lie.
u64 file_at(u64 i) { return (u64)files_ + i * FILE_SIZE; }
enum { OWNER_MOST = 24 };
u8 owner_names[576]; u64 owner_count; u64 owner_size[24]; u64 owner_files[24];
// owner_name: the name of owner number i.
u8 *owner_name(u64 i) { return owner_names + i * 24; }
// owner_find: its number. A new name is added.
u64 owner_find(u8 *name)
{
    for (u64 i = 0; i < owner_count; i++) if (same(owner_name(i), name)) return i;
    if (owner_count >= OWNER_MOST) return OWNER_MOST - 1;
    ear_text(owner_name(owner_count), name, 23); owner_size[owner_count] = 0; owner_files[owner_count] = 0; owner_count++;
    return owner_count - 1;
}

// file_hash: a number made of a file's name, to find it fast.
u64 file_hash(u8 *t)
{
    u64 h = 7; for (u64 i = 0; t[i]; i++) { u64 c = lower(t[i]); if (c == '/') c = '\\'; h = (h ^ c) * 0x100000001b3; }
    return (h ^ (h >> 20)) % HASHES;
}
// same_file: the same file? Capitals and the kind of slash don't matter.
u64 same_file(u8 *a, u8 *b)
{
    while (*a && (lower(*a) == lower(*b) || (*a == '/' && *b == '\\') || (*a == '\\' && *b == '/'))) { a++; b++; }
    return !*a && !*b;
}
// find_file: its number, or NONE.
u64 find_file(u8 *t)
{
    u64 i = file_hashes[file_hash(t)];
    while (i) { if (same_file((u8 *)file_at(i - 1), t)) return i - 1; i = get64(file_at(i - 1) + F_NEXT); } return NONE;
}

// walk: go through a folder, and all folders in it.
u64 walk_full;                                             // 1 = there are more files than fit
void walk(u8 *path, u64 deep)
{
    u8 *name = path; if (!*path) name = (u8 *)"\\";
    u64 folder = open(name, 1, 0, 0); if (!folder) return;
    while (next_in(folder)) {
        u8 t[400]; t[0] = 0; if (*path) { add(t, path); add(t, (u8 *)"\\"); }
        if (length(t) + length(found) > 118) { walk_full = 1; continue; }
        add(t, found); if (get64((u64)info + 72) & 16) { if (deep < 6) walk(t, deep + 1); continue; }
        if (!grow(IN_FILES, file_count + 1)) { walk_full = 1; break; }
        u64 f = file_at(file_count); fill((u8 *)f, 0, FILE_SIZE); add((u8 *)f, t); put64(f + F_SIZE, get64((u64)info + 8));
        u64 h = file_hash(t); put64(f + F_NEXT, file_hashes[h]); file_count++; file_hashes[h] = file_count;
    }
    close(folder);
}

// file_of: the file a heard thing is about (behind the > if it was renamed). NONE = it isn't about a file that is there now.
u64 file_of(u64 h)
{
    if (is_outside(h) || is_calling(h)) return NONE;
    u8 *t = (u8 *)(h + E_WHAT); for (u64 i = 0; t[i]; i++) if (t[i] == ' ' && t[i + 1] == '>') return find_file(t + i + 3);
    return find_file(t);
}
// whose: the rules from the top of this script. "wrote" = who was heard writing it (0 = nobody).
u8 *whose(u8 *t, u8 *wrote)
{
    if (is_borrowed(t)) return (u8 *)"borrowed";
    u8 f[130]; u64 n = 0; while (t[n] && t[n] != '\\') { f[n] = lower(t[n]); n++; } f[n] = 0;
    if (same(f, (u8 *)"efi") || same(f, (u8 *)"drivers")) return (u8 *)"golem";
    if (same(f, (u8 *)"tasks") || same(f, (u8 *)"reports") || same(f, (u8 *)"update")
        || same(f, (u8 *)"token.txt")) return (u8 *)"carapace";
    if (same(f, (u8 *)"extensions")) return (u8 *)"your extensions";
    if (same(f, (u8 *)"mine")) return (u8 *)"your kept scripts";
    if (same(f, (u8 *)"system volume information") || same(f, (u8 *)"$recycle.bin")) return (u8 *)"windows";
    if (same(f, (u8 *)"carapace")) return (u8 *)"carapace";
    if (n > 2 && !t[n] && same(f + n - 2, (u8 *)".c")) f[n - 2] = 0;       // golem.c, needle.c ...
    for (u64 i = 0; i < PROGRAMS; i++) if (same(f, program(i))) return program(i);
    if (same(f, (u8 *)"danger")) return program(MANTLE);   // (danger.c: Mantle on a pendrive of its own)
    for (u64 i = 0; i < def_count; i++) {
        u64 *d = def_at(i); if (d[D_KIND] != K_FILE) continue; u8 b[100]; def_name(b, i);
        if (same_file(b, t)) return (u8 *)"named in the code";
    }
    // Who writes a file that isn't named anywhere? Needle, and the commands you type (save, copy ...): then it's your text. Only
    // what a task, an update or another program wrote belongs to those.
    if (wrote) {
        for (u64 i = 0; i < PROGRAMS; i++) if (i != NEEDLE && same(wrote, program(i))) return wrote;
        if (same(wrote, (u8 *)"auto") || same(wrote, (u8 *)"a task") || same(wrote, (u8 *)"update")) return wrote;
        return (u8 *)"you";
    }
    return (u8 *)"NOBODY";
}
// read_files: walk over the whole pendrive, look who touched what, and say whose each file is.
u64 *file_writer;
void read_files()
{
    file_count = 0; walk_full = 0; for (u64 i = 0; i < HASHES; i++) file_hashes[i] = 0;
    ear_hush++; walk((u8 *)"", 0); ear_hush--; ear((u8 *)"looked over", (u8 *)"the pendrive", 0);
}
// judge_files: whose is each file? By who wrote it last, and else by where it lies.
void judge_files()
{
    owner_count = 0; file_writer = (u64 *)take(file_count * 8); if (!file_writer) return;
    for (u64 i = 0; i < PROGRAMS; i++) owner_find(program(i));
    owner_find((u8 *)"carapace");
    for (u64 i = 0; i < file_count; i++) { put64(file_at(i) + F_TIMES, 0); put64(file_at(i) + F_LAST, 0); }
    for (u64 i = 0; i < heard_count; i++) {
        u64 h = heard_at(i); u64 f = file_of(h); if (f == NONE) continue;
        put64(file_at(f) + F_TIMES, get64(file_at(f) + F_TIMES) + get64(h + E_TIMES)); put64(file_at(f) + F_LAST, i + 1);
        if (same((u8 *)(h + E_DID), (u8 *)"wrote")) file_writer[f] = h + E_WHO;
    }
    for (u64 i = 0; i < file_count; i++) {
        u64 f = file_at(i); u64 o = owner_find(whose((u8 *)f, (u8 *)file_writer[i])); put64(f + F_OWNER, o);
        owner_size[o] = owner_size[o] + get64(f + F_SIZE); owner_files[o] = owner_files[o] + 1;
    }
    give((u8 *)file_writer);
}
