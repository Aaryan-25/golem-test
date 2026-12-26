// eye/rename/find.c: another name for something: finding every place where it stands
// (It goes on in eye/rename/do.c, eye/rename/page.c.)
//
// Another name for something, everywhere at once
//
// On the page STRINGS, Ctrl+R. You type the new name; then you see every place that will change; and only after a y does it
// happen. It's the only thing in Eye that writes to the pendrive. In this order, so that it can't leave a broken system behind:
//   1. May it have that name? Is the name free in every program that uses it?
//   2. Find every place. A function's own variable with the same name is something else, and stays.
//   3. Put the new name in, in memory, and let the compiler build all programs from that, in memory too. A mistake? Then it stops here.
//      It also builds them with the old name, and compares: a name is only for people, so the finished program must be the same to the last
//      byte. (Not where the name stands in a text that the program shows: there it has to differ.)
//   4. Are the scripts on the pendrive still the ones that were read? Then keep the old ones in a folder of their own in "mine".
//   5. Write the new ones. If one can't be written, the ones before it get their old text back.

u64 chosen;                                                // the one in the middle of STRINGS: which def
// 0 nothing   1 you type the name   2 you look at the places   3 it's done   4 it can't be done   5 the PC stopped in the middle
u8 new_name_[100]; u64 rename_now;
u64 rename_moved;  // it's a script that gets another name: which one (plus 1). 0 = it isn't
u8 *guides_were;                                           // the guides before the change (eye/rename/guides.c)
u8 rename_says[1000]; u8 rename_told[400];                                       // why not, or what was done
// how many places in the code, in notes, scripts, and mentions that stay as they are
u64 rename_places, rename_notes, rename_scripts, rename_left;
u64 rename_top;                                            // the first place on the screen
// for each script: where its text with the new name lies (0 = nothing changes in it), and how long it is
u64 new_list[4]; u64 size_list[4]; u64 *new_texts; u64 *new_sizes; u64 new_count;

// rename_no: it can't be done: why.
void rename_no(u8 *why, u8 *more) { rename_now = 4; rename_says[0] = 0; add(rename_says, why); add(rename_says, more); }
// rename_end: give the memory back.
void rename_end()
{
    give(guides_were); guides_were = 0; give(hunt_map); hunt_map = 0; give(hunt_set); hunt_set = 0;
    for (u64 i = 0; i < new_count; i++) give((u8 *)new_texts[i]);
    list_end(new_list); list_end(size_list); new_count = 0; rename_now = 0;
}

// rename_start: is this something that can get another name at all?
void rename_start()
{
    u64 *d = def_at(chosen); u8 b[100]; def_name(b, chosen); rename_now = 1; new_name_[0] = 0; rename_top = 0;
    rename_moved = 0;
    if (d[D_KIND] == K_FILE) rename_no((u8 *)"Golem keeps something in this file, and every update looks for it under this name. With another one it would seem to be gone, so the name stays.", (u8 *)"");
    else if (d[D_KIND] == K_SCRIPT) {
        if (is_list(d[D_SCRIPT])) rename_no((u8 *)"This is the list of a program's scripts. Golem looks for exactly this name.",
            (u8 *)"");
        else if (is_extension(b)) rename_no((u8 *)"An extension gets another name in Needle's file manager (files, then r): its name is also the command you type.", (u8 *)"");
        else { rename_moved = d[D_SCRIPT] + 1; copy(new_name_, b, length(b) + 1); }
    }
    else if (d[D_KIND] == K_KIND) rename_no((u8 *)"The compiler itself knows this name, so it has to stay.", (u8 *)"");
    else if (same(b, (u8 *)"efi_main")
        || same(b, (u8 *)"VERSION")) rename_no((u8 *)"The PC, or update, looks for exactly this name, so it has to stay: ", b);
    else if (same(b, (u8 *)"extension")
        || same(b, (u8 *)"touch")) rename_no((u8 *)"Needle looks for exactly this name in every extension, so it has to stay: ",
        b);
    else { if (length(b) > 40) b[40] = 0; copy(new_name_, b, length(b) + 1); }
}

