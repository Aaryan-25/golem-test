// lantern/gaze.c: the living circle beside the menu, where the moon used to be: the one from the program Eye (eye/live.c), page LIVE
//
// In the middle is the eye, made of sand. Around it is a double ring, and on the ring stands everyone who talks: programs and
// commands, then the folders of the pendrive, then the internet. Who talks more gets a bigger piece. The dotted web in the dark
// behind the eye is everything that was ever heard. When something really happens, a light flies from one to another, through the
// eye, and bursts out on the other side. Under the ring stands the same in words: LIVE.
//
// The eye looks at the lantern, so it follows you. When you type, it looks at your letters, and when a light flies, at where it
// goes. The one that belongs to the word you're on (HEALTH: health, ROOM: mantle ...) is lit on the ring. When you leave the
// laptop alone, the words blow away, and only the lantern and this stay.
//
// (The look comes from pretty-events by MoulikRT, github.com/MoulikRT/pretty-events, MIT; see eye/live.c.)
//
// WHAT IT COSTS: everything that stands still is drawn once, onto a sheet of its own ("dial_sheet"), and copied into each
// picture. Only the lights and the eye are drawn anew.
//
// TO CHANGE IT: the numbers right here. Or choose another picture: SETTINGS, "Picture" (nothing, the moon, your own, the eye).
enum { DIAL_OUT = 190, DIAL_IN = 169 };  // how big the ring is: its outer and its inner line, in dots from the middle
enum { DIAL_Y = 250, DIAL_EDGE = 118 };  // its middle: so far from the top; and so much room for the names at the right
// the sand the eye takes at most; and what must stay spare, for the word that gets big
enum { GAZE_GRAINS = 15000, GAZE_SPARE = 10000 };

