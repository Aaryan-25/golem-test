// lantern/start/news.c: what is new: the spider's words, and white and black
// (It belongs to lantern/start/words.c, which says what all of it is about.)

u64 last_draw;                                             // the stopwatch at the last picture
u8 *spider_words;  // the spider is called, with these words (they lie in the room, so they wait there if you're busy)
// spider_says: call the spider with these words. It comes when the sand has come together and you're not reading or typing.
void spider_says(u8 *t) { copy(spider_words, t, length(t) + 1); }
// face_now: 1 = white. As long as Golem is online the desktop is always white, and without internet it has the face you chose.
// (Golem says it: online_down, golem/open/page.c. SETTINGS can switch it off.)
u64 face_now() { if (look_online && get64((u64)desk + DESK_ONLINE)) return 1; return look_face; }
// (how long golem_look waits, lantern/start/close.c)
u64 wait_long;                                             // how long to wait before that, in thousandths of a second (0 = never)
// turn: the yin-yang switch: black and white change places, and after a moment back.
u64 turn_left;
void turn()
{
    if (!motion || turn_left) return;
    turn_left = 1300; set_face(1 - face_now()); say_all();
    if (look_ring) ring_start(wide_ / 2, bar_top / 4);
}
// news_bare: what Golem left for us, without "auto 22:13: " in front. The time is new at every look, so with it the same trouble
// looked like another one each time, and the spider came again and again.
u8 *news_bare(u8 *t)
{
    if (!starts(t, (u8 *)"auto ") || length(t) < 12) return t;
    t = t + 10; while (*t == ':' || *t == ' ') t++;
    return t;
}
// news_failed: the spider's words for a trouble: they name what failed. (The whole reason stands in the lowest line.) The order
// counts: "GitHub: this token isn't right" is about the token.
u8 *news_failed(u8 *t)
{
    if (has(t, (u8 *)"token")) return (u8 *)"TOKEN NEEDED";
    if (has(t, (u8 *)"not sent")) return (u8 *)"NOT SENT";
    if (has(t, (u8 *)"wifi")) return (u8 *)"NO WI-FI";
    if (has(t, (u8 *)"net:")) return (u8 *)"NO INTERNET";
    if (has(t, (u8 *)"GitHub")) return (u8 *)"NO GITHUB";
    if (has(t, (u8 *)"update")) return (u8 *)"UPDATE FAILED";
    if (has(t, (u8 *)"memory")) return (u8 *)"MEMORY FULL";
    return (u8 *)"SOMETHING FAILED";
}
// news: is there something new in the line that Golem left for us? Then the spider brings it, or only its leg, or nothing at all.
void news()
{
    u8 *note = desk + DESK_NOTE; if (!note[0]) return;
    u8 *bare = news_bare(note); u64 h = fingerprint(bare, length(bare)); if (h == get64(room + ROOM_SEEN)) return;
    put64(room + ROOM_SEEN, h); u64 net = get64(room + ROOM_NET); u8 was_ = spider_words[0]; spider_words[0] = 0;
    if (has(note, (u8 *)"a new Golem") || has(note, (u8 *)"there is a new version") || has(note, (u8 *)"a new Lantern")
        || has(note, (u8 *)"a new Needle")) matsya_when(WHEN_NEW);
    else if (has(note, (u8 *)"looked, but") || has(note, (u8 *)"COULDN'T")
        || has(note, (u8 *)"NOT sent")) matsya_when(WHEN_FAILED);
    else if (starts(bare, (u8 *)"the battery is at")) matsya_when(WHEN_BATTERY);
    u64 off = has(note, (u8 *)"couldn't look");
    u64 looked = has(note, (u8 *)"looked on GitHub") || has(note, (u8 *)": a new ") || has(note, (u8 *)"there is a new");
    if (looked && net != 2) { put64(room + ROOM_NET, 2); if (look_ring && motion) ring_start(wide_ / 2, bar_top / 4); }
    if (off) { put64(room + ROOM_NET, 1); if (net == 2 && tell_internet) spider_says((u8 *)"NO INTERNET"); }
    // (SETTINGS, ALERTS: what it doesn't come for)
    else if (looked && !tell_updates && !has(note, (u8 *)"a new task")) { }
    else if (has(note, (u8 *)"a new Lantern")) spider_says((u8 *)"NEW LANTERN");
    else if (has(note, (u8 *)"a new Needle")) spider_says((u8 *)"NEW NEEDLE");
    else if (has(note, (u8 *)"a new Golem") || has(note, (u8 *)"there is a new version")) spider_says((u8 *)"NEW GOLEM");
    else if (has(note, (u8 *)"looked, but") || has(note, (u8 *)"COULDN'T")
        || has(note, (u8 *)"NOT sent")) { if (tell_failures) spider_says(news_failed(bare)); }
    // that is worth the whole spider
    else if (starts(bare, (u8 *)"the battery is at")) { if (tell_battery) spider_says((u8 *)"LOW BATTERY"); }
    else if (!has(note, (u8 *)"nothing new")) {
        // (in the box it stands as in the lowest line, only without the time: "a new task: walk65")
        u8 t[200]; news_words(t, note); u8 *w = t; if (starts(note, (u8 *)"auto ") && length(t) > 8) w = t + 8;
        notice(w); say_all();
    }
    // It comes: then its reason stays too, also when Lantern rests and shows no words. (An older one that still waits, waits on.)
    if (spider_words[0]) news_words(spider_why, note); else spider_words[0] = was_;
}