// name_stands: does this name stand here as a whole word? (p: a place in the code)
// (or behind a \n)
u64 name_stands(u64 p, u8 *t, u64 n)
{
    return same_bytes(code + p, t, n) && (!name_letter(code[p - 1]) || (code[p - 1] == 'n' && code[p - 2] == '\\'))
        && !name_letter(code[p + n]);
}

// THE NOTE while the scripts are written one after another. If the power goes just then, some have the new name and some the old
// one, and nothing builds.
// The note stays behind then, and Eye tells it the next time it opens (rename_cut). What it says: the old name, the new one, and
// the folder with the old scripts.
// rename_note: the note that lies there while the scripts are written.
u8 *rename_note() { return (u8 *)"eye\\renaming.txt"; }
// path_letter: may this letter stand in the name of a script, with its folders?
u64 path_letter(u64 c) { return name_letter(c) || c == '/' || c == '.'; }
// name_counts: how often does this name stand in the code (not in notes, and not in a text)?
u64 name_counts(u8 *t, u64 n)
{
    u64 many = 0;
    for (u64 s = 0; s < script_count; s++) if (belongs(s) && !get64(script_at(s) + S_COPY)) {
        r_at = get64(script_at(s) + S_AT); r_end = r_at + get64(script_at(s) + S_SIZE); r_line = 1; read_word();
        while (r_word) { if (r_word == R_NAME && r_long == n && same_bytes(code + r_from, t, n)) many++; read_word(); }
    }
    return many;
}
// rename_whole: the note says "OLD was to become NEW, ...". Is it all over: does only one of the two names stand in the code?
u64 rename_whole(u8 *t)
{
    u64 n = 0; while (path_letter(t[n])) n++;
    if (!n || !starts(t + n, (u8 *)" was to become ")) return 0;
    u8 *b = t + n + 15; u64 m = 0; while (path_letter(b[m])) m++;
    // (a script: only one of the two files is there, and every list finds what it names)
    if (n > 2 && n < 100 && m < 100 && t[n - 2] == '.') {
        u8 x[100]; u8 y[100]; copy(x, t, n); x[n] = 0; copy(y, b, m); y[m] = 0;
        return !code_missing && exists(x) + exists(y) == 1;
    }
    return !name_counts(t, n) || !name_counts(b, m);
}
// rename_cut: was the PC switched off in the middle of a renaming? Then say what may be half done.
void rename_cut()
{
    u8 *t = read_file(rename_note()); if (!t) return;
    if (rename_whole(t)) { delete(rename_note()); give(t); return; }
    rename_no((u8 *)"The PC stopped in the middle of giving another name: ", (u8 *)""); u64 n = length(t);
    if (n > 400) t[400] = 0; add(rename_says, t);
    add(rename_says, (u8 *)" So some scripts may have the new name and some the old one, and then they don't build. Give those the same name again, by hand, or copy the old scripts back out of that folder (each file there has _ for the / in its name). Eye tells this each time it opens, until only one of the two names is left.");
    give(t); rename_now = 5; eye_page = 1;
}

