// carapace/updates/auto.c: auto: tasks and updates by themselves
//
// When the command screen has been idle for a while (idle_first), and then again and again (idle_again): look on
// GitHub, quietly. New tasks are run and reported. A new Golem is put in, and started. "auto off" stops all that, "auto on"
// brings it back.
//   - If you changed a script yourself, or built your own Golem, no update comes by itself: yours stays until you type update.
//   - On a pendrive of Golem's own (golem/keeps/home.c) it only joins the Wi-Fi. It looks on GitHub when you type update or task, or
//     by itself after you typed auto on, until a restart (carapace/github/key.c).
//   - If something hangs, the PC's own alarm clock restarts it after a while, and the fallback does the rest.

// (how long it waits: idle_first, idle_again and idle_long, golem/keeps/wishes.c. As it came: after 10 seconds, then every 20,
// and after about 10 minutes every 2 minutes)
u64 auto_line;               // is the line above this one auto's? Then it's written over next time

u8 *auto_note;               // while Lantern is open: the line goes here instead, and Lantern shows it (0 = Lantern isn't open)

// auto_says: one line above the prompt, written over every time, so you always see that it looked, when, and what it found.
void auto_says(u8 *what, u8 *more)
{
    u8 t[600]; u8 d[40]; t[0] = 0; d[0] = 0; add_date(d); add(t, (u8 *)"auto "); u64 n = length(t); copy(t + n, d + 11, 2);
    t[n + 2] = ':'; copy(t + n + 3, d + 13, 2); t[n + 5] = 0;
    add(t, (u8 *)": "); add(t, what); add(t, more); if (length(t) > columns - 2) t[columns - 2] = 0;
    if (auto_note) { copy(auto_note, t, 150); auto_note[150] = 0; if (page_text) page_tell(auto_note); return; }
    while (length(t) < columns - 2) add(t, (u8 *)" ");      // wipes out what was there
    if (auto_line && cursor_row() > 0) cursor(0, cursor_row() - 1); else cursor(0, cursor_row());
    show_line(t); auto_line = 1;
}

// auto_clear: something is going to be shown. While Lantern is open, it goes onto a page that nobody needs: Lantern's picture
// stays, with one line about what is going on. (What tasks and updates did stands in the log, and in golem-reports.)
void auto_clear() { if (auto_note && !page_text) page_begin(); }

// news_names: which programs are new, in words: "Golem, Needle". (One bit for each, as look_for_news gives them.)
void news_names(u8 *to, u64 news)
{
    to[0] = 0;
    // (32 less makes it a big letter)
    for (u64 i = 0; i < PROGRAMS; i++) if (news >> i & 1) {
        if (to[0]) add(to, (u8 *)", "); u64 n = length(to); add(to, program(i)); to[n] = (u8)(to[n] - 32);
    }
    if (news == GUIDES) add(to, (u8 *)"guide");
}