// ---- Who talks to whom
// ---------------------------------------------------------------------------------------------------------------------
// It lies in the memory that stays while Lantern is closed (room), so the long record on the pendrive is read only once.
enum { DIAL_MOST = 44, DIAL_NAME = 24, DIAL_AT = 5620000, DIAL_MARK = 0x4c414944 };
// [0] the mark   [1] how many there are   [2] the last thing that was counted   then for each: how often it talked, and its kind
u64 *dial;
u8 *dial_names; u8 *dial_pairs;                            // the names; and how often each two talked (at most 255)
u64 dial_from[44]; u64 dial_to[44];                        // where the piece of each one begins and ends: a full turn is 4096
u8 *dial_name(u64 i) { return dial_names + i * DIAL_NAME; }
u64 dial_find(u8 *name, u64 kind)                          // kind: 0 a program or a command, 1 a folder, 2 outside
{
    for (u64 i = 0; i < dial[1]; i++) if (dial[60 + i] == kind && same(dial_name(i), name)) return i;
    if (dial[1] >= DIAL_MOST) return DIAL_MOST;            // full: this one isn't shown
    u64 n = dial[1]; ear_text(dial_name(n), name, DIAL_NAME - 1); dial[60 + n] = kind;
    dial[10 + n] = 0; dial[1] = n + 1;
    return n;
}
u64 dial_a, dial_b;                                        // the two that talked last
// dial_hear: one line of the record: "who" did this with "what". (The same rules as in eye/heard.c.)
void dial_hear(u8 *who, u8 *did, u8 *what, u64 times_)
{
    u8 b[24]; u64 n = 0; u64 a = dial_find(who, 0); u64 other = 0;
    u64 calls = same(did, (u8 *)"asked for") || same(did, (u8 *)"opened");
    u64 outside = same(did, (u8 *)"fetched") || same(did, (u8 *)"sent") || same(did, (u8 *)"connected to")
        || same(did, (u8 *)"looked up") || has(did, (u8 *)"online by");
    if (calls) { ear_text(b, what, 15); other = dial_find(b, 0); }
    else if (outside) { while (what[n] && what[n] != '/' && n < 22) { b[n] = what[n]; n++; } b[n] = 0; other = dial_find(b, 2); }
    else if (same(did, (u8 *)"read all of")) other = dial_find((u8 *)"all the code", 1);
    else {
        while (what[n] && what[n] != '\\' && what[n] != ' ' && n < 21) { b[n] = what[n]; n++; }
        if (what[n] != '\\') other = dial_find((u8 *)"the files", 1); else { b[n] = '\\'; b[n + 1] = 0; other = dial_find(b, 1); }
    }
    if (a >= DIAL_MOST || other >= DIAL_MOST) return;
    dial[10 + a] = dial[10 + a] + times_; dial[10 + other] = dial[10 + other] + times_; dial_a = a; dial_b = other;
    u8 *p = dial_pairs + a * DIAL_MOST + other; if (*p < 255) *p = (u8)(*p + 1);
}
// dial_record: the record on the pendrive (golem/diary.c writes it: one line for each thing, always the same columns).
void dial_cut(u8 *to, u8 *t, u64 n) { while (n > 0 && t[n - 1] == ' ') n--; copy(to, t, n); to[n] = 0; }
// dial_record: read Eye's list of who really talked to whom, so the lines in the ring are true ones.
void dial_record()
{
    ear_hush++; u8 *t = read_file((u8 *)"eye\\record.txt"); u64 n = file_size; ear_hush--; if (!t) return;
    u64 p = 0; while (p < n) {
        u64 e = p; while (e < n && t[e] != '\n') e++;
        u8 *l = t + p; if (e - p > 80 && e - p < 160 && l[20] == '|' && l[38] == '|' && l[56] == '|' && l[78] == '|') {
            u8 who[24]; u8 did[24]; u8 what[80]; dial_cut(who, l + 22, 15);
            dial_cut(did, l + 40, 15); u64 k = e - p - 80;
            if (k > 63) k = 63;
            dial_cut(what, l + 80, k);
            u64 m = 0; for (u64 i = 57; i < 64; i++) if (is_number(l[i])) m = m * 10 + l[i] - '0';
            dial_hear(who, did, what, m);
        }
        p = e + 1;
    }
    give(t);
}
// dial_places: who stands where. The three kinds are kept together, with a little room between them.
void dial_places()
{
    u64 all = 1; for (u64 i = 0; i < dial[1]; i++) all = all + root_of(root_of(dial[10 + i])) + 3;
    u64 a = 1100; u64 before = 9; for (u64 kind = 0; kind < 3; kind++) for (u64 i = 0; i < dial[1]; i++) {
        if (dial[60 + i] != kind) continue;
        if (before != 9 && before != kind) a = a + 50;
        before = kind; dial_from[i] = a; a = a + 3946 * (root_of(root_of(dial[10 + i])) + 3) / all; dial_to[i] = a;
    }
}
// dial_mid: the middle of a program's piece of the ring, as an angle.
u64 dial_mid(u64 i) { return (dial_from[i] + dial_to[i]) / 2; }

// ---- The lights
// --------------------------------------------------------------------------------------------------------------------------
enum { FLYING = 6 };
u64 fly_a[6]; u64 fly_b[6]; u64 fly_age[6];                // from whom, to whom, and how far (0 = this place is free)
void dial_send(u64 a, u64 b)
{
    for (u64 i = 0; i < FLYING; i++) if (!fly_age[i]) {
        fly_a[i] = a; fly_b[i] = b; fly_age[i] = 1;
        return;
    }
}
u64 dial_dirty;                                            // 1 = the sheet has to be drawn again
// dial_listen: has something been heard since the last time? Each new thing sends a light.
void dial_listen()
{
    if (!ears || !dial) return;
    u64 all = get64(ears + EAR_COUNT); if (!all || get64(ear_at(all - 1) + E_NUMBER) <= dial[2]) return;
    u64 from = 0; if (all > 60) from = all - 60;
    if (!dial[2]) { from = get64(ears + EAR_SAVED); if (all > EAR_MOST && from < all - EAR_MOST) from = all - EAR_MOST; }
    for (u64 i = from; i < all; i++) {
        u64 e = ear_at(i);
        if (get64(e + E_NUMBER) <= dial[2]) continue;
        dial_hear((u8 *)(e + E_WHO), (u8 *)(e + E_DID), (u8 *)(e + E_WHAT), 1);
        dial_send(dial_a, dial_b);
    }
    dial[2] = get64(ear_at(all - 1) + E_NUMBER); dial_places(); dial_dirty = 1;
}

