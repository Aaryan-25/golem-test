// lantern/start/wake.c: the PC was switched on: first somebody wakes up, then the words come
// (It belongs to lantern/start/words.c, which says what all of it is about.)
//
// His words, 27 Dec 2026: "the start screen must have only the right side lantern animation to come up first like the eye, and
// then the options of the left, like waking up from an idle screen".
//
// HOW: Lantern begins as if it were asleep: no words, no lamp, only who stands at the right. The eye gathers out of the sand with
// its lids shut, and opens them. A moment later the words grow out of the sand that the eye didn't need, and the lamp goes on.
// The eye itself isn't touched: it doesn't fall apart and come together again. Any key, or the touchpad: the words come at once.
//
// WHO: a setting (start-with). Each of the three has its word on the first screen, so Lantern simply begins on that word. Only at
// the first opening after the PC was switched on (or when a new Lantern has come), not each time you come back.
// (start_alone and start_with, the settings, are declared in lantern/sets/use.c; wakes, when the words come, in
// lantern/start/draw.c. Both need them before this script.)
// Golem waits a few seconds before it joins the Wi-Fi. That work takes the whole PC, so it's put off until the words are there.
u64 wake_light;                                            // when they came: the light on the wall grows from then on
// wake_word: on which word of the first screen does this one stand? Nobody has him: the first word.
u64 wake_word()
{
    u64 f = FACE_EYE; if (start_with == 1) f = FACE_PIG;
    if (start_with == 2) f = FACE_MATSYA;
    u64 n = menu_count(0); for (u64 i = 0; i < n; i++) if (face_word(0, i) == f) return i;
    return 0;
}
// wake_begin: only the one at the right. 0 = not this time: it's switched off, nothing may fly, or there's no room for a picture.
u64 wake_begin()
{
    if (!start_alone || !motion || play) return 0;
    menu_now = 0; on = wake_word(); peek_on = 0; face_leaves(); menu_place();
    if (!gaze_on) { on = 0; return 0; }
    // (so many grains will the words need: the eye may not take those)
    menu_dots(mark_now()); u64 need = new_count; u64 all = grains; if (!form_start()) return 0;
    shadow_none(); if (need < grains / 2) grains = grains - need;
    picture_dots(); grains = all;
    asleep = 1; lamp_on = 0; eye_clock = 0; eye_open_ = 8; marks_clock = 0;
    if (new_count) form(); else let_words_go(0);
    say_all(); wakes = ticks() + start_alone * 30 * ticks_picture; return 1;
}
// wake_up: the words come, out of the spare sand. Slowly, this once.
void wake_up()
{
    wakes = 0; asleep = 0; lamp_on = look_lamp; menu_place(); lamp_x = lamp_to_x() * 16; lamp_y = lamp_to_y() * 16;
    u64 usual = flight_time; flight_time = usual * 5; words_move(mark_now()); flight_time = usual;
    wake_light = ticks(); say_all();
}
// wake_grown: how much of the light on the wall is there (to 256)? It takes a second.
u64 wake_grown()
{
    if (!wake_light) return 256;
    u64 g = (ticks() - wake_light) * 256 / (30 * ticks_picture); if (g >= 256) { wake_light = 0; return 256; }
    return g;
}
