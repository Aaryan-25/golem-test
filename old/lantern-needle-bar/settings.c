// lantern/settings.c: the settings: how Lantern looks, the system, and about this laptop
//
// The look is kept in a small file with the size of the screen in its name (lantern\look-1366x768.txt), so each laptop has its own.
// (In Lantern 19 "image" was called "picture" and "fine-lines" was "lines". They have new names, so that everybody starts without them once.
// In Lantern 25 "image" became "beside", so that the eye is there for everybody once.)
// One line for each setting: its name and its value. A line that is missing means: as it was made.

u64 look_face, look_motion, look_lamp, look_grains, look_rest, look_idle, look_drift, look_dust, look_speed, look_ring, look_mark, look_lines;      // (look_picture is in menu.c)
u64 motion;                                                // 0 still, 1 light, 2 full: what "automatic" comes down to
u8 *look_file() { u8 *t = folder_names; t[0] = 0; add(t, (u8 *)"lantern\\look-"); add_number(t, screen_wide, 0); add(t, (u8 *)"x"); add_number(t, screen_high, 0); add(t, (u8 *)".txt"); return t; }

// look_value: the number behind this name in the file, or "else_".
u64 look_value(u8 *t, u8 *name, u64 else_, u64 most)
{
    for (u8 *p = t; p && *p; p = line_after(p)) { u8 *w = word_here(p, name); if (w && is_number(*w)) { u64 n = 0; while (is_number(*w)) { n = n * 10 + *w - '0'; w++; } if (n <= most) return n; } }
    return else_;
}
// look_use: make the settings real.
void look_use()
{
    grains = 36000; if (look_grains == 1) grains = 54000; if (look_grains == 2) grains = GRAINS;
    motion = look_motion;
    if (motion == 3) {                                     // automatic: did this laptop manage 20 pictures a second? (speed.txt says so)
        motion = 2; u8 *t = read_file((u8 *)"lantern\\speed.txt");
        if (t && starts(t, (u8 *)"Lantern draws ")) { u8 *p = t + 14; u64 n = 0; while (is_number(*p)) { n = n * 10 + *p - '0'; p++; } if (n < 20) motion = 1; }
        give(t);
    }
    flight_time = 550; if (look_speed == 0) flight_time = 1920; if (look_speed == 2) flight_time = 300; if (motion == 0) flight_time = 0;    // (slow is Gather's own time)
    drift_on = motion == 2 && look_drift; drift_far = 553; if (look_drift == 1) drift_far = 260; if (look_drift == 3) drift_far = 900;
    dust_many = look_dust * look_dust * 60; if (motion != 2) dust_many = 0; lamp_on = look_lamp; look_rim = look_mark;
}
void look_load()
{
    u8 *t = read_file(look_file());
    look_face = look_value(t, (u8 *)"face", 0, 1); look_motion = look_value(t, (u8 *)"motion", 3, 3); look_lamp = look_value(t, (u8 *)"lamp", 1, 3); look_grains = look_value(t, (u8 *)"grains", 2, 2);
    look_picture = look_value(t, (u8 *)"beside", 3, 3); look_rest = look_value(t, (u8 *)"rest", 1, 3); look_idle = look_value(t, (u8 *)"idle", 1, 1);
    look_drift = look_value(t, (u8 *)"drift", 2, 3); look_dust = look_value(t, (u8 *)"dust", 2, 3); look_speed = look_value(t, (u8 *)"speed", 1, 2); look_ring = look_value(t, (u8 *)"ring", 1, 1); look_mark = look_value(t, (u8 *)"diamond", 1, 1); look_lines = look_value(t, (u8 *)"fine-lines", 0, 1); give(t); look_use();
}
void look_line(u8 *t, u8 *name, u64 n) { add(t, name); add(t, (u8 *)" "); add_number(t, n, 0); add(t, (u8 *)"\n"); }
void look_save()
{
    u8 t[400]; t[0] = 0; add(t, (u8 *)"# how Lantern looks on a screen of this size (change it in Lantern: SETTINGS)\n");
    look_line(t, (u8 *)"face", look_face); look_line(t, (u8 *)"motion", look_motion); look_line(t, (u8 *)"lamp", look_lamp); look_line(t, (u8 *)"grains", look_grains); look_line(t, (u8 *)"beside", look_picture); look_line(t, (u8 *)"rest", look_rest); look_line(t, (u8 *)"idle", look_idle);
    look_line(t, (u8 *)"drift", look_drift); look_line(t, (u8 *)"dust", look_dust); look_line(t, (u8 *)"speed", look_speed); look_line(t, (u8 *)"ring", look_ring); look_line(t, (u8 *)"diamond", look_mark); look_line(t, (u8 *)"fine-lines", look_lines);
    write_file(look_file(), t, length(t));
}
u64 rest_after() { if (look_rest == 0) return 600; if (look_rest == 1) return 1800; if (look_rest == 2) return 5400; return 9000; }      // pictures: 20 seconds, 1, 3 or 5 minutes

