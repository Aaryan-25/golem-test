// lantern/look/blow.c: the drift for what is painted: the wind takes dots of Matsya, and letters of the pig
//
// His words, 26 Dec 2026: "Put the drift on matya or pig also". It's the same wind as in lantern/look/drift.c, with the same line
// and the same numbers: what lies past the line is blown away to the right and a little up, thins out, and comes back softly.
// Only, sand has grains that know their home. A painted dot has none, so here its place on the screen decides: always the same
// places blow away at the same moments, whatever is painted there just now.
// SETTINGS, LOOK, SAND, "Drift" says how far, or not at all. The clock is its own: it goes on while the sand rests (MUST-STAY
// A11).

u64 blow_time;                                             // thousandths of a second
u64 blow_step;                                             // from dots to steps of the wave, in 256ths (drift.c: step_)
u64 blow_from;                                             // left of here nothing ever blows, in dots
u64 blow_x, blow_y, blow_light;  // the answer of blown: how far away it is, and how much of it is still seen
// blow_on: another picture: the clock goes on.
void blow_on(u64 ms)
{
    blow_time = blow_time + ms; blow_step = 0; blow_from = fine_wide; if (!drift_on || !unit) return;
    blow_step = 41728 / unit; blow_from = 0; if (line_x > unit * 5 / 8) blow_from = line_x - unit * 5 / 8;
}
// blown: is the wind taking what stands at x, y? r: a number of its own. 0 = it's at home.
u64 blown(u64 x, u64 y, u64 r)
{
    if (x < blow_from) return 0;
    // how far is it past the line?
    u64 a = x - line_x; u64 b = line_y - y; u64 along = less((b * WIND_X - a * WIND_UP) * blow_step, 16); u64 t = blow_time;
    u64 past = less(a * WIND_X + b * WIND_UP, 8) + less((wave(along * 3 + t * 21 / 1000) * 28
        + wave(along * 8 - t * 15 / 1000 + 277) * 15) * unit, 16) + less(((r & 255) - 128) * 87 * unit, 16);
    if (past >> 63 || !past) return 0;
    // near the line it mostly stays, far from it it's nearly always leaving
    u64 away = smooth(0, (unit * 295) >> 8, past); u64 life = 3500 + (r >> 8 & 255) * 5500 / 256;
    u64 ph = (t + (r >> 32 & 255) * life / 256) % life * 1024 / life; u64 hold = 840 - away * 778 / 256; if (ph <= hold) return 0;
    u64 gone = (ph - hold) * 1024 / (1024 - hold); u64 far_ = (gone * root_of(gone * 1024)) >> 10;
    u64 go = (far_ * ((((unit * drift_far) >> 8) * away * (141 + (r >> 24 & 255) * 230 / 256)) >> 16)) >> 10;       // in dots
    u64 f = t * 49 / 1000 + ph * 2 / 5 + (r >> 16 & 255) * 4;
    blow_x = less(go * WIND_X, 8) + less(wave(f + less(y * blow_step, 8) * 2) * go * 60, 16);
    blow_y = 0 - less(go * WIND_UP, 8) + less(wave(f * 5 / 4 + less(x * blow_step, 8) * 2) * go * 77, 16);
    blow_light = 256 - smooth(307, 1024, gone); return 1;
}
