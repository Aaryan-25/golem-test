// lantern/look/fly.c: another screen: the grains fly to new places
// (It belongs to lantern/look/sand.c, which says what all of it is about.)

// ---- Another screen
// form_grain: put a home into the list for the next screen. x and y are in 16ths of a dot, deep is how near it is to you.
u64 flight_soft;                                           // 1 = the next flight is short, and without a hit
u64 *new_x, *new_y; u8 *new_word; u8 *new_deep; u64 new_count;
// form_start: begin a new screen: an empty list of homes. 0 = there's no memory for it.
u64 form_start()
{
    if (!new_x) {
        new_x = (u64 *)take(GRAINS * 8); new_y = (u64 *)take(GRAINS * 8); new_word = take(GRAINS);
        new_deep = take(GRAINS);
    }
    new_count = 0;
    return new_x != 0 && new_y != 0 && new_word != 0 && new_deep != 0;
}
// form_grain: the next picture gets a grain here. What would lie outside the screen is left out.
void form_grain(u64 x, u64 y, u64 word, u64 deep)
{
    if (new_count >= grains || x >= fine_wide * 16 || y >= fine_high * 16) return;
    new_x[new_count] = x; new_y[new_count] = y; new_word[new_count] = (u8)word;
    new_deep[new_count] = (u8)deep; new_count++;
}
// form_dot: a cell of 2 by 2 dots: four grains.
void form_dot(u64 x, u64 y, u64 word)
{
    for (u64 k = 0; k < 4; k++) form_grain(x * 32 + k % 2 * 16 + 8, y * 32 + k / 2 * 16 + 8, word, 128);
}

// throw_: how far, and which way, will the hit throw this grain? Away from the middle, each a bit different. Most go a little
// way, a few go far.
void throw_(u64 i, u64 hard)
{
    if (!unit) return;
    // from the middle: 256 = one unit
    u64 near_ = 4194304 / unit; u64 a = less((grain_x[i] - fine_wide * 8) * near_, 18);
    u64 b = less((grain_y[i] - fine_high * 8) * near_, 18);
    a = less(a * 230 + (chance(512) - 256) * 218, 8); b = less(b * 230 + (chance(512) - 256) * 218, 8); u64 c = 77 + chance(230);
    u64 all = root_of(a * a + b * b + c * c) + 1; u64 f = chance(256); f = 26 + ((f * f * 230) >> 16);
    u64 way = unit * f * 154 * 16 / all * hard; kick_x[i] = less(a * way, 16); kick_y[i] = less(b * way, 16);
}
// send: this grain begins its flight, from where it is now.
void send(u64 i, u64 x, u64 y, u64 word, u64 tone, u64 deep, u64 hard)
{
    from_x[i] = grain_x[i]; from_y[i] = grain_y[i]; from_tone[i] = grain_tone[i]; home_x[i] = x;
    home_y[i] = y; grain_word[i] = (u8)word; grain_tone[i] = (u8)tone; grain_deep[i] = (u8)deep;
    u64 a = x - grain_x[i]; u64 b = y - grain_y[i]; a = less(a, 4); b = less(b, 4); u64 far_ = 0;
    if (unit) far_ = root_of(a * a + b * b) * 128 / unit;
    if (far_ > 178) far_ = 178;
    grain_far[i] = (u8)(far_ * hard); throw_(i, hard);
}
// fly_start: one part of the sand begins to move now, and gets so many thousandths of a second for it.
void fly_start(u64 k, u64 ms) { fly_began[k] = time_; fly_long[k] = ms; fly_seed[k] = chance(1000000000); }

// form: a new screen: every grain flies to any one of its places. The ones that are left over are spare: they fly along and fade.
void form()
{
    if (!new_count) return;
    u64 first = chance(grains); u64 long_ = flight_time;
    if (flight_soft) long_ = flight_time * 6 / 10;
    fly_start(0, long_); fly_long[1] = 0; words_fly = 0;
    for (u64 i = 0; i < grains; i++) {
        u64 n = (i * 7919 + first) % grains; u64 tone = 255; if (n >= new_count) { n = n % new_count; tone = 0; }
        send(i, new_x[n], new_y[n], new_word[n], tone, new_deep[n], 1 - flight_soft);
        grain_limit[i] = (u8)even(new_x[n] >> 4, new_y[n] >> 4);
    }
    flight_soft = 0;
}
// let_words_go: the hit throws the words, the wind takes them, and they don't come back. The picture stays if "but_picture".
void let_words_go(u64 but_picture)
{
    fly_start(0, flight_time); fly_long[1] = 0; words_fly = 0;
    for (u64 i = 0; i < grains; i++) {
        if (but_picture && grain_word[i] >= DIAMOND) {
            from_x[i] = home_x[i]; from_y[i] = home_y[i]; from_tone[i] = grain_tone[i];
            kick_x[i] = 0; kick_y[i] = 0; grain_far[i] = 0; continue;
        }
        u64 x = grain_x[i] + unit * (4 + chance(20)); u64 y = grain_y[i] + unit * 2 - unit * chance(6); u64 word = grain_word[i];
        send(i, x, y, word, 0, 128, 1);
    }
}
