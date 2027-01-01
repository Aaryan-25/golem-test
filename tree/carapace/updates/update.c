// carapace/updates/update.c: update: put in what is newer
// Golem, Needle and Lantern are fetched one by one, and only if they changed. Only a new Golem needs a restart. The one you have is kept as the one before, and changes of your own are never lost.

// look_for_news: which programs are newer on GitHub? GitHub keeps their fingerprints in a tiny file, one on each line (golem,
// needle, lantern, eye, spider, mantle, and in the seventh line the guides), so looking costs almost no data. The answer has one
// bit for each:
// 1 = golem, 2 = needle, 4 = lantern, 8 = eye, 16 = spider, 32 = mantle, 3 = golem and needle, and so on. 0 = nothing new (or no
// internet).
// 64 = the guides.
enum { GUIDES = 64 };
u64 looked;                                                // did the look itself work?
// print_of: the fingerprint of the one that is installed, 0 = it's damaged or not there. To be sure of it the whole file has to
// be read, and for all six that is 5 MB: a sixth of a second at each look, in which the screen stood still. So it's done once,
// and what came out is kept, together with three things that change when somebody puts another file there: its size, the moment
// it was written, and its last 8 bytes, where the fingerprint stands.
// Asking for those is quick. If all three are as before, it's the same file.
u64 print_known[6]; u64 print_size[6]; u64 print_when[6]; u64 print_tail[6];
u64 print_of(u64 i)
{
    u64 f = open(in_folder(program(i), (u8 *)"newest.efi"), 1, 0, 0);
    if (!f && i == GOLEM) f = open((u8 *)"EFI\\BOOT\\BOOTX64.EFI", 1, 0, 0);
    if (!f) return 0;
    u64 size = 0; u64 when = 0; u8 tail[8]; u8 n[8]; put64((u64)tail, 0); put64((u64)n, 8);
    // (56: the year, month, day, hour, minute, second it was written)
    if (get_info(f)) { size = get64((u64)info + 8); when = get64((u64)info + 56); }
    // (56: go to that place; 32: read)
    if (size > 40 && !ask(f, 56, f, size - 8, 0, 0, 0, 0)) ask(f, 32, f, (u64)n, (u64)tail, 0, 0, 0);
    close(f);
    if (print_known[i] && size == print_size[i] && when == print_when[i]
        && get64((u64)tail) == print_tail[i]) return print_known[i];
    u8 *now = installed(program(i)); u64 m = file_size; u64 print = 0;
    if (whole(now, m)) print = get64((u64)now + m - 8);
    give(now);
    print_known[i] = print; print_size[i] = size; print_when[i] = when; print_tail[i] = get64((u64)tail); return print;
}
// pig_bring: his dancing pig (lantern\pig.bin, lantern/avatar/pig.c) isn't in a program, so it comes by itself, once. The Golem
// before this one doesn't know of it: so it isn't fetched along with the update, but at the first look afterwards.
u64 pig_asked;                                             // 1 = it was asked for since the start
void pig_bring()
{
    u8 *name = (u8 *)"lantern\\pig.bin"; if (pig_asked || exists(name) || stick_locked()) return;
    pig_asked = 1; if (!github((u8 *)"GET", golem_repo(), (u8 *)"pig.bin?ref=ready", (u8 *)".raw", 0, 0)) return;
    if (answer_size < 1000 || !same_bytes(answer, (u8 *)"GOLEMPIG", 8)) return;
    if (write_file(name, answer, answer_size)) write_log((u8 *)"update put in: ", (u8 *)"the dancing pig");
}
// look_for_news: fetch the list of fingerprints from GitHub, and compare it with what is installed. The answer has one bit for
// each program that is new. "looked" says whether GitHub answered at all.
u64 news_sum, news_refused;  // all fingerprints of the last look in one number; and the one that was refused
u64 news_refused_now;                                      // 1 = something new is there, but it was refused
u64 look_for_news()
{
    looked = 0; u64 sum = 7;
    if (!github((u8 *)"GET", golem_repo(), (u8 *)"fingerprint.txt?ref=ready", (u8 *)".raw", 0, 0) || answer_size < 16) return 0;
    u64 news = 0; u8 *t = answer; looked = 1;
    for (u64 i = 0; i < PROGRAMS; i++) {
        u64 theirs = 0; u64 digits = 0;
        while (*t && *t != '\n') { if (*t > 32) { theirs = theirs << 4 | hex_value(lower(*t)); digits++; } t++; }
        if (*t) t++;
        if (digits != 16) break;
        sum = sum * 31 + theirs; u64 ours = print_of(i); if (!ours || ours != theirs) news = news | 1 << i;
    }
    // The seventh line: the guides. If they're missing there, the new programs are refused later on (carapace/updates/guides.c).
    u64 g = 0; for (u64 i = 0; i < 16 && *t; i++) { g = g << 4 | hex_value(lower(*t)); t++; }
    if (g && g != guides_here()) news = news | GUIDES;
    pig_bring();                                           // (from here on, "answer" holds something else)
    // The same ones that were refused before? Then it isn't news: or they'd be fetched again at every look.
    news_sum = sum * 31 + g; if (news && news_sum == news_refused) { news_refused_now = 1; return 0; }
    news_refused_now = 0; return news;
}

