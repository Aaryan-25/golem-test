// eye/code/ask.c: asking: what is this, who uses it, and what is written above it?
// (It belongs to eye/code/words.c, which says what all of it is about.)

// ---- Asking
// def_name: its name (in a file's name, \\ becomes \).
void def_name(u8 *to, u64 i)
{
    u64 *d = def_at(i); u64 n = 0;
    for (u64 k = 0; k < d[D_LONG] && n < 99; k++) {
        to[n] = code[d[D_NAME] + k]; n++; if (d[D_KIND] == K_FILE && code[d[D_NAME] + k] == '\\') k++;
    }
    to[n] = 0;
}
// has_twin: is there another one with this name, in another program? Then its script has to be said too.
// (All names with the same hash hang behind each other, so only those few have to be looked at.)
u64 has_twin(u64 i)
{
    u64 *d = def_at(i); if (d[D_KIND] == K_FILE || d[D_KIND] == K_SCRIPT) return 0;
    for (u64 k = hashes[hash_of(d[D_NAME], d[D_LONG])]; k > 0;) {
        u64 *x = def_at(k - 1);
        if (k - 1 != i && x[D_KIND] != K_FILE && !is_copy_(k - 1) && x[D_KIND] != K_SCRIPT && x[D_LONG] == d[D_LONG]
            && same_bytes(code + x[D_NAME], code + d[D_NAME], d[D_LONG])) return 1;
        k = x[D_NEXT];
    }
    return 0;
}
// kind_name: the kinds of names in the code, in words.
u8 *kind_name(u64 k)
{
    if (k == K_SCRIPT) return (u8 *)"script";
    if (k == K_FUNCTION) return (u8 *)"function";
    if (k == K_SHARED) return (u8 *)"shared variable";
    if (k == K_NUMBER) return (u8 *)"number with a name";
    if (k == K_KIND) return (u8 *)"kind of thing";
    return (u8 *)"file";
}
// strings_of: everything that hangs on it (way 0: who uses it), or that it hangs on (way 1). For a script: the other scripts.
// Fills "to", at most "most"; gives how many.
u64 strings_of(u64 i, u64 way, u64 *to, u64 most)
{
    u64 *d = def_at(i); u64 n = 0; u64 whole_ = d[D_KIND] == K_SCRIPT;
    // A list (golem.c) uses every script it names; and every script is used by the lists that name it.
    if (whole_) for (u64 p = 0; p < LISTS; p++) {
        u64 its = same((u8 *)script_at(d[D_SCRIPT]), list_of(list_name(p)));
        if (way && its) {
            for (u64 s = 0; s < script_count && n < most; s++) if (s != d[D_SCRIPT] && get64(script_at(s) + S_IN) >> p & 1) {
                to[n] = get64(script_at(s) + S_DEF); n++;
            }
        }
        if (!way && !its && get64(script_at(d[D_SCRIPT]) + S_IN) >> p & 1) for (u64 s = 0; s < script_count
            && n < most; s++) if (same((u8 *)script_at(s), list_of(list_name(p)))) {
            to[n] = get64(script_at(s) + S_DEF); n++;
        }
    }
    for (u64 k = 0; k < tie_count && n < most; k++) {
        u64 mine = ties[k * 3 + 1 - way]; u64 other = ties[k * 3 + way]; u64 *m = def_at(mine); u64 *o = def_at(other);
        if (!whole_) { if (mine == i) { to[n] = other; n++; } continue; }
        if (m[D_SCRIPT] != d[D_SCRIPT] || o[D_SCRIPT] == d[D_SCRIPT]) continue;
        if (o[D_KIND] != K_FILE) other = get64(script_at(o[D_SCRIPT]) + S_DEF);
        u64 there = 0; for (u64 j = 0; j < n; j++) if (to[j] == other) there = 1;
        if (!there) { to[n] = other; n++; }
    }
    return n;
}
// falls: if this one goes, how many go with it in the end? Who uses it, who uses those, and so on. "marks" is a byte for each
// def.
u64 falls(u64 i, u8 *marks)
{
    fill(marks, 0, def_count); u64 n = 0; u64 more = 1; u64 *d = def_at(i); marks[i] = 1;
    if (d[D_KIND] == K_SCRIPT) for (u64 k = 0; k < def_count; k++) {
        u64 *x = def_at(k); if (x[D_SCRIPT] == d[D_SCRIPT] && x[D_KIND] != K_FILE) marks[k] = 1;
    }
    while (more) {
        more = 0;
        for (u64 k = 0; k < tie_count; k++) if (marks[ties[k * 3 + 1]] && !marks[ties[k * 3]]) {
            marks[ties[k * 3]] = 1; n++; more = 1;
        }
    }
    return n;
}

