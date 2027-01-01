// carapace/github/task.c: task: run what Claude wrote, and send back what happened
// A task is a text file with one Golem command on each line. Each task runs once.

void run(u8 *line);          // further down: golem/commands/run.c: runs one command
u64 page_yes();              // further down: golem/open/page.c: asks for a yes, on the screen or in Lantern

// was_done: is this name one of the lines in golem\done.txt?
u64 was_done(u8 *done, u8 *name)
{
    u64 n = length(name);
    while (done && *done) {
        if (starts(done, name) && done[n] == '\n') return 1; while (*done && *done != '\n') done++; if (*done) done++;
    }
    return 0;
}

// On a pendrive of Golem's own the folder tasks lies on the PC, and a virus may have been there. So there a task only runs if
// this Golem has just fetched it from GitHub itself: task_names holds those names, each with a line end behind it.
u8 task_names[4200];
// fetch_tasks: bring the waiting tasks from GitHub into the tasks folder.
void fetch_tasks(u8 *done)
{
    if (!github((u8 *)"GET", reports_repo(), (u8 *)"tasks", (u8 *)"+json", 0, 0)) {
        if (!quiet) show_line((u8 *)"task: nothing from GitHub, so only the pendrive's tasks folder is looked at"); return;
    }
    // The list has   "name": "2026-12-23_look.txt"   for each file. Copy the names out first: the next question overwrites it.
    u8 names[4096]; u64 count = 0; u8 *p = answer;
    while (*p && count < 16) {
        if (!starts(p, (u8 *)"\"name\":")) { p++; continue; }
        p = p + 7; while (*p == ' ') p++;
        if (*p != '"') continue;
        p++; u64 n = 0; u64 good = 1;
        while (*p && *p != '"') {
            u64 c = *p;
            if (!((c >= '0' && c <= '9') || (lower(c) >= 'a' && lower(c) <= 'z') || c == '-' || c == '_' || c == '.')) good = 0;
            if (n < 200) { names[count * 256 + n] = (u8)c; n++; } p++;
        }
        names[count * 256 + n] = 0;
        if (good && n > 4 && n < 200 && names[count * 256] != '.' && !was_done(done, names + count * 256)) count++;
    }
    for (u64 i = 0; i < count; i++) {
        u8 path[300]; path[0] = 0; add(path, (u8 *)"tasks/"); add(path, names + i * 256);
        if (!github((u8 *)"GET", reports_repo(), path, (u8 *)".raw", 0, 0)) return;
        if (answer_size >= 100000 || !write_file(path, answer, answer_size)) continue;
        u8 *t = names + i * 256;
        if (!was_done(task_names, t) && length(task_names) + length(t) < 4190) {
            add(task_names, t); add(task_names, (u8 *)"\n");
        }
    }
}

// ---- The log: what happened, one line each, newest last (golem\log.txt; "log" shows it)
//
// write_log: put one line behind the others, with the date. When the log gets longer
// than 6000 letters, the oldest lines go.
void write_log(u8 *what, u8 *about)
{
    u8 *old = read_file((u8 *)"golem\\log.txt"); u64 n = 0; if (old) n = file_size;
    if (!old && exists((u8 *)"golem\\log.txt")) return;     // it's there, but can't be read now: don't write over it
    u8 *t = take(n + 700); if (!t) { give(old); return; }
    // too long: forget the oldest
    u8 *from = old; while (n > 6000) { while (n > 0 && *from != '\n') { from++; n--; } if (n > 0) { from++; n--; } }
    if (n) copy(t, from, n);
    add_date(t); add(t, (u8 *)"  "); add(t, what); add(t, about); add(t, (u8 *)"\n");
    write_file((u8 *)"golem\\log.txt", t, length(t)); give(t); give(old);
}

// show_log: walk back from the end, counting lines, and show from there on.
void show_log(u64 lines)                                   // the last so many lines
{
    u8 *t = read_file((u8 *)"golem\\log.txt"); if (!t) { if (lines > 10) show_line((u8 *)"log: nothing happened yet"); return; }
    u64 i = file_size; u64 seen = 0; while (i > 0) { if (t[i - 1] == '\n') { seen++; if (seen > lines) break; } i--; }
    show(t + i); give(t);
}