// THE NOTE "halfway" in a program's folder: a new one is being put in, and its scripts aren't all on the pendrive yet. If the
// power goes just then, the program is the new one, but some scripts are still old. Golem would take those for your own changes,
// and no update would come by itself any more.
// So the note stays until the last script is there. It holds the new one's fingerprint: if another one is installed, the new one
// never got in.
// halfway_note: write that note into the folder of this program ("who"), with the fingerprint of the new one ("p", n bytes).
void halfway_note(u8 *who, u8 *p, u64 n)
{
    u8 t[24]; t[0] = 0; add_number(t, get64((u64)p + n - 8), 0); make_folder(who);
    write_file(in_folder(who, (u8 *)"halfway"), t, length(t));
}
// finish_updates: at the start (golem/start.c): is there such a note? Then put the scripts there now, out of the program itself.
// What you changed is kept, as in any update: a script that isn't one of the program before this one is yours, and goes into the
// folder mine.
void finish_updates()
{
    for (u64 i = 0; i < PROGRAMS; i++) {
        u8 *who = program(i); u8 *note = read_file(in_folder(who, (u8 *)"halfway")); if (!note) continue;
        u8 *now = installed(who); u64 n = file_size; u8 t[24]; t[0] = 0; u64 good = 1;
        if (whole(now, n)) add_number(t, get64((u64)now + n - 8), 0);
        if (t[0] && same(t, note)) {
            show((u8 *)"The last update of "); show(who);
            show_line((u8 *)" was cut off. Putting the rest of its scripts there ...");
            alarm_clock(300);
            u64 from = code_at; u64 size = code_size;
            u8 *was = read_file(in_folder(who, (u8 *)"before.efi")); u8 *old = (u8 *)"";
            u64 old_size = 0;
            if (whole(was, file_size) && !exists(in_folder(who, (u8 *)"built"))) { old = was + code_at; old_size = code_size; }
            good = put_code(who, now + from, size, old, old_size); if (good) delete(in_folder(who, (u8 *)"built"));
            give(was); alarm_clock(60);
        }
        if (good) delete(in_folder(who, (u8 *)"halfway")); give(now); give(note);
    }
}

// bring_one: put in the new one that lies in the update folder. 1 = it's in.
u64 is_new[6];                                             // a new one is in: open that one next time
u64 tell_new[6];                                           // ... and when it has opened, say so on GitHub
u64 bring_one(u8 *who)
{
    u8 from[60]; from[0] = 0; add(from, (u8 *)"update\\"); add(from, who); add(from, (u8 *)".efi");
    u8 *fresh = read_file(from); u64 n = file_size; u8 *now = installed(who); u64 m = file_size; u64 in = 0;
    if (whole(fresh, n)) {
        // The scripts that belong to the one you have now. None, if you built it here: then yours are always kept. No Needle yet?
        // Before Golem 9 it was a part of Golem, so its scripts are in the Golem before this one.
        u8 *was = now; u64 was_size = m; u8 *none = (u8 *)"";
        if (!now) { was = read_file((u8 *)"golem\\before.efi"); was_size = file_size; }
        u8 *old = none; u64 old_size = 0;
        if (exists(in_folder(who, (u8 *)"built"))) old = none;
        else if (whole(was, was_size)) { old = was + code_at; old_size = code_size; }
        halfway_note(who, fresh, n);
        if (put_in(who, fresh, n)) {
            whole(fresh, n);
            if (put_code(who, fresh + code_at, code_size, old, old_size)) delete(in_folder(who, (u8 *)"halfway"));
            delete(in_folder(who, (u8 *)"built")); delete(from); in = 1; u8 v[120]; u8 w[24]; v[0] = 0; add(v, who);
            add(v, (u8 *)" ");
            if (now) { version_of(w, now, m); add(v, w); add(v, (u8 *)" to "); }
            version_of(w, fresh, n); add(v, w); write_log((u8 *)"update put in: ", v); show((u8 *)"update: "); show_line(v);
            for (u64 i = 1; i < PROGRAMS; i++) if (same(who, program(i))) { is_new[i] = 1; tell_new[i] = 1; }
        }
        else delete(in_folder(who, (u8 *)"halfway"));
        if (!now) give(was);
    }
    give(fresh); give(now); return in;
}

