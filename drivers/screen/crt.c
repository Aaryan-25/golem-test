// drivers/screen/crt.c: the flat CRT: on and off, and the command crt
// (It belongs to drivers/screen/glass.c, which says what all of it is about.)

// ---- On and off
u8 *glass_why; u64 g_seen;                                 // why it isn't on; 1 = it ran well since the start
// glass_note: the note that lies there while the CRT is started. Still there at the next start: the CRT stays off.
u8 *glass_note() { return (u8 *)"golem\\glass-trying"; }
// glass_forget: give the memory back.
void glass_forget()
{
    give(g_clean); give(g_made); give(g_light); give(g_fade); give(g_side); give((u8 *)g_column);
    give(g_row); g_row = 0; g_clean = 0; g_made = 0; g_light = 0; g_fade = 0; g_side = 0; g_column = 0;
}
// glass_ready: find the screen, take the memory, and begin with what is on the screen now. 0 = it can't be done, glass_why says
// why.
u64 glass_ready()
{
    if (g_clean) return 1;
    if (!orders_start()) { glass_why = (u8 *)"there isn't enough memory"; return 0; }
    if (!ticks_each) { u64 s = ticks(); pause(20); ticks_each = (ticks() - s) / 20 + 1; }
    if (ask(boot, 320, (u64)name_screen, 0, (u64)&g_gop, 0, 0, 0)) {
        glass_why = (u8 *)"this PC has no picture we can reach";
        return 0;
    }
    u8 *dots = screen_copy(); g_wide = copy_wide; g_high = copy_high;
    if (!dots || g_wide > 4000 || g_high > 3200 || g_wide % 2) {
        give(dots); glass_why = (u8 *)"this screen can't be read";
        return 0;
    }
    // (a little more behind each: eight dots are looked at together, also at the end of a line)
    u64 n = g_wide * g_high + 64; g_strips = (g_high + STRIP - 1) / STRIP;
    g_clean = take(n * 4); g_made = take(n * 4); g_light = take(n); g_fade = take(n);
    g_side = take(n); g_column = (u64 *)take(g_wide * 8 + 64);
    g_row = take(g_wide * 4 + 64);
    if (!g_clean || !g_made || !g_light || !g_fade || !g_side || !g_column || !g_row) {
        give(dots); glass_forget(); glass_why = (u8 *)"there isn't enough memory"; return 0;
    }
    g_dice = ticks() | 1; for (u64 y = 0; y < g_high; y++) glass_row((u64)dots + y * g_wide * 4, 0, y, g_wide, 0);
    give(dots); return 1;
}
// glass_begin: step into the place of the firmware's order.
u64 glass_begin()
{
    if (g_on) return 1;
    glass_tables(); if (!glass_ready()) return 0;
    if (!g_door) {
        if (ask(boot, 64, 1, 64, (u64)&g_door, 0, 0, 0)) {
            g_door = 0; glass_forget(); glass_why = (u8 *)"there isn't enough memory";
            return 0;
        }
        copy((u8 *)g_door, o_glass, 56); put64(g_door + G_SIGN, GLASS); put64(g_door + G_ENTRY, my_entry());
    }
    if (!g_timer && ask(boot, 80, 0x80000200, 8, my_entry(), 0, (u64)&g_timer, 0)) g_timer = 0;
    if (!g_timer || ask(boot, 88, g_timer, 1, 300000, 0, 0, 0)) {
        glass_forget(); glass_why = (u8 *)"the firmware gives no timer";
        return 0;
    }
    g_old = get64(g_gop + 16); put64(g_gop + 16, g_door); g_on = 1; if (!g_plain) glass_picture(1); return 1;
}
// glass_end: give the order back, and show the clean picture.
void glass_end()
{
    if (!g_on) return;
    ask(boot, 88, g_timer, 0, 0, 0, 0, 0); g_on = 0; put64(g_gop + 16, g_old);
    firmware_function go = (firmware_function)g_old;
    go(g_gop, (u64)g_clean, 2, 0, 0, 0, 0, g_wide, g_high, g_wide * 4); glass_forget();
}
// glass_note_out: a note in memory that every program can find (as in drivers/touch/finger.c). Needle's extension crt writes 1
// there to hide the CRT for a moment, and 0 to show it again.
u8 name_glass[16] = { 'G', 'O', 'L', 'E', 'M', '-', 'G', 'L', 'A', 'S', 'S', '-', '0', '0', '0', '1' };
u64 g_share, g_away, g_program;                            // where the note is; hidden by it; which program is open
void glass_note_out()
{
    if (g_share) return;
    g_share = (u64)take(16);
    if (g_share && ask(boot, 192, (u64)name_glass, g_share, 0, 0, 0, 0)) {
        give((u8 *)g_share); g_share = 0;
    }
}
// glass_over: program number i is opened now. Does the CRT lie over it? (The setting: only Needle, all but rooms, or everything.)
void glass_over(u64 i)
{
    u64 was = g_plain; g_program = i; g_plain = g_away || (crt_where == 0 && i != NEEDLE) || (crt_where == 1 && i == MANTLE);
    if (!g_on || was == g_plain) return;
    if (!g_plain) { glass_picture(1); return; }
    firmware_function go = (firmware_function)g_old; go(g_gop, (u64)g_clean, 2, 0, 0, 0, 0, g_wide, g_high, g_wide * 4);
}
// glass_tick: the timer: make what is still to be made. And look whether somebody wants it hidden.
void glass_tick()
{
    if (!g_on || g_busy) return;
    if (g_share && (get64(g_share) != 0) != g_away) { g_away = !g_away; glass_over(g_program); }
    if (!g_plain && ticks() - g_last > ticks_each * G_FRAME) glass_picture(0);
}
// glass_well: it has run for a while without a freeze, or the PC is switched off properly: the note may go. (Golem comes by here
// whenever Lantern calls it or closes, and at the end.)
u64 g_since;                                               // when it was switched on
void glass_well(u64 end)
{
    if (g_on && !g_seen && (end || (ticks() - g_since) / ticks_each > 5000)) { g_seen = 1; delete(glass_note()); }
}
// glass_wish: the settings were read: make them real.
u64 g_mark;                                                // the settings that the tables were made for
u64 glass_may;                                             // 1 = the start is over, so it may begin
void glass_wish()
{
    if (!glass_may) return;
    glass_well(0); if (!crt_wanted) { glass_well(1); glass_end(); return; }
    u64 mark = 1 + crt_glow + crt_lines * 4 + crt_fading * 16 + crt_flicker * 64 + crt_static * 128 + crt_gleam * 256;
    glass_over(g_program);
    if (g_on) {
        if (mark != g_mark) {
            g_mark = mark; glass_tables();
            if (!g_plain) glass_picture(1);
        }
        return;
    }
    if (exists(glass_note())) { glass_why = (u8 *)"the PC froze when it was tried last time. To try again: crt on"; return; }
    if (!write_file(glass_note(), (u8 *)"trying\n", 7)) { glass_why = (u8 *)"the pendrive can't be written to"; return; }
    // (the note stays until it has run well for a while: glass_well)
    g_mark = mark; if (glass_begin()) { glass_note_out(); g_since = ticks(); g_seen = 0; } else delete(glass_note());
}

