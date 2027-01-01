// eye/look/gaze.c: the eye itself, made of sand. It is on every page, and it's alive
//
// The idea and the shape come from Lantern's eye (lantern/eye/strings.c), where it was drawn first. It looks at what matters: on
// LIVE at whoever is talking, on STRINGS and FILES at the row you're on. It blinks now and then. When you go to another page its
// sand flies over there. Past its right corner the wind takes grains away, as everywhere in Lantern. When nobody has pressed a
// key for a while it falls asleep, and then nothing moves any more, so the processor rests.
//
// Every grain has a home: a place in an eye that is 1024 wide to each side. From that, and from where the eye is and how big,
// comes its place on the screen. A place is counted in 16ths of a dot.

enum { SAND = 13000, SLEEP_AFTER = 25000, FLIGHT = 900 };
u64 *home_x; u64 *home_y; u8 *home_part;                   // the homes; and which part it belongs to: 1 the lids, 2 the iris
u64 eye_x, eye_y, eye_w;                                   // where the eye is, and how far it reaches to each side, in dots
// the same on the page before (was_w = 0: it's new, and comes out of dust from everywhere)
u64 was_x, was_y, was_w;
u64 moved;                                                 // thousandths of a second since it went to another place
u64 eye_clock, eye_ms;                                     // its clock, and how long the last picture took
u64 eye_open_;                                             // how open it is: 256 = open, 0 = shut
// where the iris is (in 16ths of a dot from the middle), and the place it looks at
u64 look_x, look_y, look_at_x, look_at_y;
u64 rest_ms;                                               // how long nobody pressed a key

// grain_number: every grain has a number of its own that looks like chance, always the same one.
u64 grain_number(u64 n)
{
    n = (n + 1) * 0x9e3779b97f4a7c15; n = (n ^ (n >> 30)) * 0xbf58476d1ce4e5b9; n = (n ^ (n >> 27)) * 0x94d049bb133111eb;
    return n ^ (n >> 31);
}

// gaze_start: give every grain its home. The lids are thin at the corners and thick in the middle; the iris is rays, some close
// together and some far apart, with a sharp rim inside and outside. 0 = not enough memory.
u64 gaze_start()
{
    home_x = (u64 *)take(SAND * 8); home_y = (u64 *)take(SAND * 8); home_part = take(SAND);
    if (!home_x || !home_y || !home_part) return 0;
    for (u64 i = 0; i < SAND; i++) {
        u64 r = grain_number(i); u64 a = r & 2047; u64 b = r >> 11 & 1023; u64 c = r >> 21 & 1023;
        if (i % 100 < 46) {
            u64 f = size_(a - 1024); u64 y = 430 * (1048576 - f * f) / 1048576; u64 thick = b * b / 1024 * (14 + y / 6) / 1024;
            home_part[i] = 1; home_x[i] = a - 1024;
            if (i % 5 < 3) home_y[i] = 0 - y - thick; else home_y[i] = y + thick;
        } else {
            u64 turn = a * 2; if (i % 4) turn = turn / 64 * 64 + (r >> 31 & 1023) * (r >> 41 & 1023) / 30000;
            u64 far_ = 360 - 214 * (b * c / 1024) / 1024; if (i % 7 == 0) far_ = 356 + (b & 7);
            if (i % 7 == 1) far_ = 142 + (b & 7);
            home_part[i] = 2; home_x[i] = down(cosine(turn) * far_, 14); home_y[i] = down(sine(turn) * far_, 14);
        }
    }
    return 1;
}
// gaze_place: from now on the eye is there. If it wasn't there already, its sand flies over.
void gaze_place(u64 x, u64 y, u64 w)
{
    if (x == eye_x && y == eye_y && w == eye_w) return; was_x = eye_x; was_y = eye_y; was_w = eye_w; eye_x = x; eye_y = y;
    eye_w = w; moved = 0;
}
// gaze_at: the eye should look there.
void gaze_at(u64 x, u64 y) { look_at_x = x; look_at_y = y; }

// most_: a number that may be below zero, but not further from it than "most".
u64 most_(u64 a, u64 most) { if (size_(a) <= most) return a; if (a >> 63) return 0 - most; return most; }
// gaze_time: one picture further: how open is it, and where is the iris? 0 = it's asleep.
u64 gaze_time(u64 ms)
{
    eye_ms = ms; eye_clock = eye_clock + ms; moved = moved + ms; rest_ms = rest_ms + ms;
    u64 want = 256; u64 t = eye_clock % 6400; if (t > 5900 && t < 6040) want = 10;
    if (moved < 350 && !was_w) want = 10;                  // new: it opens when its sand has come together
    if (rest_ms > SLEEP_AFTER) want = 0;
    if (eye_open_ < want) { eye_open_ = eye_open_ + ms * 256 / 380 + 1; if (eye_open_ > want) eye_open_ = want; }
    else {
        u64 s = ms * 256 / 130 + 1; if (!want) s = ms * 256 / 900 + 1;
        if (eye_open_ > want + s) eye_open_ = eye_open_ - s; else eye_open_ = want;
    }
    u64 to_x = most_((look_at_x - eye_x) * 4, eye_w * 16 * 30 / 100);
    u64 to_y = most_((look_at_y - eye_y) * 4, eye_w * 16 * 13 / 100);
    look_x = look_x + part((to_x - look_x) * 10, 32); look_y = look_y + part((to_y - look_y) * 10, 32);
    return eye_open_ > 0 || want > 0;
}
// pupil_x: where the middle of the pupil is now, in dots: all strings go through there.
u64 pupil_x() { return eye_x + down(look_x, 4); }
// pupil_y: how high the pupil stands.
u64 pupil_y() { return eye_y + down(look_y, 4); }