// rename_group: who gets the new name together with the chosen one? Two programs can each have their own "door", and one script
// that both of them have uses it. Then that script means both, so both must have the same name, or one program breaks. So: every
// script that means one of them, means all of them; go on until no more are found. 0 = there's no memory for it.
u64 rename_group()
{
    give(hunt_set); hunt_set = take(def_count + 8); if (!hunt_set) return 0;
    u64 *d = def_at(chosen); u64 name = d[D_NAME]; u64 n = d[D_LONG]; hunt_set[chosen] = 1; u64 more = 1;
    while (more) {
        more = 0;
        for (u64 s = 0; s < script_count; s++) {
            u64 one = 0; for (u64 f = find_def(name, n, s, 0); f != NONE; f = find_more(f, name, n, s)) if (hunt_set[f]) one = 1;
            if (!one) continue;
            for (u64 f = find_def(name, n, s, 0); f != NONE; f = find_more(f, name, n, s)) if (!hunt_set[f] && !is_copy_(f)) {
                // (only if this script really uses it: else they just have the same name by chance)
                u64 uses_ = 0; for (u64 k = 0; k < tie_count && !uses_; k++) if (ties[k * 3 + 1] == f) {
                    u64 *u = def_at(ties[k * 3]); uses_ = u[D_SCRIPT] == s;
                }
                if (uses_) { hunt_set[f] = 1; more = 1; }
            }
        }
    }
    return 1;
}
// near_group: is this script in a program with one of those that get the new name?
u64 near_group(u64 s)
{
    for (u64 i = 0; i < def_count; i++) if (hunt_set[i]) { u64 *x = def_at(i); if (same_program(x[D_SCRIPT], s)) return 1; }
    return 0;
}
// rename_means: does this name, in script s, mean one of those that get the new name?
u64 rename_means(u64 s)
{
    u64 *d = def_at(chosen); u64 name = d[D_NAME]; u64 n = d[D_LONG];
    for (u64 f = find_def(name, n, s, 0); f != NONE; f = find_more(f, name, n, s)) if (hunt_set[f]) return 1;
    return 0;
}

// rename_path: is this a good new name for the script? 0 = no, and rename_says says why.
u64 rename_path(u8 *old)
{
    u64 m = length(new_name_); u64 good = m > 4 && same(new_name_ + m - 2, (u8 *)".c"); u64 k = 0;
    for (u64 i = 0; i < m; i++) if (!path_letter(new_name_[i]) || (new_name_[i] == '.' && i != m - 2)
        || (new_name_[i] == '/' && (!i || new_name_[i - 1] == '/' || i + 3 >= m))) good = 0;
    if (!good) { rename_no((u8 *)"A script's name looks like this: golem/files.c. This one doesn't: ", new_name_); return 0; }
    // the first folder says which program a script belongs to, and so which update brings it (golem/code/programs.c)
    while (old[k] && old[k] != '/') k++;
    if (!old[k] || !same_bytes(old, new_name_, k + 1)) {
        rename_no((u8 *)"The first folder says which program it belongs to, so that has to stay: ", old); return 0;
    }
    if (exists(new_name_)) { rename_no((u8 *)"There is a file with that name already: ", new_name_); return 0; }
    return 1;
}
// rename_find_path: steps 1 and 2 for a script: everywhere in the code its whole name stands, with its folders. That's in the
// lists (golem.c), in the lines "// scripts:", in notes, and in texts.
u64 rename_find_path(u8 *old)
{
    if (!rename_path(old)) return 0;
    give(hunt_map); hunt_map = take(code_used + 8); give(hunt_set); hunt_set = take(def_count + 8);
    if (!hunt_map || !hunt_set) { rename_no((u8 *)"not enough memory", (u8 *)""); return 0; }
    u64 n = length(old); rename_places = 0; rename_notes = 0; rename_scripts = 0; rename_left = 0; hunt_set[chosen] = 1;
    for (u64 s = 0; s < script_count; s++) {
        u64 from = get64(script_at(s) + S_AT); u64 end = from + get64(script_at(s) + S_SIZE);
        u64 some = 0; u64 kind = 1; u64 in = 0;
        for (u64 p = from; p < end; p++) {
            // kind: 1 a list or a line "// scripts:", 2 another note, 3 between quotes
            if (p == from || code[p - 1] == '\n') {
                in = 0; kind = 1;
                if (starts(code + p, (u8 *)"//") && !starts(code + p, (u8 *)"// scripts:")) kind = 2;
                else if (!starts(code + p, (u8 *)"//") && !starts(code + p, script_line())) kind = 3;
            }
            if (kind == 3) {                               // (a note behind the code)
                if (code[p] == '"' && code[p - 1] != '\\') in = !in;
                else if (!in && code[p] == '/' && code[p + 1] == '/') kind = 2;
            }
            if (code[p] != old[0] || !same_bytes(code + p, old, n) || path_letter(code[p - 1]) || name_letter(code[p + n])
                || (code[p + n] == '.' && name_letter(code[p + n + 1]))) continue;
            hunt_map[p] = (u8)kind; some = 1; if (kind == 1) rename_places++; else rename_notes++;
        }
        rename_scripts = rename_scripts + some;
    }
    rename_now = 2; return 1;
}

