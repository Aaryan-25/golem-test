// needle/extensions/build.c: building an extension
// (It goes on in needle/extensions/run.c, needle/extensions/switch.c, needle/extensions/given.c.)
//
// Extensions: building them, switching them on and off, and keeping them out of each other's way
//
// Each one is a script in the folder "extensions", for example extensions\count.c. Switching it on means: Golem's compiler builds
// it into a small program, extensions\count.efi. Switching it off takes that program away; the script stays.
//   - a command: type its name on the command screen (count golem.c), or choose it in the menu
//   - one that stays (needle/extensions/live.c): it works by itself while a text is open
// Change the script, and it's built again the next time it's needed. Updates never touch your extensions. The ones that Needle
// brings along (needle\own\) are copied into the folder, and only replaced by newer ones as long as you didn't change them.
//
// If one freezes, a note (extensions\running) says which one it was, and Needle switches it off at the next start.

void edit(u8 *name, u64 line);                             // further down: needle/editor/edit.c

// ---- Building
// fail_put: remember what went wrong with this one, for the Extensions page. (what 0 = it's fine again.)
void fail_put(u8 *name, u8 *what, u8 *more)
{
    if (!what) {
        u8 *t = read_file(failed_file()); u64 there = value_of(t, name) != 0; give(t);
        if (there) put_value(failed_file(), name, 0); return;
    }
    u8 b[700]; b[0] = 0; add_date(b); b[10] = 0; add(b, (u8 *)" "); add(b, what); u64 n = length(b); put_short(b + n, more, 300);
    while (b[n]) { if (b[n] < 32) b[n] = ' '; n++; }
    put_value(failed_file(), name, b);
}

// "the ends": what comes before and after the script, to make a whole program of it. "began": one that stays is called again and
// again.
// ext_top: what stands before the script.   ext_end: what stands behind it.
u8 *ext_top() { return (u8 *)"typedef unsigned long long u64;\ntypedef unsigned char u8;\nenum { VERSION = 1 };\n"; }
// ext_end: the last lines that every extension gets when it's built: how Golem enters it. Which ones depends on whether it has
// "touch", a command, or both.
u8 *ext_end(u64 has_touch, u64 has_command)
{
    if (!has_touch) return (u8 *)"u64 efi_main(u64 handle, u64 table)\n{\n    if (!extension_begin(handle, table)) return 1;\n    note_read(); extension(extension_words()); note_write(); return extension_end();\n}\n";
    if (!has_command) return (u8 *)"u64 began;\nu64 efi_main(u64 handle, u64 table)\n{\n    if (!began) { if (!extension_begin(handle, table)) return 1; began = 1; }\n    u64 when = get64((u64)note + NOTE_WHEN); if (when == WHEN_BEGIN) return 0;\n    if (when == WHEN_END) { if (get64((u64)note + NOTE_WHAT)) { note_read(); touch(when, 1); } return extension_end(); }\n    if (!when) return extension_end();\n    note_read(); touch(when, get64((u64)note + NOTE_WHAT)); note_write(); return 0;\n}\n";
    return (u8 *)"u64 began;\nu64 efi_main(u64 handle, u64 table)\n{\n    if (!began) { if (!extension_begin(handle, table)) return 1; began = 1; }\n    u64 when = get64((u64)note + NOTE_WHEN); if (when == WHEN_BEGIN) return 0;\n    if (when == WHEN_END) { if (get64((u64)note + NOTE_WHAT)) { note_read(); touch(when, 1); } return extension_end(); }\n    note_read(); if (when) touch(when, get64((u64)note + NOTE_WHAT)); else extension(extension_words());\n    note_write(); if (!when) return extension_end();\n    return 0;\n}\n";
}
// THE SCRIPTS OF AN EXTENSION: first needle/extend.c, then the ones it names itself in its line "// scripts:", then its own. Each
// of them brings along what stands in its own line (golem/code/scripts.c), once, and before itself, because a script can only use
// what stands above it. Eye reads the same lines (eye/code/scripts.c).
// ext_has: is this script in the text for the compiler already?
u64 ext_has(u8 *all, u8 *name)
{
    u64 n = length(name); u64 line = 1;
    for (u64 i = 0; i < packed_size; i++) {
        if (line && starts(all + i, script_mark()) && starts(all + i + 10, name) && all[i + 10 + n] == '\n') return 1;
        line = all[i] == '\n';
    }
    return 0;
}
// ext_script: add one script to the text for the compiler, and before it those it uses. 0 = one of them can't be read. (deep: how
// many are waiting for it. If two name each other there would be no end.)
u64 ext_script(u8 *all, u8 *name, u64 deep)
{
    if (ext_has(all, name)) return 1;
    u8 *t = read_file(name); u64 n = file_size; u64 good = t && deep < USES_DEEP; u8 w[100];
    if (good) for (u8 *p = uses_line(t); p && good;) { p = uses_next(p, w); if (p) good = ext_script(all, w, deep + 1); }
    if (good) good = pack_one(all, name, t, n);
    give(t); return good;
}
// ext_pack_all: put an extension together with the scripts it uses, into one text for the compiler. needle/extend.c and what
// belongs to it is the same for all extensions, so it's read once and kept. 0 = something can't be read. The size is in
// packed_size.
u8 *ext_pack_all(u8 *name)
{
    u8 *all = take(PACK_ROOM); if (!all) return 0;
    packed_size = 0; u64 good = 1;
    if (ext_common) { copy(all, ext_common, ext_common_size); packed_size = ext_common_size; }
    else {
        good = pack_one(all, (u8 *)"extensions/top.c", ext_top(), length(ext_top()))
            && ext_script(all, (u8 *)"needle/extend.c", 0);
        if (good) {
            ext_common = take(packed_size); if (ext_common) { copy(ext_common, all, packed_size); ext_common_size = packed_size; }
        }
    }
    u8 *t = read_file(ext_path(name, (u8 *)".c")); u64 n = file_size;
    if (good && t) {
        u8 *end_ = ext_end(has_line(t, (u8 *)"void touch("), has_line(t, (u8 *)"void extension(")); u8 w[100];
        for (u8 *p = uses_line(t); p && good;) { p = uses_next(p, w); if (p) good = ext_script(all, w, 1); }
        good = good && pack_one(all, ext_path(name, (u8 *)".c"), t, n)
            && pack_one(all, (u8 *)"extensions/end.c", end_, length(end_));
    }
    else good = 0;
    give(t); if (good) return all;
    give(all); return 0;
}

