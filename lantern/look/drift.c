// lantern/look/drift.c: one picture of the sand: how it drifts, and is drawn together
// (It belongs to lantern/look/sand.c, which says what all of it is about.)

// ---- One picture
// THE LINE of the drift. "unit" is Gather's measure: half the height of the picture. The line goes through line_x, line_y, nearly
// upright, and the wind blows to the right and a little up.
u64 unit, line_x, line_y;                                  // in dots
enum { WIND_X = 253, WIND_UP = 38 };                       // the wind's direction, in 256ths

// flight_part: how far the flight is, of 1024.
u64 flight_part(u64 k)
{
    if (!fly_long[k]) return 1024;
    u64 m = (time_ - fly_began[k]) * 1024 / fly_long[k];
    if (m >= 1024) {
        fly_long[k] = 0;
        return 1024;
    }
    return m;
}

u64 hole_on, hole_x, hole_y, hole_wide;                    // an alert is there: the sand leaves this place free
u64 eye_part;  // the eye is there: its lids and its iris move by themselves (lantern/eye/strings.c)
u64 eye_x, eye_y, eye_wide, eye_high, eye_open_, look_x, look_y;
u64 eye_away;                                              // 1 = nobody sees it now: the spider is there
u64 eye_sees(u64 x, u64 y);                                // further down: lantern/eye/look.c
u64 lit_too = 999;                                         // one more word in full light: the tab you're on, in SETTINGS
u64 is_edge(u64 x, u64 y); u64 light_here(u64 x, u64 y); void wall_copy();       // further down: lantern/look/light.c
// sand_step: the sand's clock goes "ms" thousandths of a second further, and all grains are drawn into "cells". "on" is the word
// you are on: it's brighter. "floor_": nothing is drawn below this dot. The answer: does something move?
u64 sand_step(u64 on, u64 ms, u64 floor_)
{
    time_ = time_ + ms; now_++; u64 t = time_; u64 blows = drift_on && unit; wall_copy();
    if (ring) { ring = ring + 9; if (ring > wide_) ring = 0; }
    // What is the same for all grains in this picture: how far the flights are, and how far the hit has thrown.
    u64 fly[2]; u64 pull[2]; u64 thrown[2];
    for (u64 k = 0; k < 2; k++) {
        // the pull waits a moment, so the hit can open first
        u64 m = flight_part(k); fly[k] = m; pull[k] = 0; if (m > 77) pull[k] = (m - 77) * 1638 / 947;
        // the hit is nearly all there after a tenth of a second ...
        u64 left = 256; for (u64 z = fly_began[k]; z < t && left > 2; z = z + 10) left = left * 184 / 256;
        thrown[k] = ((256 - left) * (184 + ((128 * m * (2048 - m)) >> 20))) >> 8;  // ... and goes on a little, slower and slower
    }
    // One slow breath in 5.6 seconds; and the picture turns a little, to and fro, so you see that it's deep.
    u64 breath = wave(t % 5600 * 1024 / 5600); 
    // (in dots, for the nearest grains)
    u64 turn_x = less(wave(t * 37 / 1000) * unit * 34, 16); u64 turn_y = less(wave(t * 28 / 1000 + 163) * unit * 11, 16);
    u64 step_ = 41728; if (unit) step_ = 41728 / unit;     // from dots to steps of the wave, in 256ths
    u64 t2 = t * 33 / 1000; u64 t3 = t * 49 / 1000; u64 w1 = t * 21 / 1000;
    u64 w2 = 0 - t * 15 / 1000 + 277; u64 air = t * 212 / 1000;
    // to here the drift never reaches
    u64 words_end = fine_wide * 16;
    if (blows) {
        words_end = 0;
        if (line_x > unit * 5 / 8) words_end = (line_x - unit * 5 / 8) * 16;
    }
    for (u64 i = 0; i < grains; i++) {
        u64 w = grain_word[i]; u64 k = w == DIAMOND || (words_fly && w < DIAMOND);
        u64 tone = grain_tone[i]; u64 lands = fly[k] == 1024;
        // a spare grain, and nobody flies: nothing to do
        if (lands && !tone) { grain_x[i] = home_x[i]; grain_y[i] = home_y[i]; continue; }
        u64 x = home_x[i]; u64 y = home_y[i];
        if (lands && w < DIAMOND && x < words_end) {
            // a word, far from the line: it lies still. Only the lamp and the ring can change its light
            // The word you're on stands in the light. Of the others only the edge on the lantern's side does.
            grain_x[i] = x; grain_y[i] = y; u64 glow = tone;
            if (w != on && w != lit_too && lamp_on && !is_edge(x >> 4, y >> 4)) glow = 0;
            if (ring && in_ring(x >> 5, y >> 5)) glow = 255;
            x = x >> 4; y = y >> 4;
            if (glow > grain_limit[i] && y < floor_ && x >= sand_left
                && !(hole_on && x + 24 > hole_x && x < hole_x + hole_wide + 24 && y + 14 > hole_y
                && y < hole_y + 78)) cells[y * fine_wide + x] = 255;
            continue;
        }
        u64 r = mix_up(i);
        if (fly[k] < 1024) {                               // ---- the flight
            u64 q = mix_up(i + fly_seed[k]); u64 a = pull[k]; u64 late = ((q & 255) * 614) >> 8;
            if (a > late) a = a - late; else a = 0;
            if (a > 1024) a = 1024;
            u64 e = eases[a]; u64 hump = wave(e >> 3); u64 hit = (thrown[k] * (4096 - e)) >> 12;
            u64 sway = ((grain_far[i] + 77) * hump) >> 8;
            x = from_x[i] + less((x - from_x[i]) * e, 12); y = from_y[i] + less((y - from_y[i]) * e, 12);
            x = x + less(kick_x[i] * hit, 8) + less((((q >> 8) & 255) - 128) * sway * unit,
                13) + less(wave(air + (y >> 6)) * hit * unit, 16);
            y = y + less(kick_y[i] * hit, 8) + less((((q >> 16) & 255) - 128) * sway * unit,
                13) + less(wave(0 - air + (x >> 6)) * hit * unit, 16);
            // this one ends in the shadow
            if (w < DIAMOND && w != on && w != lit_too && lamp_on && !is_edge(home_x[i] >> 4, home_y[i] >> 4)) tone = 0;
            tone = from_tone[i] + less((tone - from_tone[i]) * e, 12);
        }
        grain_x[i] = x; grain_y[i] = y; if (!tone) continue;          // a spare grain
        u64 light = tone; if (w < DIAMOND && w != on && eye_part) light = tone / 2;  // a word you aren't on
        if (blows) {
            u64 px = less(x, 4); u64 py = less(y, 4);
            if (w == IN_PICTURE) {
                u64 deep = grain_deep[i] - 128;
                x = x + less((px - line_x) * breath * 11, 14) + less(turn_x * deep, 4);
                y = y + less((py - line_y) * breath * 11, 14) + less(turn_y * deep, 4);
            }
            // The stir: about one dot.
            u64 own = (r >> 40) & 1023; u64 stir = 14;
            if (w < DIAMOND) stir = 7;
            x = x + less(wave(t2 + own + py * 2) * stir, 8);
            y = y + less(wave(0 - t2 + own * 3 + px * 2) * stir, 8);
            // The drift: how far is it past the line?
            u64 a = px - line_x; u64 b = line_y - py; u64 along = less((b * WIND_X - a * WIND_UP) * step_, 16);
            u64 past = less(a * WIND_X + b * WIND_UP, 8) + less((wave(along * 3 + w1) * 28 + wave(along * 8 + w2) * 15) * unit,
                16) + less(((r & 255) - 128) * 87 * unit, 16);
            if (past < 0x8000000000000000 && past) {
                u64 away = smooth(0, (unit * 295) >> 8, past); u64 r1 = (r >> 8) & 255;
                u64 r3 = (r >> 24) & 255; u64 life = 3500 + r1 * 5500 / 256;
                // near the line it mostly stays, far from it it's nearly always leaving
                u64 ph = (t + ((r >> 32) & 255) * life / 256) % life * 1024 / life;
                u64 hold = 840 - away * 778 / 256; u64 gone = 0;
                if (ph > hold) gone = (ph - hold) * 1024 / (1024 - hold);
                if (gone) {
                    // in 16ths of a dot
                    u64 far_ = (gone * root_of(gone * 1024)) >> 10;
                    u64 reach = (((unit * drift_far) >> 8) * away * (141 + r3 * 230 / 256)) >> 16;
                    u64 go = (far_ * reach) >> 6;
                    u64 f = t3 + ph * 2 / 5 + ((r >> 16) & 255) * 4;
                    x = x + less(go * WIND_X, 8) + less(wave(f + less(py * step_, 8) * 2) * go * 60, 16);
                    y = y - less(go * WIND_UP, 8) + less(wave(f * 5 / 4 + less(px * step_, 8) * 2) * go * 77, 16);
                }
                // It comes back softly, and thins out while it leaves. The grains still at home shine a bit more, so the side
                // that fades only gets thin far out.
                u64 alive = (smooth(0, 72, ph) * (256 - smooth(307, 1024, gone))) >> 8;
                u64 soft = smooth(0, 77, away); alive = 256 - soft + ((alive * soft) >> 8);
                u64 at_home = 256; if (gone < 171) at_home = 256 + ((away * (256 - away) * (171 - gone) / 171 * 154) >> 16);
                at_home = (at_home * (256 - ((away * away * 154) >> 16))) >> 8; light = (light * alive * at_home) >> 16;
            }
        }
        if (eye_part && w > IN_PICTURE) {
            // the eye: the lids come together, and the iris looks somewhere and is hidden behind them
            if (w == IN_PICTURE + 1) y = eye_y * 16 + less((y - eye_y * 16) * eye_open_, 8); else {
                x = x + look_x; y = y + look_y;
                if (!eye_sees(x >> 4, y >> 4)) light = 0;
            }
            if (eye_away) light = 0;
        }
        // The lamp shines on the grains near it: they show sooner, so letters close to it glow.
        if (lamp_on) {
            u64 a = (x >> 5) + LAMP - (lamp_x >> 4); u64 b = (y >> 5) + LAMP - (lamp_y >> 4);
            if (a < 89 && b < 89) light = light + lamp_shape[b * 89 + a] * lamp_beat / 5;
        }
        if (ring && in_ring(x >> 5, y >> 5)) light = 255;
        x = x >> 4; y = y >> 4;
        if (light > grain_limit[i] && x < fine_wide && y < floor_ && x >= sand_left
            && !(hole_on && x + 24 > hole_x && x < hole_x + hole_wide + 24 && y + 14 > hole_y
            && y < hole_y + 78)) cells[y * fine_wide + x] = 255;
    }
    return blows || fly_long[0] || fly_long[1] || ring;
}

// dust: a few grains that belong to nothing, and drift on the wind. You only see them where the light falls, and not in a shadow.
u64 dust_many;                                                  // how many (a setting)
// dust_draw: one picture of the dust: each grain moves on by its own small step.
void dust_draw(u64 floor_)
{
    for (u64 i = 0; i < dust_many; i++) {
        u64 r = mix_up(i + 900000); u64 v = 9 + (r >> 40 & 15);
        u64 x = ((r & 0xfffff) + time_ * v / 63) % (fine_wide * 16);
        u64 y = ((r >> 20 & 0xfffff) + 0x1000000 * fine_high - time_ * (v / 2 + 3) / 63 + wave(time_ / 9 + (r >> 44)) / 8 % 1) % (fine_high * 16);
        y = y >> 4; x = x >> 4;
        if (y < floor_ && light_here(x / 2, y / 2) * 3 > (r >> 48 & 255)) {
            dot(x, y); dot(x + 1, y); dot(x, y + 1); dot(x + 1, y + 1);
        }
    }
}
