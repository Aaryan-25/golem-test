// eye/pages/files.c: the page FILES: which files are where, and whose
// At the left the owners, with how much room their files take. In the middle the files of the one you're on: how big, and who touched each one last.
// Below: everything that was heard about the file you're on, and the code that names it.

u64 some_list[4]; u64 *some_files; u64 some_count, file_on, file_top;        // the files of this owner
u64 owner_on, files_side;                                  // which owner; and where you are: 0 the owners, 1 the files
// owner_files_: collect the files of the owner you're on.
void owner_files_()
{
    some_count = 0; file_on = 0; file_top = 0; if (!list_fit(some_list, file_count)) return;
    some_files = (u64 *)some_list[LIST_AT];
    for (u64 i = 0; i < file_count; i++) if (get64(file_at(i) + F_OWNER) == owner_on) {
        some_files[some_count] = i; some_count++;
    }
    gaze_place(8 + 136, high - 78, 104);
}
// files_start_: the page opens: whose is which file? You stay on the file where you were.
void files_start_()
{
    judge_files(); if (owner_on >= owner_count) owner_on = 0; u64 was = file_on; u64 top_ = file_top; owner_files_();
    if (was < some_count) { file_on = was; file_top = top_; }
}

// files_draw: draw the page: the owners at the left with how much they have, and the files of the chosen one.
void files_draw()
{
    // At the left: the owners, each with how many files it has, and a bar for how much.
    empty_page(); ink = 255; top_line(); u8 t[300]; u8 b[40]; u64 left = 34; u64 much = 1;
    panel_title(8, 52, (u8 *)"WHOSE", (u8 *)"", left * 8);
    for (u64 i = 0; i < owner_count; i++) if (owner_size[i] > much) much = owner_size[i];
    for (u64 i = 0; i < owner_count; i++) {
        u64 y = 78 + i * 28; if (y + 26 > high - 130) break;
        t[0] = 0; add(t, owner_name(i)); spaces(t, 18); b[0] = 0; add_number(b, owner_files[i], 0);
        while (length(t) + length(b) < 23) add(t, (u8 *)" "); add(t, b); add(t, (u8 *)" files"); b[0] = 0;
        short_size(b, owner_size[i]); while (length(t) + length(b) < left) add(t, (u8 *)" "); add(t, b);
        spot(S_OWNER, i, 4, y - 4, left * 8 + 8, 28);
        row(4, y, t, left, i == owner_on && !files_side);
        if (i == owner_on && !files_side) gaze_at(144, y);
        if (i == owner_on && files_side) edge(4, y, left * 8 + 8, 16, 256);
        u64 w = root_of(owner_size[i]) * left * 8 / root_of(much); box(8, y + 19, w, 3);
        line(8, y + 20, 8 + left * 8, y + 20, 60);
    }
    // At the right: the files of the chosen owner. If the list is longer than the page, it moves along.
    u64 x = left * 8 + 36; u64 most = (wide_ - x - 12) / 8; if (most > 190) most = 190; u64 low = high - 20 - 11 * 16;
    u64 rows_ = (low - 82) / 16; b[0] = 0; add_number(b, some_count, 0);
    if (walk_full) add(b, (u8 *)" (not all of them fit in here)"); u64 name_w = 12;
    if (most > 68) name_w = most - 56;                     // (on a small screen the end of the line is cut off)
   
    panel_title(x + 4, 52, owner_name(owner_on), b, most * 8); if (file_on < file_top) file_top = file_on;
    if (file_on >= file_top + rows_) file_top = file_on - rows_ + 1;
    // Each file with its size, and who touched it last.
    for (u64 i = file_top; i < some_count && i < file_top + rows_; i++) {
        u64 f = file_at(some_files[i]); t[0] = 0; add(t, (u8 *)f);
        if (length(t) > name_w) { t[name_w - 2] = '.'; t[name_w - 1] = '.'; }
        spaces(t, name_w); b[0] = 0; short_size(b, get64(f + F_SIZE));
        while (length(t) + length(b) < name_w + 7) add(t, (u8 *)" "); add(t, b); add(t, (u8 *)"   ");
        u64 last = get64(f + F_LAST);
        if (last) {
            u64 h = heard_at(last - 1); u64 w = get64(h + E_WHEN); add_number(t, w / 1000000 % 100, 2); add(t, (u8 *)".");
            add_number(t, w / 100000000 % 100, 2); add(t, (u8 *)" "); add_number(t, w / 10000 % 100, 2); add(t, (u8 *)":");
            add_number(t, w / 100 % 100, 2); add(t, (u8 *)"  "); add(t, (u8 *)(h + E_WHO)); spaces(t, name_w + 32);
            add(t, (u8 *)" "); add(t, (u8 *)(h + E_DID));
        }
        
        spot(S_FILE, i, x, 76 + (i - file_top) * 16, most * 8 + 8, 16);
        row(x, 76 + (i - file_top) * 16, t, most, i == file_on && files_side);
        if (i == file_on && files_side) gaze_at(x + 300, 84 + (i - file_top) * 16);
    }
    // At the bottom: who was heard touching the chosen file.
    if (some_count) {
        u64 n = some_files[file_on]; u64 f = file_at(n); panel_title(x + 4, low, (u8 *)f, (u8 *)"", most * 8);
        u64 half = most * 62 / 100; u64 k = 0; u64 y = low + 24;
        for (u64 i = heard_count; i > 0 && k < 8;) {
            i--; if (file_of(heard_at(i)) != n) continue; one_heard(t, heard_at(i), half); words(x + 4, y + k * 16, t, half); k++;
        }
        if (!k) words(x + 4, y, (u8 *)"nobody was heard touching it", half);
        // And where the code speaks of it: the list that has it as a script, or a function with its name in it.
        u64 x2 = x + half * 8 + 28; words(x2, y, (u8 *)"In the code it's named by:", 40); k = 0;
        for (u64 i = 0; i < script_count; i++) if (same_file((u8 *)script_at(i), (u8 *)f)) for (u64 j = 0; j < LISTS
            && k < 7; j++) if (get64(script_at(i) + S_IN) >> j & 1) {
            k++; words(x2 + 16, y + k * 16, list_of(list_name(j)), 30);
        }
        for (u64 i = 0; i < def_count && k < 7; i++) {
            u64 *d = def_at(i); if (d[D_KIND] != K_FILE) continue; def_name(t, i); if (!same_file(t, (u8 *)f)) continue;
            for (u64 j = 0; j < tie_count && k < 7; j++) if (ties[j * 3 + 1] == i) {
                k++; def_name(t, ties[j * 3]); add(t, (u8 *)"()"); words(x2 + 16, y + k * 16, t, most - half - 6);
            }
        }
        if (!k) words(x2 + 16, y + 16, (u8 *)"nothing", 20);
    }
    bottom_line((u8 *)"up, down   right, Enter: its files   left: back   F2: open in Needle   Tab: borrowed   Esc: leave");
}
// files_key: 0 = it was for us.   1 = leave.   3 = open this file in Needle.
u64 files_key(u64 k, u64 rows_)
{
    u64 at_ = owner_on; u64 n = owner_count; if (files_side) { at_ = file_on; n = some_count; } u64 was = at_;
    if (!files_side) rows_ = 5;
    if (k == UP && at_ > 0) at_--;
    if (k == DOWN && at_ + 1 < n) at_++;
    if (k == PAGE_UP) { if (at_ > rows_) at_ = at_ - rows_; else at_ = 0; }
    if (k == PAGE_DOWN && n) { at_ = at_ + rows_; if (at_ >= n) at_ = n - 1; }
    if (k == HOME) at_ = 0;
    if (k == END && n) at_ = n - 1;
    if (at_ != was) { if (files_side) file_on = at_; else { owner_on = at_; owner_files_(); } return 0; }
    if ((k == RIGHT || k == 13) && some_count) files_side = 1;
    if (k == LEFT || k == 8) files_side = 0;
    if (k == ESC) { if (!files_side) return 1; files_side = 0; }
    if (k == F2 && some_count && files_side) return 3;
    return 0;
}