// glass_try: how long does a picture take? Every strip, with everything that can be on, 20 times; first only the making, then
// with handing it to the screen. In a task the photo goes to golem-reports.
void glass_try()
{
    u64 was = g_on;
    if (!was) {
        glass_tables();
        if (!glass_ready()) {
            show((u8 *)"crt: "); show_line(glass_why);
            return;
        }
        g_old = get64(g_gop + 16);
    }
    // (as if everything had changed: the worst that can be)
    u64 s = ticks(); for (u64 i = 0; i < 20; i++) {
        for (u64 k = 0; k < g_strips; k++) glass_fade(k);
        glass_picture(1);
    }
    u64 all = (ticks() - s) / (ticks_each / 1000 + 1) / 20; u64 a = 0;
    // how much of that is only handing it over
    firmware_function go = (firmware_function)g_old; s = ticks();
    for (u64 i = 0; i < 20; i++) go(g_gop, (u64)g_made, 2, 0, 0, 0, 0, g_wide, g_high, g_wide * 4);
    a = (ticks() - s) / (ticks_each / 1000 + 1) / 20;
    // and the usual picture: nothing new, only the static
    s = ticks(); for (u64 i = 0; i < 20; i++) glass_picture(0);
    u64 quiet_ = (ticks() - s) / (ticks_each / 1000 + 1) / 20;
    if (record) {
        u8 *p = take(g_wide * g_high * 4 + 8); if (p) copy(p, g_made, g_wide * g_high * 4);
        if (!token_shown && !token_under && make_png_of(p, g_wide, g_high, 4)) {
            u8 name[100]; name[0] = 0; add(name, (u8 *)"reports\\"); add_date(name); add(name, (u8 *)"_crt.png");
            if (send_file(name + 8, png, png_size)) { show((u8 *)"crt: sent "); show_line(name + 8); }
            give(png);
        }
    }
    else pause(1500);
    if (!was) { go(g_gop, (u64)g_clean, 2, 0, 0, 0, 0, g_wide, g_high, g_wide * 4); glass_forget(); }
    show((u8 *)"A whole picture with everything new: "); show_number(all);
    show((u8 *)" millionths of a second. Of that, handing it over: ");
    show_number(a); show((u8 *)". When only the static moves: "); show_number(quiet_); show_line((u8 *)".");
}
// glass_command: crt, crt on, crt off, crt try. On and off are kept like in SETTINGS.
void glass_command(u8 *w)
{
    if (same(w, (u8 *)"try")) { glass_try(); return; }
    if (same(w, (u8 *)"on")) { delete(glass_note()); wish_set((u8 *)"crt", (u8 *)"on"); wishes_read(); }
    if (same(w, (u8 *)"off")) { wish_set((u8 *)"crt", (u8 *)"off"); wishes_read(); }
    if (g_on) show_line((u8 *)"The CRT is on. How strong each part of it is: SETTINGS, LOOK, CRT.");
    else if (crt_wanted) { show((u8 *)"The CRT isn't on: "); show_line(glass_why); }
    else show_line((u8 *)"The CRT is off. crt on: switch it on. crt try: how long a picture takes.");
}