// ---- The pages ----------------------------------------------------------------------------------------------------------------------------
// Each page has a big word made of sand, and under it lines in the firmware's letters. set_row gets line i of page p: its name, its
// value, and what it's for. "does" is what Enter does, written as in the menu; if it's empty, left and right change the value.
enum { PAGES = 3 };
u8 look_rows[8] = { 0, 2, 4, 5, 6, 13, 14, 15 };          // which settings stand on the first page: what you change most
u8 sand_rows[8] = { 1, 3, 7, 8, 9, 10, 11, 12 };         // and on the second one: only about the sand
u64 set_real(u64 p, u64 i) { if (p == 1) return sand_rows[i]; return look_rows[i]; }
u8 set_name[100]; u8 set_value[200]; u8 *set_says; u8 *set_does;
u8 *page_name(u64 p) { if (p == 0) return (u8 *)"LOOK"; if (p == 1) return (u8 *)"SAND"; return (u8 *)"ABOUT"; }
void put_text(u8 *to, u8 *t, u64 most) { u64 n = length(t); if (n > most) n = most; copy(to, t, n); to[n] = 0; }
void set_put(u8 *name, u8 *value, u8 *says, u8 *does) { put_text(set_name, name, 90); put_text(set_value, value, 190); set_says = says; set_does = does; }
u8 *one_of(u64 n, u8 *a, u8 *b, u8 *c, u8 *d) { if (n == 0) return a; if (n == 1) return b; if (n == 2) return c; return d; }
void version_row(u64 i)
{
    u8 *p = installed(program(i)); u8 v[24]; version_of(v, p, file_size); give(p); u8 t[60]; t[0] = 0; add(t, (u8 *)"version "); add(t, v);
    set_put(program(i), t, (u8 *)"the one on the pendrive now", (u8 *)"-");
}
u64 set_row(u64 p, u64 i)
{
    u8 *none = (u8 *)""; set_name[0] = 0; u8 t[200]; t[0] = 0;
    if (p < 2) {
        if (i >= 8) return 0;
        i = set_real(p, i);
        if (i == 0) set_put((u8 *)"Face", one_of(look_face, (u8 *)"shadow (white on black)", (u8 *)"paper (black on white)", none, none), (u8 *)"or type: black and white", none);
        if (i == 1) set_put((u8 *)"Movement", one_of(look_motion, (u8 *)"still", (u8 *)"light", (u8 *)"full", (u8 *)"automatic"), (u8 *)"still: nothing flies.  light: only when something changes, no drift.  automatic: full, if this laptop is quick enough", none);
        if (i == 2) set_put((u8 *)"Lamp", one_of(look_lamp, (u8 *)"off", (u8 *)"on", (u8 *)"soft", (u8 *)"bright"), (u8 *)"the lantern beside the word you're on: the only light there is", none);
        if (i == 3) set_put((u8 *)"Sand", one_of(look_grains, (u8 *)"a little (36000 grains)", (u8 *)"normal (54000 grains)", (u8 *)"a lot (72000 grains)", none), (u8 *)"less sand is less work for the laptop", none);
        if (i == 4) set_put((u8 *)"Picture", one_of(look_picture, (u8 *)"none", (u8 *)"the moon", (u8 *)"your own", (u8 *)"the eye"), (u8 *)"the eye watches where you go.  your own: put a picture on the pendrive as lantern\\picture.bmp (a BMP, for example from Paint)", none);
        if (i == 5) set_put((u8 *)"Rests after", one_of(look_rest, (u8 *)"20 seconds", (u8 *)"1 minute", (u8 *)"3 minutes", (u8 *)"5 minutes"), (u8 *)"without a key for so long, the sand lies still, and the laptop can rest too", none);
        if (i == 6) set_put((u8 *)"Then the words", one_of(look_idle, (u8 *)"stay", (u8 *)"blow away, until you press a key", none, none), (u8 *)"the idle screen: only the picture", none);
        if (i == 7) set_put((u8 *)"Drift", one_of(look_drift, (u8 *)"off", (u8 *)"gentle", (u8 *)"normal", (u8 *)"strong"), (u8 *)"how far the sand blows past the line (only when Movement is full)", none);
        if (i == 8) set_put((u8 *)"Dust in the air", one_of(look_dust, (u8 *)"off", (u8 *)"sparse", (u8 *)"normal", (u8 *)"dense"), (u8 *)"a few grains on the wind; you see them where the light falls", none);
        if (i == 9) set_put((u8 *)"Flight", one_of(look_speed, (u8 *)"slow", (u8 *)"normal", (u8 *)"fast", none), (u8 *)"how quickly the sand comes together as the next screen", none);
        if (i == 10) set_put((u8 *)"Ring when choosing", one_of(look_ring, (u8 *)"off", (u8 *)"on", none, none), (u8 *)"a ring of light rolls out when you press Enter", none);
        if (i == 11) set_put((u8 *)"Diamond", one_of(look_mark, (u8 *)"off", (u8 *)"on", none, none), (u8 *)"the small mark in front of the word you're on", none);
        if (i == 12) set_put((u8 *)"Fine lines", one_of(look_lines, (u8 *)"off", (u8 *)"on", none, none), (u8 *)"the brackets, hairlines and ruler over the picture", none);
        if (i == 13) { u8 *b = (u8 *)"on"; if (exists((u8 *)"golem\\stay")) b = (u8 *)"off"; set_put((u8 *)"Back to Lantern by itself", b, (u8 *)"on: after about 5 minutes in Needle without a key, Lantern comes back", (u8 *)"%stay"); }
        if (i == 14) set_put((u8 *)"Change the menu", (u8 *)"Enter: open it in the editor", (u8 *)"the words, and what they do: all in one text file, lantern\\lantern.txt", (u8 *)"%edit");
        if (i == 15 && exists(menu_file())) set_put((u8 *)"The built-in menu again", (u8 *)"Enter: take your lantern.txt away", (u8 *)"yours is kept beside it, as lantern-old.txt", (u8 *)"%back");
    }
    if (p == 2) {
        if (i < PROGRAMS) version_row(i);
        if (i == PROGRAMS + 0) { u64 maker = get64(system_table + 24); u64 n = 0; while (n < 90 && get16(maker + n * 2)) { t[n] = (u8)get16(maker + n * 2); n++; } t[n] = 0; set_put((u8 *)"Firmware", t, (u8 *)"the maker of the small program inside the laptop that starts Golem", (u8 *)"-"); }
        if (i == PROGRAMS + 1) { add_number(t, screen_wide, 0); add(t, (u8 *)" by "); add_number(t, screen_high, 0); add(t, (u8 *)" pixels, "); add_number(t, fine_wide, 0); add(t, (u8 *)" by "); add_number(t, fine_high, 0); add(t, (u8 *)" dots of sand"); set_put((u8 *)"Screen", t, (u8 *)"the sand's part of it; the lowest lines stay empty", (u8 *)"-"); }
        if (i == PROGRAMS + 2) { u8 *s = read_file((u8 *)"lantern\\speed.txt"); if (s && length(s) > 14) put_text(t, s + 14, 180); for (u64 k = 0; t[k]; k++) if (t[k] == '\n' || t[k] == ',') t[k] = 0; give(s); set_put((u8 *)"Speed", t, (u8 *)"measured when Lantern was opened for the first time", (u8 *)"-"); }
        if (i == PROGRAMS + 3) { add_date(t); set_put((u8 *)"Clock", t, (u8 *)"the laptop's own clock", (u8 *)"-"); }
    }
    return set_name[0] != 0;
}
u64 set_count(u64 p) { u64 n = 0; while (set_row(p, n)) n++; return n; }

