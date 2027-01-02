// mantle/view/film.c: FILM: the last minute of what a room showed
//
// Some viruses show something only once. So while a room runs, Golem looks at its picture five times a second and keeps the last
// minute, in memory (mantle/view/reel.c). Eye's page FILM shows it afterwards. Only if "Film the rooms" is on in SETTINGS.
//
// WHO LOOKS: Golem's side, at the place where the keys are asked for (key_looks, mantle/walls/hatch.c; with the second wall
// hatch_does, mantle/walls/asked.c). That comes about 30 times a second, and there the room stands still anyway. A look never
// takes more than a fifth of the time, or the keys would answer late. The room isn't asked, and nothing in it changes.
//
// WHAT CAN BE MISSED: what stands there for less than a fifth of a second. And on a slow PC with a big picture it's a little
// more.
//
// EVERYTHING A ROOM SAYS IS A STRANGER'S WORD: the picture's size is looked at once more here (reel_right), and a line's place
// comes from picture_place. Whether a line changed is seen by a sum with a secret number in it. Without the secret a room could
// work out two different lines with the same sum, and hide the second one.
u64 film_at, film_last, film_next; u64 *film_dots;  // the film (0 = none now); when the last look was, when the next is due
enum { FILM_EACH = 200, FILM_RING = 41943040, FILM_RING_BIG = 92274688, FILM_RING_LEAST = 4194304 };
// (from grey to black and white: a dot is white if it's brighter than the number at its place. Eight by eight, and again)
u8 film_grain[64] = {
    0, 128, 32, 160, 8, 136, 40, 168, 192, 64, 224, 96, 200, 72, 232, 104, 48, 176, 16, 144, 56, 184, 24, 152, 240, 112, 208, 80,
    248, 120, 216, 88, 12, 140, 44, 172, 4, 132, 36, 164, 204, 76, 236, 108, 196, 68, 228, 100, 60, 188, 28, 156, 52, 180, 20,
        148,
    252, 124, 220, 92, 244, 116, 212, 84
};
// film_start: a room goes on your screen. A room that waited gets its own film again, and it goes on; for any other room the old
// film goes, and a new one begins.
void film_start(u64 waited)
{
    film_at = 0; film_last = 0; film_next = 0; if (!ears) return;
    if (!reel_wish()) { reel_away(); return; }
    u64 ring = FILM_RING; if (extra_more()) ring = FILM_RING_BIG;
    u8 who[40]; fill(who, 0, 40); ear_text(who, may_name(), 30); u64 f = reel_table();
    if (f && !(waited && same((u8 *)f + RL_ROOM, who) && get64(f + RL_SIZE) <= REEL_LINES + ring)) { reel_away(); f = 0; }
    // (not enough memory: then it's a shorter film)
    while (!f && ring >= FILM_RING_LEAST) { f = pages_for(REEL_LINES + ring); if (!f) ring = ring / 2; }
    if (!film_dots) film_dots = (u64 *)take(REEL_WIDE * 4 + 64);
    if (!f || !film_dots) return;
    if (!get64(f + RL_MARK)) {
        put64(f + RL_SIZE, REEL_LINES + ring); put64(f + RL_RING, ring); copy((u8 *)f + RL_ROOM, who, 40);
        put64(f + RL_KEY, (ticks() * 0x9e3779b97f4a7c15 ^ ticks() << 23) | 1); put64(f + RL_MARK, RL_MARK_IS);
        put64(ears + EAR_FILM, f);
    }
    film_at = f;
}
// film_stop: the room isn't on your screen any more. The film stays.
void film_stop()
{
    film_at = 0; if (film_dots) fill((u8 *)film_dots, 0, REEL_WIDE * 4 + 64);
    give((u8 *)film_dots); film_dots = 0;
}
// film_sum: one number for these bytes, with the secret in it.
u64 film_sum(u64 at, u64 n, u64 key_)
{
    u64 s = key_ ^ n;
    while (n > 7) { s = (s ^ get64(at)) * key_; s = s ^ s >> 29; at = at + 8; n = n - 8; }
    while (n) { s = (s ^ *(u8 *)at) * key_; s = s ^ s >> 29; at++; n--; }
    return s;
}
// film_space: room for so many bytes in one row, behind the last ones. Whoever lies there goes, the oldest first.
u64 film_space(u64 f, u64 n)
{
    u64 to = get64(f + RL_HEAD); if (to + n > get64(f + RL_RING)) to = 0;
    while (1) {
        u64 many = get64(f + RL_MANY); u64 hit = many >= REEL_MOST;
        for (u64 i = 0; i < many && !hit; i++) {
            u64 r = reel_row(f, i); u64 at = get64(r + RR_AT); hit = at < to + n && at + get64(r + RR_SIZE) > to;
        }
        if (!hit) return to;
        reel_off(f); put64(f + RL_EARLY, get64(f + RL_EARLY) + 1);
    }
}
// film_pack: one line of the room's picture, as bits: 1 = white.
void film_pack(u64 from, u8 *to, u64 y, u64 w)
{
    picture_paint((u8 *)from, film_dots); u8 *row = film_grain + y % 8 * 8; u64 p = (u64)film_dots; fill(to, 0, (w + 7) / 8);
    for (u64 x = 0; x < w; x++) {
        u64 c = get32(p + x * 4); u64 light = ((c >> 16 & 255) * 77 + (c >> 8 & 255) * 150 + (c & 255) * 29) >> 8;
        if (light > row[x & 7]) to[x / 8] = (u8)(to[x / 8] | 1 << (x & 7));
    }
}
// film_look: is it time? Then look at the room's picture, and keep what is different.
void film_look()
{
    u64 f = film_at; if (!f || small_side || spoiled || !engine_on || !room_note || !room_at) return;
    u64 t = ticks(); if (t < film_next) return;
    // (only the time in which the room ran. A longer gap than a second isn't its own. And each
    // look has a moment of its own, also the first one after the room waited)
    u64 gone = 1; if (film_last) gone = (t - film_last) / ticks_ms;
    if (gone > 1000) gone = 1000;
    film_last = t; u64 now = get64(f + RL_CLOCK) + gone; put64(f + RL_CLOCK, now); put64(f + RL_WHEN, ear_now());
    u64 kind = REEL_LETTERS; u64 w = 80; u64 h = 25; u64 colors = 0; u64 key_ = get64(f + RL_KEY);
    if (picture_look()) {
        kind = REEL_PICTURE; w = picture_wide; h = picture_high; paints_ready(); dots_more_x = 1; paint_wide = w;
        colors = film_sum((u64)picture_paints, 2048, key_) ^ picture_is * 8 ^ card_big(V_BITS) << 8;
    }
    if (!reel_right(kind, w, h)) { film_next = ticks() + FILM_EACH * ticks_ms; return; }
    // pictures that are older than a minute go onto the oldest one
    while (get64(f + RL_MANY) && now - get64(reel_row(f, 0) + RR_TIME) > REEL_MINUTE) reel_off(f);
    u64 all = kind != get64(f + RL_NOW) || w != get64(f + RL_NOW + 8) || h != get64(f + RL_NOW + 16)
        || colors != get64(f + RL_COLORS);
    u64 n = reel_line(kind, w); u64 long_ = n; if (kind == REEL_PICTURE) long_ = picture_long;
    u64 to = 0; u64 size = 0; u64 *sums = (u64 *)(f + REEL_SUMS);
    for (u64 y = 0; y < h; y++) {
        u64 at = (u64)screen_letters() + y * 160; if (kind == REEL_PICTURE) at = picture_place(y);
        u64 s = 1; if (at) s = film_sum(at, long_, key_);
        if (!all && s == sums[y]) continue;
        sums[y] = s; if (!size) to = film_space(f, h * (n + 2));
        u8 *p = (u8 *)f + REEL_LINES + to + size; put16((u64)p, y); size = size + n + 2;
        if (!at) fill(p + 2, 0, n); else if (kind == REEL_LETTERS) copy(p + 2, (u8 *)at, n); else film_pack(at, p + 2, y, w);
    }
    if (size) {
        u64 r = reel_row(f, get64(f + RL_MANY)); put64(r + RR_TIME, now); put64(r + RR_KIND, kind); put64(r + RR_WIDE, w);
        put64(r + RR_HIGH, h); put64(r + RR_AT, to); put64(r + RR_SIZE, size); put64(f + RL_MANY, get64(f + RL_MANY) + 1);
        put64(f + RL_HEAD, to + size); put64(f + RL_NOW, kind); put64(f + RL_NOW + 8, w); put64(f + RL_NOW + 16, h);
        put64(f + RL_COLORS, colors);
    }
    u64 took = ticks() - t;
    if (took * 5 < FILM_EACH * ticks_ms) film_next = t + FILM_EACH * ticks_ms;
    else film_next = t + took * 5;
}
