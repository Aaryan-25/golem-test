// eye/pages/live.c: the page LIVE: the lists at the right, and its keys
// (It belongs to eye/pages/top.c, which says what all of it is about.)

// ---- The lists at the right
// is_shown: does this line belong to the one you chose on the ring? With nobody chosen, all do.
u64 is_shown(u64 i) { return !live_on || heard_who[i] + (u64)1 == live_on || heard_with[i] + (u64)1 == live_on; }
// panel_title: a title with a line under it.
void panel_title(u64 x, u64 y, u8 *t, u8 *more, u64 w)
{
    line(x, y + 18, x + w, y + 18, 128); words(x, y, t, 40); words(x + length(t) * 8 + 8, y, more, 30);
}
// one_heard: one line of the list, such as: 16:31:04 needle read lantern\lantern.txt 1.2K x3
void one_heard(u8 *t, u64 h, u64 most)                     // 16:31:04 needle      read          lantern\lantern.txt    1.2K x3
{
    u64 w = get64(h + E_WHEN); u8 b[90]; t[0] = 0; add_number(t, w / 10000 % 100, 2); add(t, (u8 *)":");
    add_number(t, w / 100 % 100, 2); add(t, (u8 *)":"); add_number(t, w % 100, 2); add(t, (u8 *)" ");
    add(t, (u8 *)(h + E_WHO)); spaces(t, 20); add(t, (u8 *)" "); add(t, (u8 *)(h + E_DID)); spaces(t, 34); add(t, (u8 *)" ");
    u8 e[40]; e[0] = 0; if (get64(h + E_SIZE)) short_size(e, get64(h + E_SIZE));
    if (get64(h + E_TIMES) > 1) { add(e, (u8 *)" x"); add_number(e, get64(h + E_TIMES), 0); }
    ear_text(b, (u8 *)(h + E_WHAT), 63); u64 room_ = 4;
    if (most > 40 + length(e)) room_ = most - 36 - length(e);                              // (a small screen)
    if (length(b) > room_) { b[room_ - 2] = '.'; b[room_ - 1] = '.'; b[room_] = 0; }
    add(t, b); u64 k = length(t); while (k + length(e) < most) { t[k] = ' '; k++; t[k] = 0; } add(t, e);
}
// lists_draw: the lists at the right: who talked to whom, and which files.
void lists_draw()
{
    if (!panel_x) return;
    u64 w = wide_ - panel_x - 8; u64 most = w / 8; u8 t[200]; u8 *who = (u8 *)"everyone";
    if (live_on) who = ring_name(live_on - 1);
    u64 low = high - 186; u64 y = 52; panel_title(panel_x, y, (u8 *)"WHO TALKED TO WHOM", who, w); y = y + 24;
    u64 skip = live_back; if (most > 190) most = 190;
    for (u64 i = live_at; i > 0 && y + 16 < low - 6;) {
        i--; if (!is_shown(i)) continue; if (skip) { skip--; continue; } one_heard(t, heard_at(i), most);
        if (i + 1 == live_last && !live_back) words_turned(panel_x - 4, y, t, most, most * 8 + 8);
        else words(panel_x, y, t, most);
        y = y + 16;
    }
    // Below: who talks most, the internet, and the last hour minute by minute.
    u64 half = w / 2 - 10; u64 x = panel_x + half + 20; panel_title(panel_x, low, (u8 *)"WHO TALKS MOST", (u8 *)"", half);
    panel_title(x, low, (u8 *)"THE INTERNET", (u8 *)"", half);
    u8 done[44]; fill(done, 0, 44); u64 top_ = 0;
    for (u64 k = 0; k < 5; k++) {
        u64 best = RING_MOST;
        for (u64 i = 0; i < ring_count; i++) if (!done[i] && ring_kind[i] == 0
            && (best == RING_MOST || ring_times[i] > ring_times[best])) best = i;
        if (best == RING_MOST) break;
        done[best] = 1; if (!k) top_ = root_of(ring_times[best]) + 1; y = low + 24 + k * 16;
        words(panel_x, y, ring_name(best), 12); t[0] = 0; add_number(t, ring_times[best], 0); words_right(panel_x + half, y, t);
        box(panel_x + 104, y + 4, (half - 160) * root_of(ring_times[best]) / top_ + 1, 8);
    }
    for (u64 k = 0; k < net_count && k < 5; k++) {
        u64 h = heard_at(net_row[k]); y = low + 24 + k * 16; u8 *p = (u8 *)(h + E_WHAT); while (*p && *p != '/') p++; if (*p) p++;
        t[0] = 0; if (same((u8 *)(h + E_DID), (u8 *)"sent")) add(t, (u8 *)"out "); else add(t, (u8 *)"in  "); add(t, p);
        words(x, y, t, half / 8 - 7); t[0] = 0; short_size(t, net_size[k]); words_right(x + half, y, t);
    }
    if (!net_count) words(x, low + 24, (u8 *)"nothing went out or came in", 40);
    y = low + 112; panel_title(panel_x, y, (u8 *)"THE LAST HOUR", (u8 *)"", w); u64 much = 1;
    for (u64 i = 0; i < 60; i++) if (hour[i] > much) much = hour[i];
    for (u64 i = 0; i < 60; i++) {
        u64 h = root_of(hour[i]) * 30 / root_of(much); u64 step = w / 60;
        box(panel_x + (59 - i) * step, y + 52 - h, step - 2, h + 1);
    }
}
// live_lists: draw only these lists again.
void live_lists()
{
    u8 *was = page; page = under; if (panel_x) { box_empty(panel_x - 5, 44, wide_ - panel_x + 5, high - 64); lists_draw(); }
    page = was;
}
// live_under: draw all that doesn't move. The lights fly above it.
void live_under()
{ spot_count = 0;
    u8 *was = page; page = under; empty_page(); ink = 255; top_line(); ring_draw(); lists_draw();
    bottom_line((u8 *)"up, down: only this one   page up, down: older   Enter: its files   r: play it again   Tab: strings   Esc: leave");
    page = was;
}

