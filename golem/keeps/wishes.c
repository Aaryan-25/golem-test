// golem/keeps/wishes.c: the numbers of Golem that you can change, in SETTINGS
//
// They were fixed in the code once. Now each has a line in golem\settings.txt ("set low-battery 20"), and Lantern's SETTINGS
// writes those lines (lantern/sets/list.c has the whole list, with the least and the most of each). No line, or a number that
// can't
// be: then it stays as it came.
// Golem reads them at its start, and again whenever Lantern calls it or closes (golem/open/program.c), so a change counts at
// once.

// tasks and updates by themselves (carapace/updates/auto.c), in thousandths of a second: how long after your last key it looks
// for the first time, then how often, and how often when it has looked for a long time
u64 idle_first = 10000; u64 idle_again = 20000; u64 idle_long = 120000;
u64 auto_at_start = 1;                                     // 1 = at every start auto is on again
u64 update_restarts = 1;                                   // 1 = after an update of Golem itself the PC restarts by itself
u64 wifi_by_itself = 1;                                    // 1 = a remembered Wi-Fi network is joined without asking
u64 lantern_after = 5;                                     // minutes without a key, then Lantern comes back
u64 battery_low = 20; u64 battery_step = 5;                // the warning: below so many hundredths, and again after so many less
u64 heat_slow = 85; u64 heat_fast = 70;                    // in degrees: too hot for the faster mode, and cool enough again
u64 diary_most = 524288;                                   // one file of Eye's record may get so big (golem/keeps/diary.c)
u64 diary_time;                                            // 0 = only the size counts   1 = a time does   2 = it's kept forever

// the CRT (drivers/screen/glass.c): is it wanted, where, and how strong each part is
u64 crt_wanted, crt_where, crt_glow, crt_lines, crt_fading, crt_flicker, crt_static, crt_gleam;
void glass_wish();                                         // further down: drivers/screen/crt.c: make them real
// wish_word: for a setting whose value is one of several words: which one stands in the file, counted from 0?
u64 wish_word(u8 *t, u8 *name, u8 *words, u64 else_)
{
    u64 l = length(name); for (u64 i = 0; t && t[i];) {
        u8 *p = t + i; while (t[i] && t[i] != '\n') i++; if (t[i]) i++;
        if (!same_bytes(p, (u8 *)"set ", 4) || !same_bytes(p + 4, name, l) || p[4 + l] != ' ') continue;
        p = p + 5 + l; while (*p == ' ') p++;
        u64 n = 0; for (u8 *w = words; *w; n++) {
            u64 k = 0; while (w[k] && w[k] != ' ' && w[k] == p[k]) k++;
            if ((!w[k] || w[k] == ' ') && p[k] <= ' ') return n;
            while (*w && *w != ' ') w++;
            while (*w == ' ') w++;
        }
        return else_;
    }
    return else_;
}
// diary_wish: how long does Eye remember? A number, and what it counts: seconds, minutes ... Every program finds the limit in the
// ears. (A month counts as 30 days, a year as 365.)
void diary_wish(u8 *t)
{
    u64 many = wish(t, (u8 *)"record-keep", 1, 1, 999);
    u64 what = wish_word(t, (u8 *)"record-unit", (u8 *)"by-size seconds minutes hours days weeks months years forever", 0);
    u64 each = 0; if (what == 1) each = 1;
    if (what == 2) each = 60;
    if (what == 3) each = 3600;
    if (what == 4) each = 86400;
    if (what == 5) each = 604800;
    if (what == 6) each = 2592000;
    if (what == 7) each = 31536000;
    diary_time = (each > 0) + (what == 8) * 2; if (ears) put64(ears + EAR_LIMIT, many * each);
}
// wish_set: write one of them yourself (the command crt): its line is changed, or comes at the end.
void wish_set(u8 *name, u8 *value)
{
    u8 *t = read_file(wish_file()); u8 *out_ = take(file_size * (t != 0) + 400); if (!out_) { give(t); return; }
    u64 l = length(name); u64 n = 0; for (u64 i = 0; t && t[i];) {
        u64 from = i; while (t[i] && t[i] != '\n') i++; if (t[i]) i++;
        if (same_bytes(t + from, (u8 *)"set ", 4) && same_bytes(t + from + 4, name, l) && t[from + 4 + l] == ' ') continue;
        copy(out_ + n, t + from, i - from); n = n + i - from;
    }
    out_[n] = 0; add(out_, (u8 *)"set "); add(out_, name); add(out_, (u8 *)" "); add(out_, value); add(out_, (u8 *)"\n");
    make_folder((u8 *)"golem"); write_file(wish_file(), out_, length(out_)); give(out_); give(t);
}
void speed_heat();                                         // further down: golem/speed.c: tell the watcher the two temperatures
// wishes_read: take all of them from the file. (Heat: never above 90, whatever stands there. The processor protects itself at
// 105, and there has to be room below that. And between hot and cool there are at least 5 degrees, or it would switch all the
// time.)
void wishes_read()
{
    ear_hush++; u8 *t = read_file(wish_file()); ear_hush--;
    idle_first = wish(t, (u8 *)"look-first", 10, 5, 600) * 1000; idle_again = wish(t, (u8 *)"look-again", 20, 10, 600) * 1000;
    idle_long = wish(t, (u8 *)"look-later", 120, 30, 3600) * 1000;
    auto_at_start = wish(t, (u8 *)"auto-at-start", 1, 0, 1); update_restarts = wish(t, (u8 *)"restart-by-itself", 1, 0, 1);
    wifi_by_itself = wish(t, (u8 *)"wifi-by-itself", 1, 0, 1); lantern_after = wish(t, (u8 *)"lantern-after", 5, 1, 60);
    battery_low = wish(t, (u8 *)"low-battery", 20, 5, 50); battery_step = wish(t, (u8 *)"battery-again", 5, 1, 20);
    heat_slow = wish(t, (u8 *)"slower-above", 85, 60, 90); heat_fast = wish(t, (u8 *)"fast-below", 70, 45, 85);
    if (heat_fast + 5 > heat_slow) heat_fast = heat_slow - 5;
    diary_most = wish(t, (u8 *)"record", 512, 64, 4096) * 1024; diary_wish(t);
    traffic_wish(wish(t, (u8 *)"traffic", 0, 0, 1));
    crt_wanted = wish(t, (u8 *)"crt", 1, 0, 1);
    crt_where = wish_word(t, (u8 *)"crt-where", (u8 *)"needle all-but-rooms everywhere", 1);
    crt_glow = wish_word(t, (u8 *)"crt-glow", (u8 *)"off soft strong", 1);
    crt_lines = wish_word(t, (u8 *)"crt-lines", (u8 *)"off fine strong", 2);
    crt_fading = wish_word(t, (u8 *)"crt-fading", (u8 *)"off short long", 1);
    crt_flicker = wish(t, (u8 *)"crt-flicker", 0, 0, 1); crt_static = wish(t, (u8 *)"crt-static", 1, 0, 1);
    crt_gleam = wish(t, (u8 *)"crt-light", 1, 0, 1); give(t);
    if (lines_free != wish_empty()) lines_empty();       // (the empty lines at the bottom: golem/files.c)
    speed_heat(); glass_wish();
}