// THE WORDS ABOUT IT. A note begins with the name of its piece ("falls: if this one goes, ..."), and one note can tell of several
// pieces. So: is there a line that begins with this name? Then the words begin there. Or does the note begin with the name of
// another piece? Then it's about that one, and isn't shown here.
// told_name: does this line of a note begin with names and a ":"? Then their place, else 0. "is" = is this name one of them?
u64 told_is;
u64 told_name(u64 p, u64 name, u64 n)
{
    while (code[p] == '/' || code[p] == ' ') p++;
    u64 from = p; told_is = 0; if (!name_letter(code[p])) return 0;
    while (1) {
        u64 k = 0; while (name_letter(code[p + k])) k++;
        if (!k) return 0;
        if (k == n && same_bytes(code + p, code + name, n)) told_is = 1;
        p = p + k; if (code[p] == ':') return from;
        if (code[p] == ',' && code[p + 1] == ' ') p = p + 2; else return 0;
    }
}
// told_other: is the first name at this place the name of another piece of the code?
u64 told_other(u64 p, u64 name, u64 n)
{
    u64 k = 0; while (name_letter(code[p + k])) k++;
    if (k == n && same_bytes(code + p, code + name, n)) return 0;
    for (u64 i = hashes[hash_of(p, k)]; i > 0;) {
        u64 *x = def_at(i - 1);
        if (x[D_KIND] != K_FILE && x[D_KIND] != K_SCRIPT && x[D_LONG] == k && same_bytes(code + x[D_NAME], code + p, k)) return 1;
        i = x[D_NEXT];
    }
    return 0;
}
// comment_of: the words about it: the lines with // right above it, or behind it on the same line. "to" has room for "most"
// letters.
void comment_of(u64 i, u8 *to, u64 most)
{
    u64 *d = def_at(i); to[0] = 0; if (d[D_KIND] == K_FILE) return;
    u64 first = get64(script_at(d[D_SCRIPT]) + S_AT); u64 p = d[D_FROM]; u64 end = 0;
    if (d[D_KIND] == K_SCRIPT) {
        while (code[p] == '/' && code[p + 1] == '/') { while (code[p] && code[p] != '\n') p++; p++; } end = p; p = first;
    }
    else {
        while (p > first && code[p - 1] != '\n') p--;
        u64 q = d[D_FROM]; u64 start = p;
        while (code[q] && code[q] != '\n' && !(code[q] == '/' && code[q + 1] == '/' && code[q - 1] == ' ')) q++;
        if (code[q] == '/' && d[D_KIND] != K_FUNCTION) { p = q; end = q + 1; while (code[end] && code[end] != '\n') end++; }
        else {
            u64 tries = 0; end = 0;
            // go up line by line to the nearest note, but not past an empty line or another function's end
            while (start > first && tries < 40 && !end) {
                u64 before = start - 1; while (before > first && code[before - 1] != '\n') before--;
                if (code[before] == '\n' || code[before] == '}') return;
                if (code[before] == '/' && code[before + 1] == '/') end = start;
                start = before; tries++;
            }
            if (!end) return;
            p = start;
            while (p > first) {
                u64 before = p - 1; while (before > first && code[before - 1] != '\n') before--;
                if (code[before] != '/' || code[before + 1] != '/' || code[before + 3] == '-') break; p = before;
            }
        }
    }
    // whose note is it? (p to end: whole lines)
    if (d[D_KIND] != K_SCRIPT) {
        u64 its = 0; u64 other = 0; u64 first_ = 1;
        for (u64 q = p; q < end && !its; q++) {
            u64 at_ = told_name(q, d[D_NAME], d[D_LONG]); if (at_ && told_is) its = q;
            if (first_ && at_ && !told_is) other = told_other(at_, d[D_NAME], d[D_LONG]);
            while (code[q] == '/' || code[q] == ' ') q++;
            if (code[q] != '\n') first_ = 0;                // (an empty line isn't the first one yet)
            while (q < end && code[q] != '\n') q++;
        }
        if (its) p = its; else if (other) return;
    }
    // copy it, without the // and as one text; an empty // line starts a new one
    u64 n = 0;
    while (p < end && n + 2 < most) {
        while (code[p] == '/') p++;
        while (code[p] == ' ') p++;
        if (code[p] == '\n') { to[n] = '\n'; n++; }
        while (p < end && code[p] != '\n' && n + 2 < most) { to[n] = code[p]; n++; p++; }
        to[n] = ' '; n++; p++;
    }
    to[n] = 0;
}
