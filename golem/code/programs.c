// golem/code/programs.c: golem.efi, needle.efi, lantern.efi, eye.efi, spider.efi and mantle.efi, the programs
//
// Golem is the system: it makes the PC work, and stays. Needle and Lantern are programs that Golem opens: Needle is where you
// type, Lantern is the menu made of sand, Eye shows what is attached to what, Spider is a spider that hunts the pointer, Mantle
// makes rooms. Each has a folder of the same name with, next to its scripts:
//   newest.efi   the one in use        before.efi   the one before it, the fallback
//   trying       a note: "the newest one is being started". It takes the note away itself as soon as it works
//   failed       the note, renamed, if it never did: then the one before is used until the next update
//   built        a note: "this one was built here, with build", so no update may replace it by itself

u64 started_as;                                            // 0 the first one, 1 the newest, 2 the one before
// who_started: the same, in words.
u8 *who_started()
{
    if (started_as == 1) return (u8 *)"the newest";
    if (started_as == 2) return (u8 *)"the one before the newest";
    return (u8 *)"the first one, which never changes";
}

// ---- One file with everything in it (golem.efi, needle.efi, lantern.efi)
//   [the program the PC runs][the scripts, the raw code it was made from][32 bytes at the end]
//   the 32 bytes: "GOLEMEND", the program's size, the scripts' size, a fingerprint of everything before it
// If even one byte is missing or wrong (a bad download, a pendrive pulled out too early), the fingerprint doesn't fit.
// fingerprint: one number made from all the bytes. For each byte: mix it in, then multiply by a big number, so every byte moves
// every digit of the answer. Change one byte anywhere, and the answer is another one. (It finds damage. It is no protection
// against someone who does it on purpose: that is what the sealed connection to GitHub is for.)
u64 fingerprint(u8 *p, u64 n)
{
    u64 h = 0xcbf29ce484222325; for (u64 i = 0; i < n; i++) h = (h ^ p[i]) * 0x100000001b3; return h;
}
u64 code_at, code_size;                                    // where the scripts are inside it
// whole: is this really a whole golem.efi? It must start with "MZ", like every program for this kind of PC, end with our 32
// bytes, have the sizes they say, and the right fingerprint. It leaves in code_at and code_size where the raw code is.
u64 whole(u8 *p, u64 n)
{
    if (!p || n < 100 || p[0] != 'M' || p[1] != 'Z') return 0;
    u8 *end = p + n - 32; if (!same_bytes(end, (u8 *)"GOLEMEND", 8)) return 0;
    code_at = get64((u64)end + 8); code_size = get64((u64)end + 16);
    if (code_at + code_size + 32 != n) return 0;
    return get64((u64)end + 24) == fingerprint(p, n - 8);
}

// version_of: which version is a golem.efi? Its raw code says so.
void version_of(u8 *to, u8 *p, u64 n)
{
    to[0] = 0; if (!whole(p, n)) { add(to, (u8 *)"?"); return; }
    u8 *c = p + code_at;  // walk through its raw code until VERSION = is there, then read the digits behind it
    for (u64 i = 0; i + 30 < code_size; i++) if (c[i] == 'V' && starts(c + i, (u8 *)"VERSION = ")) {
        u64 v = 0; i = i + 10; while (is_number(c[i])) { v = v * 10 + c[i] - '0'; i++; } add_number(to, v, 0); return;
    }
}

// program: their names, by number.
enum { PROGRAMS = 6, GOLEM = 0, NEEDLE = 1, LANTERN = 2, EYE = 3, SPIDER = 4, MANTLE = 5 };
u8 *program(u64 i)
{
    if (i == GOLEM) return (u8 *)"golem"; if (i == NEEDLE) return (u8 *)"needle"; if (i == LANTERN) return (u8 *)"lantern";
    if (i == EYE) return (u8 *)"eye"; if (i == SPIDER) return (u8 *)"spider"; return (u8 *)"mantle";
}

