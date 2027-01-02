// lantern/sets/file.c: the settings in lantern.txt: reading one line of it
// (It goes on in lantern/sets/taken.c, lantern/sets/use.c, lantern/sets/change.c.)
//
// The settings: what each one is now, reading them, keeping them, changing them
//
// WHICH settings there are, stands in one list: lantern/sets/list.c. Here it is read (sets_build), and each row gets its number:
// for a setting with words that is the place of the word (0, 1, 2 ...), for the others the number itself.
// Lantern's own stand in lantern\\lantern.txt, in lines like "set lamp on", and Golem's in golem\\settings.txt. SETTINGS only
// changes those lines; you can also do it with any editor.
// (Until Lantern 24 the look had a file of its own, look-1366x768.txt, with numbers. It's still read once, when lantern.txt has
// no "set" lines yet. The page that was here until Lantern 49: old/lantern-settings-page.)

// (look_choice and look_picture are in lantern/menu/place.c, look_rim, look_shadows, shadow_part, light_far and look_floor in
// shadow.c)
u64 look_face, look_motion, look_lamp, look_grains, look_rest, look_idle, look_drift, look_dust, look_speed, look_ring, look_mark,
    look_lines;
u64 look_online, look_eye_words, look_eye_names, look_eye_photos;      // white when online; the words and names of the eye
// Matsya: his form, how big, where, how quickly, with the ring or without; does he feel by himself; and what comes when
// (the order of feel_when is the one of WHEN_OPEN ..., lantern/avatar/matsya.c)
u64 look_form, look_him_size, look_him_place, look_him_speed, look_him_ring, look_him_feels; u64 feel_when[10];
// the koi's pond: everywhere or in his corner; how many friends; 0 none, 1 few, 2 many leaves; the ink: 0 automatic, 1 fine,
// 2 coarse, 3 off; and do rings come
u64 look_koi_where, look_koi_friends, look_koi_leaves, look_koi_ink, look_koi_rings;
u64 look_koi_belly;                                        // how fat they are: 0 slim, 1 fat, 2 round
u64 look_pig_speed, look_pig_ring;                          // the pig: how quickly it dances, and with the ring or without
u64 tell_updates, tell_internet, tell_failures, tell_battery;          // what the spider comes for
u64 spider_long, leg_may, leg_talks;                       // how long it stays (thousandths of a second); the one leg, its words
u64 list_rows, list_says, answer_there, answer_long;       // the text box: its list, the explanation, the answer and its time
u64 bar_may, older_most, keys_known;                       // what it may run; how many old lines; when the line of keys goes
u64 nets_shown, sleep_minutes;                             // the page WI-FI; and sleep after so many minutes (0 = never)
u64 motion;                                                // 0 still, 1 light, 2 full: what "automatic" comes down to
// look_file: the file in which Lantern kept its look before lantern.txt had it all.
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
// put_text: copy a text, but at most so many letters.
void put_text(u8 *to, u8 *t, u64 most) { u64 n = length(t); if (n > most) n = most; copy(to, t, n); to[n] = 0; }