// ext_pack: all scripts of an extension in one text. (The ears needn't hear every script.)
u8 *ext_pack(u8 *name) { ear_hush++; u8 *all = ext_pack_all(name); ear_hush--; return all; }

// ext_build: compile it. 1 = it's built. If there's a mistake in it, that is shown, and kept for the Extensions page.
u64 ext_build(u8 *name)
{
    u8 *all = ext_pack(name);
    if (!all) {
        show((u8 *)"extension: a script can't be read, for "); show_line(name);
        fail_put(name, (u8 *)"not built: a script can't be read", (u8 *)""); return 0;
    }
    u8 *kept = record; u64 kept_n = record_length; u8 *said = take(RECORD_SIZE + 8);
    if (said && !kept) { record = said; record_length = 0; }
    u8 *f = make_program(all, packed_size); if (said && !kept) { record = 0; record_length = kept_n; }
    if (!f) {
        u8 *w = said; while (w && *w == '\n') w++; if (!w) w = (u8 *)""; u64 n = 0; while (w[n] && w[n] != '\n') n++; w[n] = 0;
        fail_put(name, (u8 *)"not built: ", w);
    }
    give(said); u64 good = 0;
    if (f) {
        good = write_file(ext_path(name, (u8 *)".efi"), f, made_size);
        if (good) fail_put(name, 0, 0); else show_line((u8 *)"COULDN'T write to the pendrive");
    }
    give(f); give(all); return good;
}

// ext_old: was the script (or something it's built with) changed after it was built? The program carries the scripts it was made
// from, so compare them.
u64 ext_old(u8 *name, u8 *f, u64 n)
{
    if (!whole(f, n)) return 1;
    if (!exists(ext_path(name, (u8 *)".c"))) return 0;     // the script is gone: use what there is
    u8 *all = ext_pack(name); if (!all) return 0;
    u64 old = packed_size != code_size || !same_bytes(all, f + code_at, code_size); give(all); return old;
}
// ext_get: the program of one that is on, ready to start (its size in ext_size); built again first if it's old. 0 = it can't be
// had.
u64 ext_size;
u8 *ext_get(u8 *name)
{
    u8 *f = read_file(ext_path(name, (u8 *)".efi")); u64 n = file_size; if (!f) return 0;
    if (ext_old(name, f, n)) {
        give(f); show(name); show((u8 *)" was changed, so it's built again: "); if (!ext_build(name)) return 0;
        f = read_file(ext_path(name, (u8 *)".efi")); n = file_size;
    }
    if (!whole(f, n)) { give(f); return 0; }
    ext_size = code_at; return f;
}

// note_settings: all settings of extension i, as lines NAME = VALUE, for its note.
u8 *note_settings(u64 i)
{
    u8 *t = take(8000); u8 now[60]; if (!t) return 0;
    for (u8 *p = field(ext_heads[i], (u8 *)"setting"); p; p = field(p, (u8 *)"setting")) if (set_read(p) && length(t) < 7800) {
        set_now(now, i, 0); add(t, set_name); add(t, (u8 *)" = "); add(t, now); add(t, (u8 *)"\n");
    }
    return t;
}
