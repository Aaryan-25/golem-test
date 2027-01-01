// drivers/screen/glass.c: the flat CRT: making a picture
// (It goes on in drivers/screen/crt.c.)
//
// The CRT: a flat old screen over everything that Golem shows
//
// Nothing is bent. What it does to a picture: a soft light around everything bright (glow), dark lines between the rows (lines),
// what goes away fades out (fading), the dark is alive with a faint noise (static), all of it can tremble a little (flicker), and
// a weak light lies on the glass. (His words, 24 and 25 Dec: a modern flat CRT, one look, everywhere. The drawing:
// notes/audit-25dec, 5.)
//
// HOW IT GETS OVER EVERYTHING. The firmware has one order that carries dots to the screen ("Blt"). Letters, Lantern's sand, Eye,
// a
// room: all of it goes through that order in the end. So we put ourselves in its place. What anybody draws, goes into a copy in
// memory (g_clean), and nobody notices: who asks what is on the screen, gets the clean copy too. From it we make the picture with
// the CRT (g_made), and only that one is handed to the screen, by the old order.
//
// WHEN. A new picture is made at once if the last one is old enough, and else by the firmware's timer, which calls us again and
// again. Only the strips of 16 lines in which something changed, or still fades, are made anew. The static needs new pictures all
// the time, so each time a sixth of the screen gets its turn.
//
// THE NET. While it's switched on for the first time a note lies on the pendrive (golem\glass-trying). If the PC freezes, the
// next start leaves it alone. "crt off" gives the firmware its order back.
// Typing it:  crt   how it is     crt on, crt off     crt try   how long a picture takes, and a photo of it

// our sign; a strip; how far the glow goes; thousandths between two pictures
enum { GLASS = 0x474c4153, STRIP = 16, G_REACH = 4, G_FRAME = 24 };
u64 g_gop, g_old, g_wide, g_high, g_strips;                // the firmware's picture part, its own order, the screen, its strips
u8 *g_row;                                                 // room for one line, for a piece that moves on the screen
u8 *g_clean; u8 *g_made;                                   // what was drawn, and what is on the glass: 4 bytes for each dot
u8 *g_light; u8 *g_fade; u8 *g_side;  // for each dot: how bright, how bright with what still fades, and that spread to the sides
u64 *g_column;                                             // for each column: the sum of g_side over the lines around this one
u64 g_when[256]; u8 g_white[256];                          // for each strip: when it faded last, and 1 = it's mostly white
u8 g_new[256]; u8 g_redo[256];                             // which strips have something new, and which have to be made anew
u64 g_on, g_plain, g_busy, g_last, g_turn, g_dice, g_timer;  // is it on; 1 = only pass on; making one now; when the last one was
// (the settings, crt_wanted and so on, are in golem/keeps/wishes.c)

// The tables, worked out once: what a brightness becomes on a bright line and on a dark one, what the light around it adds, how
// it fades, the noise, the light on the glass, and the colour for each sum.
u8 g_even[256]; u8 g_odd[256]; u8 g_around[256]; u8 g_less[256]; u8 g_noise[8192]; u8 g_gleams[2048]; u64 g_colour[1024];
// glass_tables: make them. "Soft" and "strong" are the numbers here: change them if you like.
void glass_tables()
{
    u64 dark = 256; if (crt_lines == 1) dark = 176; if (crt_lines == 2) dark = 128;
    u64 around = 0; if (crt_glow == 1) around = 520; if (crt_glow == 2) around = 800;
    u64 keep = 0; if (crt_fading == 1) keep = 190; if (crt_fading == 2) keep = 228;
    for (u64 i = 0; i < 256; i++) {
        g_even[i] = (u8)i; g_odd[i] = (u8)(i * dark >> 8); g_less[i] = (u8)(i * keep >> 8);
        // (never more than 92, or black letters on a white ground would drown in the light around them)
        u64 a = i * around >> 8; if (a > 92) a = 92; g_around[i] = (u8)a;
    }
    // The colour: a warm white, nearly none. From 0 to 255; more than that is as bright as it gets.
    for (u64 i = 0; i < 1024; i++) {
        u64 l = i; if (l > 255) l = 255;
        g_colour[i] = (l * 0xf6 / 255) << 16 | (l * 0xf2 / 255) << 8 | l * 0xe6 / 255; if (l > 250) g_colour[i] = 0xf8f4ea;
    }
    u64 n = 88172645463325252; for (u64 i = 0; i < 8192; i++) {
        n = n * 6364136223846793005 + 1442695040888963407; u64 v = n >> 40 & 255;
        g_noise[i] = 0; if (crt_static) g_noise[i] = (u8)(9 + (v * v * 30 >> 16));
    }
    // The light on the glass: a wide, weak patch at the top left, in pieces of 32 by 24 dots.
    for (u64 y = 0; y < 32; y++) for (u64 x = 0; x < 64; x++) {
        u64 a = x * 3 + y * 5; u64 v = 0; if (crt_gleam && a < 90) v = (90 - a) / 9; g_gleams[y * 64 + x] = (u8)v;
    }
}

