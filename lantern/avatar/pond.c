// lantern/avatar/pond.c: the pond: the whole screen is the koi's water, and he isn't alone in it
// (Who Matsya is, stands in lantern/avatar/matsya.c; how a koi is painted, in lantern/avatar/koi.c.)
//
// His words, 1 Jan 2027, about the first koi, which went round and round in a corner: "Feels incomplete". And to this plan: "U
// have all my yeses". SETTINGS, LOOK, KOI says how much of it there is.
//
// WHO SWIMS. Number 0 is Matsya: the biggest, and the only one who feels. The others are his friends: they come after him,
// scatter when a ring runs over them, and find him again.
//
// HOW THEY FIND THEIR WAY. Each fish has a place where it wants to go. It can't turn on the spot: in every picture it turns a
// little towards that place, and swims on where its nose points. So all its ways are round. When it's there, it wants to go
// somewhere else. That is all: nobody has drawn their ways.
//
// THE RINGS. Press a key, and a ring runs out from where you are. It pushes the ink and the leaves, frightens the friends, and
// Matsya turns round and comes to look.
//
// IT GOES ON. Lantern closes for a moment now and then. So where everybody is lies in the memory that stays (at POND_AT, behind
// the ring of the eye), and the ink is put there too.
//
// Numbers: places are in 256ths of a dot. A way is an angle: 4096 * 256 is once round.

enum { FISHES = 7, RINGS = 6, POND_AT = 5640000, POND_INK = 5650000, POND_MOST = 340000, POND_MARK = 0x31444e4f50 };
u64 *pond;                                                 // the memory that stays. At its start: the mark, and the pond's size
u64 *fish_x; u64 *fish_y;                                  // 12 places for each fish
u64 *fish_way; u64 *fish_goes;                             // which way its nose points; how quick it is (256ths in a second)
u64 *fish_to_x; u64 *fish_to_y; u64 *fish_until;           // where it wants to go (in dots), and when it thinks of something else
u64 *fish_beat; u64 *fish_fear;                            // the clock of its tail; how long it's still frightened
// the rings on the water. ripple_big: how long it lives (0 = there is none)
u64 *ripple_x; u64 *ripple_y; u64 *ripple_age; u64 *ripple_big;
u64 pond_clock;                                            // when everything moved last, on his own clock
u64 pond_touched, pond_last;                               // 1 = you pressed a key; and when the last ring for that began
u64 pond_x, pond_y;                                        // where you are: the lantern, or the end of what you type (in dots)
// (The settings, look_koi_..., stand in lantern/sets/file.c.)
u64 friend_size[6] = { 150, 122, 168, 112, 138, 128 };
u64 friend_has[6] = { 0x29, 0x96, 0xff, 0x44, 0x7b, 0x12 };     // which spots each friend has
u64 friend_dark[6] = { 0, 10, 105, 0, 30, 0 };             // (the third is nearly all ink)

