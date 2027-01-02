// mantle/view/reel.c: the film of a room: how it lies in memory
// (Mantle fills it, mantle/view/film.c; the page FILM of Eye shows it, eye/pages/film.c. Both have this script.)
//
// A FILM is the last minute of what a room showed: up to five pictures a second, each dot only black or white. Most of a picture
// stays the same, so a picture is kept as the lines that are different from the one before.
//
// WHAT LIES WHERE: a head; a list of the pictures, which goes round in a circle; a number for each line, by which Mantle sees
// whether it changed; the OLDEST PICTURE, whole; and the lines, one behind the other, also in a circle. When a picture gets older
// than a minute, or its place is needed, its lines are laid onto the oldest picture, and it's off the list. So the whole minute
// can always be made again, from the oldest picture on.
//
// It's only in memory, and its place stands in the ears (EAR_FILM), so Eye finds it after Mantle has closed.
enum { RL_MARK = 0, RL_SIZE = 8, RL_CLOCK = 16, RL_MANY = 24, RL_FIRST = 32, RL_HEAD = 40, RL_RING = 48, RL_EARLY = 56, RL_BASE = 64,
    RL_BASE_TIME = 88, RL_NOW = 96, RL_KEY = 120, RL_COLORS = 128, RL_WHEN = 136, RL_ROOM = 144, RL_LIST = 256,
        RL_MARK_IS = 0x314d4c49464f47
    };
//   0 a mark   8 how big all of it is   16 how long the room was watched, in thousandths of a second (only while it ran)   24 how
//   many pictures are on the list   32 which one is the oldest   40 where the next lines go   48 how much room there is for lines
//   56 how many pictures went before their minute was over, because there was no room   64 the oldest picture: what kind, how wide,
//   how high   88 when it came   96 the same three numbers for the newest   120 a secret number   128 the paint box of the last
//   look, as one number   136 the time of the last look (ear_now)   144 the room's name
enum { REEL_MOST = 320, REEL_ROW = 48, RR_TIME = 0, RR_KIND = 8, RR_WIDE = 16, RR_HIGH = 24, RR_AT = 32, RR_SIZE = 40,
    REEL_SUMS = 15616, REEL_OLD = 28672, REEL_OLD_SIZE = 290816, REEL_LINES = 319488, REEL_HIGH = 1200, REEL_WIDE = 1920,
    REEL_MINUTE = 60000, REEL_LETTERS = 1, REEL_PICTURE = 2 };
// (a picture on the list: when; letters or dots; how wide, how high; where its lines lie, and how many bytes)
// reel_line: how many bytes a line of it has. Letters: 80 times the letter and its colour.
u64 reel_line(u64 kind, u64 w) { if (kind == REEL_LETTERS) return w * 2; return (w + 7) / 8; }
// reel_right: can there be such a picture at all?
u64 reel_right(u64 kind, u64 w, u64 h)
{
    if (kind == REEL_LETTERS) return w == 80 && h == 25;
    return kind == REEL_PICTURE && w && h && w <= REEL_WIDE && h <= REEL_HIGH;
}
// reel_table: where the film is. 0 = there's none.
u64 reel_table()
{
    if (!ears) return 0;
    u64 f = get64(ears + EAR_FILM); if (!f || get64(f + RL_MARK) != RL_MARK_IS) return 0;
    return f;
}
// reel_row: picture number i on the list, the oldest is 0.
u64 reel_row(u64 f, u64 i) { return f + RL_LIST + (get64(f + RL_FIRST) + i) % REEL_MOST * REEL_ROW; }
// reel_lay: lay the lines of a picture onto "to". "is" are the three numbers of what lies there, and they change along. Another
// size: then it begins empty. Each line has its number in front (two bytes). Nothing goes outside of a whole picture.
void reel_lay(u64 f, u64 row, u8 *to, u64 is)
{
    u64 kind = get64(row + RR_KIND); u64 w = get64(row + RR_WIDE); u64 h = get64(row + RR_HIGH);
    if (!reel_right(kind, w, h)) return;
    u64 n = reel_line(kind, w);
    if (kind != get64(is) || w != get64(is + 8) || h != get64(is + 16)) {
        fill(to, 0, REEL_OLD_SIZE); put64(is, kind); put64(is + 8, w); put64(is + 16, h);
    }
    u64 at = get64(row + RR_AT); u64 end = at + get64(row + RR_SIZE); if (end > get64(f + RL_RING) || at > end) return;
    while (at + 2 + n <= end) {
        u64 p = f + REEL_LINES + at; u64 y = get16(p); if (y < h) copy(to + y * n, (u8 *)p + 2, n);
        at = at + 2 + n;
    }
}
// reel_off: the oldest picture on the list goes: its lines are laid onto the whole one.
void reel_off(u64 f)
{
    u64 r = reel_row(f, 0); reel_lay(f, r, (u8 *)f + REEL_OLD, f + RL_BASE); put64(f + RL_BASE_TIME, get64(r + RR_TIME));
    put64(f + RL_FIRST, (get64(f + RL_FIRST) + 1) % REEL_MOST); put64(f + RL_MANY, get64(f + RL_MANY) - 1);
}
// reel_wish: is the setting on?
u64 reel_wish() { u8 *t = read_file(wish_file()); u64 on = wish(t, (u8 *)"film-rooms", 0, 0, 1); give(t); return on; }
// reel_away: the film is wiped, and its memory goes back.
void reel_away()
{
    u64 f = reel_table(); if (!f) return;
    u64 n = get64(f + RL_SIZE); put64(ears + EAR_FILM, 0); fill((u8 *)f, 0, n); ask(boot, 48, f, n / 4096, 0, 0, 0, 0);
}