// bring_update: fetch what is new, and only that; ask (if "asking"); put it in. The answer is like the one of look_for_news.
// On a locked pendrive nothing can be put in, so nothing is fetched either.
u64 bring_update(u64 asking)
{
    if (record) { show_line((u8 *)"update: not from inside a task"); return 0; }
    if (stick_locked()) { stick_says((u8 *)"update"); return 0; }
    // What is new? Without internet, whatever lies in the folder update is taken: that's the way with a second pendrive.
    make_folder((u8 *)"update"); u64 news = look_for_news(); u64 there = 0; u64 from_github = looked;
    if (!from_github) show_line((u8 *)"update: nothing from GitHub, so only the pendrive's update folder is looked at");
    // First the guides: without them nothing is put in.
    if (from_github) delete(guides_fresh());
    if (from_github && news & GUIDES && !guides_fetch()) {
        show_line((u8 *)"update: the guides didn't come, so all wait for the next time (they belong together)"); return 0;
    }
    // Fetch each new program into the folder update. If one of them doesn't come, none is used: they were made for each other.
    for (u64 i = 0; i < PROGRAMS; i++) {
        u8 name[60]; name[0] = 0; add(name, (u8 *)"update\\"); add(name, program(i)); add(name, (u8 *)".efi");
        if (from_github) {
            if (!(news >> i & 1)) { delete(name); continue; }
            u8 path[60]; path[0] = 0; add(path, program(i)); add(path, (u8 *)".efi?ref=ready");
            if (!github((u8 *)"GET", golem_repo(), path, (u8 *)".raw", 0, 0)) {
                for (u64 j = 0; j <= i; j++) {
                    name[0] = 0; add(name, (u8 *)"update\\"); add(name, program(j));
                    add(name, (u8 *)".efi"); delete(name);
                }
                show_line((u8 *)"update: one of them didn't come, so all wait for the next time (they belong together)");
                return 0;
            }
            if (!write_file(name, answer, answer_size)) {
                show_line((u8 *)"update: COULDN'T write it to the pendrive");
                for (u64 j = 0; j <= i; j++) {
                    name[0] = 0; add(name, (u8 *)"update\\"); add(name, program(j));
                    add(name, (u8 *)".efi"); delete(name);
                }
                return 0;
            }
        }
        // Look at what came: is it whole, and is it really another one?
        u8 *fresh = read_file(name); u64 n = file_size; if (!fresh) continue;
        u8 *now = installed(program(i)); u64 m = file_size;
        if (!whole(fresh, n)) { show(name); show_line((u8 *)" is damaged or isn't one of ours, so it stays out"); delete(name); }
        else if (now && m == n && same_bytes(now, fresh, n)) delete(name);
        else {
            there = there | 1 << i; u8 v[24]; version_of(v, fresh, n); show((u8 *)"A new "); show(program(i));
            show((u8 *)": version "); show(v); show((u8 *)", "); show_number(n); show((u8 *)" bytes, "); show_number(code_size);
            show_line((u8 *)" of them its raw code. It is whole.");
        }
        give(now); give(fresh);
    }
    if (there && !guides_check(there)) {                   // nothing of it goes in, and it isn't fetched again and again
        news_refused = news_sum; delete(guides_fresh()); for (u64 i = 0; i < PROGRAMS; i++) {
            u8 name[60]; name[0] = 0; add(name, (u8 *)"update\\"); add(name, program(i)); add(name, (u8 *)".efi"); delete(name);
        }
        return 0;
    }
    if (!there) {                                          // only the guides: they go in without a question, they're no program
        if (guides_in()) { show_line((u8 *)"update: the guides are new. Type guide to read them"); return GUIDES; }
        if (news_refused_now) show_line((u8 *)"update: something new is there, but it isn't in the guides, so it stays out");
        else show_line((u8 *)"update: you already have the newest");
        return 0;
    }
    // Say what changed, and ask, if there is somebody to ask.
    if (from_github && github((u8 *)"GET", golem_repo(), (u8 *)"changes.txt?ref=ready", (u8 *)".raw", 0, 0)) {
        show_line((u8 *)"What changed, newest first:");
        if (asking) show_pages(answer, answer_size); else show_n(answer, answer_size);
    }
    show((u8 *)"What you have now is kept, and if a new one doesn't start, the old one does.\n");
    if (asking) { show((u8 *)"Put it in?"); if (!page_yes()) { show_line((u8 *)"update: nothing changed"); return 0; } }
    // Put them in, one by one. What was there stays as the one before.
    u64 in = 0; for (u64 i = 0; i < PROGRAMS; i++) if (there >> i & 1 && bring_one(program(i))) in = in | 1 << i;
    if (in) guides_in();
    if (asking && in & 1) show_line((u8 *)"update: done. Type restart to use it.");
    else if (asking && in) show_line((u8 *)"update: done. No restart needed.");
    return in;
}

// update: what happens when you type it.
void update() { bring_update(1); }
