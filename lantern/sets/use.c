// lantern/sets/use.c: making the settings real, and writing the two files
// (It belongs to lantern/sets/file.c, which says what all of it is about.)

// ---- Making them real
u64 start_alone, start_with;  // how many seconds alone; 0 the eye, 1 the pig, 2 Matsya (lantern/start/wake.c)
// look_use: hand every number to the piece of Lantern that works with it. (By its key. A new setting of Lantern's own gets a line
// here.)
void look_use()
{
    look_face = set_num((u8 *)"face"); look_online = set_num((u8 *)"online-white"); look_lamp = set_num((u8 *)"lamp");
    look_mark = set_num((u8 *)"diamond"); look_grains = set_num((u8 *)"sand"); look_drift = set_num((u8 *)"drift");
    look_dust = set_num((u8 *)"dust"); look_speed = set_num((u8 *)"flight"); look_ring = set_num((u8 *)"ring");
    look_motion = set_num((u8 *)"movement"); look_choice = set_num((u8 *)"picture"); look_lines = set_num((u8 *)"fine-lines");
    look_rest = set_num((u8 *)"rests-after"); look_idle = set_num((u8 *)"then-words");
    // the light, the shadows and the floor
    look_floor = set_num((u8 *)"floor"); look_shadows = set_num((u8 *)"shadows");
    shadow_part = 64 << set_num((u8 *)"shadow-long");
    u64 far_ = 220; u64 v = set_num((u8 *)"light-far"); if (v == 1) far_ = 330; if (v == 2) far_ = 420; light_reaches(far_);
    // who comes first when the PC was switched on, and how long alone (lantern/start/wake.c)
    start_alone = set_num((u8 *)"start-alone"); start_with = set_num((u8 *)"start-with");
    // the eye
    look_eye_words = set_num((u8 *)"eye-words"); look_eye_names = set_num((u8 *)"eye-names");
    look_eye_photos = set_num((u8 *)"eye-photos");
    // Matsya, and what he feels when something happens
    look_form = set_num((u8 *)"him-form"); look_him_size = set_num((u8 *)"him-size"); look_him_place = set_num((u8 *)"him-place");
    look_him_speed = set_num((u8 *)"him-speed"); look_him_ring = set_num((u8 *)"him-ring");
    look_him_feels = set_num((u8 *)"him-feels");
    // the koi's pond
    look_koi_where = set_num((u8 *)"koi-where"); look_koi_friends = set_num((u8 *)"koi-friends");
    look_koi_leaves = set_num((u8 *)"koi-leaves"); look_koi_ink = set_num((u8 *)"koi-ink");
    look_koi_rings = set_num((u8 *)"koi-rings"); look_koi_belly = set_num((u8 *)"koi-belly");
    look_pig_speed = set_num((u8 *)"pig-speed"); look_pig_ring = set_num((u8 *)"pig-ring");
    feel_when[0] = set_num((u8 *)"him-open");
    feel_when[1] = set_num((u8 *)"him-work");
    feel_when[2] = set_num((u8 *)"him-new");
    feel_when[3] = set_num((u8 *)"him-failed");
    feel_when[4] = set_num((u8 *)"him-online");
    feel_when[5] = set_num((u8 *)"him-offline");
    feel_when[6] = set_num((u8 *)"him-battery");
    feel_when[7] = set_num((u8 *)"him-answer");
    feel_when[8] = set_num((u8 *)"him-off");
    feel_when[9] = set_num((u8 *)"him-alone");
    // the spider and its leg
    tell_updates = set_num((u8 *)"spider-updates"); tell_internet = set_num((u8 *)"spider-internet");
    tell_failures = set_num((u8 *)"spider-failures"); tell_battery = set_num((u8 *)"spider-battery");
    spider_long = set_num((u8 *)"spider-stays") * 1000; leg_may = set_num((u8 *)"leg"); leg_talks = set_num((u8 *)"leg-words");
    // the text box
    list_rows = set_num((u8 *)"list-rows"); list_says = set_num((u8 *)"list-explains"); answer_there = set_num((u8 *)"answer");
    answer_long = set_num((u8 *)"answer-stays") * 1000; bar_may = set_num((u8 *)"box-runs");
    older_most = set_num((u8 *)"old-lines");
    keys_known = set_num((u8 *)"keys-line"); nets_shown = set_num((u8 *)"networks"); sleep_minutes = set_num((u8 *)"sleep-after");
    // the sand
    grains = 36000; if (look_grains == 1) grains = 54000; if (look_grains == 2) grains = GRAINS;
    motion = look_motion;
    if (motion == 3) {  // automatic: did this laptop manage 20 pictures a second? (speed.txt says so)
        motion = 2; u8 *t = read_file((u8 *)"lantern\\speed.txt");
        if (t && starts(t, (u8 *)"Lantern draws ")) {
            u8 *p = t + 14; u64 n = 0;
            while (is_number(*p)) {
                n = n * 10 + *p - '0'; p++;
            }
            if (n < 20) motion = 1;
        }
        give(t);
    }
    // (slow is Gather's own time)
    flight_time = 550;
    if (look_speed == 0) flight_time = 1920;
    if (look_speed == 2) flight_time = 300;
    if (motion == 0) flight_time = 0;
    drift_on = motion == 2 && look_drift; drift_far = 553;
    if (look_drift == 1) drift_far = 260;
    if (look_drift == 3) drift_far = 900;
    dust_many = look_dust * look_dust * 60; if (motion != 2) dust_many = 0; lamp_on = look_lamp; look_rim = look_mark;
}