// ---- Drawing
// -----------------------------------------------------------------------------------------------------------------------------
u64 round_x(u64 a, u64 r) { return eye_x + down(cosine(a) * r, 14); }
// round_y: how high a point lies that is at angle a and r steps from the middle.
u64 round_y(u64 a, u64 r) { return DIAL_Y + down(sine(a) * r, 14); }
// arc: a piece of a circle, made of single dots.
void arc(u64 a, u64 to, u64 r, u64 light) { while (a <= to) { dust(round_x(a, r), round_y(a, r), light); a = a + 3; } }
// ray: a straight line from the middle outwards, from one distance to another.
void ray(u64 a, u64 from, u64 to, u64 light) { line(round_x(a, from), round_y(a, from), round_x(a, to), round_y(a, to), light); }
// bend: a point on a curve from a to c that is pulled towards b. t goes from 0 to 256.
u64 bend(u64 a, u64 b, u64 c, u64 t) { u64 r = 256 - t; return (r * r * a + 2 * r * t * b + t * t * c) >> 16; }
// flight_line: the curve from a to b, pulled towards the pupil. Only the piece between "from" and "to" (of 256).
void flight_line(u64 a, u64 b, u64 from, u64 to, u64 light, u64 px, u64 py)
{
    u64 p = dial_mid(a); u64 q = dial_mid(b); if (a == b) q = q + 60;
    u64 ax = round_x(p, DIAL_IN - 3); u64 ay = round_y(p, DIAL_IN - 3);
    u64 cx = round_x(q, DIAL_IN - 3); u64 cy = round_y(q, DIAL_IN - 3);
    u64 x = bend(ax, px, cx, from); u64 y = bend(ay, py, cy, from);
    for (u64 t = from; t < to;) {
        t = t + 8;
        if (t > to) t = to;
        u64 g = bend(ax, px, cx, t); u64 h = bend(ay, py, cy, t); line(x, y, g, h, light); x = g;
        y = h;
    }
}
// piece_full: fill one program's whole piece of the ring: that is the one you have chosen.
void piece_full(u64 i, u64 light)
{
    for (u64 r = DIAL_IN + 3; r < DIAL_OUT - 2; r++) arc(dial_from[i] + 6, dial_to[i] - 6, r, light);
}
// small_word: a name in the small letters. turned: black on a white bar.
void small_word(u64 x, u64 y, u8 *t, u64 turned)
{
    u64 n = length(t); u64 was = ink; ink = 0; if (turned) ink = 255;
    for (u64 b = 0; b < 16; b++) for (u64 a = 0; a < n * 8 + 6; a++) dot(x - 3 + a, y + b);
    ink = 255 - ink;
    for (u64 i = 0; i < n; i++) {
        u64 c = t[i];
        if (c < 32 || c > 126) c = '?';
        for (u64 half = 0; half < 2; half++) {
            u64 b = small_letters[(c - 32) * 2 + half];
            for (u64 k = 0; k < 64; k++) if (b >> k & 1) dot(x + i * 8 + k % 8, y + k / 8 + half * 8);
        }
    }
    ink = was;
}
u64 label_x[44]; u64 label_y[44]; u64 label_w[44]; u64 label_count;
// label: a name outside of the ring, beside its piece. "must": also when it lies over another one.
void label(u64 i, u64 must)
{
    u8 t[24]; put_text(t, dial_name(i), 14); u64 a = dial_mid(i) & 4095; u64 w = length(t) * 8;
    u64 x = round_x(a, DIAL_OUT + 12); u64 y = round_y(a, DIAL_OUT + 14) - 8;
    if (a > 1024 && a < 3072) x = x - w;
    if ((a > 944 && a < 1104) || (a > 2992 && a < 3152)) x = round_x(a, DIAL_OUT) - w / 2;
    if (!must) {
        for (u64 k = 0; k < label_count; k++) if (x < label_x[k] + label_w[k] + 8 && label_x[k] < x + w + 8
            && y < label_y[k] + 15 && label_y[k] < y + 15) return;
        label_x[label_count] = x; label_y[label_count] = y; label_w[label_count] = w; label_count++;
    }
    small_word(x, y, t, must);
}
u8 *dial_sheet;                                            // everything that stands still
// LIVE, under the ring: the newest things that really happened, as on the page LIVE of the program Eye. The newest is on top.
// What went over the internet is turned: dark letters on a bar. (Only what is on the ears: since this start.) Each line of it
// stands exactly on a line of the firmware's text. Above the bottom texts it is a part of the sheet; below that the grid of dots
// ends, so there live_low draws it straight onto the screen.
enum { LIVE_WIDE = 50, LIVE_MOST = 40 };                   // so many letters wide, and at most so many lines
u64 online_now;                                            // is Golem online? (draw, in lantern/start.c, asks the desk)
u64 live_online;                                           // what the title says about it (plus 1)
// where it begins (in dots, and in lines of text), how many lines there are, and how wide
u64 live_x, live_first, live_count, live_letters;
u8 live_text[2400]; u8 live_out[40];                       // the lines, 60 bytes each; and which of them are turned
u64 live_stands;                                           // 1 = the ring is there in this picture, and LIVE too
u64 live_shown;                                            // 1 = the part below stands on the screen
void live_pad(u8 *t, u64 n) { u64 k = length(t); while (k < n) { t[k] = ' '; k++; } t[n] = 0; }
void live_line(u8 *t, u64 e, u64 most)                     // 18:42 auto     sent         golem-reports/1829.txt 1240
{
    u8 *did = (u8 *)(e + E_DID); u64 w = get64(e + E_WHEN); u64 size = get64(e + E_SIZE); u8 end[40]; end[0] = 0; u8 what[70];
    t[0] = 0; add_number(t, w / 10000 % 100, 2); add(t, (u8 *)":"); add_number(t, w / 100 % 100, 2); add(t, (u8 *)" ");
    put_text(t + 6, (u8 *)(e + E_WHO), 8); live_pad(t, 15); put_text(t + 15, did, 12); live_pad(t, 28);
    if (size) {
        add(end, (u8 *)" ");
        if (size < 10000) add_number(end, size, 0); else if (size < 10240000) {
            add_number(end, size / 1024, 0); add(end, (u8 *)"K");
        } else {
            add_number(end, size / 1048576, 0); add(end, (u8 *)"M");
        }
    }
    // (a long name: its end says more than its beginning)
    put_text(what, (u8 *)(e + E_WHAT), 63); u64 room_ = most - 28 - length(end);
    u64 n = length(what); u64 from = 0;
    if (n > room_) from = n - room_;
    add(t, what + from); if (from) { t[28] = '.'; t[29] = '.'; }
    live_pad(t, most - length(end)); add(t, end);
}
// live_draw: make the lines, and draw the upper ones onto the sheet.
void live_draw()
{
    live_count = 0; live_online = online_now + 1; screen_dirty = 1;
    live_x = eye_x - 100; u64 edge = bar_left() + BAR_WIDE * 8 / pair + 24; if (live_x < edge) live_x = edge;
    live_letters = (fine_wide - 8 - live_x) / 8; if (live_letters > LIVE_WIDE) live_letters = LIVE_WIDE;
    if (live_letters < 40 || !ears) return;
    live_first = ((DIAL_Y + DIAL_OUT + 40) * pair - text_over()) / LETTER_HIGH + 1;
    u64 lines_ = (screen_high - 4 - text_over()) / LETTER_HIGH - live_first;
    if (lines_ > LIVE_MOST) lines_ = LIVE_MOST;
    u8 *net_ = (u8 *)"no internet"; if (online_now) net_ = (u8 *)"online";
    u8 *t = live_text; t[0] = 0; add(t, (u8 *)"LIVE"); live_pad(t, live_letters - length(net_));
    add(t, net_); live_out[0] = 0; live_count = 1;
    u64 all = get64(ears + EAR_COUNT); u64 last = 0; if (all > EAR_MOST) last = all - EAR_MOST;
    for (u64 i = all; i > last && live_count < lines_;) {
        i--; u64 e = ear_at(i); u8 *did = (u8 *)(e + E_DID); live_line(live_text + live_count * 60, e, live_letters);
        live_out[live_count] = (u8)(same(did, (u8 *)"sent") || same(did, (u8 *)"fetched") || same(did, (u8 *)"connected to")
            || same(did, (u8 *)"looked up")); live_count++;
    }
    for (u64 i = 0; i < live_count && live_first + i < rows - 3; i++) small_word(live_x,
        (text_over() + (live_first + i) * LETTER_HIGH) / pair + 1, live_text + i * 60, live_out[i]);
    line(live_x, (text_over() + (live_first + 1) * LETTER_HIGH) / pair - 1, live_x + live_letters * 8,
        (text_over() + (live_first + 1) * LETTER_HIGH) / pair - 1, 200);
}
// live_low: the lines below the grid, when something has changed (screen_dirty). "there": they stand there; 0 = they go away. A
// long text at the bottom comes first: then that line is left out.
void live_low(u64 there)
{
    if (there == live_shown && !(there && screen_dirty)) return;
    live_shown = there; screen_dirty = 0; u64 left = left_ + live_x * pair - 4;
    u64 wide = live_letters * 8 * pair + 8;
    if (live_letters < 40) return;
    for (u64 i = 0; i < live_count; i++) {
        u64 r = live_first + i; if (r < rows - 3) continue;
        if ((r == rows - 2 || r == rows - 1) && text_left() + say_end[r - (rows - 2)] * 8 > left) continue;
        u64 top_ = text_over() + r * LETTER_HIGH; u8 *t = live_text + i * 60; u64 on_ = there && live_out[i];
        for (u64 b = 0; b < LETTER_HIGH; b++) for (u64 a = 0; a < wide; a++) {
            u64 light = 0; if (on_ && b > 0 && b < 18) light = 255;
            u64 x = (a - 4) / pair; u64 y = (b - 1) / pair;
            if (there && a >= 4 && b && x / 8 < length(t) && y < 16) {
                u64 c = t[x / 8];
                if (c < 32 || c > 126) c = '?';
                if (small_letters[(c - 32) * 2 + y / 8] >> (y % 8 * 8 + x % 8) & 1) light = 255 - light;
            }
            put32(to_pixels + (top_ + b) * line_size + (left + a) * 4, shade[light]);
        }
        hand_over_(2, left, top_, wide, LETTER_HIGH);
    }
}
u64 dial_on, dial_seen_on;  // the one that belongs to the word you're on (plus 1; 0 = none), now and when the sheet was drawn
void dial_draw()
{
    u8 *was = cells; cells = dial_sheet; fill_grid(cells); ink = 255; u64 n = dial[1];
    for (u64 a = 0; a < n; a++) for (u64 b = 0; b < n; b++) {        // the web
        u64 m = dial_pairs[a * DIAL_MOST + b]; if (!m) continue;
        u64 light = 44 + root_of(m) * 6; if (light > 110) light = 110;
        if (dial_on) { if (a + 1 == dial_on || b + 1 == dial_on) light = light + 90; else light = light * 2 / 3; }
        flight_line(a, b, 0, 256, light, eye_x, eye_y);
    }
    // The inside of the eye is black: the web goes behind it.
    ink = 0;
    for (u64 i = 0; i <= eye_wide * 2; i++) {
        u64 a = size_(i - eye_wide);
        u64 h = eye_high * (eye_wide * eye_wide - a * a) / (eye_wide * eye_wide);
        for (u64 y = 0; y <= h * 2; y++) dot(eye_x - eye_wide + i, eye_y - h + y);
    }
    ink = 255; arc(0, 4095, DIAL_IN, 256); arc(0, 4095, DIAL_IN - 1, 256);
    arc(0, 4095, DIAL_OUT, 256); arc(0, 4095, DIAL_OUT + 4, 90);
    for (u64 i = 0; i < n; i++) {
        ray(dial_from[i], DIAL_IN, DIAL_OUT + 6, 256); ray(dial_to[i], DIAL_IN, DIAL_OUT + 6, 256);
        u64 deep = DIAL_OUT - DIAL_IN - 6; u64 r = root_of(dial[10 + i]);
        if (r > 24) r = 24;
        for (u64 a = dial_from[i] + 10; a + 8 < dial_to[i]; a = a + 11) {
            u64 l = own_number(a, i); ray(a, DIAL_IN + 4, DIAL_IN + 4 + deep * l / 256, 200);
            if (l % 3 == 0) ray(a, DIAL_OUT + 6, DIAL_OUT + 8 + (r * 2 + 8) * (l & 63) / 64, 150);
        }
        if (dial_on == i + 1) piece_full(i, 256);
    }
    label_count = 0; u8 done[44]; fill(done, 0, 44);  // the names: who talks most comes first, the others only where there's room
    if (dial_on) { label(dial_on - 1, 0); done[dial_on - 1] = 1; }        // (the one that is lit: the others make room for it)
    for (u64 k = 0; k < n; k++) {
        u64 best = DIAL_MOST;
        for (u64 i = 0; i < n; i++) if (!done[i] && (best == DIAL_MOST || dial[10 + i] > dial[10 + best])) best = i;
        if (best == DIAL_MOST) break;
        done[best] = 1; label(best, 0);
    }
    if (dial_on) label(dial_on - 1, 1);
    live_draw(); cells = was; dial_dirty = 0; dial_seen_on = dial_on;
}

