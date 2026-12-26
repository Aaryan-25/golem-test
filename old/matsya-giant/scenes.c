// lantern/avatar/matsya.c: Matsya, the face of your AI: what he does, and when
//
// Matsya is the first avatar of Vishnu: the fish that warned Manu of the flood, and pulled his boat through it. Here he stands
// where the eye stood, in the same ring, and he can feel thirteen things. SETTINGS, LOOK, MATSYA says how he looks, and which
// feeling comes when. SETTINGS, LOOK, EYE, "Picture": the word circle there brings the eye back.
//
// FOR EVERYBODY ELSE THERE IS ONE CALL: matsya_feel(FEEL_HAPPY). Your AI uses the same one. From outside of Lantern the word
// "feel happy" does it, as anything you can type in the box, or write into lantern.txt behind a word: @feel happy.
//
// HIS SCRIPTS, each uses only what stands before it:
//   brush.c    the brush: a line with a width, its light, and what it's made of
//   moods.c    the feelings: how he stands, looks and holds his hands then
//   man.c      half a man, half a fish: the form he has when nothing happens
//   fish.c     the little fish
//   giant.c    the giant with the horn: he fills the whole place
//   things.c   water, bubbles, Manu's hands, the pot, the boat, the snake, the books
//   matsya.c   this one: the scene for each feeling, going from one to the next, and showing him
//
// WHAT IT COSTS: he's painted anew in every picture, only with whole numbers. A slow laptop can't do that thirty times a second.
// So he looks how long it took, and then takes a rest as long as that before he's painted again: the words and the sand stay
// quick.

enum { FORM_MAN = 1, FORM_FISH = 2, FORM_LITTLE = 3 };
// (His settings, look_form, look_him_... and feel_when, stand in lantern/sets/file.c.)
// What can happen: the places in feel_when.
enum { WHEN_OPEN = 0, WHEN_WORK = 1, WHEN_NEW = 2, WHEN_FAILED = 3, WHEN_ONLINE = 4, WHEN_OFFLINE = 5, WHEN_BATTERY = 6,
    WHEN_ANSWER = 7, WHEN_OFF = 8, WHEN_ALONE = 9, WHENS = 10 };
u64 next_feeling;  // the one that comes when the sand has taken him apart (plus 1; 0 = none)
u64 apart;                                                 // how much of him is there: 256 = all, 0 = only sand
u64 paint_wait, paint_cost;                                // how long until he's painted again; and how long it took
u64 painted;                                               // 0 = not yet; else what the sheet shows, so "still" paints only once
u64 him_working;                                           // how long Golem works already (0 = it doesn't)
u64 him_ms;                                                // how much time passed since he was painted last

// form_for: which form fits this feeling, if SETTINGS doesn't say another one.
u64 form_for(u64 f)
{
    if (look_form) return look_form;
    if (f == FEEL_PLEA) return FORM_LITTLE;
    if (f == FEEL_HAPPY || f == FEEL_GROWING || f == FEEL_DETERMINED || f == FEEL_ANGRY || f == FEEL_SLEEP
        || f == FEEL_FAREWELL) return FORM_FISH;
    return FORM_MAN;
}
// matsya_feel: from now on he feels this. If he needs another form for it, he falls into sand first, and comes together anew.
void matsya_feel(u64 f)
{
    if (f >= FEELINGS || (f == feeling && !next_feeling && !feel_long(f))) return;
    if (form_for(f) == form_for(feeling) && f != FEEL_GROWING && feeling != FEEL_FAREWELL && feeling != FEEL_GROWING
        && feeling != FEEL_HAPPY) {
        feeling = f; feel_clock = 0; next_feeling = 0; return;
    }
    next_feeling = f + 1;
}
// matsya_when: something happened. If SETTINGS has a feeling for it, he feels that.
void matsya_when(u64 what) { if (look_him_feels && feel_when[what]) matsya_feel(feel_when[what]); }

