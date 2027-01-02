// golem/open/lantern.c: Lantern is open: what it asks for
// (It belongs to golem/open/program.c, which says what all of it is about.)

// looked_for: how long nobody typed, after so many looks: the first 30 come quickly, the others seldom.
u64 looked_for(u64 n) { if (n > 30) return 30 * idle_again + (n - 30) * idle_long; return n * idle_again; }
// lantern_asks: Lantern is open, and calls us: do the line on the desk (what = 1), or look on GitHub (2). Meanwhile the
// firmware's timer lets Lantern draw, so the sand goes on. The answer, added up: 1 = done, 2 = the plain screen was used, 4 =
// Lantern has to close now: there's something to do that needs the whole screen, or a newer Lantern is there.
u64 looks;                                                 // how many times it looked since your last key
u64 idle_wait;                                             // how long to wait for a key before looking on GitHub
u64 lantern_asks(u64 what)
{
    if (pulled()) return 5;                                // (the pendrive is out: Lantern has to close)
    u8 *line = desk + DESK_LINE; u64 out = 1; u8 *was = auto_note; stay_free = 0;
    wishes_read(); diary_sometimes(); page_stop = get64((u64)desk + DESK_LANTERN); page_face = get64((u64)desk + DESK_FACE);
    if (what == 1) {
        looks = 0; idle_wait = idle_first; auto_note = 0; page_new(); page_title(line);
        page_begin(); run(line); line[0] = 0; token_under = 0;
        if (page_text) page_keep(); else {
            color(TURNED); show((u8 *)" any key: back to Lantern "); color(NORMAL);
            key_within(600000); clear(); page_on = 0; out = 3;
        }
    } else {
        auto_note = desk + DESK_NOTE; looks++; idle_wait = idle_again; if (looks > 30 && net_there) idle_wait = idle_long;
        tell_about(LANTERN); nested = 1; nested_waits = 0; auto_now(); nested = 0; if (nested_waits) out = 5;
        // (Lantern brings it with the spider's leg)
        u8 low[80]; if (!nested_waits && battery_warn(low)) copy(desk + DESK_NOTE, low, length(low) + 1);
        nested_waits = 0;
        u64 w = idle_wait; if (w < 30000) w = 30000;
        put64((u64)desk + DESK_WAIT, w);
    }
    if (open_eye || open_spider || !open_lantern || is_new[LANTERN]) out = out | 4;
    page_down(kept_page, kept_size, kept_new, 0); put64((u64)desk + DESK_KNOWS, 1); if (!(out & 4)) kept_new = 0;
    put64((u64)desk + DESK_AIR, (u64)shelf);               // where the networks lie, for the page WI-FI (drivers/wifi/shelf.c)
    online_down(); auto_note = was; page_stop = 0; stay_free = 1; return out;
}

// lantern_round: open Lantern, and do what it wants, until you leave it. What a command shows, Lantern shows on a page.
void lantern_round(u8 *line)
{
    // a new one starts with empty memory
    if (is_new[LANTERN] || !open_file_[LANTERN]) {
        give((u8 *)get64((u64)desk + DESK_ROOM));
        put64((u64)desk + DESK_ROOM, (u64)take(ROOM_SIZE));
    }
    token_shown = kept_token;                              // Lantern covers the whole screen, so only what is on its page counts
    // looking stops the sand for a moment, so not too often
    auto_note = desk + DESK_NOTE; u64 w = idle_wait; if (w < 30000) w = 30000;
    // but a Wi-Fi network that is remembered is joined right after the start
    if (!online && !looks && wifi_by_itself && wifi_fits_kept()) w = 4000;
    put64((u64)desk + DESK_WAIT, w * !exists((u8 *)"golem\\auto-off")); line[0] = 0;
    page_down(kept_page, kept_size, kept_new, 0); put64((u64)desk + DESK_CALL, my_entry());
    put64((u64)desk + DESK_LANTERN, 0);
    if (open_settings) put64((u64)desk + DESK_PLACE, 1);
    open_settings = 0;
    online_down(); u64 wants = open_program(LANTERN); put64((u64)desk + DESK_LANTERN, 0);
    kept_new = 0; u64 pages = get64((u64)desk + DESK_KNOWS);
    page_face = get64((u64)desk + DESK_FACE);
    if (wants == WANTS_NOTHING) {
        ask(screen, 64, screen, 1, 0, 0, 0, 0); clear();
        show_line((u8 *)"Lantern can't be opened now. update can bring another one.");
        open_lantern = 0;
    }
    if (wants == WANTS_NEEDLE) {
        clear(); open_lantern = 0;
        if (line[0]) {
            page_title(line); put64((u64)desk + DESK_DO, 1); put64((u64)desk + DESK_BACK, 1);
        } else show_line((u8 *)"Esc: back to Lantern     Ctrl+E: Needle's menu     help: all commands\n");
    }
    if (wants == WANTS_LOOK && !play) {
        looks++; idle_wait = idle_again;
        if (looks > 30 && net_there) idle_wait = idle_long;
        tell_about(LANTERN); auto_now();
    }
    if (wants == WANTS_RUN) {
        looks = 0; idle_wait = idle_first; auto_note[0] = 0;
        // a photo of Lantern itself
        if (same(line, (u8 *)"photo")) {
            quiet = 1; quiet_note[0] = 0; report((u8 *)""); quiet = 0;
            copy(auto_note, quiet_note, 150); auto_note[150] = 0;
        }
        else {
            auto_note = 0; page_new();
            if (pages) {
                page_title(line); page_begin();
            } else {
                clear(); token_under = 0; prompt(); show_line(line);
            }
            run(line);
            // (Eye shows it itself; Spider needs an empty screen)
            if (page_text && (open_eye || open_spider)) { page_end(); clear(); }
            else if (page_text) page_keep();
            // (an older Lantern, or it had to ask you something on the plain screen)
            else {
                if (!open_eye && !open_spider) {
                    color(TURNED); show((u8 *)" any key: back to Lantern "); color(NORMAL);
                    key_within(600000); clear();
                }
                page_on = 0;
            }
        }
        line[0] = 0; token_under = 0;
    }
    auto_note = 0; auto_line = 0;
}
