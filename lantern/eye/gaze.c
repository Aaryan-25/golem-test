// lantern/eye/gaze.c: the eye beside the menu, the pig or Matsya: what the rest of Lantern asks for
// (It belongs to lantern/eye/dial.c, which says what all of it is about.)

u64 spider;  // what the spider does now, 0 = it isn't there (lantern/pages/spider.c)
// ---- What the rest of Lantern asks for
//
// gaze_place: is there room
// for it at the right? Then this is its place. (menu_place asks, in lantern/menu/place.c.)
u64 gaze_place()
{
    gaze_on = 0; if (panel || look_picture < FACE_EYE || fine_wide < 1200 || fine_high < DIAL_Y + DIAL_OUT + 60) return 0;
    if (!dial_sheet) dial_sheet = take(fine_wide * fine_high + 8);
    if (!dial_sheet) return 0;
    gaze_on = 1; eye_part = 1; eye_x = fine_wide - DIAL_OUT - DIAL_EDGE;
    ring_wide = DIAL_OUT + 80;                             // (so much room to the side: no text comes nearer)
    if (look_picture == FACE_MATSYA) { eye_x = eye_x - look_him_place * 55; if (!matsya_start(eye_x, DIAL_Y)) return 0; }
    if (look_picture == FACE_PIG && pig_half() > ring_wide) ring_wide = pig_half();
    eye_y = DIAL_Y - 12;
    eye_wide = DIAL_IN * 74 / 100; eye_high = eye_wide * 42 / 100;
    picture_size = DIAL_OUT; picture_x = eye_x / 2; picture_y = eye_y / 2;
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
    if (look_picture > FACE_EYE) return;                   // (Matsya and the pig are painted, they need no grains)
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
// between: this number, but not further from 0 than "most".
u64 between(u64 a, u64 most)
{
    if (a >> 63) {
        if (0 - a > most) return 0 - most;
        return a;
    }
    if (a > most) return most;
    return a;
}
// him_draw: Matsya, one picture further: he looks at x, y. (lantern/avatar/matsya.c)
void him_draw(u64 ms, u64 x, u64 y)
{
    // First the words come together, then he does. (But a whole pond that is there already doesn't go for that.)
    if (eye_clock < 500 && !(pond_on && apart)) { apart = 0; return; }
    pond_x = x; pond_y = y;
    him_waits = 0;
    // On this laptop painting may take a while. So he waits as long as it took, before he's painted again.
    him_ms = him_ms + ms; u64 changed = painted != feeling * 2 + 1 + paper || next_feeling;
    if (paint_wait > ms) paint_wait = paint_wait - ms; else paint_wait = 0;
    if ((motion && !paint_wait) || (!motion && changed)) {
        u64 t = ticks(); u64 gone = him_ms; if (gone > 100) gone = 100;
        him_ms = 0; painted = feeling * 2 + 1 + paper;
        if (!motion) {
            apart = 256;
            if (next_feeling) {
                feeling = next_feeling - 1; next_feeling = 0;
            }
            gone = 0;
        }
        matsya_time(gone, x - eye_x, y - eye_y); if (!motion) for (u64 i = 0; i < PARTS; i++) am[i] = want[i];
        light_from(lamp_x / 8 - sheet_x, lamp_y / 8 - sheet_y); scene();
        paint_wait = (ticks() - t) * 33 / ticks_picture; if (paint_wait > 120) paint_wait = 120;
        pond_took(paint_wait);
        if (feeling == FEEL_SLEEP && paint_wait < 100) paint_wait = 100;  // (asleep he moves so slowly that a few pictures do)
    }
    sheet_show(apart);
}
// ONE FACE GOES, ANOTHER COMES. The eye is sand, so its grains fly into the new words. The two that are painted fall apart into
// single dots, and the next one comes together out of dots.
u64 face_went, face_fades, face_x;  // who is going, how much of it is still there (of 256), and where it was
u64 pig_there;                                             // how much of the pig is there
// face_leaves: the menu changes: remember who stood there. (Called before menu_place, which works out who comes.)
void face_leaves()
{
    face_went = 0;
    if (gaze_on && look_picture > FACE_EYE) {
        face_went = look_picture; face_x = eye_x;
    }
    face_fades = 256;
}
// face_fade: the one that goes, one picture further. The same one comes back at once: then there's nothing to do.
void face_fade(u64 ms)
{
    if (!face_went) return;
    u64 less_ = ms * 256 / 350; if (!motion || spider || face_fades <= less_) { face_went = 0; return; }
    face_fades = face_fades - less_;
    if (face_went == FACE_PIG) pig_show(face_x, DIAL_Y, face_fades); else sheet_show(face_fades);
}
// face_draw: the one that is painted, one picture further. It looks at x, y (the pig doesn't care: it dances).
void face_draw(u64 ms, u64 x, u64 y)
{
    if (look_picture == FACE_MATSYA) him_draw(ms, x, y);
    if (look_picture != FACE_PIG) return;
    if (eye_clock < 500) { pig_there = 0; return; }        // first the words come together
    pig_there = pig_there + ms * 256 / 700; if (pig_there > 256 || !motion) pig_there = 256;
    if (motion) pig_dance(ms);
    pig_show(eye_x, DIAL_Y, pig_there);
}
// gaze_draw: one picture further.
u64 dial_where;                                            // the word that dial_on was worked out for
u64 dial_step;                                             // thousandths of a second that the lights haven't used yet
void gaze_draw(u64 ms)
{
    if (!motion) { ms = 0; eye_clock = 2000; eye_open_ = 256; }      // "still": it's open, doesn't blink, and nothing flies
    dial_listen(); u64 ringed = face_ring(); face_fade(ms); blow_on(ms); if (look_picture != FACE_MATSYA) matsya_away(ms);
    // (nobody sees the lights without the ring, so nobody looks after them)
    if (!ringed) for (u64 i = 0; i < FLYING; i++) fly_age[i] = 0;
    // (asked only when you go somewhere)
    u64 where = menu_now * 4096 + on * 8 + asleep * 4 + 1;
    if (ringed && (where != dial_where || dial_dirty)) {
        dial_where = where; dial_on = dial_mine();
    }
    // (not in the same moment as the words move: that's work enough)
    if (ringed && !fly_long[1] && (dial_dirty || dial_on != dial_seen_on)) dial_draw();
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
    if (eye_clock < 700 || spider) { if (!spider) face_draw(ms, x, y); return; }
    if (!ringed) { face_draw(ms, x, y); return; }
    // The sheet: 8 dots at a time, only where the circle is.
    u64 *to = (u64 *)cells; u64 *from = (u64 *)dial_sheet; u64 wide = fine_wide / 8;
    u64 left = (eye_x - DIAL_OUT - 14 - 14 * 8 - 8) / 8;
    for (u64 b = DIAL_Y - DIAL_OUT - 40; b < DIAL_Y + DIAL_OUT + 40; b++) for (u64 i = b * wide + left; i < (b + 1) * wide; i++)
        if (from[i]) to[i] = to[i] | from[i];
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
    face_draw(ms, x, y);                                   // it stands before all of it
}