u64 him_mid;                                               // the middle of his ring, on the sheet (in dots)
// put_him: the brush's middle: x and y in 16ths from the middle of the sheet, and how big (256 = usual).
void put_him(u64 x, u64 y, u64 turn_, u64 size)
{
    u64 big = 256; if (look_him_size == 0) big = 205; if (look_him_size == 2) big = 282;
    brush_at(him_mid * 16 + down(x * big, 8), MIDDLE * 16 + down(y * big, 8), turn_, size * big >> 8);
}
// scene_man: half man, half fish, and what stands around him.
void scene_man(u64 t)
{
    u64 y = 0 - 34 * 16 + am[RISE] + down(sine(him_clock * 5 / 8) * 70, 14); u64 size = 256;
    if (feeling == FEEL_GROWING) size = 70 + after(t, 1200, 5200) * 186 / 256;
    if (feeling == FEEL_FAREWELL) y = y + after(t, 2600, 2500) * 40;
    if (feeling == FEEL_HAPPY) y = y - size_(down(sine(t * 2) * 420, 14));
    if (feeling == FEEL_ANGRY && t > 700 && t < 1300) y = y + (mix_up(him_clock / 30) & 63);
    put_him(0, 0, 0, 256); if (feeling == FEEL_ANGRY && t > 900) rays(0, 0 - 1500, 2500, 900, 40);
    if (feeling == FEEL_VICTORY) {
        u64 up = after(t, 300, 1500) * 9; rays(100, 0 - 1100 - up, 1500, 1100, 26);
    }
    if (feeling == FEEL_TEACHING && after(t, 500, 900) > 128) { put_him(0 - 190 * 16, 100 * 16, 0, 200); scripture(0, 0); }
    put_him(down(sine(him_clock * 3 / 8) * 60, 14), y, down(am[LEAN], 1), size); man();
    if (feeling == FEEL_WARNING && t > 700) sounds(0 - 66 * 16, 0 - 40 * 16, t);
    if (feeling == FEEL_VICTORY) {                         // the four Vedas, out of the water
        u64 up = after(t, 300, 1500);
        for (u64 i = 0; i < 4; i++) book((i % 2 * 2 - 1) * 40 + 129 * 16, (0 - 92) * 16 - i * 275 - up * 2 + 512, 640 - i * 50);
    }
    put_him(0, 0, 0, 256);
    if (feeling == FEEL_WARNING) water(330 - after(t, 0, 6500) / 2, 7);
    if (feeling == FEEL_FAREWELL || feeling == FEEL_HAPPY) water(300, 4);
    if (feeling == FEEL_SAD) { u64 m = t % 2600; if (m < 1500) bubble(20 * 16, 0 - 40 * 16 - m / 2, 50 + m / 30); }
    else if (feeling == FEEL_SLEEP) sleepy(60 * 16, 0 - 120 * 16);
    else if (feeling != FEEL_ANGRY) bubbles(0 - 150 * 16, 300 * 16, 4);
}
// scene_little: the small fish in Manu's hands.
void scene_little(u64 t)
{
    u64 up = down(sine(him_clock * 5) * 14, 14); u64 size = 200;
    if (feeling == FEEL_GROWING) size = 90 + after(t, 1000, 5000) * 160 / 256;
    put_him(0, 0, 0, 256); if (feeling != FEEL_SLEEP) two_hands(0);
    put_him(0 - 26 * 16 + up, 78 * 16 + down(sine(him_clock * 3 / 2) * 60,
        14) - size_(down(sine(t * 2) * 900 * (feeling == FEEL_HAPPY), 14)), down(sine(him_clock) * 60, 14), size);
    little_fish();
    u64 x = nose_x; u64 y = nose_y; put_him(0, 0, 0, 256); if (feeling != FEEL_SLEEP) two_hands(1);
    if (feeling == FEEL_SLEEP) sleepy(0 - 100 * 16, 30 * 16); else { brush_at(x, y, 0, 180); bubbles(0, 0, 3); }
}
enum { BURST = 4200 };                                     // when the pot bursts, in thousandths of a second
// scene_growing: small, in a pot that gets too small. The pot bursts, and then scene_giant goes on.
void scene_growing(u64 t)
{
    u64 g = after(t, 900, BURST - 900); put_him(0, 80 * 16, 0, 256);
    if (t < BURST) {
        u64 shake = 0; if (t > 2600) shake = (mix_up(him_clock / 35) & 63) - 32;
        put_him(shake, 60 * 16, 0, 256); pot(158, 0, 0);
        put_him(shake * 2, 60 * 16 + 500 - g * 5, 900 + down(sine(him_clock * 2) * 90, 14), 110 + g * 60 / 256);
        little_fish();
        put_him(shake, 60 * 16, 0, 256); pot(158, (t > 2600) + (t > 3200) + (t > 3700), 1);
        if (t > 2600) drops(shake, 30 * 16, 12, (t - 2600) / 5 % 300);
    }
}
// put_giant: the same for the giant. He has a middle of his own, and never gets bigger than the place he has.
void put_giant(u64 x, u64 y, u64 turn_, u64 size)
{
    if (look_him_size == 0) size = size * 4 / 5;
    brush_at(310 * 16 + x, 350 * 16 + y, turn_, size);
}
// giant_wants: what is different for him: he has jaws, and no hands. (After feel_wants.)
void giant_wants(u64 f)
{
    want[SWAY] = part(want[SWAY] * 3, 5);
    if (f == FEEL_HAPPY) { want[MOUTH] = 60 + down(sine(feel_clock * 9) * 60, 14); want[LIDS] = 170; want[BROW] = 60; }
    if (f == FEEL_WARNING) want[MOUTH] = 130;
    if (f == FEEL_ANGRY) { want[MOUTH] = 30; if (feel_clock % 1500 > 700) want[MOUTH] = 170; }
    if (f == FEEL_GREETING) { want[MOUTH] = 0; want[LIDS] = 190; }
    if (f == FEEL_SAD || f == FEEL_PLEA) want[MOUTH] = 0 - 50;
    if (f == FEEL_SLEEP) want[MOUTH] = 0 - 46 + down(sine(feel_clock * 5 / 8) * 14, 14);
    if (f == FEEL_DETERMINED || f == FEEL_VICTORY) want[MOUTH] = 0 - 20;
}
// wide_water: water over the whole width of his place, y dots under the middle.
void wide_water(u64 y, u64 deep) { brush_at(SHEET_WIDE * 8, (MIDDLE + y) * 16, 0, 380); water(0, deep); }
// scene_giant: the giant with the horn, and what stands around him.
void scene_giant(u64 t)
{
    if (feeling == FEEL_GROWING && t < BURST) { scene_growing(t); return; }
    u64 x = down(sine(him_clock * 3 / 8) * 90, 14); u64 y = down(sine(him_clock * 5 / 8) * 110, 14);
    u64 a = down(sine(him_clock / 3) * 34, 14); u64 size = 256;
    if (feeling == FEEL_GREETING) a = a - down(sine(after(t, 300, 2600) * 8) * 170, 14);       // he bows
    if (feeling == FEEL_HAPPY) { y = y - size_(down(sine(t * 3) * 480, 14)); a = a + down(sine(t * 3 / 2) * 110, 14); }
    if (feeling == FEEL_PLEA) a = a + 110;
    if (feeling == FEEL_SAD) { y = y + after(t, 0, 2500) * 3; a = a - 90; }
    if (feeling == FEEL_SLEEP) { a = a - 60; y = y + 300; }
    if (feeling == FEEL_ANGRY) {                           // still, and then he comes at you
        size = 240 + after(t, 700, 500) * 24 / 256;
        if (t % 1500 > 700 && t > 900) {
            x = (mix_up(him_clock / 30) & 127) - 64; size = size + 14;
        }
    }
    if (feeling == FEEL_GROWING) size = 70 + after(t, BURST, 2600) * 186 / 256;
    if (feeling == FEEL_FAREWELL) y = y + after(t, 700, 4300) * 42;
    if (feeling == FEEL_DETERMINED) {                      // Manu's boat on the water over him, and the snake as the rope
        size = 205; x = x - 40 * 16; y = y + 72 * 16; put_him(0, 0, 0, 230); boat(130 * 16, 0 - 150 * 16);
    }
    if (feeling == FEEL_VICTORY || feeling == FEEL_TEACHING) {
        brush_at(150 * 16, 160 * 16, 0, 200);
        if (feeling == FEEL_TEACHING) scripture(0, 0); else rays(0, 0, 900, 700, 24);
    }
    put_giant(x, y, a, size); giant();
    u64 hx = horn_x; u64 hy = horn_y; u64 nx = nose_x; u64 ny = nose_y; u64 big = at_size;
    if (feeling == FEEL_VICTORY) for (u64 i = 0; i < 4; i++) {
        brush_at(150 * 16, 200 * 16, 0, 230);
        book((i % 2 * 2 - 1) * 40, 0 - i * 275 - after(t, 300, 1500) * 2 + 512, 680 - i * 50);
    }
    if (feeling == FEEL_ANGRY && t > 900) {
        brush_at(out_x(0 - 34 * 16, 0 - 46 * 16), out_y(0 - 34 * 16, 0 - 46 * 16), 0, big);
        rays(0, 0, 560, 420, 16);
    }
    if (feeling == FEEL_DETERMINED) {
        put_him(0, 0, 0, 230); u64 tx = out_x(10 * 16, 0 - 184 * 16);
        u64 ty = out_y(10 * 16, 0 - 184 * 16 + down(sine(him_clock * 3 / 4) * 90, 14));
        wide_water(0 - 118, 2); brush_at(0, 0, 0, 220);
        rope(hx * 256 / 220, hy * 256 / 220, tx * 256 / 220, ty * 256 / 220);
        return;
    }
    if (feeling == FEEL_GROWING) {
        brush_at(310 * 16, 330 * 16, 0, 256); shards((t - BURST) * 256 / 1500);
        drops(0, 0, 40, (t - BURST) * 256 / 1700);
    }
    if (feeling == FEEL_WARNING) { brush_at(nx + 900, ny + 900, 0, 256); sounds(0, 0, t); }
    put_him(0 - 60 * 16, 0, 0, 256);
    if (feeling == FEEL_WARNING) wide_water(330 - after(t, 0, 6500) / 3, 6);
    if (feeling == FEEL_FAREWELL) { under(262); wide_water(258, 5); }
    if (feeling == FEEL_HAPPY) {
        drops(0 - 120 * 16, 300 * 16, 30, t % 1300 / 5);
        drops(120 * 16, 300 * 16, 30, (t + 600) % 1300 / 5);
    }
    brush_at(nx, ny - 200, 0, 256);
    if (feeling == FEEL_SLEEP) sleepy(400, 0 - 200);
    else if (feeling != FEEL_ANGRY && feeling != FEEL_FAREWELL) bubbles(0, 0, 3);
}
// scene: paint him, with everything around him, onto a clean sheet.
void scene()
{
    u64 lids = am[LIDS]; u64 f = form_for(feeling); sheet_clean();
    if (him_clock % 5200 < 140 && lids > 100) am[LIDS] = 0;          // he blinks
    if (f == FORM_LITTLE && feeling == FEEL_GROWING) f = FORM_FISH;
    if (f == FORM_MAN) scene_man(feel_clock);
    if (f == FORM_FISH) scene_giant(feel_clock);
    if (f == FORM_LITTLE) scene_little(feel_clock);
    am[LIDS] = lids;
}
// matsya_time: his clocks go on. (to_x, to_y): what he looks at, seen from his head, in dots.
void matsya_time(u64 ms, u64 to_x, u64 to_y)
{
    u64 fast = ms; if (look_him_speed == 0) fast = ms * 2 / 3; if (look_him_speed == 2) fast = ms * 3 / 2;
    him_clock = him_clock + fast; feel_clock = feel_clock + fast; swim_clock = swim_clock + fast * am[SWIM] / 256;
    spin_clock = spin_clock + fast * am[SPIN] / 256;
    if (next_feeling) {                                    // he falls into sand, and is somebody else when he comes back
        u64 less_ = ms * 256 / 420; if (apart > less_) apart = apart - less_;
        else {
            apart = 0; feeling = next_feeling - 1; next_feeling = 0; feel_clock = 0;
            feel_wants(feeling);
            for (u64 i = 0; i < PARTS; i++) am[i] = want[i];
        }
    } else if (apart < 256) { apart = apart + ms * 256 / 700; if (apart > 256) apart = 256; }
    u64 long_ = feel_long(feeling); if (long_ && feel_clock > long_ && !next_feeling) matsya_feel(FEEL_IDLE);
    feel_wants(feeling);
    if (feeling == FEEL_ANGRY && feel_clock < 700) {
        feel_wants(FEEL_IDLE); want[SMILE] = 0; want[SWIM] = 0; want[SPIN] = 0;
    }
    want[LOOK_X] = want[LOOK_X] + part(to_x, 9); want[LOOK_Y] = want[LOOK_Y] + part(to_y, 14);
    if (size_(want[LOOK_X]) > 58) { u64 m = want[LOOK_X] >> 63; want[LOOK_X] = 58; if (m) want[LOOK_X] = 0 - 58; }
    if (size_(want[LOOK_Y]) > 30 && feeling != FEEL_PLEA) {
        u64 m = want[LOOK_Y] >> 63; want[LOOK_Y] = 30;
        if (m) want[LOOK_Y] = 0 - 30;
    }
    if (form_for(feeling) == FORM_FISH) giant_wants(feeling);
    // (the little one is never tired, only sad or asleep)
    if (form_for(feeling) == FORM_LITTLE && feeling != FEEL_SAD && feeling != FEEL_SLEEP) want[LIDS] = 256;
    feel_go(fast);
}
// matsya_work: Golem works, or has finished. Only when it takes longer is that worth a feeling.
void matsya_work(u64 works, u64 ms)
{
    if (!works) { if (him_working >= 1500 && feeling == feel_when[WHEN_WORK]) matsya_feel(FEEL_IDLE); him_working = 0; return; }
    u64 was = him_working; him_working = was + ms + 1; if (was < 1500 && him_working >= 1500) matsya_when(WHEN_WORK);
}
u64 him_online = 2; u64 him_alone;                         // how it was the last time (2 = he doesn't know yet)
// matsya_sees: is there internet, and is anybody here? What changed since the last time is something that happened.
void matsya_sees(u64 online, u64 alone)
{
    if (him_online == 2) him_online = online;
    if (online && !him_online) matsya_when(WHEN_ONLINE);
    if (!online && him_online) matsya_when(WHEN_OFFLINE);
    if (alone && !him_alone) matsya_when(WHEN_ALONE);
    if (!alone && him_alone && feeling == FEEL_SLEEP) matsya_feel(FEEL_IDLE);      // he wakes up with you
    him_online = online; him_alone = alone;
}
// matsya_start: 1 = he can be shown. (mx, my): the middle of his ring on the screen.
u64 matsya_start(u64 mx, u64 my)
{
    if (!brush_start()) return 0;
    // (the sheet reaches to the right edge of the screen, or as far to the left of it as he stands nearer)
    sheet_x = mx + 308 - SHEET_WIDE; him_mid = mx - sheet_x; sheet_y = my + 12 - MIDDLE; if (sheet_y >> 63) sheet_y = 0;
    if (!am[SWIM]) { feel_wants(feeling); for (u64 i = 0; i < PARTS; i++) am[i] = want[i]; }
    return 1;
}
