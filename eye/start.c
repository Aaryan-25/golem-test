// eye/start.c: the start of Eye, and the keys
//
// While something moves it draws about 30 pictures a second. When nothing moves it only waits for a key, so the processor rests.
//
// EYE STAYS OPEN. Golem has to look on GitHub now and then, and one program can't work while another one does. So Eye calls
// Golem, at the place where Golem begins (eye_asks, golem/open/others.c), and the firmware's timer interrupts Golem again and
// again: then Eye draws one picture (busy_draw). It's the way Lantern does it (lantern/start/close.c). Eye closes only for
// something that needs the whole screen, and afterwards it comes back.

// The desk: the piece of memory that Golem and Eye share. (golem/open/program.c has the other half; the numbers must be the
// same.)
enum { DESK_WANTS = 8, DESK_WAIT = 16, DESK_TYPED = 24, DESK_LINE = 64, DESK_PLAY = 5200, DESK_UNDER = 5560 };
enum { WANTS_RUN = 1, WANTS_LOOK = 2, WANTS_NEEDLE = 4 };
enum { STATE_TOLD = 176 };  // in the ears, behind where you were: 1 = Eye only closed for a page of the guide
u8 *desk;

// Where you were, kept in the ears while Eye is closed.
// eye_remember: write down where you are, before Eye closes.
void eye_remember()
{
    u64 s = ears + EAR_STATE; put64(s, 1); put64(s + 8, eye_page); put64(s + 16, live_on); put64(s + 24, side);
    put64(s + 32, chosen); put64(s + 40, name_on); put64(s + 48, name_top);
    put64(s + 56, owner_on); put64(s + 64, files_side); put64(s + 72, file_on); put64(s + 80, file_top);
    copy((u8 *)s + 88, search, 40); put64(s + 136, eye_open_); put64(s + 144, look_x); put64(s + 152, look_y);
    put64(s + 160, eye_clock); put64(s + 168, rest_ms);
}
// eye_recall: go on where you were when Eye closed.
void eye_recall()
{
    u64 s = ears + EAR_STATE; if (!get64(s)) return;
    if (get64(s + STATE_TOLD)) { put64(s + STATE_TOLD, 0); put64(ears + EAR_PAGE, 0); }        // (you want your own page back)
    eye_page = get64(s + 8); live_on = get64(s + 16); side = get64(s + 24); u64 c = get64(s + 32); u64 on = get64(s + 40);
    u64 top_ = get64(s + 48);
    owner_on = get64(s + 56); files_side = get64(s + 64); file_on = get64(s + 72); file_top = get64(s + 80);
    copy(search, (u8 *)s + 88, 40);
    eye_open_ = get64(s + 136); look_x = get64(s + 144); look_y = get64(s + 152); eye_clock = get64(s + 160);
    rest_ms = get64(s + 168); if (eye_page == PAGE_TRAFFIC && !traffic_page()) eye_page = 0;
    if (eye_page == PAGE_WATCH && !watch_page()) eye_page = 0;
    if (eye_page == PAGE_FILM && !film_page()) eye_page = 0;
    // (the code was read anew: the numbers mean other names now, so begin at the first row, and that one stands in the middle)
    find_names(); if (c >= def_count) return;
    if (on < row_count) { name_on = on; name_top = top_; }
    if (row_count) choose_def(c);
}

