// lantern/settings.c: the settings: how Lantern looks, the system, and about this laptop
//
// All of it stands in the one config file, lantern\lantern.txt, in lines like "set lamp on". This page only changes those lines;
// you can also do it with any editor.
// (Until Lantern 24 the look had a file of its own, look-1366x768.txt, with numbers. It's still read once, when lantern.txt has
// no "set" lines yet.)

// (look_picture is in menu.c)
u64 look_face, look_motion, look_lamp, look_grains, look_rest, look_idle, look_drift, look_dust, look_speed, look_ring, look_mark,
    look_lines;
u64 motion;                                                // 0 still, 1 light, 2 full: what "automatic" comes down to
u8 *look_file()
{
    u8 *t = folder_names; t[0] = 0; add(t, (u8 *)"lantern\\look-"); add_number(t, screen_wide, 0);
    add(t, (u8 *)"x"); add_number(t, screen_high, 0); add(t, (u8 *)".txt");
    return t;
}

// look_value: the number behind this name in the file, or "else_".
u64 look_value(u8 *t, u8 *name, u64 else_, u64 most)
{
    for (u8 *p = t; p && *p; p = line_after(p)) {
        u8 *w = word_here(p, name);
        if (w && is_number(*w)) {
            u64 n = 0;
            while (is_number(*w)) {
                n = n * 10 + *w - '0'; w++;
            }
            if (n <= most) return n;
        }
    }
    return else_;
}
// look_use: make the settings real.
void look_use()
{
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
// THE LINES WITH "SET". Each setting has a name, the words it can be (in the order of its numbers: 0, 1, 2 ...), and how it was
// made.
enum { OPTIONS = 13 };
u8 *opt_name(u64 i)
{
    if (i == 0) return (u8 *)"face";
    if (i == 1) return (u8 *)"movement";
    if (i == 2) return (u8 *)"lamp";
    if (i == 3) return (u8 *)"sand";
    if (i == 4) return (u8 *)"picture";
    if (i == 5) return (u8 *)"rests-after";
    if (i == 6) return (u8 *)"then-words";
    if (i == 7) return (u8 *)"drift";
    if (i == 8) return (u8 *)"dust";
    if (i == 9) return (u8 *)"flight";
    if (i == 10) return (u8 *)"ring"; if (i == 11) return (u8 *)"diamond"; return (u8 *)"fine-lines";
}
// opt_words: the words that a setting can have, in lantern.txt. Their place in the row is the number that Lantern works with.
u8 *opt_words(u64 i)
{
    if (i == 0) return (u8 *)"shadow paper";
    if (i == 1) return (u8 *)"still light full automatic";
    if (i == 2) return (u8 *)"off on soft bright";
    if (i == 3) return (u8 *)"little normal lot";
    if (i == 4) return (u8 *)"none moon own circle";
    if (i == 5) return (u8 *)"20-seconds 1-minute 3-minutes 5-minutes";
    if (i == 6) return (u8 *)"stay leave";
    if (i == 7) return (u8 *)"off gentle normal strong";
    if (i == 8) return (u8 *)"off sparse normal dense";
    if (i == 9) return (u8 *)"slow normal fast";
    return (u8 *)"off on";
}
u8 opt_made[13] = { 0, 3, 1, 2, 3, 1, 1, 2, 2, 1, 1, 1, 0 };
// opt_get: how a setting stands now.
u64 opt_get(u64 i)
{
    if (i == 0) return look_face;
    if (i == 1) return look_motion;
    if (i == 2) return look_lamp;
    if (i == 3) return look_grains;
    if (i == 4) return look_picture;
    if (i == 5) return look_rest;
    if (i == 6) return look_idle;
    if (i == 7) return look_drift;
    if (i == 8) return look_dust;
    if (i == 9) return look_speed;
    if (i == 10) return look_ring;
    if (i == 11) return look_mark;
    return look_lines;
}
// opt_put: set it. (get and put are two long lists, because our C has no way to give a value a name.)
void opt_put(u64 i, u64 v)
{
    if (i == 0) look_face = v;
    if (i == 1) look_motion = v;
    if (i == 2) look_lamp = v;
    if (i == 3) look_grains = v;
    if (i == 4) look_picture = v;
    if (i == 5) look_rest = v;
    if (i == 6) look_idle = v;
    if (i == 7) look_drift = v;
    if (i == 8) look_dust = v;
    if (i == 9) look_speed = v;
    if (i == 10) look_ring = v;
    if (i == 11) look_mark = v;
    if (i == 12) look_lines = v;
}
// one_word: copy the word that begins here; the answer: the place behind it and its spaces.
u8 *one_word(u8 *to, u8 *p, u64 most)
{
    u64 n = 0;
    while (*p && *p != ' ' && *p != 9 && *p != '\n' && *p != 13) {
        if (n < most) {
            to[n] = *p; n++;
        }
        p++;
    }
    to[n] = 0;
    while (*p == ' ' || *p == 9) p++;
    return p;
}
// opt_word: word number v of setting i, into "to". 0 = it hasn't so many.
u64 opt_word(u8 *to, u64 i, u64 v)
{
    u8 *p = opt_words(i);
    for (u64 k = 0; k <= v; k++) {
        if (!*p) return 0;
        p = one_word(to, p, 20);
    }
    return 1;
}
// opt_line: one setting as a line of lantern.txt, with all its words behind it as a help.
void opt_line(u8 *t, u64 i)
{
    u8 w[24]; u64 from = length(t); add(t, (u8 *)"set "); add(t, opt_name(i));
    while (length(t) - from < 18) add(t, (u8 *)" ");
    opt_word(w, i, opt_get(i)); add(t, w);
    while (length(t) - from < 32) add(t, (u8 *)" ");
    add(t, (u8 *)"# "); add(t, opt_words(i)); add(t, (u8 *)"\n");
}
// config_write: write lantern.txt: all lines as they are, only the ones with "set" as things are now. A setting that has no line
// gets one at the end.
void config_write()
{
    rooms_cut(); u8 *t = take(MENU_ROOM); if (!t) { rooms_menu(); return; }
    u8 done[16]; fill(done, 0, 16);
    for (u8 *p = menu_text; *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"set"); u8 n[24]; if (word_here(p, (u8 *)"made")) continue;
        if (w) {
            one_word(n, w, 20); u64 k = 0;
            while (k < OPTIONS && !same(opt_name(k), n)) k++;
            if (k < OPTIONS) {
                if (!done[k]) opt_line(t, k);
                done[k] = 1; continue;
            }
        }
        u64 e = 0; while (p[e] && p[e] != '\n') e++;
        u64 at_ = length(t); copy(t + at_, p, e); t[at_ + e] = '\n'; t[at_ + e + 1] = 0;
    }
    u64 any = 0;
    for (u64 i = 0; i < OPTIONS; i++) if (!done[i]) {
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
// look_save: write the settings now.
void look_save() { config_write(); }
// look_keep: write what you changed in SETTINGS, once, when you leave the page (or Lantern closes). Not at every key: that's
// slow, and wears the pendrive.
u64 look_changed;
void look_keep() { if (look_changed) config_write(); look_changed = 0; }
// look_load: read the settings from lantern.txt. A name or word that Lantern doesn't know is told, and left as it was.
void look_load()
{
    for (u64 i = 0; i < OPTIONS; i++) opt_put(i, opt_made[i]);
    u64 any = 0; for (u8 *p = set_lines; p && *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"set"); if (!w) continue;
        u8 n[24]; u8 v[24]; u8 a[24]; w = one_word(n, w, 20); one_word(v, w, 20); any = 1; u64 good = 0;
        for (u64 i = 0; i < OPTIONS; i++) if (same(opt_name(i), n)) for (u64 k = 0; opt_word(a, i, k); k++) if (same(a, v)) {
            opt_put(i, k); good = 1;
        }
        if (!good && !trouble[0]) {
            add(trouble, (u8 *)"lantern.txt: this isn't known: set "); add(trouble, n);
            add(trouble, (u8 *)" "); add(trouble, v);
        }
    }
    if (!any) {                                            // the older file with numbers, once
        u8 *t = read_file(look_file());
        look_face = look_value(t, (u8 *)"face", 0, 1);
        look_motion = look_value(t, (u8 *)"motion", 3, 3);
        look_lamp = look_value(t, (u8 *)"lamp", 1, 3);
        look_grains = look_value(t, (u8 *)"grains", 2, 2);
        look_rest = look_value(t, (u8 *)"rest", 1, 3);
        look_idle = look_value(t, (u8 *)"idle", 1, 1);
        look_drift = look_value(t, (u8 *)"drift", 2, 3);
        look_dust = look_value(t, (u8 *)"dust", 2, 3);
        look_speed = look_value(t, (u8 *)"speed", 1, 2); give(t);
    }
    // "picture own", but there's no such picture? Then the eye, and not the moon (his words, 24 Dec: "I want the eye not the
    // moon").
    if (look_picture == 2 && !exists((u8 *)"lantern\\picture.bmp")) { look_picture = 3; look_changed = 1; }
    // The file is written when there is none, or when it misses something (new words, or no lines with "set").
    rooms_cut(); if (!fell_back && (!any || (!words_yours && made_number(set_lines) != words_number(menu_text)))) config_write();
    rooms_menu(); give(set_lines); set_lines = 0; look_use();
}
// pictures: 20 seconds, 1, 3 or 5 minutes
u64 rest_after()
{
    if (look_rest == 0) return 600;
    if (look_rest == 1) return 1800;
    if (look_rest == 2) return 5400;
    return 9000;
}

// ---- The pages
// ----------------------------------------------------------------------------------------------------------------------------
// Each page has a big word made of sand, and under it lines in the firmware's letters. set_row gets line i of page p: its name,
// its value, and what it's for. "does" is what Enter does, written as in the menu; if it's empty, left and right change the
// value.
// ONE PAGE is all you see: SETTINGS, with what you really change. The other lines are still there: type their name in the text
// box (drift, dust, diamond ...), or write them in lantern.txt. Then the page MORE opens, and ABOUT beside it.
enum { PAGES = 1, ALL_PAGES = 3, LOOK_ROWS = 12, MORE_ROWS = 10 };
u8 look_rows[12] = { 17, 18, 19, 20, 21, 0, 4, 2, 1, 3, 5, 16 };               // which settings stand on that page, in this order
u8 more_rows[10] = { 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };      // and on MORE
u64 set_real(u64 p, u64 i) { if (p == 1) return more_rows[i]; return look_rows[i]; }
u8 set_name[100]; u8 set_value[200]; u8 *set_says; u8 *set_does;
// page_name: what is written above each page of settings.
u8 *page_name(u64 p) { if (p == 0) return (u8 *)"SETTINGS"; if (p == 1) return (u8 *)"MORE"; return (u8 *)"ABOUT"; }
// put_text: copy a text, but at most so many letters.
void put_text(u8 *to, u8 *t, u64 most) { u64 n = length(t); if (n > most) n = most; copy(to, t, n); to[n] = 0; }
// set_put: fill in the line that is asked for: name, value, explanation, and what Enter does.
void set_put(u8 *name, u8 *value, u8 *says, u8 *does)
{
    put_text(set_name, name, 90); put_text(set_value, value, 190); set_says = says; set_does = does;
}
// one_of: the n-th of four texts.
u8 *one_of(u64 n, u8 *a, u8 *b, u8 *c, u8 *d) { if (n == 0) return a; if (n == 1) return b; if (n == 2) return c; return d; }
// the version of each program, 24 letters for each: read once, because reading six whole programs takes a while
u8 versions[160]; u64 versions_read;
void version_row(u64 i)
{
    if (!versions_read) {
        versions_read = 1;
        for (u64 k = 0; k < PROGRAMS; k++) {
            u8 *q = installed(program(k)); version_of(versions + k * 24, q, file_size); give(q);
        }
    }
    u8 *v = versions + i * 24; u8 t[60]; t[0] = 0; add(t, (u8 *)"version "); add(t, v);
    set_put(program(i), t, (u8 *)"the one on the pendrive now", (u8 *)"-");
}
u64 air_row(u64 i);                                        // further down: lantern/air.c, the page WI-FI
u64 set_row(u64 p, u64 i)
{
    if (p == 3) return air_row(i);
    u8 *none = (u8 *)""; set_name[0] = 0; u8 t[200]; t[0] = 0;
    if (p < 2) {
        if ((p == 0 && i >= LOOK_ROWS) || (p == 1 && i >= MORE_ROWS)) return 0;
        i = set_real(p, i);
        // First how Lantern looks. (Each line: name, how it is now, what it means, and what Enter does.)
        if (i == 0) set_put((u8 *)"Face",
            one_of(look_face, (u8 *)"shadow (white on black)", (u8 *)"paper (black on white)", none, none),
            (u8 *)"online it's always white", none);
        if (i == 1) set_put((u8 *)"Movement", one_of(look_motion, (u8 *)"still", (u8 *)"light", (u8 *)"full", (u8 *)"automatic"),
            (u8 *)"still: nothing flies.  light: only when something changes, no drift.  automatic: full, if this laptop is quick enough", none);
        if (i == 2) set_put((u8 *)"Lamp", one_of(look_lamp, (u8 *)"off", (u8 *)"on", (u8 *)"soft", (u8 *)"bright"),
            (u8 *)"the lantern beside the word you're on: the only light there is", none);
        if (i == 3) set_put((u8 *)"Sand",
            one_of(look_grains, (u8 *)"a little (36000 grains)", (u8 *)"normal (54000 grains)", (u8 *)"a lot (72000 grains)",
            none), (u8 *)"less sand is less work for the laptop", none);
        if (i == 4) set_put((u8 *)"Picture",
            one_of(look_picture, (u8 *)"none", (u8 *)"the moon", (u8 *)"your own", (u8 *)"the living circle"),
            (u8 *)"the circle: who talks to whom.  your own: put a picture on the pendrive as lantern\\picture.bmp (a BMP, for example from Paint)", none);
        if (i == 5) set_put((u8 *)"It rests after",
            one_of(look_rest, (u8 *)"20 seconds", (u8 *)"1 minute", (u8 *)"3 minutes", (u8 *)"5 minutes"),
            (u8 *)"without a key for so long, the sand lies still, and the laptop can rest too", none);
        if (i == 6) set_put((u8 *)"Then the words",
            one_of(look_idle, (u8 *)"stay", (u8 *)"blow away, until you press a key", none, none),
            (u8 *)"the idle screen: only the picture", none);
        if (i == 7) set_put((u8 *)"Drift", one_of(look_drift, (u8 *)"off", (u8 *)"gentle", (u8 *)"normal", (u8 *)"strong"),
            (u8 *)"how far the sand blows past the line (only when Movement is full)", none);
        if (i == 8) set_put((u8 *)"Dust in the air",
            one_of(look_dust, (u8 *)"off", (u8 *)"sparse", (u8 *)"normal", (u8 *)"dense"),
            (u8 *)"a few grains on the wind; you see them where the light falls", none);
        if (i == 9) set_put((u8 *)"Flight", one_of(look_speed, (u8 *)"slow", (u8 *)"normal", (u8 *)"fast", none),
            (u8 *)"how quickly the sand comes together as the next screen", none);
        if (i == 10) set_put((u8 *)"Ring when choosing", one_of(look_ring, (u8 *)"off", (u8 *)"on", none, none),
            (u8 *)"a ring of light rolls out when you press Enter", none);
        if (i == 11) set_put((u8 *)"Diamond", one_of(look_mark, (u8 *)"off", (u8 *)"on", none, none),
            (u8 *)"the small mark in front of the word you're on", none);
        if (i == 12) set_put((u8 *)"Fine lines", one_of(look_lines, (u8 *)"off", (u8 *)"on", none, none),
            (u8 *)"the brackets, hairlines and ruler over the picture", none);
        // Then what it does.
        if (i == 13) {
            u8 *b = (u8 *)"on";
            if (exists((u8 *)"golem\\stay")) b = (u8 *)"off";
            set_put((u8 *)"Back to Lantern by itself", b,
                (u8 *)"on: after about 5 minutes in Needle without a key, Lantern comes back", (u8 *)"%stay");
        }
        if (i == 14) set_put((u8 *)"Everything in one file", (u8 *)"Enter: open it in the editor",
            (u8 *)"lantern\\lantern.txt: the words, what they do, and how all of it looks", (u8 *)"%edit");
        if (i == 15 && words_yours) set_put((u8 *)"The words as they were made", (u8 *)"Enter: put yours away",
            (u8 *)"yours is kept beside it, as lantern-old.txt", (u8 *)"%back");
    }
    if (p < 2 && i == 16) {
        u8 *b = (u8 *)"on";
        if (auto_is_off()) b = (u8 *)"off";
        set_put((u8 *)"Automatic updates", b,
            (u8 *)"on: updates and tasks come by themselves when nobody types.  off: only when you choose UPDATE, until the next start", (u8 *)"%auto");
    }
    // The PC's own lines (his decision, 24 Dec, 14:03). Enter does the same as typing the command.
    // Then the PC itself.
    if (p == 0 && i == 17) set_put((u8 *)"Wi-Fi", (u8 *)"Enter: choose a network",
        (u8 *)"the networks around: Enter on one, type its password, and that's all", (u8 *)"%wifi");
    if (p == 0 && i == 18) {
        u8 *k = read_file((u8 *)"golem\\light");
        if (k && is_number(k[0])) {
            put_text(t, k, 3);
            for (u64 j = 0; t[j]; j++) if (!is_number(t[j])) t[j] = 0;
            add(t, (u8 *)"%");
        } else add(t, (u8 *)"as the firmware chose");
        give(k); add(t, (u8 *)"   Enter: change it");
        set_put((u8 *)"Brightness", t, (u8 *)"a number from 10 to 100", (u8 *)"?light ");
    }
    if (p == 0 && i == 19) {
        u8 *k = read_file((u8 *)"golem\\loud");
        if (k && is_number(k[0])) {
            put_text(t, k, 3);
            for (u64 j = 0; t[j]; j++) if (!is_number(t[j])) t[j] = 0;
        } else add(t, (u8 *)"30");
        give(k); add(t, (u8 *)" of 100   Enter: change it");
        set_put((u8 *)"Sound", t, (u8 *)"a number from 0 to 100", (u8 *)"?sound loud ");
    }
    if (p == 0 && i == 20) set_put((u8 *)"Touchpad", (u8 *)"Enter: how it is", (u8 *)"to switch it, type: touch on, or touch off",
        (u8 *)"touch");
    if (p == 0 && i == 21) set_put((u8 *)"Sleep", (u8 *)"Enter: sleep now", (u8 *)"dark and at rest, until you press a key",
        (u8 *)"sleep");
    // ABOUT: the programs with their versions, and what this PC is.
    if (p == 2) {
        if (i < PROGRAMS) version_row(i);
        if (i == PROGRAMS + 0) {
            u64 maker = get64(system_table + 24); u64 n = 0;
            while (n < 90 && get16(maker + n * 2)) {
                t[n] = (u8)get16(maker + n * 2); n++;
            }
            t[n] = 0;
            set_put((u8 *)"Firmware", t, (u8 *)"the maker of the small program inside the laptop that starts Golem", (u8 *)"-");
        }
        if (i == PROGRAMS + 1) {
            add_number(t, screen_wide, 0); add(t, (u8 *)" by "); add_number(t, screen_high, 0);
            add(t, (u8 *)" pixels, "); add_number(t, fine_wide, 0); add(t, (u8 *)" by ");
            add_number(t, fine_high, 0); add(t, (u8 *)" dots of sand");
            set_put((u8 *)"Screen", t, (u8 *)"the sand's part of it; the lowest lines stay empty", (u8 *)"-");
        }
        if (i == PROGRAMS + 2) {
            u8 *s = read_file((u8 *)"lantern\\speed.txt");
            if (s && length(s) > 14) put_text(t, s + 14, 180);
            for (u64 k = 0; t[k]; k++) if (t[k] == '\n' || t[k] == ',') t[k] = 0;
            give(s);
            set_put((u8 *)"Speed", t, (u8 *)"measured when Lantern was opened for the first time", (u8 *)"-");
        }
        if (i == PROGRAMS + 3) { add_date(t); set_put((u8 *)"Clock", t, (u8 *)"the laptop's own clock", (u8 *)"-"); }
    }
    return set_name[0] != 0;
}
// set_count: how many lines a page of settings has.
u64 set_count(u64 p) { u64 n = 0; while (set_row(p, n)) n++; return n; }

// set_change: left or right on a line of the first or second page (i: its number in set_row). 1 = the sand has to be made anew
// (another number of grains).
u64 step_of(u64 n, u64 many, u64 up) { if (up) return (n + 1) % many; return (n + many - 1) % many; }
// set_change: the arrows left and right on a setting: the step before or after, and show it at once.
u64 set_change(u64 i, u64 up)
{
    u64 was = grains;
    if (i == 0) look_face = step_of(look_face, 2, up);
    if (i == 1) look_motion = step_of(look_motion, 4, up);
    if (i == 2) look_lamp = step_of(look_lamp, 4, up);
    if (i == 3) look_grains = step_of(look_grains, 3, up);
    // (your own is skipped as long as there is none)
    if (i == 4) {
        look_picture = step_of(look_picture, 4, up);
        if (look_picture == 2 && !exists((u8 *)"lantern\\picture.bmp")) look_picture = step_of(look_picture, 4, up);
    }
    if (i == 5) look_rest = step_of(look_rest, 4, up);
    if (i == 6) look_idle = step_of(look_idle, 2, up);
    if (i == 7) look_drift = step_of(look_drift, 4, up);
    if (i == 8) look_dust = step_of(look_dust, 4, up);
    if (i == 9) look_speed = step_of(look_speed, 3, up);
    if (i == 10) look_ring = step_of(look_ring, 2, up);
    if (i == 11) look_mark = step_of(look_mark, 2, up);
    if (i == 12) look_lines = step_of(look_lines, 2, up);
    look_use(); look_changed = 1; return grains != was;
}