// ---- Where things are. "who" is the program's name: golem, needle, lantern
//
// in_folder: the name of something in its folder, like
// golem\newest.efi. (Three can be in use at once, then the first is used again.)
u8 folder_names[300]; u64 folder_turn;
u8 *in_folder(u8 *who, u8 *what)
{
    folder_turn = (folder_turn + 1) % 3; u8 *t = folder_names + folder_turn * 100; t[0] = 0; add(t, who); add(t, (u8 *)"\\");
    add(t, what); return t;
}
// list_of: the script that lists all others of this program: golem.c, needle.c, lantern.c. (In a folder with no name behind it,
// the \ at the end becomes .c)
u8 *list_of(u8 *who) { u8 *t = in_folder(who, (u8 *)""); t[length(t) - 1] = 0; add(t, (u8 *)".c"); return t; }

// installed: the newest one that is there, as it lies on the pendrive (its size in file_size). 0 = there is none.
u8 *installed(u8 *who)
{
    u8 *p = read_file(in_folder(who, (u8 *)"newest.efi"));
    if (!p && same(who, (u8 *)"golem")) p = read_file((u8 *)"EFI\\BOOT\\BOOTX64.EFI");
    return p;
}
// running_file: the golem.efi this Golem was started from.
u8 *running_file()
{
    if (started_as == 1) return (u8 *)"golem\\newest.efi";
    if (started_as == 2) return (u8 *)"golem\\before.efi";
    return (u8 *)"EFI\\BOOT\\BOOTX64.EFI";
}

// not_its_own: Needle is made with a few of Golem's scripts too (the tools, the screen, the files), and with two of Eye's. Those
// belong to Golem: an update of Needle doesn't write them, and changing them doesn't count as changing Needle.
u64 not_its_own(u8 *who, u8 *script)
{
    for (u64 i = 0; i < PROGRAMS; i++) if (starts(script, program(i)) && !same(who, program(i))) return 1; return 0;
}

// changed: did you change its scripts? Take the scripts out of the installed one, and compare each with the one on the pendrive.
// "all": also look at those that belong to Golem.
u64 changed(u8 *who, u64 all)
{
    u8 *now = installed(who); u64 m = file_size; if (!whole(now, m)) { give(now); return 0; }
    ear_hush++;                                            // (the ears hear one thing, not every script)
    u8 *p = now + code_at; u8 *end = p + code_size; u64 yes_ = 0;
    while (p && p < end && !yes_) {
        p = next_script(p, end); u8 *t = script_text; if (!p) break;
        if (all || !not_its_own(who, script_name)) {
            u8 *yours = read_file(script_name);
            if (!yours || file_size != script_size || !same_bytes(yours, t, script_size)) yes_ = 1; give(yours);
        }
        give(t);
    }
    ear_hush--; ear_file((u8 *)"looked over", list_of(who), code_size); give(now); return yes_;
}
// yours_: is this program your own work, because you built it here or changed its scripts?
u64 yours_(u8 *who) { return exists(in_folder(who, (u8 *)"built")) || changed(who, 0); }

// ---- Putting a new one in
//
// keep_yours:
// you changed this script, and a new one comes. Yours goes into the folder "mine", with the date in its name, so no two of them
// ever overwrite each other. 1 = it is kept.
u64 keep_yours(u8 *name, u8 *yours, u64 n)
{
    u8 to[300]; to[0] = 0; make_folder((u8 *)"mine"); add(to, (u8 *)"mine\\"); add_date(to); add(to, (u8 *)"_");
    u64 k = length(to); add(to, name);
    while (to[k]) { if (to[k] == '/' || to[k] == '\\') to[k] = '_'; k++; }
    if (!write_file(to, yours, n)) {
        show((u8 *)"COULDN'T keep your "); show(name); show_line((u8 *)", so it stays; the new one isn't put there"); return 0;
    }
    show((u8 *)"you changed "); show(name); show((u8 *)": yours is kept as "); show_line(to); return 1;
}