// ---- The two files
// opt_line: one setting as a line of lantern.txt, with all it can be behind it, as a help.
void opt_line(u8 *t, u64 i)
{
    u8 w[260]; u64 from = length(t); add(t, (u8 *)"set "); set_piece(w, i, 1); add(t, w);
    while (length(t) - from < 22) add(t, (u8 *)" ");
    set_say(w, i, set_is[i]); add(t, w);
    while (length(t) - from < 36) add(t, (u8 *)" ");
    add(t, (u8 *)"# ");
    if (set_numbers(i)) {
        add_number(t, num_least, 0); add(t, (u8 *)" to "); add_number(t, num_most, 0); add(t, (u8 *)" "); add(t, num_unit);
    } else { set_piece(w, i, 3); add(t, w); }
    add(t, (u8 *)"\n");
}
// config_write: write lantern.txt: all lines as they are, only the ones with "set" as things are now. A setting that has no line
// gets one at the end.
void config_write()
{
    rooms_cut(); u8 *t = take(MENU_ROOM); if (!t) { rooms_menu(); return; }
    u8 done[SETS_MOST]; fill(done, 0, SETS_MOST);
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"set"); u8 n[24]; if (word_here(p, (u8 *)"made")) continue;
        if (w) {
            one_word(n, w, 20); u64 k = set_find(n);
            if (k < sets_many && set_kind(k) == 'l') {
                if (!done[k]) opt_line(t, k);
                done[k] = 1; continue;
            }
        }
        u64 e = 0; while (p[e] && p[e] != '\n') e++;
        u64 at_ = length(t); copy(t + at_, p, e); t[at_ + e] = '\n'; t[at_ + e + 1] = 0;
    }
    u64 any = 0;
    for (u64 i = 0; i < sets_many; i++) if (!done[i] && set_kind(i) == 'l') {
        if (!any) add(t, (u8 *)"\n# How it looks. Behind each # stand the words it can be. SETTINGS changes these same lines.\n");
        any = 1; opt_line(t, i);
    }
    if (!words_yours) { add(t, (u8 *)"made "); add_number(t, words_number(t), 0); add(t, (u8 *)"\n"); }
    // Your file couldn't be used (too long, or no menu in it), so the built-in one is on the screen. Yours is never written over:
    // it's put aside first.
    if (fell_back) {
        delete((u8 *)"lantern\\lantern-old.txt"); rename(menu_file(), (u8 *)"lantern-old.txt");
        fell_back = 0; words_yours = 0;
    }
    copy(menu_text, t, length(t) + 1);
    if (!write_file(menu_file(), t, length(t))) copy(trouble,
        (u8 *)"lantern.txt couldn't be written: is the pendrive full, or locked?", 66);
    give(t); rooms_menu();
}
// golem_write: the same for Golem's settings, in golem\\settings.txt. Golem reads it when Lantern calls it or closes.
void golem_write()
{
    u8 *t = take(8000); if (!t) return;
    add(t, (u8 *)"# Golem's settings. Lantern's SETTINGS writes them; golem/keeps/wishes.c reads them.\n");
    // (only what you changed: if a new Golem comes with better numbers, you get those)
    for (u64 i = 0; i < sets_many; i++) if (set_kind(i) == 'g' && set_is[i] != set_came(i)) opt_line(t, i);
    if (!write_file(wish_file(), t, length(t))) copy(trouble,
        (u8 *)"golem\\settings.txt couldn't be written: is the pendrive full?", 62);
    give(t);
}
// look_save: write the settings now.
void look_save() { config_write(); }
// look_keep: write what you changed in SETTINGS, once, when you leave the page (or Lantern closes). Not at every key: that's
// slow, and wears the pendrive.
u64 look_changed, golem_changed;
void look_keep()
{
    if (look_changed) config_write();
    if (golem_changed) golem_write();
    look_changed = 0; golem_changed = 0;
}
// set_put: give the setting with this key a value, from somewhere else in Lantern (the command flip).
void set_put(u8 *key_, u64 v) { u64 i = set_find(key_); if (i < sets_many) set_is[i] = v; look_use(); look_changed = 1; }
// look_older: a setting out of the file with numbers that Lantern 24 and older had.
void look_older(u8 *t, u8 *key_, u8 *name, u64 most)
{
    u64 i = set_find(key_); if (i < sets_many) set_is[i] = look_value(t, name, set_is[i], most);
}
// golem_read: Golem's settings: only the lines that the file has; the others are as they came. Asked again whenever SETTINGS
// opens, because a command can change them too (crt on).
void golem_read()
{
    for (u64 i = 0; i < sets_many; i++) if (set_kind(i) == 'g') set_is[i] = set_came(i);
    u8 *t = read_file(wish_file()); for (u8 *p = t; p && *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"set"); if (!w) continue;
        u8 n[24]; u8 v[24]; w = one_word(n, w, 20); one_word(v, w, 20); u64 i = set_find(n);
        if (i < sets_many && set_kind(i) == 'g') { u64 k = set_read(i, v); if (k != SET_NOT) set_is[i] = k; }
    }
    give(t);
}
// look_load: read the settings. First everything is as it came; then the lines of the two files count. A name or word that
// Lantern doesn't know is told, and left as it was.
void look_load()
{
    if (!sets_build()) return;
    for (u64 i = 0; i < sets_many; i++) set_is[i] = set_came(i);
    u64 any = 0; u64 knows_him = 0; u64 knows_pig = 0; for (u8 *p = set_lines; p && *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"set"); if (!w) continue;
        u8 n[24]; u8 v[24]; w = one_word(n, w, 20); one_word(v, w, 20); any = 1; u64 i = set_find(n);
        if (same(n, (u8 *)"him-form")) knows_him = 1;
        if (same(n, (u8 *)"pig-speed")) knows_pig = 1;
        u64 k = SET_NOT;
        if (i < sets_many && set_kind(i) == 'l') k = set_read(i, v);
        if (k != SET_NOT) set_is[i] = k;
        else if (!trouble[0]) {
            add(trouble, (u8 *)"lantern.txt: this isn't known: set "); add(trouble, n);
            add(trouble, (u8 *)" "); add(trouble, v);
        }
    }
    if (!any) {                                            // the older file with numbers, once
        u8 *t = read_file(look_file());
        look_older(t, (u8 *)"face", (u8 *)"face", 1); look_older(t, (u8 *)"movement", (u8 *)"motion", 3);
        look_older(t, (u8 *)"lamp", (u8 *)"lamp", 3); look_older(t, (u8 *)"sand", (u8 *)"grains", 2);
        look_older(t, (u8 *)"rests-after", (u8 *)"rest", 3); look_older(t, (u8 *)"then-words", (u8 *)"idle", 1);
        look_older(t, (u8 *)"drift", (u8 *)"drift", 3); look_older(t, (u8 *)"dust", (u8 *)"dust", 3);
        look_older(t, (u8 *)"flight", (u8 *)"speed", 2); give(t);
    }
    golem_read();
    // "picture own", but there's no such picture? Then the eye, and not the moon (his words, 24 Dec: "I want the eye not the
    // moon").
    u64 i = set_find((u8 *)"picture");
    if (set_is[i] == FACE_OWN && !exists((u8 *)"lantern\\picture.bmp")) { set_is[i] = FACE_EYE; look_changed = 1; }
    // This file is from before the three words (Lantern 63 and older), and has the face that came with it: then each word gets
    // its own face, once, and Matsya swims free, without the ring. After that it counts what you choose. (His plan and his word,
    // 26 Dec
    // 2026. An eye that was chosen when Matsya was there already stays: it was chosen on purpose.)
    if (any && !knows_pig) {
        if (set_is[i] == FACE_MATSYA || (!knows_him && set_is[i] == FACE_EYE)) set_is[i] = FACE_EACH;
        u64 r = set_find((u8 *)"him-ring"); if (r < sets_many) set_is[r] = 0;
        any = 0;
    }
    look_use();
    // The file is written when there is none, or when it misses something (new words, or no lines with "set").
    rooms_cut(); if (!fell_back && (!any || (!words_yours && made_number(set_lines) != words_number(menu_text)))) config_write();
    rooms_menu(); give(set_lines); set_lines = 0;
}
// pictures: 20 seconds, 1, 3 or 5 minutes
// rest_after: after how many pictures without a key the sand comes to rest.
u64 rest_after()
{
    if (look_rest == 0) return 600;
    if (look_rest == 1) return 1800;
    if (look_rest == 2) return 5400;
    return 9000;
}