// ---- Making a picture
// glass_fade: strip s: what is new shines at once, what is gone fades. Then it's spread to the sides. 1 = something still fades.
u64 glass_fade(u64 s)
{
    u64 still = 0; u64 end = s * STRIP + STRIP; if (end > g_high) end = g_high;
    // How many steps of fading since the last time? So it takes as long on a slow PC as on a fast one. On white ground it's over
    // at once: there the dark things are what you look at, and one that moves would never get dark.
    u64 t = ticks(); u64 steps = (t - g_when[s]) / ticks_each / G_FRAME; g_when[s] = t; if (!steps) steps = 1;
    if (g_white[s]) steps = steps * 4;
    if (steps > 12) steps = 12;
    u64 white = 0;
    for (u64 y = s * STRIP; y < end; y++) {
        u8 *l = g_light + y * g_wide; u8 *f = g_fade + y * g_wide; u8 *z = g_side + y * g_wide; u64 any = 0;
        for (u64 x = 0; x < g_wide; x = x + 8) {
            u64 *a = (u64 *)(l + x); u64 *b = (u64 *)(f + x); if (a[0] == b[0]) { any = any | a[0]; continue; }
            // (eight at once are the same nearly everywhere; only where they aren't, each one is looked at)
            for (u64 i = x; i < x + 8; i++) {
                u64 v = f[i]; for (u64 k = 0; k < steps && v > l[i]; k++) v = g_less[v];
                if (v < l[i] + 3) v = l[i]; else still = 1;
                f[i] = (u8)v; any = any | v;
            }
        }
        if (!any) { u64 *q = (u64 *)z; for (u64 i = 0; i < g_wide / 8; i++) q[i] = 0;
            for (u64 i = g_wide / 8 * 8; i < g_wide; i++) z[i] = 0;
            continue; }
        // The middle of nine dots beside each other: one comes, one goes.
        u64 sum = 0; for (u64 x = 0; x < G_REACH; x++) sum = sum + f[x];
        for (u64 x = 0; x < g_wide; x++) {
            if (x + G_REACH < g_wide) sum = sum + f[x + G_REACH];
            if (x > G_REACH) sum = sum - f[x - G_REACH - 1];
            z[x] = (u8)(sum * 7282 >> 16);
        }
        for (u64 x = 0; x < g_wide; x = x + 16) white = white + (l[x] > 127);
    }
    g_white[s] = (u8)(white * 2 > (end - s * STRIP) * (g_wide / 16)); return still;
}
// glass_strip: put strip s together, and hand it to the screen.
void glass_strip(u64 s)
{
    u64 y0 = s * STRIP; u64 y1 = y0 + STRIP; if (y1 > g_high) y1 = g_high;
    // the sums of the columns, for the line before the first one
    u64 *c = g_column; for (u64 x = 0; x < g_wide; x++) c[x] = 0;
    u64 a = 0; if (y0 > G_REACH) a = y0 - G_REACH - 1;
    for (u64 y = a; y < y0 + G_REACH && y < g_high; y++) {
        u8 *z = g_side + y * g_wide;
        for (u64 x = 0; x < g_wide; x++) c[x] = c[x] + z[x];
    }
    u64 tremble = 0; if (crt_flicker) { g_dice = g_dice * 6364136223846793005 + 1442695040888963407; tremble = g_dice >> 60 & 7; }
    for (u64 y = y0; y < y1; y++) {
        if (y + G_REACH < g_high) {
            u8 *z = g_side + (y + G_REACH) * g_wide;
            for (u64 x = 0; x < g_wide; x++) c[x] = c[x] + z[x];
        }
        if (y > G_REACH && y - G_REACH - 1 >= a) {
            u8 *z = g_side + (y - G_REACH - 1) * g_wide;
            for (u64 x = 0; x < g_wide; x++) c[x] = c[x] - z[x];
        }
        // every second line is a dark one
        u8 *t = g_even; if (y & 1) t = g_odd;
        g_dice = g_dice * 6364136223846793005 + 1442695040888963407; u8 *noise = g_noise + (g_dice >> 40 & 4095);
        u8 *f = g_fade + y * g_wide; u8 *gleam = g_gleams + y / 24 % 32 * 64; u64 *to = (u64 *)(g_made + y * g_wide * 4);
        for (u64 x = 0; x < g_wide; x = x + 2) {
            u64 m = gleam[x >> 5 & 63] + tremble;
            u64 p = t[f[x]] + t[g_around[c[x] * 7282 >> 16]] + m + t[noise[x]];
            u64 q = t[f[x + 1]] + t[g_around[c[x + 1] * 7282 >> 16]] + m + t[noise[x + 1]];
            to[x / 2] = g_colour[p] | g_colour[q] << 32;
        }
    }
    firmware_function go = (firmware_function)g_old; go(g_gop, (u64)g_made, 2, 0, y0, 0, y0, g_wide, y1 - y0, g_wide * 4);
}
// glass_picture: one picture. all: 1 = every strip, whether it's new or not.
void glass_picture(u64 all)
{
    if (g_busy) return;
    g_busy = 1; g_last = ticks();
    for (u64 s = 0; s < g_strips; s++) if (g_new[s] || all) {
        g_new[s] = 0; if (glass_fade(s)) g_new[s] = 1;
        // (the light around it reaches into the strips above and below)
        g_redo[s] = 1; if (s) g_redo[s - 1] = 1; g_redo[s + 1] = 1;
    }
    if (crt_static || crt_flicker) { g_turn++; for (u64 s = g_turn % 6; s < g_strips; s = s + 6) g_redo[s] = 1; }
    for (u64 s = 0; s < g_strips; s++) if (g_redo[s]) { g_redo[s] = 0; glass_strip(s); }
    g_busy = 0;
}