// put_code: put new scripts on the pendrive. "code" is all of them, packed. "was" is the packed text that came with the one you
// have now: a script that is different from that was changed by you, so it is kept first (was = 0: don't look).
// The list (golem.c, needle.c) is written last: as long as it is the old one, nothing is mixed up.
u64 put_code(u8 *who, u8 *code, u64 n, u8 *was, u64 was_size)
{
    u64 good = 1; u8 name[200]; u8 list_[100]; list_[0] = 0; add(list_, list_of(who));
    // Round 0 writes all scripts except the list, round 1 only the list.
    for (u64 round = 0; round < 2; round++) {
        u8 *p = code; u8 *end = code + n;
        while (p && p < end && good) {
            p = next_script(p, end); u8 *fresh = script_text; u64 size = script_size; if (!p) { good = 0; break; }
            copy(name, script_name, 200);
            if (same(name, list_) == round && !not_its_own(who, name)) {
                for (u64 i = 1; name[i]; i++) if (name[i] == '/') { name[i] = 0; make_folder(name); name[i] = '/'; }
                // Only write if it's different. And if it is: was that you, or is it only old? If your text is one that came with
                // the Golem you have, it's only old.
                u8 *yours = read_file(name); u64 m = file_size;
                u64 write = !yours || m != size || !same_bytes(yours, fresh, size);
                if (write && yours && was && !starts(yours, script_mark())) {
                    u8 *q = was; u64 mine = 1;             // look for it in the old ones
                    while (q && q < was + was_size && mine) {
                        q = next_script(q, was + was_size);
                        if (q && same(script_name, name) && script_size == m && same_bytes(script_text, yours, m)) mine = 0;
                        give(script_text);
                    }
                    if (mine) write = keep_yours(name, yours, m);
                }
                if (write && !write_file(name, fresh, size)) { show((u8 *)"COULDN'T write "); show_line(name); good = 0; }
                give(yours);
            }
            give(fresh);
        }
    }
    return good;
}

// put_in: make this the newest one. The one you have now becomes the one before. (Not if it's the one that failed: then the good
// one before it stays.) 1 = it's in.
u64 put_in(u8 *who, u8 *fresh, u64 n)
{
    u64 went = 1; make_folder(who); u8 *now = read_file(in_folder(who, (u8 *)"newest.efi")); u64 m = file_size;
    if (whole(now, m) && !exists(in_folder(who, (u8 *)"failed"))) went = write_file(in_folder(who, (u8 *)"before.efi"), now, m);
    give(now); if (went) went = write_file(in_folder(who, (u8 *)"newest.efi"), fresh, n);
    if (went) {
        delete(in_folder(who, (u8 *)"failed")); delete(in_folder(who, (u8 *)"trying")); delete(in_folder(who, (u8 *)"broken"));
    }
    else show_line((u8 *)"COULDN'T write it (is the pendrive full, or locked?); you keep the one you have");
    return went;
}

// settle_code: at the start. Is Golem's raw code on the pendrive as a tree of scripts? If golem.c is missing, take it all out of
// this Golem itself. If an older Golem left it there in one piece, take it apart.
void settle_code()
{
    u8 *t = read_file((u8 *)"golem.c"); u64 n = file_size;
    if (!t) { t = read_file(running_file()); if (whole(t, file_size)) put_code((u8 *)"golem", t + code_at, code_size, 0, 0); }
    else if (starts(t, script_mark())) put_code((u8 *)"golem", t, n, 0, 0);
    give(t);
}

// my_entry: where this program begins in memory: the place of efi_main. The firmware's timer, or another of our programs, can
// call it there. (As in needle/extensions/live.c: our C has no word for "the place of a function", but the program's own first
// lines say where it begins.)
u64 my_entry() { u64 base = get64(me + 64); return base + get32(base + get32(base + 60) + 40); }

// start_program: start a program that is in memory (p, n bytes long). "note" goes along: a few bytes it can read, and write in.
// 1 = it ran, and is finished now. 0 = the PC refused it.
u64 start_program(u8 *p, u64 n, u8 *note, u64 note_size)
{
    u64 other = 0; u64 about = 0;
    if (ask(boot, 200, 0, self, get64(me + 32), (u64)p, n, (u64)&other)) return 0;
    // Tell it which pendrive it came from, and give it the note.
    if (ask(boot, 152, other, (u64)name_loaded_image, (u64)&about, 0, 0, 0)) return 0;
    put64(about + 24, get64(me + 24)); put64(about + 56, (u64)note); put32(about + 48, note_size);
    return ask(boot, 208, other, 0, 0, 0, 0, 0) == 0;
}
