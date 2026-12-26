// eye/rename/do.c: another name for something: trying it, and doing it
// (It belongs to eye/rename/find.c, which says what all of it is about.)

// rename_try: the second half: does every program still build? It's packed the same way as for "build" (golem/code/scripts.c),
// but from memory.
// name_now: under which name script s is written: the one that moves gets its new one.
u8 *name_now(u64 s) { if (rename_moved == s + 1) return new_name_; return (u8 *)script_at(s); }
// rename_pack: put a program's scripts together for the compiler. fresh: 1 = with the new name, 0 = as it is now.
u64 rename_pack(u8 *all, u8 *name, u64 fresh)          // fresh: 1 = with the new name, 0 = as it is now
{
    for (u64 s = 0; s < script_count; s++) if ((fresh && same(name_now(s), name))
        || (!fresh && same((u8 *)script_at(s), name))) {
        if (fresh && new_texts[s]) return pack_one(all, name, (u8 *)new_texts[s], new_sizes[s]);
        return pack_one(all, name, code + get64(script_at(s) + S_AT), get64(script_at(s) + S_SIZE));
    }
    return 0;
}
// rename_all: pack all scripts of program i. packed_touched: does the name stand in it? packed_shown: in a text that it shows?
u64 packed_touched, packed_shown;
u8 *rename_all(u64 i, u64 fresh)
{
    u8 *all = take(PACK_ROOM); if (!all) { rename_no((u8 *)"not enough memory", (u8 *)""); return 0; }
    packed_touched = 0; packed_shown = 0; u8 *list_ = list_of(list_name(i)); u8 l[40]; copy(l, list_, length(list_) + 1);
    packed_size = 0; u64 good = rename_pack(all, l, fresh);
    for (u64 s = 0; s < script_count; s++) if (same((u8 *)script_at(s), l)) {
        u64 p = get64(script_at(s) + S_AT); u64 end = p + get64(script_at(s) + S_SIZE);
        while (p < end && good) {
            if (starts(code + p, script_line())) {
                u8 name[100]; u64 n = 0; p = p + 10;
                while (p < end && code[p] != '"' && code[p] != '\n' && n < 99) { name[n] = code[p]; n++; p++; }
                // (the list is read as it was, so the script that moves has its old name there)
                name[n] = 0; u8 it[100]; copy(it, name, n + 1);
                if (fresh && rename_moved && same((u8 *)script_at(rename_moved - 1), name)) copy(it, new_name_,
                    length(new_name_) + 1);
                good = rename_pack(all, it, fresh);
                for (u64 k = 0; k < script_count; k++) if (new_texts[k] && same((u8 *)script_at(k), name)) {
                    packed_touched = 1; u64 from = get64(script_at(k) + S_AT);
                    for (u64 q = from; q < from + get64(script_at(k) + S_SIZE); q++) if (hunt_map[q] == 3) packed_shown = 1;
                }
            }
            while (p < end && code[p] != '\n') p++;
            p++;
        }
    }
    if (!good) { give(all); rename_no((u8 *)"a script couldn't be read for ", list_name(i)); return 0; }
    return all;
}
// rename_there: is the list of program i among the scripts? (Danger mode's isn't on every laptop.)
u64 rename_there(u64 i)
{
    for (u64 s = 0; s < script_count; s++) if (same((u8 *)script_at(s), list_of(list_name(i)))) return 1;
    return 0;
}
// rename_try: before anything is written: build every program with the new name. Only if all of them can be built does it go on.
u64 rename_try()
{
    for (u64 i = 0; i < LISTS; i++) {
        if (!rename_there(i)) continue;
        // Danger mode is never built on the laptop, and what lies here of it can be older than the rest. If it doesn't build with
        // the old name either, the new one isn't to blame.
        if (i == DANGER) {
            u8 *was = rename_all(i, 0); if (!was) { rename_now = 2; continue; }
            u8 *w = compile(was, packed_size); give(was); if (!w) continue;
            give(w);
        }
        u8 *all = rename_all(i, 1); if (!all) return 0;
        if (!packed_touched) { give(all); continue; }      // this one stays as it is
        u8 *f = compile(all, packed_size); u64 size = program_size;
        if (!f) {
            u64 on = find_line(all, packed_size, mistake_line);
            rename_no((u8 *)"With the new name it wouldn't build, so nothing was changed. ", script_name);
            add(rename_says, (u8 *)", line "); add_number(rename_says, on, 0); add(rename_says, (u8 *)", at \"");
            add(rename_says, mistake_word); add(rename_says, (u8 *)"\": "); add(rename_says, mistake);
            give(all); return 0;
        }
        give(all); u64 good = 1;
        if (!packed_shown) {
            all = rename_all(i, 0); if (!all) { give(f); return 0; } u8 *g = compile(all, packed_size);
            good = g && program_size == size && same_bytes(f, g, size); give(g); give(all);
        }
        give(f);
        if (!good) {
            rename_no((u8 *)"With the new name this program would work differently, so nothing was changed: ",
                list_name(i));
            return 0;
        }
    }
    return 1;
}
// rename_back: the first "n" changed scripts get their old text again. 1 = all of them have it.
u64 rename_back(u64 n)
{
    u64 good = 1;
    for (u64 s = 0; s < n; s++) if (new_texts[s]
        && !write_file((u8 *)script_at(s), code + get64(script_at(s) + S_AT), get64(script_at(s) + S_SIZE))) good = 0;
    if (good && rename_moved && rename_moved <= n) delete(new_name_);
    return good;
}
// rename_do: steps 3, 4 and 5.
void rename_do()
{
    // First everything is made ready in memory, and every program is built as a try. Up to here nothing was written.
    if (!rename_texts()) { rename_no((u8 *)"not enough memory", (u8 *)""); return; }
    if (!rename_try()) return;
    // Is each script still the one that Eye read?
    for (u64 s = 0; s < script_count; s++) {
        if (!new_texts[s]) continue;
        ear_hush++; u8 *t = read_file((u8 *)script_at(s)); ear_hush--;
        u64 good = t && file_size == get64(script_at(s) + S_SIZE) && same_bytes(t, code + get64(script_at(s) + S_AT), file_size);
        give(t);
        if (!good) {
            rename_no((u8 *)"This script isn't the one any more that Eye has read. Leave Eye, open it again, and try once more: ",
                (u8 *)script_at(s));
            return;
        }
    }
    // Keep all the old scripts in a folder of their own.
    u8 old[100]; def_name(old, chosen); u8 f[200]; f[0] = 0; add(f, (u8 *)"mine\\"); add_date(f); add(f, (u8 *)"_before-");
    add(f, old); for (u64 i = 0; f[i]; i++) if (f[i] == '/') f[i] = '_';
    make_folder((u8 *)"mine"); make_folder(f);
    for (u64 s = 0; s < script_count; s++) {
        if (!new_texts[s]) continue;
        u8 to[400]; to[0] = 0; add(to, f); add(to, (u8 *)"\\"); u64 k = length(to); add(to, (u8 *)script_at(s));
        while (to[k]) { if (to[k] == '/') to[k] = '_'; k++; }
        if (!write_file(to, code + get64(script_at(s) + S_AT), get64(script_at(s) + S_SIZE))) {
            rename_no((u8 *)"The old scripts couldn't be kept (is the pendrive full?), so nothing was changed: ", to); return;
        }
    }
    // Leave a note, in case the PC stops in the middle.
    make_folder((u8 *)"eye"); u8 *told = rename_told; told[0] = 0; add(told, old); add(told, (u8 *)" was to become ");
    add(told, new_name_); add(told, (u8 *)", and the old scripts are in "); add(told, f); add(told, (u8 *)".");
    if (!write_file(rename_note(), told, length(told))) {
        rename_no((u8 *)"The pendrive can't be written to, so nothing was changed.", (u8 *)""); return;
    }
    // Now write. If one can't be written, all get their old text back.
    if (rename_moved) {                                    // (its folders may be new too)
        u8 w[100]; copy(w, new_name_, 100); for (u64 i = 1; w[i]; i++) if (w[i] == '/') { w[i] = 0; make_folder(w); w[i] = '/'; }
    }
    for (u64 s = 0; s < script_count; s++) if (new_texts[s] && !write_file(name_now(s), (u8 *)new_texts[s], new_sizes[s])) {
        u8 b[100]; copy(b, (u8 *)script_at(s), 100);
        if (rename_back(s + 1)) {
            delete(rename_note());
            rename_no((u8 *)"This script couldn't be written, so all of them have their old text again: ", b);
        }
        else {
            rename_no((u8 *)"The pendrive can't be written to. Some scripts have the new name and some the old one; the old ones are in ", f);
        }
        return;
    }
    // Done: the note goes, and the page says where the old ones are.
    if (rename_moved) delete((u8 *)script_at(rename_moved - 1));
    u64 guided = guides_rename(old); rename_tell(old);
    delete(rename_note()); rename_now = 3; rename_says[0] = 0; add(rename_says, old); add(rename_says, (u8 *)" is now ");
    add(rename_says, new_name_); add(rename_says, (u8 *)". The old scripts are kept in "); add(rename_says, f);
    if (guided) add(rename_says, (u8 *)". It changed in the guide too, and a report about it goes to GitHub at the next look.");
    else add(rename_says, (u8 *)". The guide couldn't be changed: it still has the old name.");
    ear((u8 *)"gave a name", new_name_, 0);
}
