// lantern/start/start.c: the start of Lantern, and the keys
// (It belongs to lantern/start/words.c, which says what all of it is about.)

// efi_main: here Lantern begins, each time it is opened.
u64 efi_main(u64 handle, u64 table)
{
    if (busy_timer && handle == busy_timer) { busy_draw(); return 0; }  // not a start at all: the timer (see WHILE GOLEM WORKS)
    if (handle == CALLED) return golem_calls(table);       // or Golem
    self = handle; system_table = table; boot = get64(table + 96); runtime = get64(table + 88); screen_join();
    if (!files_start()) return 1;
    desk = (u8 *)get64(me + 56);
    if (get32(me + 48) < 8192 || !desk || !same_bytes(desk, (u8 *)"NEEDLE-1", 8) || !get64((u64)desk + DESK_ROOM)) return 1;
    if (get64((u64)desk + DESK_PLAY)) play = (u64)desk + DESK_PLAY;
    p_looks = P_LANTERN; if (!pixels_start() || !menu_load() || !watch_start() || !shadow_start()) return 1;
    look_load(); lamp_start(); ask(screen, 64, screen, 0, 0, 0, 0, 0);       // no blinking cursor in the sand
    page_load(desk); put64((u64)desk + DESK_KNOWS, 1);     // (Golem: this Lantern can show pages)
    u64 memory = get64((u64)desk + DESK_ROOM); u64 there = sand_start(memory);
    if (!exists((u8 *)"lantern\\speed.txt")) speed_state = 0; else speed_state = 2 * there;
    spider_words = (u8 *)(room + ROOM_ALERT); turn_start(); dice = ticks() | 1;
    u64 back = there && !get64(room + ROOM_LEFT);          // were we only closed for a moment?
    // a room waits: its last picture lies behind the sand
    paper = face_now(); if (get64((u64)desk + DESK_WAITING_)) behind_look(get64((u64)desk + DESK_BEHIND));
    if (back && !paper && !behind) {  // the thin edges beside the sand may still have something of another program
        paper = 0; set_shades(); u64 end = left_ + fine_wide * pair; if (left_) hand_over_(2, 0, 0, left_, screen_high);
        if (end < screen_wide) hand_over_(2, end, 0, screen_wide - end, screen_high);
    } else set_face(face_now());
    u64 gone = 0;                                          // 1 = the page that was open isn't there any more
    if (back) {
        menu_now = get64(room + ROOM_MENU); on = get64(room + ROOM_ON);
        still = get64(room + ROOM_STILL); keys_seen = get64(room + ROOM_KEYS);
        panel = get64(room + ROOM_PANEL); line_on = get64(room + ROOM_LINE); set_tab = get64(room + ROOM_TAB);
        asleep = get64(room + ROOM_IDLE);
        from_panel = get64(room + ROOM_FROM); from_menu = get64(room + ROOM_FROM + 8);
        from_on = get64(room + ROOM_FROM + 16); from_line = get64(room + ROOM_FROM + 24);
        if (panel == PANEL_PAGE) {
            menu_place(); page_count(); page_go(get64(room + ROOM_TOP));
            if (get64((u64)desk + DESK_PAGE_NEW)) page_go(0);
            if (!read_text) {
                gone = 1; panel = 0; menu_now = from_menu; on = from_on;
                if (from_panel) {
                    menu_now = 0; on = 0;
                }
            }
        }
        if (panel == PANEL_BLUE) { panel = 0; open_home((u8 *)"%blue"); }      // (what it had heard is gone: back to its word)
        if (panel == PANEL_SAVES) { panel = 0; open_home((u8 *)"%saves"); }    // (and there may be other saves now)
        if (!menu_row(menu_now, 0)) { menu_now = 0; on = 0; }
        if (!panel) word_again();
        eye_on = get64(room + ROOM_EYE); marks_clock = 5000;
        if (panel == PANEL_EYE) {
            eye_room();
            if (eye_count) {
                eye_place(); eye_part = 1; eye_clock = 2000; eye_open_ = 256;
            } else panel = 0;
        }
        // (menu_dots: so the shadows know where the words stand. The sand itself is there already)
        if (panel != PANEL_EYE) {
            peek_on = 0;
            if (!asleep) peek_on = peek_make();
            menu_place(); eye_clock = 2000; eye_open_ = 256;
            if (!asleep) menu_dots(look_mark);
        }
        lamp_x = lamp_to_x() * 16; lamp_y = lamp_to_y() * 16; 
        say_all();
    }
    // it's new, or you left it: the words gather out of the sand, slowly this once
    else {
        put64(room + ROOM_LEFT, 0); spider_words[0] = 0; lamp_x = wide_ * 8; lamp_y = 0;
        u64 usual = flight_time;
        if (flight_time) flight_time = 1920;
        // (the PC was just switched on: first only the eye. But if there's something to tell, or SETTINGS was asked for, all at
        // once)
        u64 told_ = (read_text && get64((u64)desk + DESK_PAGE_NEW)) || get64((u64)desk + DESK_PLACE);
        if (there || told_ || !wake_begin()) open_menu(0, 0);
        flight_time = usual; matsya_when(WHEN_OPEN);
        him_waits = 1;                                     // (he greets you when you come to him)
    }
    // (the first picture goes over all lines of text, so write them again)
    draw(); news(); u64 fresh = read_text && get64((u64)desk + DESK_PAGE_NEW);
    if (fresh && get64(room + ROOM_ANSWER) && !panel && !read_asks) { answer_take(); say_all(); }
    else if (fresh) open_page();
    // (the sand still lies in the shape of the page that is gone: without this it lay over the menu, and the eye was missing)
    else if (gone) { wipe(); open_menu(menu_now, on); }
    else if (back) say_all();
    put64(room + ROOM_ANSWER, 0);
    // "settings" was typed on the screen where you type: the same page as from here
    if (get64((u64)desk + DESK_PLACE)) {
        put64((u64)desk + DESK_PLACE, 0); asleep = 0; lamp_on = look_lamp; still = 0; open_board(0, 0, 0);
    }
    delete((u8 *)"lantern\\trying"); alarm_clock(0);        // it works: the note may go, and the alarm clock too

    // idle: thousandths of a second without a key
    history = desk + DESK_HISTORY; older_read(); wait_long = get64((u64)desk + DESK_WAIT);
    u64 idle = 0; u64 moving = 1; typed = 0; u64 last_key = ticks();
    // Golem on a pendrive of its own: is it pulled out? Then close at once, so that a room that waits is saved. Resting, it looks
    // once a second, and not only when half a minute is over.
    u64 stick = ears && get64(ears + EAR_PC);
    while (1) {
        if (stick && get64(ears + EAR_PULLED)) return lantern_says(WANTS_AGAIN);
        // SLEEP AFTER so many minutes without a key (a setting; 0 = never). ticks_picture is a 30th of a second.
        if (sleep_minutes && !play && (ticks() - last_key) / ticks_picture / 1800 >= sleep_minutes) {
            copy(desk + DESK_LINE, (u8 *)"sleep", 6); lantern_says(WANTS_RUN); return 0;
        }
        u64 k = 0; u64 resting = still > rest_after(); if (play_over()) return lantern_says(WANTS_LOOK);      // a test has ended
        if (resting && !moving) {                          // everything lies still: only wait
            if (wait_long && !air_types && !(searching && find_size)) {
                u64 most = 0; if (wait_long > idle) most = wait_long - idle;
                u64 part = stick && most > 1000; if (part) most = 1000;
                if (most) k = pointer_wait(most);
                if (!k && part) { idle = idle + 1000; continue; }
                if (!k) {
                    if (golem_look()) return lantern_says(WANTS_LOOK); pig_again();
                    idle = 0; moving = 1; continue;
                }
            } else {
                u64 most = 0;
                if (sleep_minutes) most = 30000;
                if (stick) most = 1000;
                k = pointer_wait(most);
                if (!k) continue;
            }
        } else {
            k = picture_key();
            if (!k) {
                moving = draw(); if (!resting) speed_note(); still++; idle = idle + 33 + 33 * resting;
                if (wakes) { if (ticks() > wakes) wake_up(); continue; }
                // the idle screen
                if (still == rest_after() && look_idle && !panel && !searching) {
                    asleep = 1; shadow_none();
                    if (picture_size || look_mark) let_words_go(1); else {
                        peek_on = 0; menu_place();
                        if (form_start()) {
                            picture_dots();
                            if (new_count) form(); else let_words_go(0);
                        }
                    }
                    say_all();
                }
                if (wait_long && idle >= wait_long && !air_types && !(searching && find_size)) {
                    if (golem_look()) return lantern_says(WANTS_LOOK); pig_again();
                    idle = 0;
                }
                continue;
            }
        }
        if (k >= P_CLICK) {                                // the pointer
            // (asleep: it only wakes Lantern, like any key)
            typed = 1; idle = 0; moving = 1; still = 0; last_key = ticks();
            if (asleep && !wakes) k = 1; else {
                if (wakes) { wake_up(); continue; }
                k = point(k);
                if (!k) continue;
                if (k == POINT_LEAVES) return 0;
            }
        }
        typed = 1; still = 0; idle = 0; keys_seen++; last_key = ticks();
        pond_touched = 1;                                  // (the koi's water feels every key: lantern/avatar/pond.c)
        if (k == ESC) keys_seen = 0;
        if (keys_seen == keys_known + 1 && !panel && !searching && !asleep) say(rows - 1, (u8 *)"", ink_plain());
        moving = 1; alert_away(); u8 *note = desk + DESK_NOTE; u64 told = note[0] || trouble[0];
        note[0] = 0; trouble[0] = 0;
        // the first key only wakes it. But a letter isn't lost: it opens the bar
        if (asleep) {
            sure = 0; add(trouble, spider_why); spider_why[0] = 0;
            if (wakes) wake_up(); else { asleep = 0; lamp_on = look_lamp; open_menu(menu_now, on); }
            if (k > 32 && k < 127) {
                if (k == '/') k = 0;
                find_open(k);
            }
            continue;
        }
        spider_why[0] = 0; if (told) say_all();
        // y does it, anything else doesn't
        if (sure) { if (lower(k) == 'y' && act(sure_does)) return 0; sure = 0; say_all(); continue; }
        // Ctrl+E: Needle's menu, from here too
        if (k == 5 && !air_types && !(panel == PANEL_PAGE && read_asks)) {
            if (panel == PANEL_SETTINGS) look_keep();
            leave((u8 *)"menu");
            return 0;
        }
        // ---- the pages WI-FI, BLUETOOTH and SAVES
        if (panel == PANEL_AIR && (air_types || air_drops || !(k > 32 && k < 127))) { if (air_key(k)) return 0; continue; }
        if (panel == PANEL_BLUE && (blue_drops || !(k > 32 && k < 127))) { if (blue_key(k)) return 0; continue; }
        if (panel == PANEL_SAVES && (saved_types || saved_asks || !(k > 32 && k < 127))) { if (saves_key(k)) return 0; continue; }
        if (panel && !read_asks && k > 32 && k < 127) {
            // you just type, whatever page you're on: it closes, and the letter stands in the box
            if (panel == PANEL_SETTINGS) {
                // q and e: the tab before, and the next one. Every other letter begins to look for a setting
                if (k == 'q' || k == 'e') { open_board((set_tab + TABS + 2 * (k == 'e') - 1) % TABS, 0, 0); continue; }
                look_keep(); from_on = on; from_line = line_on; letter_from_board = 1; panel = 0; wipe();
            }
            if (panel == PANEL_PAGE) close_page();
            if (panel || letter_from_board) open_menu(0, 0);
            if (k == '/') k = 0;
            find_open(k); continue;
        }
        if (panel == PANEL_EYE) {                          // ---- the eye
            if (k == UP) { if (eye_on > 0) eye_on--; else eye_on = eye_count - 1; }
            if (k == DOWN) { eye_on++; if (eye_on >= eye_count) eye_on = 0; }
            if (k == PAGE_UP) { if (eye_on > 10) eye_on = eye_on - 10; else eye_on = 0; }
            if (k == PAGE_DOWN) { eye_on = eye_on + 10; if (eye_on >= eye_count) eye_on = eye_count - 1; }
            if (k == 13 || k == RIGHT) {
                u8 l[80]; l[0] = 0; add(l, (u8 *)"edit "); add(l, eye_name(eye_on)); leave(l);
                return 0;
            }
            if (k == 9) { if (act((u8 *)"eye")) return 0; continue; }
            if (k == ESC || k == 8 || k == LEFT) { open_home((u8 *)"@eye"); continue; }
            eye_words(); continue;
        }
        if (panel == PANEL_PAGE) {                         // ---- a page
            if (read_asks && (lower(k) == 'y' || lower(k) == 'n' || k == ESC || k == 8)) {
                say(rows - 2, (u8 *)"", ink_plain());
                say(rows - 1, (u8 *)"one moment ...", ink_plain());
                if (lower(k) == 'y') return lantern_says(WANTS_YES);
                return lantern_says(WANTS_NO);
            }
            u64 top = read_top; if (k == UP && top) page_go(top - 1);
            if (k == DOWN) page_go(top + 1);
            if (k == PAGE_UP) { if (top > page_high()) page_go(top - page_high()); else page_go(0); }
            if (k == PAGE_DOWN || k == ' ') page_go(top + page_high());
            if (k == HOME) page_go(0);
            if (k == END) page_go(read_count);
            if (top != read_top) say_all(); else if (!read_asks && (k == ESC || k == 8 || k == LEFT || k == 13)) close_page();
            continue;
        }
        if (searching) { if (find_key(k)) return 0; continue; }      // ---- the bar
        if (panel) {                                       // ---- the settings
            if (k == UP || k == DOWN) { board_step(k == DOWN); continue; }
            u64 pages = tab_pages(set_tab);
            if (k == PAGE_DOWN || k == 9) { board_go((on + 1) % pages, 0); continue; }
            if (k == PAGE_UP) { board_go((on + pages - 1) % pages, 0); continue; }
            if (k == ESC || k == 8) { look_keep(); open_home((u8 *)"="); continue; }
            if (!board_rows()) continue;
            u64 s = board_set();
            if (!set_wears(s)) {                           // something to do: its order, as it stands in the menu
                if (k != 13 || set_kind(s) == 'i') continue;
                u8 what[260]; set_piece(what, s, 7); look_keep(); if (what[0] != '%' && what[0] != '=') open_home((u8 *)"=");
                if (act(what)) return 0;
                continue;
            }
            if (k != LEFT && k != RIGHT && k != 13 && k != DELETE) continue;
            u64 how_ = 1; if (k == LEFT) how_ = 0; if (k == DELETE) how_ = 2;
            u64 r = set_change(s, how_);
            if (r == 1) {                                  // another number of grains: all sand is new
                put64(room + ROOM_MARK, 0); sand_start(memory); panel = 0; open_board(set_tab, on, line_on); continue;
            }
            if (r == 2) {
                // an order for Lantern itself, or for Golem: it does it quietly, and the page stays
                if (set_order[0] == '?' || set_order[0] == '@' || set_order[0] == '!') {
                    if (set_order[0] != '@') { look_keep(); open_home((u8 *)"="); }
                    if (act(set_order)) return 0;
                    continue;
                }
                if (air_golem(set_order, (u8 *)"one moment ...")) return 0;
                board_look();
            }
            if (paper != face_now()) { set_face(face_now()); fill((u8 *)board_print, 0, BOARD_LINES * 8); }
            say_all(); continue;
        }
        // ---- the menu. But first an answer that stands beside the box: page up and down scroll it, Esc takes it away
        if (answer_key(k)) { say_all(); continue; }
        if (k == ESC && answer_on) { answer_off(); say_all(); continue; }
        u64 n = menu_count(menu_now); u64 was = on;
        if (k == UP) { if (on > 0) on--; else on = n - 1; }
        if (k == DOWN) { on++; if (on >= n) on = 0; }
        if (!n) continue;
        if (on != was) { u64 to = on; on = was; go_to(to); }
        if (k == ESC || k == 8 || k == LEFT) {
            if (menu_now) {                                // back, onto the word that brought us here
                menu_up(menu_now); open_menu(up_menu, up_word);
            } else say_all();                              // (Esc: the line with the keys comes back)
        }
        if (k == 13 || k == RIGHT) { menu_row(menu_now, on); if (act(row_does)) return 0; }
        if (k >= 32 && k < 127) { if (k == ' ' || k == '/') k = 0; find_open(k); }      // any letter opens the bar
    }
}