// auto_now: one look, called when the command screen is idle. The order: get online, run every new task, then see if there is a
// new Golem. An alarm clock of half an hour runs meanwhile: if anything hangs, the PC restarts.
// nested: Lantern is open, and its sand goes on meanwhile. Then this only looks. If there is something to do, that waits
// (nested_waits) until Lantern has closed.
// NEST_CALM: Eye is open instead. Then a task that only looks and reads runs at once, and Eye shows it live.
enum { NEST_CALM = 2 };
u64 nested, nested_waits;
// task_calm: does every line of this task only look and read? Then nothing of it needs the screen. A command that isn't in this
// row makes the whole task wait until Eye has closed.
u64 task_calm(u8 *first)
{
    u8 name[300]; name[0] = 0; add(name, (u8 *)"tasks\\"); add(name, first); u8 *t = read_file(name); if (!t) return 0;
    u8 *calm = (u8 *)" info list show log check net battery "; u64 good = 1; u64 i = 0;
    while (t[i] && good) {
        while (t[i] == ' ') i++;                           // (run leaves them out too)
        u8 w[20]; u64 n = 1; w[0] = ' ';
        while (t[i] > ' ' && n < 18) { w[n] = t[i]; n++; i++; }
        w[n] = ' '; w[n + 1] = 0;
        if (n > 1 && w[1] != '#') { good = 0; for (u64 k = 0; calm[k]; k++) if (starts(calm + k, w)) good = 1; }
        while (t[i] && t[i] != '\n') i++;
        if (t[i]) i++;
    }
    give(t); return good;
}
// yours_among: which of these new ones wait for you, because you changed or built yours? To find out, all scripts of that program
// have to be read and compared. As long as the same ones are new, that is only done at every tenth look:
// if you put your scripts back as they were, the update comes a few minutes later by itself.
u64 yours_news, yours_was, yours_turn;
u64 yours_among(u64 news)
{
    if (yours_was && news == yours_news && yours_turn % 10) { yours_turn++; return yours_was; }
    yours_news = news; yours_turn = 1; yours_was = 0;
    for (u64 i = 0; i < PROGRAMS; i++) if (news >> i & 1 && yours_(program(i))) yours_was = yours_was | 1 << i;
    return yours_was;
}
void stay_say();                                           // further down: drivers/wifi/stay.c
u64 auto_now()                                             // 1 = it showed something, 0 = auto is off
{
    if (exists((u8 *)"golem\\auto-off")) return 0;
    stay_say(); ear_as((u8 *)"auto"); alarm_under = 1800; alarm_clock(1800); quiet = 1;
    quiet_note[0] = 0; quiet_at = 0; u64 did = 0;
    u64 ran = 1; u8 first[256]; way_begin(); u64 there = online || go_online(0);
    if (there && root_pc && !(token_auto && token[0])) {   // (Golem's own pendrive: online, but nothing is fetched by itself)
        quiet = 0; auto_says((u8 *)"online. Nothing new is fetched by itself (type update or task)", (u8 *)"");
    } else if (there) {
        // What was said on the way to the internet ("wifi: joined ...") is no trouble: we are online. Only what comes after it
        // counts.
        quiet_note[0] = 0; quiet_at = 0;
        u8 *done = read_file((u8 *)"golem\\done.txt"); fetch_tasks(done); give(done);
        for (u64 i = 0; i < 20 && !gave_way; i++) {
            done = read_file((u8 *)"golem\\done.txt"); u64 more = next_task(done, first);
            if (more && nested && (nested != NEST_CALM || !task_calm(first))) { nested_waits = 1; give(done); break; }
            if (more) {
                quiet = 0; auto_clear(); auto_says((u8 *)"a new task: ", first); auto_line = 0; did = 1;
                way_end(); ran = run_task(done, first, 0); way_begin(); quiet = 1; quiet_note[0] = 0; quiet_at = 0;
            }
            give(done); if (!more || !ran) break;         // (it couldn't be noted as done: not again and again)
        }
        if (!nested_waits && !way_out()) unsent_send();
        // GitHub answers the look: then nothing said during that look is trouble, only what was said before it.
        u8 before[200]; copy(before, quiet_note, 200);
        // What you built or changed yourself is left alone: that one waits until you type update.
        u64 news = 0; if (!nested_waits && !way_out()) news = look_for_news(); way_end();
        if (looked) copy(quiet_note, before, 200);
        u64 mine = 0; if (news) mine = yours_among(news); else yours_news = 0;
        u64 shut = news && !mine && stick_locked(); if (news && !mine && !shut && nested) nested_waits = 1;
        if (nested_waits || gave_way) quiet = 0;           // (or you pressed a key: it looks again later)
        else if (shut) { quiet = 0; auto_says((u8 *)"there is a new version, but the pendrive is locked", (u8 *)""); }
        else if (news && !mine) {
            quiet = 0; auto_clear(); u8 names[80]; news_names(names, news); auto_says((u8 *)"a new ", names);
            auto_line = 0; did = 1;
            if (bring_update(0) & 1) {                     // Golem itself is new: that needs a restart. Needle alone doesn't
                if (!update_restarts) {                    // (a setting: you'd rather restart yourself)
                    show_line((u8 *)"auto: a new Golem is in. It begins at the next start");
                    write_log((u8 *)"no restart by itself: a setting", (u8 *)"");
                    if (auto_note) auto_says((u8 *)"a new Golem is in. It begins when you restart", (u8 *)"");
                } else {
                show_line((u8 *)"auto: restarting in 10 seconds (any key: not now)");
                if (page_text) page_tell((u8 *)"a new Golem is in: restarting in 10 seconds (any key: not now)");
                if (!key_within(10000)) { write_file((u8 *)"golem\\tell", (u8 *)"tell\n", 5); stop(0); }
                // You pressed a key: this Golem goes on, and the new one begins at the next start. (The log says so, or it'd look
                // as if the new one never came up.)
                write_log((u8 *)"the restart was put off, by a key", (u8 *)"");
                }
            }
        } else if (!did) {
            quiet = 0; if (quiet_note[0]) auto_says((u8 *)"looked, but: ", quiet_note);
            else if (mine) auto_says((u8 *)"there is a new version, but you changed or built yours. To get it, type: update",
                (u8 *)"");
            else if (news_refused_now) auto_says((u8 *)"something new is there, but it isn't in the guides, so it stays out",
                (u8 *)"");
            else auto_says((u8 *)"looked on GitHub, nothing new", (u8 *)"");
        }
    } else if (gave_way) quiet = 0;
    else { quiet = 0; auto_says((u8 *)"couldn't look: ", quiet_note); }
    quiet = 0; way_end(); gave_way = 0; if (auto_note) page_end();
    alarm_under = 0; alarm_clock(0); ear_as((u8 *)"golem"); return 1;
}

