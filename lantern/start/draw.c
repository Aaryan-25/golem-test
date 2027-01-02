// lantern/start/draw.c: one picture further
// (It belongs to lantern/start/words.c, which says what all of it is about.)

u64 wakes;  // when the words come, in ticks. 0 = they're there (lantern/start/wake.c)
u64 wake_grown();                                          // further down: lantern/start/wake.c
// draw: one picture further. The lamp breathes slowly when everything may move. The answer: how much moved.
u64 draw()
{
    u64 beat = 16; if (motion == 2 && still <= rest_after()) { u64 p = now_ % 90; if (p > 45) p = 90 - p; beat = 13 + p / 9; }
    if (look_lamp == 2) beat = beat / 2;
    if (look_lamp == 3) beat = beat * 2;
    u64 floor_ = bar_top;
    ink = 255;
    // How long ago was the last picture? So the sand is as quick on a slow laptop as on a fast one. When it rests, the drift
    // stands still.
    u64 t = ticks(); u64 ms = (t - last_draw) * 33 / ticks_picture; if (ms > 100) ms = 100;
    last_draw = t; u64 real = ms;                          // the spider, the needle and the eye go on when the sand rests
    if (still > rest_after() && !fly_long[0] && !fly_long[1]) ms = 0;
    eye_away = spider != 0 && gaze_on; u64 moving = sand_step(on, ms, floor_); if (!ms) moving = 0; lamp_beat = beat;
    light_end = wide_; light_soft = 40; if (keep_wide[1]) { keep_part(1); light_end = keep_x / 2; light_soft = 90; }
    // (a page has no bar)
    slot_x = bar_left() - 8; slot_end = bar_left() + BAR_WIDE * 8 / pair + 8;
    slot_y = bar_base - 26;
    if (panel || asleep) slot_end = 0;
    // (in the hand it doesn't lag behind)
    if (pointer_here() && lamp_on && panel != PANEL_EYE) { lamp_x = lamp_to_x() * 16; lamp_y = lamp_to_y() * 16; }
    if (pointer_here() != lamp_held && !asleep && !fly_long[0] && !fly_long[1] && panel != PANEL_EYE) {
        lamp_held = pointer_here();
        if (look_mark) words_move(mark_now());
    }
    u64 grown = 256;
    if (fly_long[0]) grown = flight_part(0) / 4;
    if (wakes) grown = 0; else if (wake_grown() < grown) grown = wake_grown();      // (lantern/start/wake.c)
    if (panel != PANEL_EYE) moving = moving + wall_draw(lamp_to_x(), lamp_to_y(), beat, grown, fine_high);
    if (dust_many && ms) dust_draw(floor_);
    if (!panel && look_lines && picture_size && motion) marks_draw(picture_x * 2, picture_y * 2, picture_size, ms);
    // The eye never rests: also when nobody types, it looks around, blinks, and lights fly (his words, 24 Dec: "Keep the eye
    // script on, even when the pc is idle"). Only the sand rests.
    matsya_sees(get64((u64)desk + DESK_ONLINE) != 0, still > rest_after());
   
    if (gaze_on && !panel) { gaze_draw(real); if (motion) moving = 1; }
    if (panel == PANEL_EYE) { eye_draw(real); moving = still <= rest_after(); }
    if (answer_left && !searching) {                       // the answer fades
        u64 was = answer_left; if (answer_left > real) answer_left = answer_left - real; else answer_left = 0;
        if (!answer_left) { answer_off(); say_all(); }
        else if ((was >= 2000 && answer_left < 2000) || (was >= 900 && answer_left < 900)) side_draw();
        moving = 1;
    }
    if (bar_draw(real, !panel && !asleep)) moving = 1;
    side_lines(); if (panel == PANEL_SETTINGS) board_lines();
    // It waits until the sand has come together, and while you read a page, or type.
    if (spider_words[0] && !fly_long[0] && !panel && !searching && !spider) {
        alert(spider_words); spider_words[0] = 0; say_all();
    }
    if (spider_draw(real)) { moving = 1; if (!spider && !leg_clock) say_all(); }
    if (turn_left) {
        if (turn_left > real) turn_left = turn_left - real; else {
            turn_left = 0; set_face(face_now()); say_all();
        }
        moving = 1;
    }
    else if (paper != face_now()) {                        // the internet came, or went
        // (gone: Golem looks again after a few seconds, and joins)
        if (look_online && !get64((u64)desk + DESK_ONLINE) && wait_long > 4000) wait_long = 4000;
        set_face(face_now()); say_all(); moving = 1;
    }
    keep_black(cells);                                     // last of all: the texts are there, so no light and no sand on them
    pointer_hide(); show_cells();
    if (bar_again) {
        bar_again = 0;
        if (!panel && !asleep) bar_text();
    }
    pointer_show(); return moving;
}
