// carapace/health/health.c: the command health: all of it, one part after the other
// (It belongs to carapace/health/found.c, which says what all of it is about.)

// ---- All of it
// health_file: where the last test lies. Eye reads it for its page HEALTH.
u8 *health_file() { return (u8 *)"eye\\health.txt"; }
// HISTORY: one line for each test, in golem\health-history.txt: the day, how much the battery can still hold, how full it is, the
// heat, the free room. So slow wear can be seen. At most 400 lines; then the oldest go.
// history_file: the file with one line for each test.
u8 *history_file() { return (u8 *)"golem\\health-history.txt"; }
void battery_short(u8 *to);                                // further down: drivers/power/battery.c
// health_note: add today's line to the history, and take the oldest ones away.
void health_note()
{
    u8 l[200]; l[0] = 0; add_date(l); l[10] = 0; battery_short(l);
    u8 c[16]; fill(c, 0, 16); do_order(48, 0, (u64)c);
    u64 intel = same_bytes(c + 4, (u8 *)"Genu", 4) && get32((u64)c) >= 6;
    if (intel) do_order(48, 6, (u64)c);
    if (intel && c[0] & 1) {
        u64 top = do_order(80, S_HOTTEST, 0) >> 16 & 127; add(l, (u8 *)", heat ");
        add_number(l, top - (do_order(80, S_HEAT, 0) >> 16 & 127), 0); add(l, (u8 *)" C");
    }
    add(l, (u8 *)"\n"); u8 *old = read_file(history_file()); u64 n = 0;
    if (old) n = file_size;
    u64 from = 0; u64 lines = 0;
    for (u64 i = n; i > 0 && lines < 400; i--) if (old[i - 1] == '\n') {
        lines++;
        if (lines == 400) from = i;
    }
    u8 *t = take(n - from + 210);
    if (t) {
        if (old) copy(t, old + from, n - from);
        t[n - from] = 0; add(t, l); write_file(history_file(), t, length(t));
    }
    give(t); give(old);
}
// health_history: show the line that each earlier test left behind, so you see how battery and heat change over the weeks.
void health_history()
{
    u8 *t = read_file(history_file());
    if (t) show_pages(t, file_size);
    else show_line((u8 *)"health: no test was kept yet. Type: health test");
    give(t);
}
// health_test: test all nine parts, one after the other, and write down what was found. 1 = it's done, and in the file.
u64 health_test()                                          // 1 = it's done, and in the file
{
    if (!orders_start()) { show_line((u8 *)"health: not enough memory"); return 0; }
    found_text = take(FOUND_ROOM + 8); found_size = 0; h[0] = 0;
    if (!found_text) { show_line((u8 *)"health: not enough memory"); return 0; }
    u64 s = ticks(); pause(50); ticks_each = (ticks() - s) / 50 + 1; u8 t[40]; t[0] = 0; add_date(t); found_put((u8 *)"tested|");
    found_put(t); found_put((u8 *)"\n");
    tests_begin(); if (!tests_on) show_line((u8 *)"Testing every part of this PC. The memory takes longest.");
    // (this also wakes the parts that the firmware hasn't looked at yet, like the disk)
    test_now(0); usb_look(0); health_processor();
    test_now(1); health_cores();
    test_now(2); health_memory();
    test_now(3); health_pendrive();
    test_now(4); health_places();
    test_now(5); health_battery();
    test_now(6); health_disk();
    test_now(7); u64 net_ = health_internet();
    test_now(8); health_golem();
    drivers_usb(); drivers_rest(); drivers_chips(); make_folder((u8 *)"eye");
    u64 went = write_file(health_file(), found_text, found_size);
    if (!went) test_low((u8 *)"health: COULDN'T write it down");
    if (record) show_n(found_text, found_size);
    else if (net_) {
        test_low((u8 *)"Sending it to golem-reports ..."); quiet = 1; write_report((u8 *)"health", found_text, found_size);
        quiet = 0;
    }
    tests_end(); give(found_text); found_text = 0; health_note(); return went;
}