// rename_find: steps 1 and 2. 0 = it can't be done, and rename_says says why.
u64 rename_find()
{
    u64 *d = def_at(chosen); u8 old[100]; def_name(old, chosen); u64 n = length(old);
    u64 m = length(new_name_);
    if (code_missing) {
        rename_no((u8 *)"Eye couldn't read all scripts, or there are too many of them, so it doesn't know every place where the name stands. Nothing is changed.", (u8 *)"");
        return 0;
    }
    if (same(old, new_name_)) { rename_no((u8 *)"That is the name it has already.", (u8 *)""); return 0; }
    if (rename_moved) return rename_find_path(old);
    u64 good = m > 0 && !is_number(new_name_[0]); for (u64 i = 0; i < m; i++) if (!name_letter(new_name_[i])) good = 0;
    if (!good) {
        rename_no((u8 *)"A name has only letters, digits and _ , and doesn't begin with a digit: ", new_name_); return 0;
    }
    u8 *taken = (u8 *)" u64 u8 void if else while for break continue return enum typedef firmware_function efi_main VERSION extension touch ";
    for (u64 i = 0; taken[i]; i++) if (taken[i] == ' ' && starts(taken + i + 1, new_name_) && taken[i + 1 + m] == ' ') {
        rename_no((u8 *)"This word means something already: ", new_name_); return 0;
    }
    if (!rename_group()) { rename_no((u8 *)"not enough memory", (u8 *)""); return 0; }
    for (u64 i = 0; i < def_count; i++) {
        u64 *x = def_at(i);
        if (x[D_KIND] == K_FILE || x[D_KIND] == K_SCRIPT || x[D_LONG] != m || !same_bytes(code + x[D_NAME], new_name_, m)
            || !near_group(x[D_SCRIPT])) continue;
        rename_no((u8 *)"There is one with that name already, in ", (u8 *)script_at(x[D_SCRIPT])); return 0;
    }
    if (!hunt_map) hunt_map = take(code_used + 8);
    if (!hunt_map) { rename_no((u8 *)"not enough memory", (u8 *)""); return 0; }
    // In the code: go through everything that has a name, like when the strings were made, and mark where this one stands.
    fill(hunt_map, 0, code_used); hunt = chosen; hunt_new = new_name_; hunt_clash = NONE;
    for (u64 i = 0; i < def_count; i++) if (hunt_set[i]) { u64 *x = def_at(i); hunt_map[x[D_NAME]] = 1; }
    for (u64 i = 0; i < def_count; i++) read_ties(i);
    hunt = NONE;
    if (hunt_clash != NONE) {
        u8 b[100]; def_name(b, hunt_clash);
        rename_no((u8 *)"A function that uses it has a variable of its own with that name: ", b); return 0;
    }
    rename_places = 0; rename_notes = 0; rename_scripts = 0; rename_left = 0; u64 plain = 1;
    for (u64 i = 0; i < n; i++) if (old[i] == '_') plain = 0;
    for (u64 s = 0; s < script_count; s++) {
        u64 from = get64(script_at(s) + S_AT); u64 end = from + get64(script_at(s) + S_SIZE);
        if (!rename_means(s)) {
            // (a script that belongs to nothing: nobody can say what it means there, so it stays, and is counted)
            if (!belongs(s)) for (u64 p = from; p < end; p++) if (code[p] == old[0] && name_stands(p, old, n)) rename_left++;
            continue;
        }
        // Where a function is only announced (void run(u8 *line);) it stands outside of everything else.
        r_at = from; r_end = end; r_line = 1; read_word(); u64 deep = 0; while (r_word) {
            if (r_word == '{' || r_word == '(') deep++; if (r_word == '}' || r_word == ')') deep--;
            if (!deep && d[D_KIND] == K_FUNCTION && r_word == R_NAME && r_long == n && same_bytes(code + r_from, old, n)) {
                u64 p = r_from; read_word(); if (r_word == '(') hunt_map[p] = 1; continue;
            }
            read_word();
        }
        // In the notes, and between quotes. A note only changes where the word can't mean anything else: name_like_this, name(,
        // or "// name:".
        u64 where_ = 0; for (u64 p = from; p < end; p++) {   // where_: 0 code, 1 a note, 2 between "
            u64 c = code[p]; if (c == '\n') where_ = 0;
            else if (where_ == 2 && c == '\\') { p++; continue; }
            else if (c == '"' && where_ != 1) where_ = 2 - where_;
            else if (!where_ && c == '\'') { p++; if (code[p] == '\\') p++; p++; continue; }
            else if (!where_ && c == '/' && code[p + 1] == '/') where_ = 1;
            if (!where_ || c != old[0] || !name_stands(p, old, n)) continue;
            // between quotes: only where it's clearly a piece of code, like in the script a new extension starts as
            if (where_ == 2) {
                u64 a = code[p - 1]; u64 z = code[p + n];
                if (z == '(' || (!plain && a != '"' && a != '.' && a != '/' && a != '\\' && z != '"' && z != '.' && z != '/'
                    && z != '\\')) hunt_map[p] = 3;
                else rename_left++;
                continue;
            }
            if (!plain || code[p + n] == '('
                || (code[p - 1] == ' ' && code[p - 2] == '/' && (code[p + n] == ':' || code[p + n] == ','))) hunt_map[p] = 2;
            else rename_left++;
        }
    }
    for (u64 s = 0; s < script_count; s++) {
        u64 from = get64(script_at(s) + S_AT); u64 end = from + get64(script_at(s) + S_SIZE); u64 some = 0;
        for (u64 p = from; p < end; p++) if (hunt_map[p]) {
            some = 1; if (hunt_map[p] == 1) rename_places++; else rename_notes++;
        }
        rename_scripts = rename_scripts + some;
    }
    rename_now = 2; return 1;
}

