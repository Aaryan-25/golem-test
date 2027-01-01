// eye/look/point.c: the pointer in Eye: the touchpad or a mouse
//
// Whoever draws a line you could point at also says so: spot(). So a click only has to look in that list, and no page has to work
// out its own places a second time.
// One click goes to a line, a second click on the same line does what Enter does. A click on LIVE, STRINGS, FILES opens that
// page. Right: back, like Esc. The wheel goes up and down.
// And while you point, the eye looks at your pointer. (What a click does: spot_click, in eye/start.c.)
// S_LIST: 3, 4, 5 are the three lists of STRINGS
enum { S_PAGE = 1, S_RING = 2, S_LIST = 3, S_OWNER = 6, S_FILE = 7, S_PART = 8, SPOT_MOST = 300 };
u64 spots[1800]; u64 spot_count;                           // six numbers for each: what, which one, x, y, how wide, how high
// spot: here's something you can point at: which kind, which number, and its box.
void spot(u64 what, u64 which, u64 x, u64 y, u64 w, u64 h)
{
    if (spot_count == SPOT_MOST) return;
    u64 *s = spots + spot_count * 6; s[0] = what; s[1] = which; s[2] = x; s[3] = y; s[4] = w; s[5] = h; spot_count++;
}
// spot_under: on which one is the pointer? 0 = on none. (The last one drawn lies on top.)
u64 *spot_under()
{
    for (u64 i = spot_count; i > 0; i--) {
        u64 *s = spots + (i - 1) * 6;
        if (pointer_x - s[2] < s[4] && pointer_y - s[3] < s[5]) return s;
    }
    return 0;
}
// pointer_page: draw it into the picture, as the last thing. (Not over it, as in Lantern: here every picture is made anew anyway,
// so nothing has to be put back.)
void pointer_page()
{
    if (!pointer_here()) return;
    p_make(); u64 was = ink; u64 h = hide_w; hide_w = 0;
    for (u64 y = 0; y < P_HIGH; y++) for (u64 x = 0; x < P_WIDE; x++) {
        u64 m = p_mask[y * P_WIDE + x];
        if (m) {
            ink = 255;
            if (m == 1) ink = 0;
            dot(pointer_x - p_hot_x() + x, pointer_y - p_hot_y() + y);
        }
    }
    ink = was; hide_w = h;
}