// auto_tell: after a restart by itself, say on GitHub how it went (also if the fallback had to step in). 1 = the check found
// something to look at.
u64 auto_tell()
{
    if (!exists((u8 *)"golem\\tell")) return 0;
    // (no blinking cursor: nothing is typed now)
    delete((u8 *)"golem\\tell"); alarm_under = 600; alarm_clock(600);
    show_line((u8 *)"auto: started after an update, so a check goes to golem-reports");
    if (page_text) { page_tell((u8 *)"updated. checking ..."); ask(screen, 64, screen, 0, 0, 0, 0, 0); }
    record = take(RECORD_SIZE + 8); record_length = 0; check(); u8 *result = record; record = 0;
    if (result) { report_sent = 0; write_report((u8 *)"started by itself after an update", result, record_length); give(result); }
    if (report_sent) write_log((u8 *)"started after the update, check sent", (u8 *)"");
    else write_log((u8 *)"started after the update, check NOT sent", (u8 *)"");
    alarm_under = 0; alarm_clock(0); return problems != 0;
}

// auto_begin: at every start auto is on again, also if you typed "auto off" the last time (his words, 25 Dec, 13:46: "the auto is
// always on for now, like as a default when it starts"). It's also what joins the Wi-Fi network you kept, a few seconds after the
// start: with auto off, nobody would. To make "auto off" last over a restart: SETTINGS, UPDATES, BY THEMSELVES.
void auto_begin() { if (auto_at_start && exists((u8 *)"golem\\auto-off")) delete((u8 *)"golem\\auto-off"); }

// auto_: what happens when you type auto, auto on, auto off or auto now. "Off" is a small file on the pendrive. It lasts until
// the next start (auto_begin).
void auto_(u8 *what)
{
    if (same(what, (u8 *)"off")) write_file((u8 *)"golem\\auto-off", (u8 *)"off\n", 4);
    if (same(what, (u8 *)"on")) {
        delete((u8 *)"golem\\auto-off");
        if (root_pc) { token_auto = token[0] || token_open(); if (!token_auto) return; }
    }
    if (same(what, (u8 *)"now")) { auto_now(); auto_line = 0; return; }
    if (exists((u8 *)"golem\\auto-off")) show_line((u8 *)"auto is off until the next start. auto on: tasks and updates come by themselves when the screen is idle.");
    else if (root_pc && !token_auto) show_line((u8 *)"auto joins your Wi-Fi, and nothing else. auto on: it asks for your password, and then tasks and updates come by themselves until a restart, or until a room opens.");
    else {
        show((u8 *)"auto is on: "); show_number(idle_first / 1000); show((u8 *)" seconds after your last key, and then every ");
        show_number(idle_again / 1000);
        show_line((u8 *)" seconds, tasks run and updates come by themselves. auto off stops it.");
    }
    for (u64 i = 0; i < PROGRAMS; i++) if (yours_(program(i))) {
        show((u8 *)"You changed or built "); show(program(i));
        show_line((u8 *)" yourself, so its updates wait until you type update.");
    }
}