u64 spider;                                                // what the spider does now, 0 = it isn't there (lantern/spider.c)
// ---- What the rest of Lantern asks for
// ----------------------------------------------------------------------------------------------------- gaze_place: is there room
// for it at the right? Then this is its place. (menu_place asks, in lantern/menu.c.)
u64 gaze_place()
{
    gaze_on = 0; if (panel || look_picture != 3 || fine_wide < 1200 || fine_high < DIAL_Y + DIAL_OUT + 60) return 0;
    if (!dial_sheet) dial_sheet = take(fine_wide * fine_high + 8);
    if (!dial_sheet) return 0;
    gaze_on = 1; eye_part = 1; eye_x = fine_wide - DIAL_OUT - DIAL_EDGE; eye_y = DIAL_Y - 12;
    eye_wide = DIAL_IN * 74 / 100; eye_high = eye_wide * 42 / 100;
    picture_size = DIAL_OUT; picture_x = eye_x / 2; picture_y = eye_y / 2; ring_wide = DIAL_OUT + 70;
    if (!dial) {
        dial = (u64 *)(room + DIAL_AT); dial_names = (u8 *)(room + DIAL_AT + 1024);
        dial_pairs = dial_names + DIAL_MOST * DIAL_NAME;
        if (dial[0] != DIAL_MARK) {
            fill((u8 *)dial, 0, 1024 + DIAL_MOST * DIAL_NAME + DIAL_MOST * DIAL_MOST);
            dial[0] = DIAL_MARK; dial_record();
        }
        dial_listen(); dial_places(); for (u64 i = 0; i < FLYING; i++) fly_age[i] = 0;
    }
    dial_dirty = 1; return 1;
}
// gaze_dots: the homes of the eye's sand. What the words don't need, but not all of it.
void gaze_dots()
{
    if (grains < new_count + GAZE_SPARE + 4000) return;
    u64 many = grains - new_count - GAZE_SPARE; if (many > GAZE_GRAINS) many = GAZE_GRAINS;
    eye_dots(many);
}
// dial_mine: who on the ring belongs to the word you're on? (plus 1; 0 = nobody)
u64 dial_mine()
{
    if (asleep || !menu_row(menu_now, on)) return 0;
    u8 w[64]; u8 *d = row_does; if (*d == '!' || *d == '?') d++;
    put_text(w, d, 40); for (u64 i = 0; w[i]; i++) if (w[i] == ' ') w[i] = 0;
    if (!w[0]) put_text(w, (u8 *)"needle", 20);
    if (same(w, (u8 *)"off") || w[0] == '>' || w[0] == '@') put_text(w, (u8 *)"golem", 20);
    if (w[0] == '=') put_text(w, (u8 *)"lantern", 20);
    for (u64 i = 0; i < dial[1]; i++) if (dial[60 + i] == 0 && same(dial_name(i), w)) return i + 1;
    return 0;
}
// not further from 0 than "most"
u64 between(u64 a, u64 most)
{
    if (a >> 63) {
        if (0 - a > most) return 0 - most;
        return a;
    }
    if (a > most) return most;
    return a;
}
// gaze_draw: one picture further.
u64 dial_where;                                            // the word that dial_on was worked out for
u64 dial_step;                                             // thousandths of a second that the lights haven't used yet
void gaze_draw(u64 ms)
{
    if (!motion) { ms = 0; eye_clock = 2000; eye_open_ = 256; }      // "still": it's open, doesn't blink, and nothing flies
    dial_listen(); if (online_now + 1 != live_online) dial_dirty = 1;
    // (asked only when you go somewhere)
    u64 where = menu_now * 4096 + on * 8 + asleep * 4 + 1;
    if (where != dial_where || dial_dirty) {
        dial_where = where; dial_on = dial_mine();
    }
    // (not in the same moment as the words move: that's work enough)
    if (!fly_long[1] && (dial_dirty || dial_on != dial_seen_on)) dial_draw();
    // Where does it look? At the lantern; or at the end of what you type; or at where the light goes.
    u64 x = lamp_x / 8; u64 y = lamp_y / 8;
    if (searching) {
        x = bar_left() + find_size * 8 / pair;
        if (find_size > BAR_WIDE) x = bar_left() + BAR_WIDE * 8 / pair;
        y = bar_base;
    }
    if (!searching) for (u64 i = 0; i < FLYING; i++) if (fly_age[i]) {
        u64 at_ = fly_b[i];
        if (fly_age[i] < 9) at_ = fly_a[i];
        x = round_x(dial_mid(at_), DIAL_IN); y = round_y(dial_mid(at_), DIAL_IN);
    }
    eye_moves(ms, between((x - eye_x) * 4, eye_wide * 16 * 30 / 100), between((y - eye_y) * 4, eye_wide * 16 * 13 / 100));
    // first the sand comes together. And while the spider is there, the ring steps aside
    live_stands = 0; if (eye_clock < 700 || spider) return; live_stands = 1;
    // The sheet: 8 dots at a time, only where the circle and the live list are.
    u64 *to = (u64 *)cells; u64 *from = (u64 *)dial_sheet; u64 wide = fine_wide / 8;
    u64 left = (eye_x - DIAL_OUT - 14 - 14 * 8 - 8) / 8;
    for (u64 b = DIAL_Y - DIAL_OUT - 40; b < fine_high; b++) for (u64 i = b * wide + left; i < (b + 1) * wide; i++) if (from[i]) to[i] = to[i] | from[i];
    // The lights. (They go as fast on a slow laptop: 33 thousandths of a second for each step.)
    // Only what really happens sends one (dial_listen). There used to be others in between, about old things: nobody could tell
    // them apart.
    dial_step = dial_step + ms; u64 steps = dial_step / 33; dial_step = dial_step % 33;
    u64 px = eye_x + less(look_x, 4); u64 py = eye_y + less(look_y, 4);
    for (u64 i = 0; i < FLYING; i++) {
        if (!fly_age[i]) continue;
        u64 a = fly_a[i]; u64 b = fly_b[i]; u64 t = fly_age[i] * 11; u64 first = 0; if (t > 90) first = t - 90;
        if (first < 256) {
            u64 last = t;
            if (last > 256) last = 256;
            flight_line(a, b, first, last, 170, px, py); first = first + (last - first) / 2;
            flight_line(a, b, first, last, 256, px, py); eye_x++;
            flight_line(a, b, first, last, 256, px + 1, py); eye_x--;
        }
        if (t < 120) piece_full(a, 256 - t * 2);
        if (t >= 246) {                                    // it arrives: the piece lights up, and the light bursts outwards
            u64 n = (t - 246) / 11; if (n > 24) { fly_age[i] = 0; continue; }
            u64 light = 256 - n * 9; piece_full(b, light); u64 g = dial_mid(b);
            for (u64 k = 0; k < 11; k++) {
                u64 l = own_number(i + b, k); u64 r = DIAL_OUT + 5 + n * 2;
                ray(g + k * 11 - 55, r + (l & 15), r + 8 + l * 34 / 256, light);
            }
        }
        fly_age[i] = fly_age[i] + steps;
    }
}
