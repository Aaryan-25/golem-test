// carapace/updates/guides.c: the guides come along with an update, and what isn't in them stays out
//
// His words, 25 Dec 2026: "make sure that its impossible for code or file gets on the system without being on the guides".
// builder/guides.py refuses that before publishing. But somebody could give update something without asking it. So Golem looks
// too, before it puts anything in:
//   - the guides have to say that they're true for exactly this version of each new program,
//   - and every script of it has to stand in them (golem/code/guides.c says how the file looks).
// If one is missing, nothing of that update is put in.

// guides_fresh: where the new ones wait until they're put in.
u8 *guides_fresh() { return (u8 *)"update\\guides.txt"; }
// guides_here: the fingerprint of the guides on the pendrive, out of their last line. 0 = there are none.
// If you gave something another name in Eye, they changed along (eye/rename/guides.c), and guides\from holds the fingerprint of
// the ones that came. That one counts then, or the old ones would be fetched again at every look.
u64 guides_here()
{
    u8 *was = read_file((u8 *)"guides\\from");
    if (was) {
        u64 h = 0; for (u64 i = 0; i < 16 && was[i]; i++) h = h << 4 | hex_value(lower(was[i]));
        give(was); if (h && exists(guides_file())) return h;
    }
    u64 f = open(guides_file(), 1, 0, 0); if (!f) return 0;
    u8 end[32]; fill(end, 0, 32); u8 n[8]; put64((u64)n, GUIDES_TAIL); u64 size = 0; if (get_info(f)) size = get64((u64)info + 8);
    // (56: go to that place; 32: read)
    if (size > GUIDES_TAIL && !ask(f, 56, f, size - GUIDES_TAIL, 0, 0, 0, 0)) ask(f, 32, f, (u64)n, (u64)end, 0, 0, 0);
    close(f); return guides_print(end);
}
// guides_fetch: get the new ones from GitHub into the folder update. 1 = they're there, and whole.
u64 guides_fetch()
{
    if (!github((u8 *)"GET", golem_repo(), (u8 *)"guides.txt?ref=ready", (u8 *)".raw", 0, 0)) return 0;
    if (!guides_whole(answer, answer_size)) return 0;
    return write_file(guides_fresh(), answer, answer_size);
}
// guides_agree: does everything in this new program stand in the guides t? If not, it says what is missing.
u64 guides_agree(u8 *t, u8 *who, u8 *p, u64 n)
{
    u8 v[24]; version_of(v, p, n); if (!t) { show_line((u8 *)"update: the guides are missing, so nothing is put in"); return 0; }
    if (!guides_for(t, who, v)) {
        show((u8 *)"update: the guides aren't made for "); show(who); show((u8 *)" "); show(v);
        show_line((u8 *)", so nothing is put in");
        return 0;
    }
    if (!whole(p, n)) return 0;
    u8 *c = p + code_at; u8 *end = c + code_size; while (c && c < end) {
        c = next_script(c, end); give(script_text); if (!c) return 0;
        if (guides_know(t, script_name)) continue;
        show((u8 *)"update: "); show(script_name); show_line((u8 *)" isn't in the guides, so nothing is put in"); return 0;
    }
    return 1;
}
// guides_check: look at all new programs that wait in the folder update (one bit for each in "there"). 1 = all of them stand in
// the guides:
// the new ones, or, if there are no new ones, those you have.
u64 guides_check(u64 there)
{
    u8 *t = read_file(guides_fresh());
    if (!guides_whole(t, file_size)) {
        give(t); t = read_file(guides_file());
        if (!guides_whole(t, file_size)) {
            give(t); t = 0;
        }
    }
    u64 good = 1; for (u64 i = 0; i < PROGRAMS && good; i++) if (there >> i & 1) {
        u8 name[60]; name[0] = 0; add(name, (u8 *)"update\\"); add(name, program(i)); add(name, (u8 *)".efi");
        u8 *p = read_file(name); good = guides_agree(t, program(i), p, file_size); give(p);
    }
    give(t); return good;
}
// guides_in: put the new ones in, if there are any. 1 = there are new ones now.
u64 guides_in()
{
    u8 *t = read_file(guides_fresh()); u64 n = file_size; if (!t) return 0;
    make_folder((u8 *)"guides"); u64 in = guides_whole(t, n) && write_file(guides_file(), t, n); give(t); delete(guides_fresh());
    if (in) delete((u8 *)"guides\\from");
    if (in) write_log((u8 *)"update put in: ", (u8 *)"the guides"); return in;
}
