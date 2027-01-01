// needle/extensions/try.c: building and trying an extension while its script is open
// (It belongs to needle/extensions/live.c, which says what all of it is about.)

// live_build: save, and build what was changed: this extension, if that's what is open, or else everything that was changed. If
// there's a mistake, it offers to go there.
void live_build()
{
    if (live_changed) live_save();
    if (live_changed) return;
    pick_drawn = 0; clear(); live_all = 1; mistake = 0; u8 n[60]; u64 k = 0;
    if (same_bytes(live_file, (u8 *)"extensions", 10) && ends(live_file, (u8 *)".c") && length(live_file) < 48) {
        while (live_file[11 + k] && live_file[11 + k] != '.') { n[k] = live_file[11 + k]; k++; }
        n[k] = 0;
        if (ext_name(n)) {
            show((u8 *)"Building "); show(n); show((u8 *)": ");
            if (ext_build(n)) { live_reload = 1; show_line((u8 *)"It's on, and works from now."); }
        }
    } else if (build((u8 *)"")) { live_built = 1; show_line((u8 *)"It's used as soon as you leave this text."); }
    if (mistake) {
        show((u8 *)"\n any key: go to the mistake   Esc: back to where you were ");
        if (key() != ESC) live_go_to(script_name, mistake_row);
    }
    else wait_key();
}

// live_try: one of them asked for a quiet run (please_try): build the open text, if it's an extension that is on, and run it.
// What it shows goes onto a page of ours, and from there to the one that asked. The text you have open can't be changed by it:
// it's told that there is none.
u64 live_once(u64 i, u64 when, u64 what, u64 deep);
u64 live_tried;                                            // what it said, as long as it's being handed over
void live_try(u64 i, u64 deep)
{
    u8 n[60]; u64 k = 0; u8 *name = live_file; u8 *kept_page_ = page_text; u64 kept_n = page_length;
    u64 kept_on = page_on; page_begin();
    if (!page_text) {
        page_text = kept_page_;
        return;
    }
    if (lower(name[0]) == 'e' && same_bytes(name + 1, (u8 *)"xtensions", 9) && ends(name, (u8 *)".c") && length(name) < 48) {
        while (name[11 + k] && name[11 + k] != '.') {
            n[k] = name[11 + k]; k++;
        }
    }
    n[k] = 0; u64 x = 0; if (k) x = ext_find(n);
    if (!x) show_line((u8 *)"Only extensions can run here:\nfiles in the folder extensions.");
    else if (!ext_is_on[x]) show_line((u8 *)"This one is off. Build it once\n(F9), then it runs here each\ntime you save.");
    else {
        u64 good = ext_build(n); if (good) page_length = 0;  // (when it's built, nobody needs the size)
        if (good && !ext_command[x]) {
            show_line((u8 *)"Built. It works while a text is\nopen, so look at your text.");
            live_reload = 1;
        }
        if (good && ext_command[x]) {
            u64 a = at; u64 l = text_length; u8 *t = text; editing = 0; text = 0; text_length = 0;
            at = 0; u8 go[210]; copy(go, go_name, 210); u64 gl = go_line;
            ext_run(n, (u8 *)""); editing = 1; text = t; text_length = l; at = a; copy(go_name, go, 210); go_line = gl;
        }
    }
    if (page_text) { if (page_length >= RECORD_SIZE) page_length = RECORD_SIZE - 1; page_text[page_length] = 0; }
    live_tried = (u64)page_text; if (!live_tried) live_tried = (u64)"It needed the whole screen.";
    u8 *mine = page_text; page_text = 0; live_once(i, WHEN_ANSWER, 1, deep + 1); live_tried = 0;
    give(mine); page_text = kept_page_; page_length = kept_n; page_on = kept_on; live_all = 1;
}
