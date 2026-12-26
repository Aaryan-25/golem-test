// lantern/look/shadow.c: the shadows, and the wall they fall on
// (It belongs to lantern/look/light.c, which says what all of it is about.)

u64 look_rim;                                              // is there a diamond?
// shadows_cast: make "darkness" anew. "long_": how long the shadows are now, of 256 (they grow while the words come together).
void shadows_cast(u64 long_)
{
    u64 *z = (u64 *)darkness; u64 n = wide_ * high / 8; for (u64 i = 0; i < n; i++) z[i] = 0;
    u64 cx = lamp_x / 16; u64 cy = lamp_y / 16;
    for (u64 i = 0; i < word_cells; i++) {
        u64 x = word_cell[i] & 65535; u64 y = word_cell[i] >> 16; u64 a = x - cx; u64 b = y - cy;
        u64 p = a;
        if (p >> 63) p = 0 - p;
        u64 q = b;
        if (q >> 63) q = 0 - q;
        darkness[y * wide_ + x] = 255; if (!look_shadows) continue;
        u64 most = p; if (q > p) most = q; if (!most) continue;
        a = part(a << 16, most); b = part(b << 16, most);  // one step along the line, in 65536ths of a cell
        u64 u = (x << 16) + 32768 + a; u64 v = (y << 16) + 32768 + b; u64 k = v >> 17 << 2;
        k = (v >> 16) * 2 * fine_wide + (u >> 16) * 2;
        if ((u >> 16) < wide_ && (v >> 16) < high && solid[k]) continue;  // not at the back of the letter
        u64 far_ = most * 110 >> 8; if (far_ > SHADOW_LONG) far_ = SHADOW_LONG;
        far_ = (far_ * long_ >> 8) * shadow_part >> 7; if (!far_) continue;
        // darkest at the word, thinner at its end; and never as dark as the word itself, so you still see its shape
        u64 fade = 35000 / far_; u64 dark = 38000;
        u64 lies = v >> 16 >= floor_line / 2;              // is it on the floor already?
        for (u64 s = 0; s < far_; s++) {
            u64 g = u >> 16; u64 h = v >> 16;
            // here it bends: flatter, and twice as long
            if (!lies && h >= floor_line / 2 && h < high) { lies = 1; b = b / 2; far_ = far_ + (far_ - s); fade = fade / 2; }
            if (g >= wide_ - 1 || h >= high - 1) s = far_;
            // two cells thick, so no gaps come between the lines
            else {
                u8 *to = darkness + h * wide_ + g; u8 now_dark = (u8)(dark >> 8);
                if (*to < now_dark) *to = now_dark;
                to = to + 1;
                if (q < p) to = to + wide_ - 1;
                if (*to < now_dark) *to = now_dark;
            }
            u = u + a; v = v + b; dark = dark - fade;
        }
    }
    // A black rim around the diamond, so it's a thing that hangs there, and not just the brightest place.
    if (look_rim) for (u64 y = 0; y < 21; y++) for (u64 x = 0; x < 21; x++) {
        u64 d = size_(x - 10) + size_(y - 10); u64 g = cx + x - 10; u64 h = cy + y - 10;
        if (d > 7 && d < 10 && g < wide_ && h < high) darkness[h * wide_ + g] = 255;
    }
}
// light_here: how much light falls on this cell now, 0 to 255.
u64 light_here(u64 x, u64 y)
{
    if (!wall || !lamp_on || x >= wide_ || y >= high) return 0;
    u64 a = x - lamp_x / 16; u64 b = y - lamp_y / 16; u64 d = a * a + b * b; if (d >= light_far * light_far) return 0;
    return light_at[d >> 6] * (256 - darkness[y * wide_ + x]) >> 8;
}
u64 wall_slot;                                             // where the bar was when the wall was made
// a text stands at the right from this cell on: there the light is gone already, and over so many cells before it, it fades
u64 light_end, light_soft;
// the search bar's line of text lies on the floor: from slot_x to slot_end it stays black, 29 dots high
u64 slot_x, slot_end, slot_y;
// floor_light: the light on one cell of the floor. k: how many dots below the line; a: how far to the side of the lantern,
// squared; b: the same for height and depth together.
u64 floor_light(u64 x, u64 k, u64 a, u64 b)
{
    if (a + b >= light_far * light_far) return 0;
    u64 l = light_at[(a + b) >> 6] * 5 / 2; if (l > 130) l = 130 + (l - 130) / 4;
    u64 r = wave((260000 / (k + 30) + less(wave(x * 3 + k * 5) * 210, 8) + less(wave(x * 8 + k * 9 + 300) * 90, 8)) & 1023);
    l = less(l * (256 + less(r * 105, 8)), 8); if (l > 250) l = 250;
    return l;
}
// wall_lines: make every eighth line anew, from line "from" on. "beat": how bright the lantern is just now, of 16.
void wall_lines(u64 from, u64 beat, u64 floor_)
{
    u64 cx = lamp_x / 16; u64 cy = lamp_y / 16; u64 first = 0;
    if (cx > light_far) first = cx - light_far;
    u64 end = cx + light_far;
    if (end > wide_) end = wide_;
    if (end > light_end) end = light_end;
    for (u64 y = from; y < floor_; y = y + 8) {
        u64 *z = (u64 *)(wall + y * fine_wide); for (u64 i = 0; i < fine_wide / 8; i++) z[i] = 0;
        if (!lamp_on || (!look_floor && y >= floor_line)) continue;
        u64 b = y / 2 - cy; b = b * b; u64 k = 0;
        if (y >= floor_line) { k = y - floor_line; u64 deep = k * 3 / 2 - 24; b = floor_line / 2 - cy; b = b * b + deep * deep; }
        if (b >= light_far * light_far) continue;
        u8 *to = wall + y * fine_wide; u8 *dark = darkness + y / 2 * wide_; u8 *own = (u8 *)grain_table + (y & 63) * 64;
        for (u64 x = first; x < end; x++) {
            u64 a = x - cx; a = a * a + b; if (a >= light_far * light_far) continue;
            u64 l = 0;
            if (y < floor_line) {
                l = light_at[a >> 6] * beat >> 4;
                if (floor_line - y < 48) l = l * (floor_line - y + 16) / 64;
            } else l = floor_light(x, k, a - b, b) * beat >> 4;
            if (y >= slot_y && y < slot_y + 29 && x * 2 >= slot_x && x * 2 < slot_end) continue;
            if (light_end - x < light_soft) l = l * (light_end - x) / light_soft;
            // the bar lies on the floor: the light ends softly before it
            if (y >= floor_line && slot_end) {
                if (x * 2 + 8 >= slot_x) l = 0;
                else if (slot_x - x * 2 < 160) l = l * (slot_x - x * 2) / 160;
            }
            if (floor_ - y < 40) l = l * (floor_ - y) / 40;
            if (dark[x]) l = l * (256 - dark[x]) >> 8;
            u64 i = x * 2 & 63; if (l > own[i]) to[x * 2] = 255;
            if (l > own[i + 1]) to[x * 2 + 1] = 255;
        }
    }
}
// wall_draw: the lantern glides to its place, and the wall follows. "grown": how far the words have come together, of 256. 1 = it
// isn't finished yet.
u64 ticks(); u64 ticks_picture;                            // the stopwatch: further down, in lantern/start/clock.c
u64 wall_draw(u64 to_x, u64 to_y, u64 beat, u64 grown, u64 floor_)
{
    if (!wall) return 0;
    if (lamp_on) { lamp_x = nearer(lamp_x, to_x * 16); lamp_y = nearer(lamp_y, to_y * 16); }
    u64 lines = 1;
    if (lamp_x / 4 != wall_x || lamp_y / 4 != wall_y || grown != wall_grown || slot_end != wall_slot) {
        wall_slot = slot_end; wall_x = lamp_x / 4; wall_y = lamp_y / 4; wall_grown = grown;
        shadows_cast(grown); wall_left = 8;
    }
    if (wall_left) lines = 8;
    u64 t = ticks();  // at least one group, and then as many as fit into a quarter of a picture's time
    while (lines) {
        wall_lines((wall_phase * 5) & 7, beat, floor_); wall_phase++; lines--;
        if (wall_left) wall_left--;
        if (ticks() - t > ticks_picture / 4) lines = 0;
    }
    return wall_left != 0;
}
// wall_copy: begin a picture with the wall as it was drawn last. Only what moves is drawn on it.
void wall_copy()
{
    u64 *a = (u64 *)cells; u64 *b = (u64 *)wall; u64 n = fine_wide * fine_high / 8;
    for (u64 i = 0; i < n; i++) a[i] = b[i];
}