u64 busy_timer, busy_now, busy_next, busy_in;               // see busy_draw
// eye_says: write on the desk what we want from Golem, and tidy up. The room stays.
u64 eye_says(u64 wants)
{
    put64((u64)desk + DESK_WANTS, wants); put64((u64)desk + DESK_TYPED, typed); room_keep(); draw_end(); color(NORMAL);
    ask(screen, 64, screen, 1, 0, 0, 0, 0);
    pointer_end(); give((u8 *)pairs); list_end(names_list); give((u8 *)users); give((u8 *)uses);
    list_end(some_list); give(about); list_end(marks_list);
    borrowed_end(); traffic_end(); film_end(); give((u8 *)home_x); give((u8 *)home_y);
    give(home_part); give(health_text); give((u8 *)watch);
    if (key_timer) ask(boot, 112, key_timer, 0, 0, 0, 0, 0);
    if (busy_timer) ask(boot, 112, busy_timer, 0, 0, 0, 0, 0);
    rest_end();
    files_end();                                          // (both parts of the pendrive)
    return 0;
}
// eye_lists: memory for the lists that Eye needs only while it's open. 0 = there isn't enough.
u64 eye_lists()
{
    pairs = (u64 *)take(RING_MOST * RING_MOST * 8); users = (u64 *)take(STRING_MOST * 8);
    uses = (u64 *)take(STRING_MOST * 8); about = take(2000); list_start(names_list, 8); list_start(some_list, 8);
    list_start(marks_list, 1); list_start(new_list, 8); list_start(size_list, 8); return pairs && users && uses && about;
}
// page_start: another page was opened: work out what stands on it.
void page_start()
{
    stale = 1; hide_w = 0;
    // Eye stays open for a long time now. So was something changed meanwhile? Then read it again, or the page would be old.
    if (eye_page == 1 && !rename_now && ears_changed(code_number, 1)) {
        read_code(); code_number = get64(ears + EAR_HEARD); chosen = 0; way_count = 0; side = 0; find_names();
        if (row_count) choose_def(names_[0]);
    }
    if (eye_page == 2 && ears_changed(files_number, 0)) { read_files(); files_number = get64(ears + EAR_HEARD); hear(); }
 if (eye_page == 0) live_start(); if (eye_page == 1) strings_start(); if (eye_page == 2) files_start_();
    if (eye_page == PAGE_BORROWED) borrowed_start();
    else if (eye_page == PAGE_TRAFFIC) traffic_start();
    else if (eye_page == PAGE_WATCH) watch_start_();
    else if (eye_page == PAGE_FILM) film_open();
    else if (eye_page > 2) health_start();
}