// lid: how far the lids stand from the middle at x (in 16ths of a dot), when the eye is so open. 0 = outside the eye.
u64 lid(u64 x, u64 open_)
{
    u64 a = size_(x) * 64 / eye_w; if (a >= 1024) return 0; return (430 * (1048576 - a * a) / 1048576) * eye_w / 64 * open_ / 256;
}
// gaze_hole: make the inside of the eye black, so nothing that stands behind it shines through.
void gaze_hole()
{
    u64 was = ink; ink = 0;
    for (u64 i = 0; i <= eye_w * 2; i++) {
        u64 x = i - eye_w; u64 h = lid(x * 16, 256) / 16; for (u64 y = 0; y < h * 2 + 1; y++) dot(eye_x + x, eye_y - h + y);
    }
    ink = was;
}

// gaze_draw: every grain once.
void gaze_draw()
{
    for (u64 i = 0; i < SAND; i++) {
        u64 r = grain_number(i); u64 x = down(home_x[i] * eye_w, 6); u64 y = down(home_y[i] * eye_w, 6);
        if (home_part[i] == 1) y = down(y * eye_open_, 8);
        else { x = x + look_x; y = y + look_y; if (size_(y) >= lid(x, eye_open_)) continue; }
        x = x + eye_x * 16; y = y + eye_y * 16;
        // The flight from the page before: each grain leaves a bit later than another, and swings out on the way.
        u64 late = r & 255; if (moved < FLIGHT) {
            u64 m = 0; if (moved > late) m = (moved - late) * 256 / (FLIGHT - 255); if (m > 256) m = 256;
            u64 e = m * m * (768 - m * 2) / 65536; u64 from_x = (r >> 8 & 0xffff) % (wide_ * 16);
            u64 from_y = (r >> 24 & 0xffff) % (high * 16); if (from_x < 16) from_x = 16;
            if (was_w) { from_x = was_x * 16 + down(home_x[i] * was_w, 6); from_y = was_y * 16 + down(home_y[i] * was_w, 6); }
            else if (own_number(i, 3) > e) continue;        // new: the dust gets thicker
            u64 swing = m * (256 - m) / 64; x = from_x + part((x - from_x) * e, 256) + part(((r >> 40 & 255) - 128) * swing, 40);
            y = from_y + part((y - from_y) * e, 256) + part(((r >> 48 & 255) - 128) * swing, 40);
        }
        // The wind: past this line grains live a short life: at home, then away to the right and a little up, thinner and
        // thinner.
        u64 past = down(x, 4) - eye_x - eye_w * 58 / 100; if (past < eye_w) {
            u64 away = past * 256 / (eye_w * 42 / 100 + 1); if (away > 256) away = 256; u64 life = 2600 + (r >> 16 & 2047);
            u64 ph = (eye_clock + (r >> 28 & 8191)) % life * 1024 / life; u64 stay = 1000 - away * 3;
            if (ph > stay) {
                u64 g = (ph - stay) * 256 / (1024 - stay); if ((r >> 50 & 255) < g) continue; x = x + g * g * eye_w / 9000;
                y = y - g * g * eye_w / 60000 + part(sine(ph * 3 + (r >> 20 & 4095)) * g, 90000);
            }
        }
        // The stir: it's never quite still.
        x = x + down(sine(eye_clock + (r & 4095)) * 9, 14); y = y + down(sine(eye_clock * 9 / 10 + (r >> 12 & 4095)) * 9, 14);
        dot(down(x, 4), down(y, 4));
    }
}

// ---- Beads: they run along a string, so you see which way it goes
// bead: one bead: a small round dot.
void bead(u64 x, u64 y)
{
    dot(x, y); dot(x + 1, y); dot(x, y + 1); dot(x + 1, y + 1); dot(x + 2, y); dot(x + 2, y + 1); dot(x, y + 2);
    dot(x + 1, y + 2);
}
// thread_beads: on a string made by thread() (eye/draw.c), from its beginning to its end.
void thread_beads(u64 x, u64 y, u64 to_x, u64 to_y, u64 own)
{
    u64 mx = (x + to_x) / 2; u64 my = (y + to_y) / 2;
    for (u64 t = (eye_clock * 160 / 1000 + own * 77) % 171; t < 512; t = t + 171) {
        if (t < 256) bead(bend(x, (x + mx) / 2, mx, t), bend(y, y, my, t));
        else bead(bend(mx, (mx + to_x) / 2, to_x, t - 256), bend(my, to_y, to_y, t - 256));
    }
}
