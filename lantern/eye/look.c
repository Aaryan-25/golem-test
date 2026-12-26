// lantern/eye/look.c: the page EYE: how it looks
// (It belongs to lantern/eye/strings.c, which says what all of it is about.)

// ---- How it looks
enum { EYE_LIST = 46 };                                    // the list at the left is so many letters wide
// eye_place: where the eye stands on this page, and how big it is.
void eye_place()
{
    sand_left = (EYE_LIST + 4) * 8 / pair; eye_x = (sand_left + fine_wide) / 2; eye_y = bar_top / 2;
    eye_wide = (fine_wide - sand_left) * 40 / 100; eye_high = bar_top * 30 / 100;
    ring_wide = eye_wide * 112 / 100; ring_high = bar_top * 46 / 100;
    unit = bar_top / 2; line_x = eye_x + eye_wide * 60 / 100; line_y = eye_y;
}
// eye_point: where script i stands, on a wide ring around the eye. In dots.
// point_x: where script i stands on the wide ring around the eye, from left to right.   point_y: from top to bottom.
u64 point_x(u64 i) { return eye_x + less(wave(i * 1024 / eye_count) * ring_wide, 8); }
// point_y: how high the point of script number i stands on the ring.
u64 point_y(u64 i) { return eye_y - less(wave(i * 1024 / eye_count + 256) * ring_high, 8); }
// eye_dots: the homes of the grains: the two lids, the iris with its rays, and the rim of the pupil. "many": so much sand.
void eye_dots(u64 many)
{
    u64 r1 = eye_high * 82 / 100; u64 r0 = eye_high * 34 / 100;
    for (u64 n = 0; n < many * 44 / 100; n++) {          // the lids: thin at the corners, thick in the middle
        u64 a = chance(2001); u64 far_ = 0; if (a > 1000) far_ = a - 1000; else far_ = 1000 - a;
        u64 y = eye_high * (1000000 - far_ * far_) / 1000000; u64 deep = chance(256);
        deep = deep * deep / 256 * (3 + y / 12) * 16 / 256; u64 at_ = y * 16 + deep;
        u64 x = (eye_x - eye_wide) * 16 + a * eye_wide * 16 / 1000 + chance(16);
        if (n % 5 < 3) form_grain(x, eye_y * 16 - at_, EYE_LID, 128);
        else form_grain(x, eye_y * 16 + at_, EYE_LID, 128);
    }
    for (u64 n = 0; n < many * 56 / 100; n++) {          // the iris: rays, some close together and some far apart
        u64 a = chance(1024);
        if (wave(a * 19) + wave(a * 43 + 100) + 300 > chance(700) && n % 4) a = chance(1024) / 16 * 16 + chance(5);
        u64 b = chance(1024);
        u64 r = (r0 * 16 + (r1 - r0) * 16 * (1024 - b * chance(1024) / 1024) / 1024);
        if (n % 6 == 0) r = r1 * 16 + chance(40);
        if (n % 6 == 1) r = r0 * 16 + chance(30);
        form_grain(eye_x * 16 + less(wave(a) * r, 8), eye_y * 16 + less(wave(a + 256) * r, 8), EYE_IRIS, 128);
    }
}
// eye_sees: is this grain of the iris between the lids now? (x, y in dots)
u64 eye_sees(u64 x, u64 y)
{
    u64 a = x - eye_x; if (a > eye_wide) a = 0 - a;
    if (a >= eye_wide) return 0;
    u64 h = eye_high * (eye_wide * eye_wide - a * a) / (eye_wide * eye_wide) * eye_open_ / 256;
    return y + h > eye_y && y < eye_y + h;
}
// tie_draw: a string from script a, through the pupil, to script b: a curve. "beads": which way they run (1 = from a to b).
void tie_draw(u64 a, u64 b, u64 beads)
{
    u64 x0 = point_x(a); u64 y0 = point_y(a); u64 x2 = point_x(b); u64 y2 = point_y(b);
    u64 x1 = eye_x + less(look_x, 4); u64 y1 = eye_y + less(look_y, 4);
    u64 at_ = eye_clock * 256 / 1700 + b * 77; if (!beads) at_ = 0 - at_;
    for (u64 s = 0; s <= 256; s++) {
        u64 o = 256 - s; u64 x = (x0 * o * o + 2 * x1 * o * s + x2 * s * s) >> 16;
        u64 y = (y0 * o * o + 2 * y1 * o * s + y2 * s * s) >> 16;
        u64 bead = (s - at_) % 86;
        if (bead < 3) {
            dot(x, y); dot(x + 1, y); dot(x, y + 1); dot(x + 1, y + 1);
        } else if (s % 3 == 0) dot(x, y);
    }
}
// square: a small diamond of dots with its middle at x, y.
void square(u64 x, u64 y, u64 r)
{
    for (u64 b = 0; b <= 2 * r; b++) for (u64 a = 0; a <= 2 * r; a++) {
        u64 p = a;
        if (p > r) p = 2 * r - p;
        u64 q = b;
        if (q > r) q = 2 * r - q;
        if (p + q >= r) dot(x + a - r, y + b - r);
    }
}
// eye_moves: one picture further: it blinks, and looks slowly towards "to_x, to_y" (how far from its middle, in 16ths of a dot).
void eye_moves(u64 ms, u64 to_x, u64 to_y)
{
    // it opens when the sand has come together, and blinks now and then
    eye_clock = eye_clock + ms; u64 want = 256; u64 t = eye_clock % 6400;
    if (eye_clock < 1500 || (t > 5900 && t < 6050)) want = 8;
    if (eye_open_ < want) {
        eye_open_ = eye_open_ + ms * 256 / 380 + 1;
        if (eye_open_ > want) eye_open_ = want;
    } else {
        u64 s = ms * 256 / 120;
        if (eye_open_ > want + s) eye_open_ = eye_open_ - s; else eye_open_ = want;
    }
    look_x = look_x + less(to_x - look_x, 3); look_y = look_y + less(to_y - look_y, 3);
}
// eye_strings: the points, and the strings of the script "eye_on".
void eye_strings()
{
    for (u64 i = 0; i < eye_count; i++) {
        u64 uses = eye_ties[eye_on * EYES + i]; u64 used = eye_ties[i * EYES + eye_on]; u64 r = 1;
        if (uses || used) r = 3;
        if (i == eye_on) r = 7 + less(wave(eye_clock / 2) + 256, 8);
        square(point_x(i), point_y(i), r); if (i == eye_on) { square(point_x(i), point_y(i), 2); continue; }
        if (uses) tie_draw(eye_on, i, 1);
        if (used) tie_draw(i, eye_on, 1);
    }
}
// eye_draw: the page: it looks at the script you're on.
void eye_draw(u64 ms)
{
    eye_moves(ms, less((point_x(eye_on) - eye_x) * 16 * 30, 7), less((point_y(eye_on) - eye_y) * 16 * 40, 7));
    if (eye_clock >= 1300) eye_strings();
}
// eye_words: the list, and the two lines under it.
void eye_words()
{
    u64 lines = bar_row - 2; if (eye_on < eye_top) eye_top = eye_on; if (eye_on >= eye_top + lines) eye_top = eye_on - lines + 1;
    for (u64 i = 0; i < lines; i++) {
        u8 t[100]; t[0] = 0; u64 k = eye_top + i; u64 c = BRIGHT;
        if (k < eye_count) {
            add(t, (u8 *)"  "); add(t, eye_name(k)); while (length(t) < 28) add(t, (u8 *)" ");
            if (k != eye_on) {
                if (eye_ties[eye_on * EYES + k]) add(t, (u8 *)"it uses this ");
                if (eye_ties[k * EYES + eye_on]) add(t, (u8 *)"> uses it");
            } else {
                add(t, (u8 *)"here"); c = TURNED;
            }
        }
        put_at(2, 1 + i, t, EYE_LIST, c);
    }
    u64 a = 0; u64 b = 0;
    for (u64 i = 0; i < eye_count; i++) {
        a = a + (eye_ties[eye_on * EYES + i] > 0); b = b + (eye_ties[i * EYES + eye_on] > 0);
    }
    u8 s[300]; s[0] = 0; add(s, eye_name(eye_on)); add(s, (u8 *)" uses "); add_number(s, a, 0);
    add(s, (u8 *)" scripts, and "); add_number(s, b, 0); add(s, (u8 *)" use it");
    if (!b) add(s, (u8 *)": nothing hangs on it");
    say(rows - 2, s, BRIGHT);
    say(rows - 1, (u8 *)"up, down: another script     Enter: open it in the editor     Tab: the whole Eye (live, names, files)     Esc: back", BRIGHT);
}