// one_picture: draw the page as it is now. What stands still is drawn once, into "under", and copied; what moves is drawn over
// it. 0 = nothing moves any more: the eye sleeps.
u64 last_picture;
u64 one_picture()
{
    u64 t = ticks(); u64 ms = (t - last_picture) / ticks_ms; if (ms > 100) ms = 100; last_picture = t;
    // (you point: the eye looks there)
    u64 gx = look_at_x; u64 gy = look_at_y;
    if (pointer_here()) {
        gaze_at(pointer_x, pointer_y); rest_ms = 0;
    }
    u64 awake = gaze_time(ms); gaze_at(gx, gy);
    u64 moving = 0;
    // (something got too old while you look at FILES: then "who touched it last" isn't true any more)
    if (eye_page == 2 && live_gone != get64(ears + EAR_GONE)) {
        live_gone = get64(ears + EAR_GONE); hear(); files_start_(); stale = 1;
    }
    if (eye_page == PAGE_TRAFFIC && traffic_news()) { stale = 1; moving = 1; }
    if (eye_page == PAGE_FILM && film_news()) moving = 1;
    if (eye_page && stale) {
        u8 *was = page; page = under; spot_count = 0;
        if (eye_page == 1 && rename_now) rename_draw();
        else if (eye_page == 1) strings_draw();
        else if (eye_page == 2) files_draw();
        else if (eye_page == PAGE_BORROWED) borrowed_draw();
        else if (eye_page == PAGE_TRAFFIC) traffic_draw();
        else if (eye_page == PAGE_WATCH) watch_draw();
        else if (eye_page == PAGE_FILM) film_draw();
        else health_draw();
        page = was; stale = 0;
    }
    if (eye_page == 0) moving = live_step(); else copy_page(page, under);
    ink = 255; if (eye_page == 1 && !rename_now) { strings_age++; strings_move(); }
    u64 h = hide_w; hide_w = 0;
    if (eye_page != 1 || row_count) gaze_draw();
    hide_w = h; pointer_page(); show_page();
    return moving || awake || pointer_here();
}
// busy_draw: the timer rang while Golem works for us: one more picture. Drawing never gets more than half of the time.
void busy_draw()
{
    if (!busy_now || busy_in || ticks() < busy_next) return;
    busy_in = 1; u64 t = ticks(); one_picture(); busy_next = ticks() + (ticks() - t); busy_in = 0;
}
// golem_look: nobody typed for a while: let Golem look on GitHub, while we stay open. 1 = Eye has to close for it: Golem is an
// older one that can't do this, or there's something that needs the whole screen. (A key ends the look, and then we get that
// key.)
u64 golem_look()
{
    u64 where = get64((u64)desk + DESK_UNDER); if (!where) return 1;
    if (!busy_timer) {
        if (ask(boot, 80, 0x80000200, 8, my_entry(), 0, (u64)&busy_timer, 0)) busy_timer = 0;
        else ask(boot, 88, busy_timer, 1, 300000, 0, 0, 0);
    }
    busy_next = 0; last_picture = ticks(); busy_now = 1; u64 r = call_other(where, ASKS_EYE); busy_now = 0; return r & 4;
}
// needle_line: the line Needle has to do: open this script at this line, or this file.
u64 needle_line()
{
    u8 *l = desk + DESK_LINE; l[0] = 0; add(l, (u8 *)"edit ");
    if (eye_page == PAGE_BORROWED) { add(l, borrowed_script()); return 1; }
    if (eye_page == 2) {
        u8 *f = (u8 *)file_at(some_files[file_on]); u64 n = length(f);
        if (n > 4 && (same(f + n - 4, (u8 *)".efi") || same(f + n - 4, (u8 *)".png") || same(f + n - 4, (u8 *)".bmp"))) return 0;
        add(l, f); return 1;
    }
    u64 *d = def_at(chosen); if (d[D_KIND] == K_FILE) return 0;
    add(l, (u8 *)script_at(d[D_SCRIPT])); add(l, (u8 *)" "); add_number(l, d[D_LINE], 0); return 1;
}
// owner_from_live: Enter on LIVE: the page FILES, with the one you're on chosen, if it owns files.
void owner_from_live()
{
    u8 t[24]; ear_text(t, ring_name(live_on - 1), 23); u64 n = length(t); if (n && t[n - 1] == '\\') t[n - 1] = 0;
    judge_files(); files_side = 0;
    for (u64 i = 0; i < owner_count; i++) if (same(owner_name(i), t)) { owner_on = i; files_side = 1; }
    if (same(t, (u8 *)"tasks") || same(t, (u8 *)"reports") || same(t, (u8 *)"update") || same(t, (u8 *)"task")
        || same(t, (u8 *)"report")) {
        owner_on = PROGRAMS; files_side = 1;
    }
}

