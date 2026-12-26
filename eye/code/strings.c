// eye/code/strings.c: reading them the second time: what uses what
// (It belongs to eye/code/words.c, which says what all of it is about.)

// ---- The second time: the strings
// A function's own variables hide shared ones with the same name, so they are written down on the way: 64 at most, where and how
// long.
u64 own_at[64]; u64 own_long[64]; u64 own_count;
// THE HUNT: for another name (eye/rename/find.c) the same reading is done once more, to mark every place where one certain name
// stands.
// which one (NONE = no hunt); its new name; a function where the new name means something else already
// hunt_set: a byte for each def. 1 = it gets the new name: the one you chose, and those that go with it (rename_group)
u8 *hunt_set; u64 hunt; u8 *hunt_new; u64 hunt_clash;
// a byte for each letter of the code: 1 = the name stands here, in the code   2 = in a note
u8 *hunt_map;
// own_add: this name belongs to the function that is being read now, so it isn't the shared one.
// (more than 64 don't fit. Then the map isn't sure any more, and has to say so.)
void own_add()
{
    if (own_count >= 64) { code_missing++; return; }
    own_at[own_count] = r_from; own_long[own_count] = r_long; own_count++;
}
// is_own: does the word we're at mean one of the function's own variables?
u64 is_own()
{
    for (u64 i = 0; i < own_count; i++) if (own_long[i] == r_long
        && same_bytes(code + own_at[i], code + r_from, r_long)) return 1;
    return 0;
}

// names_a_file: is this text the name of a file? No spaces, and either a \\ in it or a known ending.
u64 names_a_file(u64 from, u64 n)
{
    u64 slash = 0; if (n < 5 || n > 60 || code[from] == '.') return 0;
    for (u64 i = 0; i < n; i++) {
        u64 c = code[from + i];
        if (c == '\\') { if (code[from + i + 1] != '\\' || i == 0 || i + 2 >= n) return 0; slash = 1; i++; }
        else if (!name_letter(c) && c != '.' && c != '-') return 0;
    }
    u8 *e = code + from + n - 4;
    return slash || same_bytes(e, (u8 *)".txt", 4) || same_bytes(e, (u8 *)".efi", 4) || same_bytes(e, (u8 *)".bmp", 4)
        || same_bytes(e, (u8 *)".img", 4) || same_bytes(e, (u8 *)"bseq", 4);
}
// used: the name that was just read is used by i. Write it down, or mark it when we're on a hunt. (firmware_function is a word of
// the compiler's own. Like every other kind of thing it has a place where it gets its name.)
u64 hunt_hit;
void used(u64 i, u64 script)
{
    u64 f = find_def(r_from, r_long, script, 0);
    while (f != NONE) {
        if (hunt == NONE) tie(i, f); else if (hunt_set[f]) { hunt_map[r_from] = 1; hunt_hit = 1; }
        f = find_more(f, r_from, r_long, script);
    }
}
// read_ties: go through the inside of number i, word by word. Three things can happen to a name in there:
//   1. it stands behind a type (u64 a): then the function gives it out itself, and from here to the closing } it means that one ("own_add")
//   2. it's one of those: then it hangs on nothing outside
//   3. anything else: it's a name from outside, so there's a string to it ("used")
// inside: how many { are open. deep: how many ( and [ are, so that the comma in  u64 a = f(x, y), b;  between x and y isn't taken
// for the one before b.
void read_ties(u64 i)
{
    u64 *d = def_at(i); u64 script = d[D_SCRIPT]; u64 inner = d[D_KIND] == K_FUNCTION; u64 own = 0;
    u64 deep = 0; u64 own_deep = 0;
    if (d[D_KIND] == K_SCRIPT || d[D_KIND] == K_FILE) return;
    // before: at each {, how many own names there were. They're forgotten at its }
    u64 before[32]; u64 inside = 0; u64 saw_new = 0; hunt_hit = 0;
    // (from here on d isn't used: a new name can move the list)
    r_at = d[D_FROM]; r_end = d[D_TO]; r_line = 1; own_count = 0; read_word(); read_word();      // (its own name first)
    while (r_word) {
        if (r_word == '{') { if (inside < 32) before[inside] = own_count; else code_missing++; inside++; }
        if (r_word == '}' && inside) { inside--; if (inside < 32) own_count = before[inside]; }
        if (r_word == '(' || r_word == '[') deep++;
        if (r_word == ')' || r_word == ']') { deep--; if (deep < own_deep) own = 0; }
        if (r_word == ';') own = 0;
        if (hunt != NONE && r_is(hunt_new)) saw_new = 1;
        // "own": we're in a line like  u64 a = 1, b;  Behind each comma there comes another name.
        if (inner && r_type()) {
            if (r_is((u8 *)"firmware_function")) used(i, script);
            read_word(); u64 star = 0; while (r_word == '*') { star = 1; read_word(); }
            if (r_word == R_NAME) {
                if (hunt != NONE && r_is(hunt_new)) saw_new = 1; own_add(); own = 1; own_deep = deep; read_word();
            }
            else if (star && !own) own = 0;
            continue;
        }
        if (own && r_word == ',' && deep == own_deep) {
            read_word(); while (r_word == '*') read_word();
            if (r_word == R_NAME && !r_type()) { if (hunt != NONE && r_is(hunt_new)) saw_new = 1; own_add(); read_word(); }
            continue;
        }
        if (r_word == R_NAME && !is_own()) used(i, script);
        if (hunt == NONE && r_word == R_TEXT && names_a_file(r_from, r_long)) {
            u64 f = find_def(r_from, r_long, script, 1); if (f == NONE) f = new_def(K_FILE, r_from, r_long, NONE, 0); tie(i, f);
        }
        read_word();
    }
    if (hunt_hit && saw_new) hunt_clash = i;
}
// is_copy_: does this one stand in a script that is only a copy?   is_list: is this script the list of a program (golem.c)?
u64 is_copy_(u64 i) { u64 *d = def_at(i); return d[D_KIND] != K_FILE && get64(script_at(d[D_SCRIPT]) + S_COPY); }
// is_list: is this script one of the lists, like golem.c?
u64 is_list(u64 s) { for (u64 i = 0; i < LISTS; i++) if (same((u8 *)script_at(s), list_of(list_name(i)))) return 1; return 0; }

