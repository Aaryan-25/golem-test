// lantern/avatar/pig.c: the dancing pig, the face of MANTLE OF LIES
//
// He made it himself: 247 pictures of letters, 12 a second, 108 letters wide and 44 high (notes/plan-26dec/pig.txt). It dances
// for ever, in small letters of pure white (or pure black, on white paper), without a sound.
// His file had 294. The last 47, four seconds, only showed the logo of the app that the film came from: they're cut off (his
// words, 27 Dec 2026).
//
// ITS FILE is lantern\pig.bin on the disk, not a part of lantern.efi: 154 KB, read the first time it's needed. pig.py beside this
// script makes it. The first 16 bytes: GOLEMPIG, how wide, how high, how many pictures a second, how many pictures (two bytes),
// and three spare ones. Then the pictures. Each only says what is different from the one before it, from the top left on:
//   0            this picture is done
//   1 to 126     a letter, some times over: (its number in the list below) * 7 + how often (1 to 7)
//   127 + n      the next n letters (1 to 128) stay as they were
// The first picture begins with an empty place, and so does the dance, each time it starts again.

enum { PIG_LETTERS = 18, PIG_WIDE = 5, PIG_HIGH = 10, PIG_HEAD = 16 };        // how many letters, and how big one is, in dots
// The letters, from nothing to full:   . ` ' : - ~ = + * c x o O 0 # % @   Each is 5 dots wide and 10 high, five bits for a row,
// the lowest bit is the dot at the top left.
u64 pig_shapes[18] = { 0x0, 0x63000000000, 0x1040, 0x11080, 0x63000630000, 0x1e000000, 0x1b200000, 0x3c0f00000, 0x213e420000,
    0x144711400, 0x7042170000, 0x4a4c948000, 0x3252930000, 0x325294a4c0, 0x3252b6a4c0, 0xa57d4afa940, 0xce44444e60, 0x6485ad6a526
    };
u8 *pig; u64 pig_size;                                     // the file, and how long it is
u8 *pig_now; u64 pig_cells;                                // the picture that is shown now: a number for each letter; how many
u64 pig_at, pig_ms;                                        // where the next picture begins, and how long this one stands already
u64 pig_tried;                                             // 1 = the file was looked for already

// pig_next: the next picture. After the last one the dance begins again.
void pig_next()
{
    if (pig_at >= pig_size) { pig_at = PIG_HEAD; fill(pig_now, 0, pig_cells); }
    u64 i = 0; while (pig_at < pig_size) {
        u64 b = pig[pig_at]; pig_at++; if (!b) return;
        if (b > 127) { i = i + b - 127; continue; }
        b--; for (u64 n = b % 7 + 1; n > 0; n--) { if (i < pig_cells) pig_now[i] = (u8)(b / 7); i++; }
    }
}
// pig_cut: a PC that got the pig before 27 Dec 2026 still has the file with all 294 pictures, and a file that is there isn't
// fetched again. So the dance ends there after picture 247, before the logo. Each picture ends with a 0, and nothing else in the
// file is a 0: so they can be counted. A pig that he makes himself has another size, and is left alone.
enum { PIG_OLD_SIZE = 162287, PIG_DANCES = 247 };
void pig_cut()
{
    if (pig_size != PIG_OLD_SIZE || get16((u64)pig + 11) != 294) return;
    u64 at = PIG_HEAD; u64 n = 0; while (at < pig_size && n < PIG_DANCES) { if (!pig[at]) n++; at++; }
    pig_size = at;
}
// pig_start: read the file, once. 0 = it isn't there, or it's broken.
u64 pig_start()
{
    if (pig_now) return 1;
    if (pig_tried) return 0;
    pig_tried = 1; pig = read_file((u8 *)"lantern\\pig.bin"); pig_size = file_size; if (!pig) return 0;
    u64 good = pig_size > PIG_HEAD && same_bytes(pig, (u8 *)"GOLEMPIG", 8) && pig[8] && pig[8] < 129 && pig[9] && pig[9] < 51
        && pig[10];
    if (good) { pig_cells = pig[8] * (u64)pig[9]; pig_now = take(pig_cells); }
    if (!pig_now) { give(pig); pig = 0; return 0; }
    pig_cut();
    pig_at = pig_size; pig_next(); return 1;
}
// pig_again: Golem has just looked on GitHub, and may have brought the file: so it's looked for once more.
void pig_again() { if (!pig_now) pig_tried = 0; }
// pig_end: Lantern closes: give the memory back.
void pig_end() { give(pig); give(pig_now); }
// pig_dance: so much time has passed: is it time for the next picture?
void pig_dance(u64 ms)
{
    if (look_pig_speed == 0) ms = ms / 2;
    if (look_pig_speed == 2) ms = ms * 3 / 2;
    pig_ms = pig_ms + ms; u64 each = 1000 / pig[10]; while (pig_ms >= each) { pig_ms = pig_ms - each; pig_next(); }
}
// pig_half: how far it reaches to each side, in dots.
u64 pig_half() { return pig[8] * PIG_WIDE / 2; }
// pig_show: put it into the picture, its middle at x, y. Behind each letter it's black, so the lit wall doesn't shine through.
// "grown" (to 256): how much of it is there: it comes out of the sand, and goes back into it.
void pig_show(u64 x, u64 y, u64 grown)
{
    u8 *noise = (u8 *)grain_table; u64 wide = pig[8]; x = x - pig_half(); y = y - pig[9] * PIG_HIGH / 2;
    for (u64 i = 0; i < pig_cells; i++) {
        u64 shape = pig_now[i]; if (!shape || shape >= PIG_LETTERS) continue;
        shape = pig_shapes[shape]; u64 left = x + i % wide * PIG_WIDE; u64 top = y + i / wide * PIG_HIGH;
        // the wind takes whole letters
        u64 seen_ = grown;
        if (grown == 256 && blown(left, top, mix_up(i))) {
            left = left + blow_x; top = top + blow_y; seen_ = blow_light;
        }
        for (u64 b = top; b < top + PIG_HIGH; b++) for (u64 a = left; a < left + PIG_WIDE; a++) {
            u64 lit = shape & 1; shape = shape >> 1; if (a >= fine_wide || b >= fine_high) continue;
            if (seen_ < 256 && noise[(b & 63) * 64 + (a & 63)] >= seen_) continue;
            cells[b * fine_wide + a] = (u8)(255 * lit);
        }
    }
}