// spot_click: a click. It says which key would have done the same, after going to that line. 0 = done, nothing more to do.
u64 spot_click()
{
    u64 *s = spot_under(); if (!s) { if (eye_page == 0 && live_on) { live_on = 0; live_under(); } return 0; }
    u64 w = s[0]; u64 n = s[1];
    if (w == S_PAGE) { if (n != eye_page) { eye_page = n; page_start(); } return 0; }
    if (w == S_RING) { if (live_on == n + 1) return 13; live_on = n + 1; live_back = 0; live_under(); return 0; }
    if (w == S_LIST) {
        if (!side && name_on == n) return 13;
        side = 0; name_on = n; way_count = 0; choose_def(names_[n]);
        return 0;
    }
    if (w == S_LIST + 1 || w == S_LIST + 2) {
        u64 l = w - S_LIST;
        if (side == l && side_on[l] == n) return 13;
        side = l; side_on[l] = n;
        return 0;
    }
    if (w == S_OWNER) {
        if (!files_side && owner_on == n) return 13;
        files_side = 0;
        if (owner_on != n) {
            owner_on = n; owner_files_();
        }
        return 0;
    }
    // (a file: the second click opens it in Needle)
    if (w == S_FILE) { if (files_side && file_on == n) return F2; files_side = 1; file_on = n; return 0; }
    if (w == S_BORROWED) borrowed_on = n;
    if (w == S_TRAFFIC) trf_on = n;
    if (w == S_SHELF) { trf_shelf = n; trf_top = 0; trf_on = 0; traffic_look(); }
    if (w == S_SEEN) wat_on = n;
    if (w == S_SEEN_KIND) { wat_shelf = n; wat_top = 0; wat_on = 0; }
    if (w == S_PART) health_on = n;
    return 0;
}
// tell_def: the line for a page about this piece of the code.
void tell_def(u8 *l, u64 i)
{
    u64 *d = def_at(i); u8 t[100]; if (d[D_KIND] == K_FILE) { def_name(t, i); add(l, (u8 *)"file "); add(l, t); return; }
    if (d[D_KIND] == K_SCRIPT) { add(l, (u8 *)"file "); add(l, (u8 *)script_at(d[D_SCRIPT])); return; }
    def_name(t, i); add(l, (u8 *)"name "); add(l, (u8 *)script_at(d[D_SCRIPT])); add(l, (u8 *)" "); add(l, t);
}
// spot_tell: the left button: the guide opens with a page about the thing under the pointer. Its line for Needle goes onto the
// desk. 0 = there's nothing under it.
u64 spot_tell()
{
    u64 *s = spot_under(); if (!s) { spot_click(); return 0; }
    u64 w = s[0]; u64 n = s[1]; u8 *l = desk + DESK_LINE; if (w != S_PAGE) spot_click();       // (you stand on it from now on)
    l[0] = 0; add(l, (u8 *)"guide eye:about:");
    if (w == S_RING) {
        // a program, a command, a folder, or a place on the internet
        u8 *t = ring_name(n); u64 k = length(t); if (ring_kind[n] == 2) add(l, (u8 *)"word net");
        else if (same(t, (u8 *)"the files")) add(l, (u8 *)"word files");
        else if (same(t, (u8 *)"all the code")) add(l, (u8 *)"word build");
        else if (k && t[k - 1] == '\\') { add(l, (u8 *)"file "); add(l, t); }
        else { add(l, (u8 *)"word "); add(l, t); }
    }
    else if (w == S_LIST) tell_def(l, names_[n]);
    else if (w == S_LIST + 1) tell_def(l, users[n]);
    else if (w == S_LIST + 2) tell_def(l, uses[n]);
    else if (w == S_OWNER) { add(l, (u8 *)"word "); add(l, owner_name(n)); }
    else if (w == S_FILE) { add(l, (u8 *)"file "); add(l, (u8 *)file_at(some_files[n])); }
    else if (w == S_BORROWED) { add(l, (u8 *)"file "); add(l, borrowed_script()); }
    else if (w == S_TRAFFIC || w == S_SHELF) add(l, (u8 *)"word traffic");
    else if (w == S_SEEN || w == S_SEEN_KIND) add(l, (u8 *)"word watch");
    else if (w == S_PART) { add(l, (u8 *)"part "); health_part(l + length(l), n); }
    else add(l, (u8 *)"word eye");
    return 1;
}
enum { EYE_TELLS = 1002 };                                 // (no key has this number)
// point_key: what the pointer did, as a key. 1000 = something happened, but it's no key. 0 = nothing.
u64 point_key(u64 ms)
{
    u64 k = pointer_look(ms); if (!k) return 0;
    if (rename_now) return 1000;                           // while you give a name: only keys
    if (k == P_UP) return UP; if (k == P_DOWN) return DOWN;
    // the left button tells about it, the right one goes to it and opens it (a second click used to do that)
    k = button(k); if (k == P_CLICK) { stale = 1; typed = 1; if (spot_tell()) return EYE_TELLS; }
    if (k == P_RIGHT) { stale = 1; typed = 1; k = spot_click(); if (!k) k = spot_click(); if (k) return k; }
    return 1000;
}
// quiet_key: nothing moves: wait for a key or the pointer, at most so long (0 = for ever). 1001 = there's news for LIVE.
u64 quiet_key(u64 most)
{
    if (play) { if (most) return key_within(most); return key(); }
    u64 time = 0;
    while (!most || time < most) {
        u64 k = key_within(60);
        if (!k) k = point_key(60);
        if (k) return k;
        // (something happened while the eye slept: it wakes)
        if (!eye_page && seen_number != get64(ears + EAR_HEARD)) return 1001;
        if (eye_page == PAGE_TRAFFIC && traffic_changed()) return 1001;
        if ((!eye_page || eye_page == 2) && live_gone != get64(ears + EAR_GONE)) return 1001;
        time = time + 60;
    }
    return 0;
}