// read_code: all of it. First every script that lies on the pendrive is written down; then they are read, program by program,
// extension by extension, and the rest; then the names in them; and then what uses what.
void read_code()
{
    script_count = 0; code_used = 8; def_count = 0; tie_count = 0; code_missing = 0; hunt = NONE;
    for (u64 i = 0; i < HASHES; i++) hashes[i] = 0;
    ear_hush++; list_start(there, THERE_LONG); there_count = 0; scripts_there((u8 *)"", 0);
    // How many extensions? Each has a bit in the notes of a script, so that says how long these are.
    u64 n = 0; for (u64 i = 0; i < there_count; i++) if (is_extension(there_at(i))) n++;
    u64 *l = room_list(IN_SCRIPTS); list_end(l); list_start(l, S_EXT + (n / 64 + 1) * 8); room_places();
    if (!grow(IN_CODE, 16)) code_missing++; else fill(code, 0, 16);
    ext_number = 0; for (u64 i = 0; i < LISTS; i++) add_program(list_of(list_name(i)), 1 << i, i != DANGER);
    for (u64 kind = 1; kind < 3; kind++) for (u64 i = 0; i < there_count; i++) {
        u8 *name = there_at(i); if (is_extension(name) != kind) continue;
        u64 had = 0; for (u64 s = 0; s < script_count; s++) if (same((u8 *)script_at(s), name)) had = 1;
        if (!had) add_extension(name, kind - 1);
    }
    for (u64 i = 0; i < there_count; i++) if (!is_extension(there_at(i))) add_script(there_at(i), 0);
    list_end(there); ear_hush--; ear((u8 *)"read all of", (u8 *)"the code", code_used);
    for (u64 i = 0; i < script_count; i++) read_names(i);
    n = def_count; for (u64 i = 0; i < n; i++) if (!is_copy_(i)) read_ties(i);
}