// ---- In the place of the firmware's order
// The way in: the firmware's order gets ten things, but our beginning only takes two. So a few orders of the processor come
// first:
// they put the first four beside the others, and call us with our sign, and the place where all ten lie.
u8 o_glass[56] = { 0x48, 0x89, 0x4c, 0x24, 0x08, 0x48, 0x89, 0x54, 0x24, 0x10, 0x4c, 0x89, 0x44, 0x24, 0x18, 0x4c, 0x89, 0x4c, 0x24, 0x20,
    0x48, 0x8d, 0x54, 0x24, 0x08, 0x48, 0xb9, 0, 0, 0, 0, 0, 0, 0, 0, 0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0x48, 0x83, 0xec, 0x28,
        0xff, 0xd0,
    0x48, 0x83, 0xc4, 0x28, 0xc3 };
enum { G_SIGN = 27, G_ENTRY = 37, G_WRONG = 2 };
u64 g_door;                                                // where these orders lie, in memory that may be run
// The ten: 0 the picture part, 1 the dots, 2 what (0 one colour, 1 screen to memory, 2 memory to screen, 3 screen to screen), 3
// and 4 from where, 5 and 6 to where, 7 and 8 how wide and high, 9 how long a line in memory is (0 = as wide as the piece).
// glass_row: a row of dots was drawn, w long: into the clean copy, and how bright each is. 1 = something is different now.
u64 glass_row(u64 from, u64 x, u64 y, u64 w, u64 one)
{
    u64 to = (u64)g_clean + (y * g_wide + x) * 4; u8 *l = g_light + y * g_wide + x; u64 any = 0;
    for (u64 i = 0; i < w; i++) {
        u8 *a = (u8 *)(from + i * 4 * !one); u8 *b = (u8 *)(to + i * 4);
        if (a[0] == b[0] && a[1] == b[1] && a[2] == b[2]) continue;
        b[0] = a[0]; b[1] = a[1]; b[2] = a[2]; u64 m = a[0];
        if (a[1] > m) m = a[1];
        if (a[2] > m) m = a[2];
        l[i] = (u8)m; any = 1;
    }
    return any;
}
// glass_order: what the firmware's order would have done, with the copy instead of the screen. The answer is the firmware's: 0 =
// done.
u64 glass_order(u64 t)
{
    u64 what = get32(t + 16); u64 from = get64(t + 8); u64 sx = get64(t + 24); u64 sy = get64(t + 32); u64 x = get64(t + 40);
    u64 y = get64(t + 48); u64 w = get64(t + 56); u64 h = get64(t + 64); u64 line_ = get64(t + 72);
    u64 no = (u64)1 << 63 | G_WRONG;
    if (what > 3 || !w || !h || w > g_wide || h > g_high) return no;
    if (!line_) line_ = w * 4;
    if (what == 1) {                                       // what is on the screen? The clean copy
        if (sx + w > g_wide || sy + h > g_high) return no;
        for (u64 i = 0; i < h; i++) copy((u8 *)from + (y + i) * line_ + x * 4, g_clean + ((sy + i) * g_wide + sx) * 4, w * 4);
        return 0;
    }
    if (x + w > g_wide || y + h > g_high || (what == 3 && (sx + w > g_wide || sy + h > g_high))) return no;
    for (u64 k = 0; k < h; k++) {
        // (a piece that moves down: its last line first, so none is written over before it was read)
        u64 i = k; if (what == 3 && y > sy) i = h - 1 - k;
        u64 row_ = from; if (what == 2) row_ = from + (sy + i) * line_ + sx * 4;
        if (what == 3) {
            // (over a row in between, because both places can be on the same line)
            row_ = (u64)g_row; copy((u8 *)row_, g_clean + ((sy + i) * g_wide + sx) * 4, w * 4);
        }
        if (glass_row(row_, x, y + i, w, what == 0)) g_new[(y + i) / STRIP] = 1;
    }
    if (g_plain) {                                         // no CRT over this one: pass it on
        firmware_function go = (firmware_function)g_old;
        return go(g_gop, (u64)g_clean, 2, x, y, x, y, w, h, g_wide * 4);
    }
    if (!g_busy && ticks() - g_last > ticks_each * G_FRAME) glass_picture(0);
    return 0;
}
