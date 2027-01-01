// carapace/github/report.c: report: say what happened
// To GitHub if there is internet, and always to the pendrive.

// THE ONES THAT WAIT: a report that couldn't be sent is on the pendrive, and its name goes into golem\unsent.txt, one line each.
// The next time Golem looks on GitHub by itself, it sends them (carapace/updates/auto.c). So a report of the night isn't lost
// only because the internet was away for a moment.
// unsent_file: the file with the names of reports that wait.
u8 *unsent_file() { return (u8 *)"golem\\unsent.txt"; }
// unsent_add: remember the name of a report that couldn't be sent, so that it goes out the next time there is internet.
void unsent_add(u8 *name)
{
    u8 *old = read_file(unsent_file()); u64 n = 0; if (old) n = file_size; if (!old && exists(unsent_file())) return;
    u8 *t = take(n + 200);
    if (t && n < 4000) {
        if (old) copy(t, old, n);
        t[n] = 0; add(t, name); add(t, (u8 *)"\n"); write_file(unsent_file(), t, length(t));
    }
    give(t); give(old);
}
// unsent_send: five at a time. What still can't be sent stays on the list; a file that isn't there any more comes off it.
void write_log(u8 *what, u8 *about);
void unsent_send()
{
    u8 *list_ = read_file(unsent_file()); if (!list_) return; u8 *left = take(file_size + 8); if (!left) { give(list_); return; }
    u8 *p = list_; u64 tries = 0; u64 some = 0;
    while (*p) {
        if (way_out()) tries = 5;                          // (you pressed a key: the rest waits)
        // The next name of the list. After five tries, or one that failed, the others wait for the next time.
        u8 name[128]; u64 n = 0;
        while (*p && *p != '\n') {
            if (n < 120) {
                name[n] = *p; n++;
            }
            p++;
        }
        if (*p) p++;
        name[n] = 0;
        if (n < 9) continue;
        u8 *t = 0; u64 size = 0; if (tries < 5) { t = read_file(name); size = file_size; }
        // The file is gone: then forget it.
        if (tries < 5 && !t && !exists(name)) { some = 1; continue; }
        u64 went = 0;
        // Send it. A key doesn't end this: half a report would be worse than a short wait.
        if (t) {
            tries++; u64 gives = gives_way; gives_way = 0; went = send_file(name + 8, t, size);
            gives_way = gives;
            if (!went) tries = 5;
        }
        give(t);
        // Sent: say so in the log. Not sent: it stays on the list.
        if (went) {
            some = 1; write_log((u8 *)"a report that had waited is sent: ", name);
        } else {
            add(left, name); add(left, (u8 *)"\n");
        }
    }
    if (some) { if (left[0]) write_file(unsent_file(), left, length(left)); else delete(unsent_file()); }
    give(left); give(list_);
}

// token_stars: the last gate before something leaves. The file token.txt itself can't get into a report, but its words can lie
// somewhere else too: in a note you pasted it into, or in a copy with another name.
// Every GitHub token begins in one of three ways, and then come at least 20 letters without a gap. Such a row is turned into
// stars, whoever wrote it and wherever it stands.
void token_stars(u8 *t, u64 n)
{
    for (u64 i = 0; i + 12 < n; i++) {
        if (t[i] != 'g') continue;
        u64 k = 0;
        if (same_bytes(t + i, (u8 *)"github_pat_", 11)) k = 11;
        if (same_bytes(t + i, (u8 *)"ghp_", 4) || same_bytes(t + i, (u8 *)"gho_", 4)) k = 4;
        if (!k) continue;
        u64 m = k; while (i + m < n && token_letter(t[i + m])) m++;
        if (m >= k + 20) fill(t + i + k, '*', m - k);
        i = i + m - 1;
    }
}

u64 report_sent;                                           // did the last one reach GitHub?
// write_report: make a report and send it. "about" is its title. It is always written to the pendrive first: if the internet is
// away, nothing is lost. Then it goes to GitHub, and a photo of the screen after it.
void write_report(u8 *about, u8 *body, u64 n)
{
    u8 name[128];                                          // named after this second; is it taken? Then wait for the next one
    for (u64 i = 0; i < 20; i++) {
        name[0] = 0; add(name, (u8 *)"reports\\"); add_date(name); add(name, (u8 *)".txt"); if (!exists(name)) break; pause(100);
    }
    u8 *all = take(n + 1000); if (!all) { show_line((u8 *)"report: not enough memory"); return; }
    add(all, (u8 *)"Golem 6 report, version "); add_number(all, VERSION, 0); add(all, (u8 *)"\ndate: "); add_date(all);
    add(all, (u8 *)"\nabout: "); add(all, about); add(all, (u8 *)"\n\n");
    u64 head = length(all); copy(all + head, body, n); token_stars(all, head + n);
    make_folder((u8 *)"reports");
    u64 kept = write_file(name, all, head + n); if (!kept) show_line((u8 *)"report: COULDN'T write it to the pendrive");
    // Now to GitHub: the photo first (it shows the screen as it is now), then the text.
    if (token_shown || token_under) show_line((u8 *)"report: no photo goes along, because something of yours is on the screen. Type clear, and then photo");
    u64 picture = take_photo(); u64 with = 0; u64 k = length(name);
    u64 went = send_file(name + 8, all, head + n);
    if (went && picture) {
        copy(name + k - 3, (u8 *)"png", 3); with = send_file(name + 8, png, png_size); copy(name + k - 3, (u8 *)"txt", 3);
    }
    if (picture) give(png);
    report_sent = went;
    if (went && with) show_line((u8 *)"report: sent to golem-reports, with a photo of the screen");
    else if (went) show_line((u8 *)"report: sent to golem-reports");
    else if (kept) { unsent_add(name); show((u8 *)"report: not sent. It's on the pendrive: "); show_line(name); }
    else show_line((u8 *)"report: NOT sent and NOT kept: there's no internet, and the pendrive can't be written to (full? bin empty makes room)");
    give(all);
}

// is_token: is this the file with your token?
u64 is_token(u8 *name)
{
    u64 f = open(name, 1, 0, 0); if (!f) return 0;
    u64 yes_ = get_info(f) && lower(get16((u64)info + 80)) == 't' && lower(get16((u64)info + 82)) == 'o'
        && lower(get16((u64)info + 84)) == 'k';
    close(f); return yes_;
}

// report WORDS, or report FILE
// report: the command: send words, or a file, to GitHub, with a photo of the screen.
void report(u8 *what)
{
    if (record) { show_line((u8 *)"report: a task is reported by itself"); return; }
    if (is_token(what)) { show_line((u8 *)"report: your token doesn't go into a report"); return; }
    u8 *body = read_file(what);
    if (body) { write_report(what, body, file_size); give(body); }
    else if (*what) write_report((u8 *)"a note", what, length(what));
    else write_report((u8 *)"a photo", (u8 *)"(only the photo)", 16);
}