// fish_size: how big this one is (256 = Matsya as he came).
u64 fish_size(u64 f)
{
    u64 big = 256; if (look_him_size == 0) big = 205; if (look_him_size == 2) big = 300;
    if (f) return friend_size[f - 1] * big >> 8;
    return big;
}
// fish_put: a fish is here now, and points this way: its body lies straight behind it.
void fish_put(u64 f, u64 x, u64 y, u64 way)
{
    fish_way[f] = way * 256; fish_goes[f] = 40 * 256; fish_until[f] = 0; fish_fear[f] = 0; fish_beat[f] = f * 3000;
    u64 step_ = KOI_STEP * fish_size(f);
    for (u64 i = 0; i < KOI_SPINE; i++) {
        fish_x[f * KOI_SPINE + i] = x * 256 - down(cosine(way) * step_ * i, 14);
        fish_y[f * KOI_SPINE + i] = y * 256 - down(sine(way) * step_ * i, 14);
    }
}
// fish_skin: from now on the spots of this fish count. (Matsya has all eight.)
void fish_skin(u64 f)
{
    koi_has = 255; koi_more = 0; koi_over = 0; skin_now = skins + f * SKIN_ALL;
    if (f) { koi_has = friend_has[f - 1]; koi_more = friend_dark[f - 1]; koi_over = f & 1; }
}
// skins_start: the skin of every fish, painted once. 0 = there isn't enough memory.
u64 skins_start()
{
    if (skins) return 1;
    skins = take(SKIN_ALL * FISHES); if (!skins) return 0;
    for (u64 f = 0; f < FISHES; f++) { fish_skin(f); skin_make(f); }
    return 1;
}
// pond_start: the water, the leaves and the fish, once. 0 = there isn't enough memory. (mx, my): where he usually stands.
u64 pond_start(u64 mx, u64 my)
{
    leaf_many = look_koi_leaves * (LEAVES / 2); if (look_koi_leaves == 1) leaf_many = 21;
    if (pond) {                                            // it's there already. Did you choose another kind of ink?
        if (look_koi_ink == 2) water_easier();
        if (look_koi_ink == 1 && water_bits == 3) {        // (finer squares begin with clear water)
            water_squares(2); for (u64 i = 0; i < water_wide * water_high; i++) water_ink[i] = 0;
        }
        return 1;
    }
    u64 *p = (u64 *)(room + POND_AT);
    u64 there = p[0] == POND_MARK && p[1] == fine_wide && p[2] == fine_high;
    u64 n = FISHES * KOI_SPINE;
    u64 bits = 2; if (there && p[4] == 3) bits = 3;
    if (look_koi_ink == 1) bits = 2;
    if (look_koi_ink == 2) bits = 3;
    if (!water_start(bits) || !leaves_start() || !skins_start()) return 0;
    pond = p; fish_x = p + 8; fish_y = fish_x + n; fish_way = fish_y + n; fish_goes = fish_way + FISHES;
    fish_to_x = fish_goes + FISHES; fish_to_y = fish_to_x + FISHES; fish_until = fish_to_y + FISHES;
    fish_beat = fish_until + FISHES; fish_fear = fish_beat + FISHES; ripple_x = fish_fear + FISHES; ripple_y = ripple_x + RINGS;
    ripple_age = ripple_y + RINGS; ripple_big = ripple_age + RINGS; leaf_dx = ripple_big + RINGS; leaf_dy = leaf_dx + LEAVES;
    leaf_vx = leaf_dy + LEAVES; leaf_vy = leaf_vx + LEAVES;
    if (there) {                                           // we were only closed for a moment: his clock and the ink go on
        him_clock = p[3]; u8 *kept = (u8 *)(room + POND_INK);
        if (p[4] == water_bits) for (u64 i = 0; i < water_wide * water_high; i++) water_ink[i] = (u64)kept[i] << 8;
    } else {
        fill((u8 *)p, 0, (8 + n * 2 + FISHES * 7 + RINGS * 4 + LEAVES * 4) * 8); p[0] = POND_MARK;
        p[1] = fine_wide; p[2] = fine_high;
        fish_put(0, mx + 60, my + 60, 2200);
        for (u64 f = 1; f < FISHES; f++) fish_put(f, mx + 150 - f * 37, my + 140 - f % 3 * 120, 1900 + f * 130);
    }
    pond_clock = him_clock; return 1;
}
// koi_end: Lantern closes: keep the ink and his clock, and give the memory back.
void koi_end()
{
    if (pond) {
        pond[3] = him_clock; pond[4] = water_bits; u8 *kept = (u8 *)(room + POND_INK); u64 n = water_wide * water_high;
        if (n > POND_MOST) pond[4] = 0;                    // (a screen so big that it doesn't fit: the ink begins anew)
        else for (u64 i = 0; i < n; i++) { u64 v = water_ink[i] >> 8; if (v > 255) v = 255; kept[i] = (u8)v; }
        pond = 0;
    }
    water_stop(); give(leaf_ink); leaf_ink = 0; give(skins); skins = 0;
}
// pond_took: painting took so long (thousandths of a second). Is it too much, again and again? Then the ink gets coarser: that
// takes the most work, and there you see it least. Only if SETTINGS leaves it to us.
u64 pond_slow;
void pond_took(u64 ms)
{
    if (!pond || look_koi_ink || water_bits == 3) return;
    if (ms > 17) pond_slow++; else if (pond_slow) pond_slow--;
    if (pond_slow > 25) water_easier();
}
// ripple_new: a ring begins here (in dots). big: how long it lives, in thousandths of a second. The oldest one makes room.
void ripple_new(u64 x, u64 y, u64 big)
{
    if (!look_koi_rings) return;
    u64 k = 0; for (u64 i = 0; i < RINGS; i++) { if (!ripple_big[i]) { k = i; break; } if (ripple_age[i] > ripple_age[k]) k = i; }
    ripple_x[k] = x; ripple_y[k] = y; ripple_age[k] = 0; ripple_big[k] = big;
}
enum { RING_KEY = 3600, RING_NOSE = 1900 };
// ripple_wide: how wide this ring is now, in dots. The one of a key is quick and goes far, the one of a nose is small.
u64 ripple_wide(u64 k)
{
    if (ripple_big[k] == RING_KEY) return 10 + ripple_age[k] * 21 / 100;
    return 5 + ripple_age[k] * 4 / 100;
}
// rings_move: they grow, and the big ones push whatever they reach in this moment.
void rings_move(u64 ms)
{
    for (u64 k = 0; k < RINGS; k++) {
        if (!ripple_big[k]) continue;
        u64 was = ripple_wide(k); ripple_age[k] = ripple_age[k] + ms;
        if (ripple_age[k] >= ripple_big[k]) {
            ripple_big[k] = 0; continue;
        }
        if (ripple_big[k] != RING_KEY) continue;
        u64 now = ripple_wide(k); u64 left = 256 - ripple_age[k] * 256 / RING_KEY;
        // the water, in its big squares
        for (u64 b = 0; b < flow_high - 1; b++) for (u64 a = 0; a < flow_wide - 1; a++) {
            u64 x = a * FLOW - ripple_x[k]; u64 y = b * FLOW - ripple_y[k]; u64 d = root_of(x * x + y * y) + 1;
            if (d + 20 < was || d > now + 20) continue;
            water_pull(a * FLOW, b * FLOW, part(x * 52 * left, d), part(y * 52 * left, d));
        }
        // the leaves, and the fish
        for (u64 i = 0; i < leaf_many; i++) {
            u64 x = leaf_at_x(i) - ripple_x[k]; u64 y = leaf_at_y(i) - ripple_y[k]; u64 d = root_of(x * x + y * y) + 1;
            if (d < was || d >= now) continue;
            leaf_vx[i] = leaf_vx[i] + part(x * 24 * left, d); leaf_vy[i] = leaf_vy[i] + part(y * 24 * left, d);
        }
        for (u64 f = 0; f <= look_koi_friends; f++) {
            u64 x = down(fish_x[f * KOI_SPINE], 8) - ripple_x[k]; u64 y = down(fish_y[f * KOI_SPINE], 8) - ripple_y[k];
            u64 d = root_of(x * x + y * y) + 1; if (d < was || d >= now) continue;
            fish_fear[f] = 1500; if (!f) { fish_fear[0] = 4200; continue; }
            // (a friend flees from where the ring came)
            fish_to_x[f] = ripple_x[k] + part(x * 620, d);
            fish_to_y[f] = ripple_y[k] + part(y * 420, d); fish_until[f] = him_clock + 1500;
        }
    }
}
// rings_show: each is made of single dots, and gets thinner the further it has come. Two lines: a strong one, a weak one inside.
void rings_show()
{
    for (u64 k = 0; k < RINGS; k++) {
        if (!ripple_big[k]) continue;
        u64 r = ripple_wide(k); u64 left = 230 - ripple_age[k] * 230 / ripple_big[k]; u64 n = r * 5 + 24;
        for (u64 i = 0; i < n; i++) {
            u64 a = i * 4096 / n; u64 c = cosine(a); u64 s = sine(a);
            u64 wavy = r + down(sine(a * 5 + him_clock / 2) * (r / 60 + 1), 14);
            for (u64 l = 0; l < 2; l++) {
                u64 w = wavy - l * (r / 9 + 4); if (own_number(i, k * 7 + l) >= left >> l) continue;
                u64 x = ripple_x[k] + down(c * w, 14); u64 y = ripple_y[k] + down(s * w, 14);
                if (y < water_end) blot(x * 16, y * 16, INK);
            }
        }
    }
}
// fish_round: this fish wants to swim round a place: the next point on the circle, a bit ahead of where it is now.
void fish_round(u64 f, u64 x, u64 y, u64 r)
{
    u64 a = down(fish_x[f * KOI_SPINE], 8) - x; u64 b = down(fish_y[f * KOI_SPINE], 8) - y; u64 d = root_of(a * a + b * b) + 1;
    u64 c = cosine(620); u64 s = sine(620); fish_to_x[f] = x + part(down(a * c - b * s, 14) * r, d);
    fish_to_y[f] = y + part(down(a * s + b * c, 14) * r, d);
}
// fish_wishes: where does it want to go now? (mx, my): where he usually stands.
void fish_wishes(u64 f, u64 mx, u64 my)
{
    u64 x = down(fish_x[f * KOI_SPINE], 8); u64 y = down(fish_y[f * KOI_SPINE], 8);
    u64 a = fish_to_x[f] - x; u64 b = fish_to_y[f] - y; u64 there = a * a + b * b < 70 * 70 || him_clock >= fish_until[f];
    if (!f) {
        if (feeling == FEEL_TEACHING || feeling == FEEL_VICTORY || feeling == FEEL_WARNING || feeling == FEEL_GROWING
            || feeling == FEEL_ANGRY) { fish_round(0, mx, my, 150); return; }
        // you touched the water, or he wants something from you: he comes to where you are
        if (fish_fear[0] || feeling == FEEL_PLEA || feeling == FEEL_GREETING) {
            u64 to = pond_x + 210; if (to > mx || look_koi_where) to = mx - 90; fish_round(0, to, pond_y + 60, 120); return;
        }
        if (!there) return;
        // Else anywhere. Three times of five it's where he usually stands: that's his place. Asleep he stays there.
        u64 r = chance(5); fish_until[0] = him_clock + 11000; fish_to_x[0] = mx - 190 + chance(330);
        fish_to_y[0] = 70 + chance(my + 110);
        if (r < 2 && !look_koi_where && feeling != FEEL_SLEEP) {
            fish_to_x[0] = 110 + chance(fine_wide - 300); fish_to_y[0] = 70 + chance(water_end - 150);
        }
        return;
    }
    if (!there) return;
    // a friend: mostly to him, a little beside; now and then somewhere of its own, even out of the picture
    u64 r = chance(6); fish_until[f] = him_clock + 1700 + chance(1500); fish_to_x[f] = down(fish_x[4], 8) - 170 + chance(340);
    fish_to_y[f] = down(fish_y[4], 8) - 150 + chance(300);
    if (!r && !look_koi_where) {
        fish_to_x[f] = chance(fine_wide + 200) - 100; fish_to_y[f] = chance(water_end + 120) - 60;
        fish_until[f] = him_clock + 6500;
    }
}
// fish_follows: the body comes after the nose: every place is pulled along by the one before it, and keeps its distance.
void fish_follows(u64 f)
{
    u64 step_ = KOI_STEP * fish_size(f); u64 *x = fish_x + f * KOI_SPINE; u64 *y = fish_y + f * KOI_SPINE;
    for (u64 i = 1; i < KOI_SPINE; i++) {
        u64 a = x[i] - x[i - 1]; u64 b = y[i] - y[i - 1]; u64 d = root_of(a * a + b * b); if (!d) { a = 1; d = 1; }
        x[i] = x[i - 1] + part(a * step_, d); y[i] = y[i - 1] + part(b * step_, d);
    }
}
// fish_swims: one fish, "ms" further.
void fish_swims(u64 f, u64 ms, u64 mx, u64 my)
{
    fish_wishes(f, mx, my); u64 *x = fish_x + f * KOI_SPINE; u64 *y = fish_y + f * KOI_SPINE;
    u64 a = fish_to_x[f] - down(x[0], 8); u64 b = fish_to_y[f] - down(y[0], 8);
    // too near to another one? Then a bit away from it. (Matsya doesn't step aside for anybody.)
    if (f) for (u64 i = 0; i <= look_koi_friends; i++) {
        u64 k = i * KOI_SPINE + 3; if (i == f) continue;
        u64 p = down(x[0] - fish_x[k], 8); u64 q = down(y[0] - fish_y[k], 8); u64 d = p * p + q * q; if (d > 75 * 75) continue;
        a = a + p * 5; b = b + q * 5;
    }
    // Which side is that place on? The nearer to straight ahead, the less it turns. Behind it: as much as it can.
    u64 c = cosine(fish_way[f] >> 8 & 4095); u64 s = sine(fish_way[f] >> 8 & 4095); u64 d = root_of(a * a + b * b) + 1;
    u64 side = part(c * b - s * a, d); if ((c * a + s * b) >> 63) { u64 m = side >> 63; side = 16384; if (m) side = 0 - 16384; }
    // how quick: Matsya by his feeling, a friend a little quicker than he, and much quicker when it's frightened
    u64 want_ = (26 + am[SWIM] / 8) * 256; if (am[SWIM] >> 63) want_ = 26 * 256;
    if (want_ > 130 * 256) want_ = 130 * 256;
    if (f) { want_ = want_ * 9 / 8 + d * 20; if (want_ > 120 * 256) want_ = 120 * 256; if (fish_fear[f]) want_ = 210 * 256; }
    fish_goes[f] = fish_goes[f] + part((want_ - fish_goes[f]) * ms, 550); u64 go = fish_goes[f];
    // (how tight it can turn: a small fish tighter. 167: from dots in a second to this angle in a thousandth of a second)
    u64 tight = 40 + fish_size(f) * 9 / 32; u64 turn_ = go * 167 / (tight * 256);
    fish_way[f] = fish_way[f] + down(side * turn_ * ms, 14) + down(sine(him_clock / 3 + f * 900) * turn_ * ms, 16);
    x[0] = x[0] + part(down(c * go, 14) * ms, 1000); y[0] = y[0] + part(down(s * go, 14) * ms, 1000); fish_follows(f);
    fish_beat[f] = fish_beat[f] + ms * (40 + go / 180) / 128;
    if (fish_fear[f] > ms) fish_fear[f] = fish_fear[f] - ms; else fish_fear[f] = 0;
    // it pulls the water along, and the leaves over it
    for (u64 i = 2; i < KOI_SPINE; i = i + 4) water_pull(down(x[i], 8), down(y[i], 8), down(c * go, 15), down(s * go, 15));
    leaves_push(down(x[1], 8), down(y[1], 8), 10, part(down(c * go, 14) * ms, 350), part(down(s * go, 14) * ms, 350));
}
// pond_moves: everything goes on, up to now. (mx, my): where he usually stands.
void pond_moves(u64 mx, u64 my)
{
    u64 ms = him_clock - pond_clock; pond_clock = him_clock; if (ms > 150) ms = 150;
    // a key: a ring, but not one for each letter when you type quickly
    if (pond_touched && him_clock - pond_last > 450) { ripple_new(pond_x, pond_y, RING_KEY); pond_last = him_clock; }
    pond_touched = 0; if (!ms) return;
    rings_move(ms); for (u64 f = 0; f <= look_koi_friends; f++) fish_swims(f, ms, mx, my);
    leaves_move(ms); if (look_koi_ink == 3) return;
    water_calms(ms); water_moves(ms);
}
// pond_friends: paint his friends, and how much ink they leave.
void pond_friends(u64 ms)
{
    for (u64 f = look_koi_friends; f; f--) {
        fish_skin(f);
        koi_takes(fish_x + f * KOI_SPINE, fish_y + f * KOI_SPINE, fish_size(f), fish_beat[f]);
        koi(ms * (fish_goes[f] >> 8) / 7);
    }
    fish_skin(0);
}
