// live: runs the extension you are writing each time you save it, and shows what it says beside it
// touches: right, save after, end
// key: switch = none  Run it beside this text, or put that away
// setting: wide = 50 [20..90]  How many letters wide it is
// info: For your own extensions, in the folder extensions. Switch it on, change something, save: it's built, run, and what it said stands at the right.
// info: Is there a mistake? Then the line where it is stands there, and nothing is run.
// info: It really runs, so whatever it does happens. If it never comes back, switch the PC off: it was saved, and it's off at the next start.

u8 *said; u64 on; u64 asked;
// touch: when the script was saved, it's tried at once, and what comes out stands beside the lines.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(said); said = 0; on = 0; return; }
    if (when == WHEN_ACTION && what == 1) {
        on = 1 - on; redraw(); if (!on) return;
        if (is_changed()) { give(said); said = 0; tell((u8 *)"live: it runs when you save"); } else { asked = 1; please_try(); }
        return;
    }
    if (when == WHEN_SAVE && on && !before() && !is_changed()) { asked = 1; please_try(); return; }
    if (when == WHEN_ANSWER && asked) {
        asked = 0; u8 *t = tried(); if (!t) return;
        u64 n = length(t);
        if (n > 20000) n = 20000;
        give(said); said = take(n + 1);
        if (said) {
            copy(said, t, n); said[n] = 0;
        }
        redraw();
        return;
    }
    if (when == WHEN_RIGHT && on) {
        u64 wide = setting_number((u8 *)"wide"); if (!what) { how_wide(wide); return; }
        if (what == 1) { panel((u8 *)"live", BOLD); return; }
        // Row "what": long lines go on in the next row.
        u8 *p = said; if (!p) { if (what == 3) panel((u8 *)"save, and it runs", PLAIN); return; }
        u64 room = wide - 2; u64 y = 3;
        while (*p) {
            u64 n = 0; while (p[n] && p[n] != '\n' && n < room) n++;
            if (y == what) {
                u8 b[100]; copy(b, p, n); b[n] = 0;
                for (u64 i = 0; i < n; i++) if (b[i] < 32) b[i] = ' ';
                panel(b, PLAIN);
                return;
            }
            p = p + n; if (*p == '\n') p++; y++;
        }
    }
}
