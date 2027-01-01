// lantern/eye/ring.c: the eye beside the menu: its ring, its names, and the words inside
// (It belongs to lantern/eye/dial.c, which says what all of it is about.)

// ---- Drawing
// round_x: where the point at angle a, r dots from the middle of the ring, lies from left to right. (round_y: from top to
// bottom.)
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
// LIVE, inside the ring, under the eye: the last thing that really happened, in at most four lines, as on the page LIVE of the
// program Eye (live_step, eye/pages/live.c): who did what, to what, how big, and when. It's drawn onto the sheet, so it costs
// nothing while nothing happens. (The long list that stood under the ring before: old/lantern-live-list.)
enum { LIVE_STEP = 17, LIVE_LETTERS = 60 };                // from one line to the next, in dots; and room for so many letters
// live_line: one of these lines, in the middle under the eye. "k" is its number: the ring gets narrower further down, so there is
// less room.
void live_line(u64 k, u8 *t)
{
    u64 most = (DIAL_IN * 2 - 80 - k * 36) / 8; u64 n = length(t);
    // (a long name: its end says more than its beginning)
    if (n > most) { t = t + n - most; n = most; t[0] = '.'; t[1] = '.'; }
    u64 x = eye_x - n * 4; u64 y = eye_y + eye_high + 16 + k * LIVE_STEP;
    small_word(x, y, t, 0);                                // (it wipes its own place first)
}
// live_draw: the last thing on the ears (golem/ears.c), as those lines. Without a size there is one line less.
void live_draw()
{
    if (look_picture != FACE_EYE || !look_eye_words || !ears || !get64(ears + EAR_COUNT)) return;
    u64 e = ear_at(get64(ears + EAR_COUNT) - 1); u64 w = get64(e + E_WHEN); u64 size = get64(e + E_SIZE);
    u8 t[110]; u64 k = 0;
    t[0] = 0; put_text(t, (u8 *)(e + E_WHO), 20); add(t, (u8 *)" "); put_text(t + length(t), (u8 *)(e + E_DID), 24);
    live_line(k, t); k++;
    put_text(t, (u8 *)(e + E_WHAT), LIVE_LETTERS); if (play && !look_eye_photos) t[0] = 0;
    if (t[0]) { live_line(k, t); k++; }
    if (size) { t[0] = 0; add_number(t, size, 0); add(t, (u8 *)" bytes"); live_line(k, t); k++; }
    t[0] = 0; add_number(t, w / 10000 % 100, 2); add(t, (u8 *)":"); add_number(t, w / 100 % 100, 2); add(t, (u8 *)":");
    add_number(t, w % 100, 2); live_line(k, t);
}
u64 dial_on, dial_seen_on;  // the one that belongs to the word you're on (plus 1; 0 = none), now and when the sheet was drawn
// dial_draw: draw what stands still on the ring onto a sheet of its own: the web, the ring, the names. Each picture then only
// copies it.
void dial_draw()
{
    u8 *was = cells; cells = dial_sheet; fill_grid(cells); ink = 255; u64 n = dial[1];
    for (u64 a = 0; a < n; a++) for (u64 b = 0; b < n; b++) {        // the web
        u64 m = dial_pairs[a * DIAL_MOST + b]; if (!m) continue;
        u64 light = 44 + root_of(m) * 6; if (light > 110) light = 110;
        if (dial_on) { if (a + 1 == dial_on || b + 1 == dial_on) light = light + 90; else light = light * 2 / 3; }
        flight_line(a, b, 0, 256, light, eye_x, eye_y);
    }
    // The inside of the eye is black: the web goes behind it. (Matsya and the pig stand before the web.)
    ink = 0; u64 eye_there = look_picture == FACE_EYE;
    for (u64 i = 0; i <= eye_wide * 2 && eye_there; i++) {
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
    label_count = 0; if (!look_eye_names) { live_draw(); cells = was; dial_dirty = 0; dial_seen_on = dial_on; return; }
    u8 done[44]; fill(done, 0, 44);  // the names: who talks most comes first, the others only where there's room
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