// rename_texts: step 3, first half: the scripts with the new name in them.
u64 rename_texts()
{
    u64 *d = def_at(chosen); u64 n = d[D_LONG]; u64 m = length(new_name_);
    for (u64 i = 0; i < new_count; i++) give((u8 *)new_texts[i]);
    new_count = 0; if (!list_fit(new_list, script_count) || !list_fit(size_list, script_count)) return 0;
    new_texts = (u64 *)new_list[LIST_AT]; new_sizes = (u64 *)size_list[LIST_AT];
    for (u64 i = 0; i < script_count; i++) new_texts[i] = 0;
    new_count = script_count;
    for (u64 s = 0; s < script_count; s++) {
        u64 from = get64(script_at(s) + S_AT); u64 size = get64(script_at(s) + S_SIZE); u64 count = 0;
        for (u64 p = 0; p < size; p++) if (hunt_map[from + p]) count++;
        if (!count && rename_moved != s + 1) continue;     // (a script that moves is written in any case)
        u8 *t = take(size + count * m + 8); if (!t) return 0;
        u64 k = 0;
        for (u64 p = 0; p < size;) {
            if (hunt_map[from + p]) { copy(t + k, new_name_, m); k = k + m; p = p + n; } else { t[k] = code[from + p]; k++; p++; }
        }
        new_texts[s] = (u64)t; new_sizes[s] = k;
    }
    return 1;
}