// ---- The page
// live_count: who stands on the ring, how often each two of them talked, and the sums.
void live_count()
{
    ring_start(); sums(); for (u64 i = 0; i < RING_MOST * RING_MOST; i++) pairs[i] = 0;
    for (u64 i = 0; i < heard_count; i++) {
        u64 *p = pairs + heard_who[i] * (u64)RING_MOST + heard_with[i]; *p = *p + get64(heard_at(i) + E_TIMES);
    }
}
// live_news: did something happen since the last picture, or was something forgotten? Then bring the page up to date, while the
// lights go on flying. In the list, and on the ring, everything may have another place afterwards: so remember what flies, and
// whom you chose, by their words, and find them again. At most twice a second, because all of it is drawn anew.
u8 live_words[1632]; u64 live_gone, live_next;             // 16 lights and the last one, 96 letters each
u64 live_news()
{
    if (seen_number == get64(ears + EAR_HEARD) && live_gone == get64(ears + EAR_GONE)) return 0;
    if (ticks() < live_next) return 1;
    live_next = ticks() + ticks_ms * 500; u8 name[24]; u64 kind = 0; name[0] = 0; u64 left = heard_count - live_at;
    if (live_on) { copy(name, ring_name(live_on - 1), 24); kind = ring_kind[live_on - 1]; }
    for (u64 i = 0; i <= FLY_MOST; i++) {
        u64 e = live_last; if (i < FLY_MOST) e = fly_event[i] * (fly_age[i] > 0) + (fly_age[i] > 0);
        fill(live_words + i * 96, 0, 96); if (e && e <= heard_count) copy(live_words + i * 96, (u8 *)heard_at(e - 1) + E_WHO, 96);
    }
    hear(); live_count();
    // What is new flies next, behind what still waits.
    u64 k = heard_count; while (k > 0 && get64(heard_at(k - 1) + E_NUMBER) > seen_number) k--;
    left = left + heard_count - k; if (left > heard_count) left = heard_count;
    if (left > REPLAY) left = REPLAY;
    live_at = heard_count - left; seen_number = get64(ears + EAR_HEARD); live_gone = get64(ears + EAR_GONE);
    for (u64 i = 0; i <= FLY_MOST; i++) {
        u8 *w = live_words + i * 96; u64 e = 0; if (*w) e = heard_count;
        while (e && !same_bytes((u8 *)heard_at(e - 1) + E_WHO, w, 96)) e--;
        if (i == FLY_MOST) live_last = e; else if (e) fly_event[i] = e - 1; else fly_age[i] = 0;
    }
    if (live_on) {
        live_on = 0;
        for (u64 i = 0; i < ring_count; i++) if (ring_kind[i] == kind && same(ring_name(i), name)) live_on = i + 1;
    }
    live_under(); return 1;
}
// live_start: where everything stands on the page LIVE: how big the ring is, and where the lists begin.
void live_start()
{
    u64 h = high - 64; panel_x = wide_ * 57 / 100; if (wide_ < 1000) panel_x = 0;
    u64 w = panel_x; if (!w) w = wide_;
    mid_x = w / 2; mid_y = 43 + h / 2; ring_out = h / 2 - 82; if (ring_out + 150 > w / 2) ring_out = w / 2 - 150;
    if (ring_out > 400) ring_out = 400; ring_in = ring_out - ring_out / 9;
    gaze_place(mid_x, mid_y - 22, ring_in * 74 / 100); live_count();
    for (u64 i = 0; i < FLY_MOST; i++) fly_age[i] = 0;
    // What flies: everything that is newer than what you saw last, or the last ones if you're new here.
    live_last = 0; live_wait = 0; live_back = 0; if (live_on > ring_count) live_on = 0;
    live_at = heard_count;
    while (live_at > 0 && heard_count - live_at < REPLAY
        && (!seen_number || get64(heard_at(live_at - 1) + E_NUMBER) > seen_number)) live_at--;
    seen_number = get64(ears + EAR_HEARD); live_gone = get64(ears + EAR_GONE); live_under();
}
// live_step: one picture further. 0 = nothing moves any more.
u64 live_step()
{
    u64 moving = live_news(); copy_page(page, under); ink = 255;
    if (live_wait) live_wait--;
    if (live_at < heard_count && !live_wait) {
        for (u64 i = 0; i < FLY_MOST; i++) if (!fly_age[i]) {
            fly_age[i] = 1; fly_event[i] = live_at; live_at++; live_last = live_at; live_wait = 4; live_lists(); break;
        }
    }
    if (live_at < heard_count) moving = 1;
    for (u64 i = 0; i < FLY_MOST; i++) {
        if (!fly_age[i]) continue;
        moving = 1; u64 e = fly_event[i]; u64 a = heard_who[e]; u64 b = heard_with[e]; u64 t = fly_age[i] * 11;
        if (!is_shown(e)) { fly_age[i] = 0; continue; }
        u64 from = 0; if (t > 90) from = t - 90;
        if (from < 256) {
            u64 to = t; if (to > 256) to = 256;
            flight_line(a, b, from, to, 170); from = from + (to - from) / 2; flight_line(a, b, from, to, 256); mid_x++;
            flight_line(a, b, from, to, 256); mid_x--; mid_y++; flight_line(a, b, from, to, 256); mid_y--;
        }
        if (t < 120) piece_full(a, 256 - t * 2);
        if (t >= 246) {                                    // it arrives: the piece lights up, and the light bursts outwards
            u64 n = (t - 246) / 11; u64 light = 256 - n * 9; u64 size = root_of(root_of(get64(heard_at(e) + E_SIZE))) * 2 + 14;
            if (size > 60) size = 60;
            piece_full(b, light); u64 x = ring_mid(b);
            for (u64 k = 0; k < 13; k++) {
                u64 l = own_number(e, k); u64 r = ring_out + 5 + n * size / 14;
                ray(x + k * 9 - 54, r + (l & 15), r + 8 + l * size / 256, light);
            }
            if (n > 24) { fly_age[i] = 0; continue; }
        }
        fly_age[i] = fly_age[i] + 1;
    }
    // The eye looks at the one who talks, and then at the one it talks to. Nobody talks? Then at the one you chose, or slowly
    // around.
    u64 look = RING_MOST;
    for (u64 i = 0; i < FLY_MOST; i++) if (fly_age[i] && fly_event[i] + 1 == live_last) {
        look = heard_with[fly_event[i]]; if (fly_age[i] < 9) look = heard_who[fly_event[i]];
    }
    if (look == RING_MOST && live_on) look = live_on - 1;
    if (look < RING_MOST) gaze_at(round_x(ring_mid(look), ring_in), round_y(ring_mid(look), ring_in));
    else gaze_at(mid_x + part(sine(eye_clock / 3) * 60, 16384), mid_y + part(sine(eye_clock / 5) * 14, 16384));
    if (live_last) {                                       // under the eye: what is happening now, in words
        u64 h = heard_at(live_last - 1); u8 t[140];
        if (moving) { label(heard_who[live_last - 1], 1); label(heard_with[live_last - 1], 1); }
        u64 y = mid_y + eye_w * 42 / 100 + 26;
        for (u64 k = 0; k < 4; k++) {
            t[0] = 0; u64 v = get64(h + E_WHEN);
            if (k == 0) { add(t, (u8 *)(h + E_WHO)); add(t, (u8 *)" "); add(t, (u8 *)(h + E_DID)); }
            if (k == 1) add(t, (u8 *)(h + E_WHAT));
            if (k == 2 && get64(h + E_SIZE)) { add_number(t, get64(h + E_SIZE), 0); add(t, (u8 *)" bytes"); }
            if (k == 3) {
                add_number(t, v / 10000 % 100, 2); add(t, (u8 *)":"); add_number(t, v / 100 % 100, 2); add(t, (u8 *)":");
                add_number(t, v % 100, 2);
            }
            u64 most = (ring_in * 2 - 60 - k * 40) / 8; u64 n = length(t); if (n > most) n = most; if (!n) continue;
            box_empty(mid_x - n * 4 - 4, y + k * 17, n * 8 + 8, 17); words(mid_x - n * 4, y + k * 17, t, most);
        }
    }
    return moving;
}
// live_key: 0 = it was for us.   2 = show the files of the one you're on.
u64 live_key(u64 k)
{
    if (k == UP) { if (live_on) live_on--; else live_on = ring_count; live_back = 0; }
    if (k == DOWN) { live_on++; if (live_on > ring_count) live_on = 0; live_back = 0; }
    if (k == PAGE_UP) live_back = live_back + 12;
    if (k == PAGE_DOWN) { if (live_back > 12) live_back = live_back - 12; else live_back = 0; }
    if (k == 'r') { live_at = heard_count; if (live_at > REPLAY) live_at = live_at - REPLAY; else live_at = 0; live_back = 0; }
    if (k == 13) return 2;
    live_under(); return 0;
}
