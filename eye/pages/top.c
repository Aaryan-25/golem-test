// eye/pages/top.c: the line on top of every page, and the sums of what was heard
// (It goes on in eye/pages/ring.c, eye/pages/live.c.)
//
// The page LIVE: who talks to whom
//
// The look is taken from pretty-events by MoulikRT (github.com/MoulikRT/pretty-events, MIT), redrawn here in dots of pure black
// and white, in our own code. Around the ring stands everyone: programs and commands, then the folders of the pendrive, then the
// internet. When one talks to another, a light flies through the eye in the middle and bursts out on the other side. In the dark
// behind it: everything that was ever heard.
// When you open the page it first plays what happened last. After that it's live: it moves only when something happens. Eye stays
// open while Golem works underneath, and what Golem does then flies at that moment (live_news, eye/pages/live.c).

enum { FLY_MOST = 16, REPLAY = 140 };
u64 fly_event[16]; u64 fly_age[16];                        // which one of the heard, and how far it is (0 = this place is free)
u64 live_at, live_wait;                                    // which one flies next, and how many pictures until then
// the one on the ring you chose (plus 1; 0 = all), and how far the list is scrolled
u64 live_on, live_back;
u64 live_last;                                             // the last one that flew (plus 1)
u64 ring_in, ring_out, panel_x;                            // how big the ring is, and where the lists at the right start
u64 sum_times, sum_hour, sum_in, sum_out;                  // for the numbers at the top
u64 *pairs;                                                // how often each two on the ring talked
u64 hour[60]; u64 net_row[8]; u64 net_size[8]; u64 net_count;

// top_number: one of the numbers at the top, with its name above it.
void top_number(u64 x, u8 *name, u8 *t) { words(x, 2, name, 20); words(x, 20, t, 20); }
// top_line: the name, the pages, and at the right four numbers. Every page has it.
// 0 LIVE   1 STRINGS   2 FILES   3 and 4 are about the PC (eye/pages/health.c)   5 BORROWED   6 TRAFFIC, if it's counted   7
// WATCH, if it's on   8 FILM, if it's on
u64 eye_page; enum { PAGE_BORROWED = 5, PAGE_TRAFFIC = 6, PAGE_WATCH = 7, PAGE_FILM = 8 };
u64 stale;                                                 // 1 = what stands still on the page must be drawn again
u64 traffic_page(); // further down: eye/pages/traffic.c: is there such a page?
u64 watch_page();   // the same: eye/pages/watch.c
u64 film_page();    // the same: eye/pages/film.c
void top_line()
{
    u8 t[40]; u64 here = 0; u64 x = 8 + head(8, 4, (u8 *)"EYE", 32, 1) + 34;
    u64 gap = 28; if (wide_ < 800) { gap = 14; x = x - 14; }                               // (a small screen)
    u64 tabs = 4 + traffic_page() + watch_page() + film_page(); u64 big = 24; if (tabs > 4 && wide_ < 1000) big = 20;
    if (tabs > 5 && wide_ < 1000) { big = 16; gap = 10; }
    // (the last ones are only there if they're switched on)
    u64 more[3]; u64 k = 0; if (traffic_page()) { more[k] = PAGE_TRAFFIC; k++; } if (watch_page()) { more[k] = PAGE_WATCH; k++; }
    if (film_page()) more[k] = PAGE_FILM;
    for (u64 i = 0; i < tabs; i++) {
        u8 *n = (u8 *)"LIVE"; u64 p = i; if (i == 1) n = (u8 *)"STRINGS"; if (i == 2) n = (u8 *)"FILES";
        if (i == 3) { n = (u8 *)"BORROWED"; p = PAGE_BORROWED; }
        if (i > 3) {
            p = more[i - 4]; n = (u8 *)"TRAFFIC"; if (p == PAGE_WATCH) n = (u8 *)"WATCH"; if (p == PAGE_FILM) n = (u8 *)"FILM";
        }
        if (p == eye_page) here = i;
        u64 w = head(x, 34 - big, n, big, p == eye_page); spot(S_PAGE, p, x - 8, 4, w + 16, 32); x = x + w + gap;
    }
    ink = 255; if (x + 470 < wide_) {
        x = wide_ - 470; t[0] = 0; add_number(t, sum_times, 0); top_number(x, (u8 *)"HEARD", t); t[0] = 0;
        add_number(t, sum_hour, 0); top_number(x + 110, (u8 *)"LAST HOUR", t);
        t[0] = 0; short_size(t, sum_in); top_number(x + 220, (u8 *)"NET, IN", t); t[0] = 0; short_size(t, sum_out);
        top_number(x + 330, (u8 *)"NET, OUT", t);
    }
    line(0, 40, wide_, 40, 100); line(0, 41, wide_ / tabs * (here + 1), 41, 256);
    line(0, 40, wide_ / tabs * (here + 1), 40, 256);
}
// bottom_line: the line with the keys.
void bottom_line(u8 *t) { words(8, high - 17, t, wide_ / 8 - 2); }

// minute_of: the minute, counted from long ago (second_of, golem/ears.c).
u64 minute_of(u64 w) { return second_of(w) / 60; }
// sums: count once through everything that was heard.
void sums()
{
    sum_times = 0; sum_hour = 0; sum_in = 0; sum_out = 0; net_count = 0; u64 now = minute_of(ear_now());
    for (u64 i = 0; i < 60; i++) hour[i] = 0;
    for (u64 i = heard_count; i > 0;) {
        i--; u64 h = heard_at(i); u64 n = get64(h + E_TIMES); u64 w = get64(h + E_WHEN); u64 s = get64(h + E_SIZE);
        sum_times = sum_times + n;
        if (now >= minute_of(w) && now - minute_of(w) < 60) {
            u64 m = now - minute_of(w); hour[m] = hour[m] + n; sum_hour = sum_hour + n;
        }
        // Golem's own words, and those of a room (mantle/keeping/heard.c)
        u8 *did = (u8 *)(h + E_DID); u64 sent_ = same(did, (u8 *)"sent") || same(did, (u8 *)"gave to");
        if (!sent_ && !same(did, (u8 *)"fetched") && !same(did, (u8 *)"got from")) continue;
        if (sent_) sum_out = sum_out + s; else sum_in = sum_in + s;
        u64 k = 0; while (k < net_count && !same_bytes((u8 *)heard_at(net_row[k]) + E_DID, (u8 *)h + E_DID, 80)) k++;
        if (k == net_count && k < 8) { net_row[k] = i; net_size[k] = 0; net_count++; }
        if (k < net_count) net_size[k] = net_size[k] + s;
    }
}