// efi_main: here Eye begins, each time it is opened. First: is there really a desk, and are there ears? Then: read what isn't in
// the room yet, and go round: a picture, a key.
u64 efi_main(u64 handle, u64 table)
{
    // the timer rang while Golem works for us (busy_draw)
    if (busy_timer && handle == busy_timer) { busy_draw(); return 0; }
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88); screen_join();
    if (!files_start()) return 1;
    desk = (u8 *)get64(me + 56); if (get32(me + 48) < 8192 || !desk || !same_bytes(desk, (u8 *)"NEEDLE-1", 8)) return 1;
    if (get64((u64)desk + DESK_PLAY)) play = (u64)desk + DESK_PLAY;
    if (!draw_start() || !watch_start() || !room_start() || !eye_lists()) return 1;
    turn_start(); if (!gaze_start()) return 1;
    // (p_own: we draw the arrow ourselves, eye/look/point.c)
    ink = 255; ask(screen, 64, screen, 0, 0, 0, 0, 0); chosen = 0; p_own = 1;
    u64 fresh = !script_count || ears_changed(code_number, 1); u64 walk_ = fresh || !file_count || ears_changed(files_number, 0);
    if (fresh) {
        if (!script_count) { empty_page(); words(mid_x + 16, 16, (u8 *)"reading all the code ...", 40); show_page(); }
        read_code(); code_number = get64(ears + EAR_HEARD); if (get64(ears + EAR_STATE)) put64(ears + EAR_STATE + 32, NONE);
    }
    if (walk_) { read_files(); files_number = get64(ears + EAR_HEARD); }
    delete((u8 *)"eye\\trying"); alarm_clock(0);            // it works: the note may go, and the alarm clock too
    hear(); sums(); eye_recall(); u64 to_page = get64(ears + EAR_PAGE); put64(ears + EAR_PAGE, 0); if (to_page == 3) eye_page = 3;
    if (to_page == 1 && eye_page > 2) eye_page = 0;
    rename_cut();                                          // (was the power cut in the middle of another name?)
    // it was only closed for a moment: the eye is still there
    u64 back = get64(ears + EAR_STATE); page_start(); if (back) { moved = FLIGHT; was_w = eye_w; }
    if (eye_page == 0 && live_at < heard_count) rest_ms = 0;      // news wakes it
    last_picture = ticks(); u64 wait = get64((u64)desk + DESK_WAIT); u64 idle = 0; u64 moving = 1; typed = 0; u64 next = ticks();
    // (the note we just deleted isn't news)
    if (files_number < get64(ears + EAR_HEARD) && walk_) files_number = get64(ears + EAR_HEARD);
    while (1) {
        if (rename_now) wait = 0;                          // while you give a name, Eye isn't closed to look on GitHub
        else wait = get64((u64)desk + DESK_WAIT);
        if (play_over()) { eye_remember(); return eye_says(WANTS_LOOK); }
        u64 k = 0;
        if (moving) {                                      // the next picture, 33 thousandths of a second after the last one
            k = key_now(); if (!k) {
                moving = one_picture(); next = next + ticks_ms * 33; u64 t = ticks(); if (t > next + ticks_ms * 60) next = t;
                while (ticks() < next && !k) { k = key_now(); if (!k) pause(1); }
                if (!k) k = point_key(33);
                idle = idle + 33;
            }
        }
        else if (wait) { if (wait > idle) k = quiet_key(wait - idle); if (!k) idle = wait; }
        else k = quiet_key(0);
        if (!k && wait && idle >= wait) {                  // nobody typed for a while: Golem looks on GitHub
            if (play || golem_look()) { eye_remember(); return eye_says(WANTS_LOOK); }
            idle = 0; last_picture = ticks(); next = ticks(); moving = 1; continue;
        }
        if (!k) continue;
        if (k == 1001) { moving = 1; rest_ms = 0; last_picture = ticks(); next = ticks(); continue; }
        if (k == EYE_TELLS) { eye_remember(); put64(ears + EAR_STATE + STATE_TOLD, 1); return eye_says(WANTS_NEEDLE); }
        if (k == 1000) { if (!moving) { last_picture = ticks(); next = ticks(); } idle = 0; moving = 1; continue; }
        typed = 1; idle = 0; moving = 1; stale = 1; rest_ms = 0; last_picture = ticks(); next = ticks(); u64 does = 0;
        u64 rows_ = (high - 100) / 16;
        // the page for another name takes all keys. Afterwards the code is read again
        if (rename_now) {
            u64 build_ = rename_key(k);
            if (build_) {
                desk[DESK_LINE] = 0; add(desk + DESK_LINE, (u8 *)"build"); eye_remember(); return eye_says(WANTS_NEEDLE);
            }
            if (!rename_now && ears_changed(code_number, 1)) {
                u8 b[100]; copy(b, new_name_, 100); b[38] = 0; read_code(); code_number = get64(ears + EAR_HEARD); read_files();
                files_number = get64(ears + EAR_HEARD); hear(); way_count = 0; side = 0; copy(search, b, 38); search[38] = 0;
                for (u64 i = 0; search[i]; i++) search[i] = lower(search[i]); find_names();
                if (!row_count) { search[0] = 0; find_names(); }
            }
            continue;
        }
        if (eye_page == 3 || eye_page == 4) {              // the pages about this PC
            if (k == 9) { eye_page = 7 - eye_page; page_start(); continue; }
            does = health_key(k);
            if (does == 4) {
                desk[DESK_LINE] = 0; add(desk + DESK_LINE, (u8 *)"health test"); eye_remember(); return eye_says(WANTS_RUN);
            }
            if (does == 1) { desk[DESK_LINE] = 0; eye_page = 0; eye_remember(); return eye_says(WANTS_NEEDLE); }
            continue;
        }
        // Tab: LIVE, STRINGS, FILES, BORROWED, TRAFFIC if it's counted, WATCH and FILM if they're on, and round again
        if (k == 9) {
            if (eye_page == 2) eye_page = PAGE_BORROWED;
            else if (eye_page == PAGE_BORROWED && traffic_page()) eye_page = PAGE_TRAFFIC;
            else if ((eye_page == PAGE_BORROWED || eye_page == PAGE_TRAFFIC) && watch_page()) eye_page = PAGE_WATCH;
            else if (eye_page >= PAGE_BORROWED && eye_page != PAGE_FILM && film_page()) eye_page = PAGE_FILM;
            else if (eye_page >= PAGE_BORROWED) eye_page = 0; else eye_page++;
            page_start(); continue;
        }
        if (eye_page == 0) {
            if (k == ESC) does = 1; else does = live_key(k);
            if (does == 2) { if (live_on) { owner_from_live(); eye_page = 2; page_start(); } continue; }
        }
        else if (eye_page == 1) does = strings_key(k, rows_);
        else if (eye_page == PAGE_BORROWED) does = borrowed_key(k);
        else if (eye_page == PAGE_TRAFFIC) does = traffic_key(k);
        else if (eye_page == PAGE_WATCH) does = watch_key(k);
        else if (eye_page == PAGE_FILM) does = film_key(k);
        else does = files_key(k, rows_ - 12);
        // (look anew at the room that waits: Mantle does that, and then Golem opens Eye again: golem/open/others.c)
        if (does == 5) {
            desk[DESK_LINE] = 0; add(desk + DESK_LINE, (u8 *)"mantle watch sums"); eye_remember();
            return eye_says(WANTS_RUN);
        }
        if (does == 1) { desk[DESK_LINE] = 0; eye_remember(); return eye_says(WANTS_NEEDLE); }
        if (does == 3 && needle_line()) { eye_remember(); return eye_says(WANTS_NEEDLE); }
        if (does == 3) desk[DESK_LINE] = 0;
    }
}