// set_change: left or right on a line of the first or second page (i: its number in set_row). 1 = the sand has to be made anew (another number of grains).
u64 step_of(u64 n, u64 many, u64 up) { if (up) return (n + 1) % many; return (n + many - 1) % many; }
u64 set_change(u64 i, u64 up)
{
    u64 was = grains;
    if (i == 0) look_face = step_of(look_face, 2, up);
    if (i == 1) look_motion = step_of(look_motion, 4, up);
    if (i == 2) look_lamp = step_of(look_lamp, 4, up);
    if (i == 3) look_grains = step_of(look_grains, 3, up);
    if (i == 4) look_picture = step_of(look_picture, 4, up);
    if (i == 5) look_rest = step_of(look_rest, 4, up);
    if (i == 6) look_idle = step_of(look_idle, 2, up);
    if (i == 7) look_drift = step_of(look_drift, 4, up);
    if (i == 8) look_dust = step_of(look_dust, 4, up);
    if (i == 9) look_speed = step_of(look_speed, 3, up);
    if (i == 10) look_ring = step_of(look_ring, 2, up);
    if (i == 11) look_mark = step_of(look_mark, 2, up);
    if (i == 12) look_lines = step_of(look_lines, 2, up);
    look_use(); look_save(); return grains != was;
}