// next_task: the oldest one that hasn't run yet (their names start with the date). Its name goes into "first". 0 = none.
u64 next_task(u8 *done, u8 *first)
{
    first[0] = 0; u64 folder = open((u8 *)"tasks", 1, 0, 0); if (!folder) return 0;
    while (next_in(folder)) {
        if (get64((u64)info + 72) & 16 || was_done(done, found) || (root_pc && !was_done(task_names, found))) continue;
        // (left over from a power cut while saving)
        u64 z = length(found); if (z > 4 && (same(found + z - 4, (u8 *)".was") || same(found + z - 4, (u8 *)".new"))) continue;
        u64 i = 0; while (found[i] && found[i] == first[i]) i++;
        if (!first[0] || found[i] < first[i]) copy(first, found, 256);
    }
    close(folder); return first[0] != 0;
}

u64 stop_after;                                            // a task said restart or off: do that when its report is sent
void stop(u64 how);                                        // further down: golem/commands/look.c

// run_task: show it, ask (if "asking"), run it line by line, and report. Everything shown is recorded, and becomes the report.
u64 run_task(u8 *done, u8 *first, u64 asking)
{
    u8 name[300]; name[0] = 0; add(name, (u8 *)"tasks\\"); add(name, first);
    u8 *body = read_file(name); u64 n = file_size;
    if (!body) { show_line((u8 *)"task: can't read it"); n = 0; }
    show((u8 *)"---- task "); show_line(first);
    if (asking) {
        if (body) show_pages(body, n); show((u8 *)"---- Run it?");
        if (!page_yes()) { show_line((u8 *)"task: not run"); give(body); return 1; }
    }
    // Remember that it ran, before it runs: a task that stops the PC must not start again and again.
    // (it's there, but can't be read: don't write over it)
    u64 kept_ = 0;
    if (!done && exists((u8 *)"golem\\done.txt")) {
        show_line((u8 *)"task: golem\\done.txt can't be read, so nothing runs"); give(body);
        return 0;
    }
    u64 old = 0; if (done) old = length(done);
    u8 *more = take(old + 300);
    if (more) {
        if (done) add(more, done); add(more, first); add(more, (u8 *)"\n");
        kept_ = write_file((u8 *)"golem\\done.txt", more, length(more)); give(more);
    }
    if (!kept_) {
        show_line((u8 *)"task: it can't be noted that it ran (pendrive full?), so it doesn't run");
        give(body);
        return 0;
    }

    record = take(RECORD_SIZE + 8); record_length = 0; stop_after = 0; u8 line[256]; u64 i = 0;
    while (i < n) {
        u64 j = 0;
        while (i < n && body[i] != '\n') { if (body[i] != 13 && j < 255) { line[j] = body[i]; j++; } i++; }
        line[j] = 0; i++;
        if (j == 0 || line[0] == '#') continue;            // empty lines and notes
        show((u8 *)"> "); show_line(line); run(line);
    }
    u8 *result = record; record = 0;
    if (result) { report_sent = 0; write_report(first, result, record_length); give(result); }
    if (report_sent) write_log((u8 *)"task run, report sent: ", first);
    else write_log((u8 *)"task run, report NOT sent: ", first);
    give(body); if (stop_after) stop(stop_after - 1);
    return 1;
}

// task: what happens when you type it. Fetch what is waiting on GitHub, take the oldest one, show it, and run it if you say yes.
void task()
{
    if (record) { show_line((u8 *)"task: a task can't start another task"); return; }
    u8 *done = read_file((u8 *)"golem\\done.txt"); u8 first[256]; fetch_tasks(done);
    if (!next_task(done, first)) show_line((u8 *)"task: no tasks waiting");
    // Lantern is open underneath, and a task may need the whole screen (or open Lantern itself). So only say that one is there.
    // Lantern knows these words (task_waits, lantern/start/act.c): it closes, and sends this command again.
    else if (page_stop) { show((u8 *)"task: one waits: "); show_line(first); }
    else { run_task(done, first, 1); alarm_clock(0); }
    give(done);
}
