// lantern/start/act.c: doing what stands behind a word, a key or a line
// (It belongs to lantern/start/words.c, which says what all of it is about.)

// only_words: does this one only answer with words, though its first word stands among those that need the whole screen? Then
// Lantern stays open for it.
u64 only_words(u8 *line)
{
    return same(line, (u8 *)"health history") || same(line, (u8 *)"sleep look") || same(line, (u8 *)"sleep again")
        || same(line, (u8 *)"keys") || same(line, (u8 *)"keys again");
}
// needs_all: does this command need the whole screen, or does it close Golem? Then Lantern closes first, as it always did.
// (photo and task aren't among them any more: a photo is of Lantern itself, and task first only looks: see task_waits.)
u64 needs_all(u8 *line)
{
    if (only_words(line)) return !get64((u64)desk + DESK_CALL);
    u8 w[64]; first_word(line, w);
    u8 *t = (u8 *)" play eye health spider mantle room lantern needle restart off sleep keys token ";
    // (installing asks for a whole sentence. Only looking, and all the words of wifi, need nothing but a place for their answer.
    // token asks for a password: that is never typed on a page of Lantern's)
    u64 n = length(w);
    if (starts(line, (u8 *)"install s") || starts(line, (u8 *)"install p") || starts(line, (u8 *)"install c")) return 1;
    for (u64 i = 0; t[i]; i++) if (t[i] == ' ' && starts(t + i + 1, w) && t[i + 1 + n] == ' ') return 1;
    return !get64((u64)desk + DESK_CALL);
}
// task_waits: "task" was typed, and Golem has answered. Does a task wait? Then Golem only said so (task, carapace/github/task.c),
// because a task may need the whole screen: Lantern closes, and the same command asks, and runs it.
u64 task_waits() { return read_text && has(read_text, (u8 *)"task: one waits"); }
// golem_does: let Golem do this line. "short_": it was typed, so its answer appears beside the bar; else it gets a page. 1 =
// Lantern has to close now.
u64 golem_does(u8 *what, u64 short_)
{
    if (same(what, (u8 *)"wifi") || same(what, (u8 *)"wifi join")) return open_air();      // the page, instead of texts
    if (same(what, (u8 *)"blue")) return open_blue();
    u8 *line = desk + DESK_LINE; if (line != what) copy(line, what, length(what) + 1);
    if (same(line, (u8 *)"photo")) short_ = 1;             // (that says one line: no page for it, also from a menu of yours)
    answer_off(); say_all(); busy(line); put64(room + ROOM_ANSWER, short_ && answer_beside());
    if (needs_all(line)) { lantern_says(WANTS_RUN); return 1; }
    u64 task_ = same(what, (u8 *)"task"); u64 r = golem_call(1); page_load(desk);
    if (r & 2) wipe();
    if (task_ && task_waits()) {
        copy(line, (u8 *)"task", 5); put64(room + ROOM_ANSWER, 0); lantern_says(WANTS_RUN);
        return 1;
    }
    if (r & 4) { lantern_says(WANTS_AGAIN); return 1; }
    if (!read_text) { say_all(); return 0; }
    // (it asked you something meanwhile: then a page is open already, and the rest of it goes there too)
    if (short_ && answer_beside() && !panel && !read_asks) { answer_take(); say_all(); return 0; }
    open_page(); return 0;
}
// golem_calls: Golem calls us while it works: it needs a yes or no (1), or the plain screen (2).
u64 golem_calls(u64 what)
{
    u64 was = busy_now; busy_now = 0; if (what != ASK_YES) return 0;
    page_load(desk); still = 0; last_draw = ticks(); next_picture = last_draw; open_page(); u64 good = 0;
    while (1) {
        if (play_over()) break;
        u64 k = picture_key(); if (!k) { draw(); continue; }
        if (lower(k) == 'y') { good = 1; break; }
        if (lower(k) == 'n' || k == ESC) break;
        u64 top = read_top; if (k == UP && top) page_go(top - 1);
        if (k == DOWN) page_go(top + 1);
        if (k == PAGE_UP) { if (top > page_high()) page_go(top - page_high()); else page_go(0); }
        if (k == PAGE_DOWN) page_go(top + page_high());
        if (top != read_top) say_all();
    }
    say(rows - 2, (u8 *)"", ink_plain()); say(rows - 1, (u8 *)"one moment ...", ink_plain());
    busy_next = 0; busy_now = was;
    return good;
}

void find_open(u64 letter); void find_fill(u8 *t); void find_new(u64 list_too);      // further down
// act: do what stands behind a word, a key or a line of the settings. 1 = Lantern has to close now (everything is written down).
u64 act(u8 *does_)
{
    u8 does[200]; put_text(does, does_, 190); u64 c = does[0]; if (!c || c == '-') return 0;
    if (look_ring) ring_start(lamp_x / 16, lamp_y / 16);
    // > goes to another menu.
    if (c == '>') {
        u64 m = menu_find(does + 1);
        if (m == 99) {
            trouble[0] = 0; add(trouble, (u8 *)"lantern.txt has no menu with this name: ");
            put_text(trouble + length(trouble), does + 1, 60); say_all();
        } else open_menu(m, 0);
        return 0;
    }
    // = opens the settings, maybe at the one with this key.
    if (c == '=') { if (does[1]) open_setting(does + 1); else open_board(0, 0, 0); return 0; }
    // INFO: the guide. Needle shows it, and Esc there comes back here
    if (starts(does, (u8 *)"@info")) { leave((u8 *)"guide"); return 1; }
    if (same(does, (u8 *)"wifi join")) { leave(does); return 1; }      // (typed: it needs the whole screen, for its list)
    if (same(does, (u8 *)"@eye")) { open_eye(); return 0; }
    if (same(does, (u8 *)"@notice")) { notice((u8 *)"something small happened"); say_all(); return 0; }
    if (starts(does, (u8 *)"@feel ")) {                    // Matsya feels this
        u64 f = feel_find(does + 6); 
        if (f < FEELINGS) {
            matsya_feel(f); if (look_picture == FACE_MATSYA) return 0;
            him_waits = 1; trouble[0] = 0;
            if (look_choice == FACE_EACH) add(trouble, (u8 *)"he feels it, and shows it when you come to him: SIMPLE TRICK");
            else add(trouble, (u8 *)"he feels it, but he isn't here: SETTINGS, LOOK, EYE, Picture brings him");
            say_all(); return 0;
        }
        trouble[0] = 0; add(trouble, (u8 *)"he doesn't know this feeling: "); put_text(trouble + length(trouble), does + 6, 40);
        say_all(); return 0;
    }
    if (same(does, (u8 *)"@turn")) { turn(); return 0; }
    if (starts(does, (u8 *)"@alert ")) {
        u8 w[24]; put_text(w, does + 7, 20);
        for (u64 i = 0; w[i]; i++) if (w[i] >= 'a' && w[i] <= 'z') w[i] = (u8)(w[i] - 32);
        copy(spider_words, w, 24);
        return 0;
    }
    if (same(does, (u8 *)"%stay")) {
        if (exists((u8 *)"golem\\stay")) delete((u8 *)"golem\\stay");
        else write_file((u8 *)"golem\\stay", (u8 *)"stay in Needle\n", 15);
        say_all();
        return 0;
    }
    // the word NEEDLE: the screen where you type. Esc there brings Lantern back
    if (c == '!' && !does[1]) { leave((u8 *)""); return 1; }
    if (same(does, (u8 *)"!last")) {  // go on with the text you had open last (Needle keeps a list of them); there's none: type
        // edit without a name: open the text you had last. If there's none, ask which one.
        u8 *t = read_file((u8 *)"extensions\\places.txt"); u8 l[200]; l[0] = 0;
        add(l, (u8 *)"edit ");
        if (t) {
            u64 n = 0;
            while (t[n] && t[n] != '|' && t[n] != '\n' && t[n] != 13 && n < 150) {
                l[5 + n] = t[n]; n++;
            }
            while (n && l[4 + n] == ' ') n--;
            l[5 + n] = 0;
        }
        give(t);
        if (l[5] && exists(l + 5)) { leave(l); return 1; }
        find_open(0); return 0;
    }
    // ! means: close Lantern and do this, because it needs the whole screen.
    if (c == '!') { leave(does + 1); return 1; }
    // A few things that Lantern does itself.
    if (same(does, (u8 *)"flip")) {
        set_put((u8 *)"face", 1 - look_face); look_keep();
        if (face_now() != look_face) copy(desk + DESK_NOTE, (u8 *)"online: always white. Without internet it's black again", 56);
        set_face(face_now()); say_all();
        return 0;
    }
    if (same(does, (u8 *)"@auto") || same(does, (u8 *)"%auto")) {
        if (auto_is_off()) delete((u8 *)"golem\\auto-off"); else write_file((u8 *)"golem\\auto-off", (u8 *)"off\n", 4);
        if (panel == PANEL_SETTINGS) board_look();
        if (panel) say_all(); else open_menu(menu_now, on);
        return 0;
    }
    // Deleting asks first.
    if (!sure && starts(does, (u8 *)"@drop ") && length(does) < 70) {
        sure = 1; copy(sure_does, does, length(does) + 1); say_all();
        return 0;
    }
    if (starts(does, (u8 *)"@may ") || starts(does, (u8 *)"@drop ") || starts(does, (u8 *)"@new ")) {
        // your rooms (lantern/menu/rooms.c)
        u64 m = rooms_do(does); sure = 0; pool_size = 0; if (m == 99) say_all(); else open_menu(m, rooms_on); return 0;
    }
    if (same(does, (u8 *)"%wifi")) return open_air();
    if (same(does, (u8 *)"%blue")) return open_blue();
    if (same(does, (u8 *)"%saves")) return open_saves();
    if (same(does, (u8 *)"%edit")) {
        if (!exists(menu_file())) config_write();
        leave((u8 *)"edit lantern/lantern.txt");
        return 1;
    }
    if (same(does, (u8 *)"%back")) {
        delete((u8 *)"lantern\\lantern-old.txt"); rename(menu_file(), (u8 *)"lantern-old.txt");
        menu_load(); look_save(); open_board(0, 0, 0);
        return 0;
    }
    // it wants to know something first: you type it in the box
    if (c == '?') {
        find_open(0); find_fill(does + 1);
        if (searching && find_size) {
            if (find[find_size - 1] != ' ') {
                find[find_size] = ' '; find_size++;
            }
            find_new(1);
        }
        return 0;
    }
    // ask first
    if (!sure && (same(does, (u8 *)"off") || same(does, (u8 *)"restart"))) {
        matsya_when(WHEN_OFF); sure = 1; copy(sure_does, does, length(does) + 1); say_all();
        return 0;
    }
    return golem_does(does, 0);
}
