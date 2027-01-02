// mantle/view/shot.c: PICTURE: a picture of a room, taken from outside
//
// With "picture key yes" in a room's settings, F7 takes a picture of it. (Without it, F7 is the room's own key, as always.)
//
// WHY NO PROGRAM IN THE ROOM CAN FORBID IT: the picture isn't asked for in the room. What a room draws has to lie in its picture
// card's memory, and that card is Mantle's. So it's read there, from Golem's side, while the room stands still. The room gets no
// key, and its clock stands still too, so for it that moment wasn't there. (What it could see: a clock on the internet goes on.)
//
// WHAT'S ON IT: what the room shows, in its own size and its own colours. Not our screen: so nothing is stretched, and Mantle's
// own line about the keys isn't on it. Letters are painted with the same shapes as on our screen, in the sixteen colours that an
// old PC has for them.
//
// WHERE IT GOES: mantle\pictures, as a PNG, which every phone and PC can open: ROOM_2027-01-02_1715-30.png. And into Eye's
// record:
// "mantle pictured room\NAME".
//
// EVERYTHING A ROOM SAYS IS A STRANGER'S WORD: how big its picture is, where a line begins, how long it is. So the size is looked
// at once more here, and each line's place comes from picture_place, which gives none that isn't wholly inside the card's memory.
// The file is made by us from finished dots: nothing in it is the room's, except what you see. (A stranger's picture files are
// never opened here.)
enum { SHOT_LETTERS_WIDE = 640, SHOT_LETTERS_HIGH = 475, SHOT_AGAIN = 700, SHOT_LEAST = 4 };
u8 *shot_raw; u64 shot_wide, shot_high, shot_all;          // the dots, three bytes each, a 0 in front of each line; how big
u8 *shot_out; u64 shot_room, shot_size;                    // the finished file, and how much room there is for it
u64 shot_bits, shot_count;                                 // bits that don't make a whole byte yet, and how many
u64 shot_last;                                             // when the last one was done
u8 shot_path[120];                                         // where it lies
// (the colours of letters on an old PC: black, blue, green ... and the same once more, bright)
u64 shot_colors[16] = { 0, 0x0000aa, 0x00aa00, 0x00aaaa, 0xaa0000, 0xaa00aa, 0xaa5500, 0xaaaaaa, 0x555555, 0x5555ff, 0x55ff55,
    0x55ffff, 0xff5555, 0xff55ff, 0xffff55, 0xffffff };

// ---- THE DOTS
// shot_take: memory for a picture of this size. 0 = there isn't enough, or nobody has such a picture.
u64 shot_take(u64 w, u64 h)
{
    if (!w || !h || w > WIDE_MOST || h > HIGH_MOST) return 0;
    shot_wide = w; shot_high = h; shot_all = (w * 3 + 1) * h; shot_raw = take(shot_all); return shot_raw != 0;
}
// shot_dot: dot x of line y gets this colour (red, green, blue).
void shot_dot(u64 x, u64 y, u64 c)
{
    if (x >= shot_wide || y >= shot_high) return;
    u8 *p = shot_raw + y * (shot_wide * 3 + 1) + 1 + x * 3;
    p[0] = (u8)(c >> 16); p[1] = (u8)(c >> 8); p[2] = (u8)c;
}
// shot_picture: the room's picture, line by line, as it lies in the card's memory. A line that isn't there stays black.
// (picture_paint makes the dots, the same as for our screen: here each one once.)
u64 shot_picture()
{
    if (!shot_take(picture_wide, picture_high)) return 0;
    u64 *dots = (u64 *)take(shot_wide * 4 + 64); if (!dots) return 0;
    paints_ready(); dots_more_x = 1; paint_wide = shot_wide;
    for (u64 y = 0; y < shot_high; y++) {
        u64 at = picture_place(y); if (!at) continue;
        picture_paint((u8 *)at, dots);
        for (u64 x = 0; x < shot_wide; x++) shot_dot(x, y, get32((u64)dots + x * 4));
    }
    fill((u8 *)dots, 0, shot_wide * 4 + 64); give((u8 *)dots); return 1;
}
// shot_letters: a room that shows letters: 80 by 25 of them, each 8 dots wide and 19 high. They're copied once, and then painted.
u64 shot_letters()
{
    if (!page_has) { if (!picture_open()) our_wide = 0; page_learn(); }
    if (!shot_take(SHOT_LETTERS_WIDE, SHOT_LETTERS_HIGH)) return 0;
    u8 *page_ = take(4000); if (!page_) return 0;
    copy(page_, screen_letters(), 4000);
    u64 wide_ = cell_wide; u64 high_ = cell_high; cell_wide = SHAPE_WIDE; cell_high = SHAPE_HIGH;
    for (u64 i = 0; i < 2000; i++) {
        u64 l = page_[i * 2]; u64 c = page_[i * 2 + 1];
        for (u64 y = 0; y < SHAPE_HIGH; y++) for (u64 x = 0; x < SHAPE_WIDE; x++) {
            u64 paint_ = c >> 4 & 7; if (page_dot(l, x, y)) paint_ = c & 15;
            shot_dot(i % 80 * SHAPE_WIDE + x, i / 80 * SHAPE_HIGH + y, shot_colors[paint_]);
        }
    }
    cell_wide = wide_; cell_high = high_; fill(page_, 0, 4000); give(page_); return 1;
}

// ---- THE FILE
// (carapace/github/photo.c makes Golem's photos, in four shades of grey and without looking how much room there is. This one has
// colours, and looks at each byte.)
// shot_byte: one whole byte.   shot_big: a number in four bytes, the highest first.   shot_put: a few bits, the lowest first.
// shot_code: the same, the highest first.
void shot_byte(u64 n) { if (shot_size < shot_room) shot_out[shot_size] = (u8)n; shot_size++; }
void shot_big(u64 n) { shot_byte(n >> 24); shot_byte(n >> 16); shot_byte(n >> 8); shot_byte(n); }
void shot_put(u64 n, u64 many)
{
    shot_bits = shot_bits | n << shot_count; shot_count = shot_count + many;
    while (shot_count >= 8) { shot_byte(shot_bits & 255); shot_bits = shot_bits >> 8; shot_count = shot_count - 8; }
}
void shot_code(u64 n, u64 many)
{
    u64 t = 0; for (u64 i = 0; i < many; i++) t = t | (n >> i & 1) << (many - 1 - i);
    shot_put(t, many);
}
// shot_letter: a byte, or a sign, in the code that is fixed for every PNG.
void shot_letter(u64 v)
{
    if (v < 144) shot_code(48 + v, 8);
    else if (v < 256) shot_code(400 + v - 144, 9);
    else if (v < 280) shot_code(v - 256, 7);
    else shot_code(192 + v - 280, 8);
}
// shot_again: the sign for "the same n bytes (3 to 258) as those that stand so far back (1 to 32768)". Big numbers have a code
// for their size, and behind it the rest of their bits.
void shot_again(u64 n, u64 back)
{
    u64 l = n - 3; u64 e = 0; while (l >> (e + 3)) e++;
    if (n == 258) shot_letter(285);
    else if (!e) shot_letter(257 + l);
    else { shot_letter(261 + e * 4 + (l >> e & 3)); shot_put(l & ((1 << e) - 1), e); }
    l = back - 1; if (l < 4) { shot_code(l, 5); return; }
    e = 1; while (l >> (e + 2)) e++;
    shot_code(e * 2 + 2 + (l >> e & 1), 5); shot_put(l & ((1 << e) - 1), e);
}
// shot_same: how many bytes from i on are the same as those "back" before them? At most 258.
u64 shot_same(u64 i, u64 back)
{
    if (back > i || back > 32768) return 0;
    u64 n = 0; while (n < 258 && i + n < shot_all && shot_raw[i + n] == shot_raw[i + n - back]) n++;
    return n;
}
// shot_part: a PNG is a row of parts: how long, the name, what's in it, a check sum. This puts the length and the sum to a part
// that begins at "from" and is finished. (The table makes the sum quick: a big picture has millions of bytes.)
void shot_part(u64 from, u64 *table)
{
    if (shot_size > shot_room) return;
    u64 n = shot_size - from - 8; u64 c = 0xffffffff;
    for (u64 i = 0; i < 4; i++) shot_out[from + i] = (u8)(n >> (24 - i * 8));
    for (u64 i = from + 4; i < shot_size; i++) c = table[(c ^ shot_out[i]) & 255] ^ c >> 8;
    shot_big(c ^ 0xffffffff);
}
// shot_name: begin a part.
u64 shot_name(u8 *name) { u64 from = shot_size; shot_big(0); for (u64 i = 0; i < 4; i++) shot_byte(name[i]); return from; }
// shot_squeeze: the dots, packed: what stands there already, one dot to the left or one line above, is only named. No byte needs
// more than 9 bits, and a name is shorter than the 4 bytes that it saves at least. That's why shot_png has room enough.
void shot_squeeze()
{
    u64 a = 1; u64 b = 0; shot_bits = 0; shot_count = 0; shot_byte(0x78); shot_byte(1); shot_put(3, 3);
    for (u64 i = 0; i < shot_all;) {
        u64 back = 3; u64 n = shot_same(i, 3); u64 up = shot_same(i, shot_wide * 3 + 1);
        if (up > n) { n = up; back = shot_wide * 3 + 1; }
        if (n < SHOT_LEAST) { n = 1; shot_letter(shot_raw[i]); } else shot_again(n, back);
        for (u64 j = i; j < i + n; j++) {
            a = a + shot_raw[j];
            if (a >= 65521) a = a - 65521;
            b = b + a;
            if (b >= 65521) b = b - 65521;
        }
        i = i + n;
    }
    shot_letter(256); if (shot_count) shot_put(0, 8 - shot_count);
    shot_big(b << 16 | a);
}
// shot_png: make the file out of the dots, in shot_out. 0 = not enough memory.
u64 shot_png()
{
    shot_room = shot_all + shot_all / 4 + 1000; shot_size = 0; shot_out = take(shot_room);
    u64 *table = (u64 *)take(2048); u64 good = shot_out && table;
    if (good) {
        for (u64 i = 0; i < 256; i++) {
            u64 c = i; for (u64 j = 0; j < 8; j++) { u64 low_ = c & 1; c = c >> 1; if (low_) c = c ^ 0xedb88320; }
            table[i] = c;
        }
        u8 *head = (u8 *)"\x89PNG\r\n\x1a\n"; for (u64 i = 0; i < 8; i++) shot_byte(head[i]);
        u64 from = shot_name((u8 *)"IHDR"); shot_big(shot_wide); shot_big(shot_high);
        // (8 bits for each colour, 2 = red, green, blue)
        shot_byte(8); shot_byte(2); shot_byte(0); shot_byte(0); shot_byte(0); shot_part(from, table);
        from = shot_name((u8 *)"IDAT"); shot_squeeze(); shot_part(from, table);
        from = shot_name((u8 *)"IEND"); shot_part(from, table); good = shot_size <= shot_room;
    }
    give((u8 *)table); return good;
}
// shot_write: onto the pendrive, under another name first. It's read back and compared, and only then it gets its real name. In
// small pieces, because after each one it listens whether the pendrive was pulled out: then Golem has to hear from us within 5
// seconds, and the room's last moment is worth more than this picture. 0 = it isn't there, and nothing of it stays.
u64 shot_write(u8 *path)
{
    u8 fresh[130]; fresh[0] = 0; add(fresh, path); add(fresh, (u8 *)".new"); delete(fresh);
    u64 f = open(fresh, 3, 1, 0); u8 size[8]; u64 good = f != 0;
    for (u64 at = 0; good && at < shot_size;) {
        u64 n = shot_size - at; if (n > 65536) n = 65536; put64((u64)size, n);
        good = !ask(f, 40, f, (u64)size, (u64)shot_out + at, 0, 0, 0) && get64((u64)size) == n; at = at + n;
        if (hurry_heard() || hurry_on()) good = 0;
    }
    if (f && ask(f, 80, f, 0, 0, 0, 0, 0)) good = 0;
    if (f) close(f);
    u8 *piece = take(65536); if (!piece) good = 0;
    if (good && pipe_read(fresh)) {
        good = pipe_all == shot_size;
        for (u64 at = 0; good && at < shot_size;) {
            u64 n = shot_size - at; if (n > 65536) n = 65536;
            good = pipe_get(piece, n) && same_bytes(piece, shot_out + at, n); at = at + n;
        }
        pipe_close(); fill(piece, 0, 65536);
    } else good = 0;
    give(piece); if (good) good = !exists(path) && rename(fresh, path);
    if (!good) delete(fresh); else ear_file((u8 *)"wrote", path, shot_size);
    return good;
}
// shot_names: where this one goes. The room's name may come out of a save, so only letters that a file's name can have go in.
u64 shot_names()
{
    u8 n[48]; u8 *r = may_name(); u64 k = 0;
    while (r[k] && k < 40) {
        u64 c = lower(r[k]); n[k] = r[k]; if (!((c >= 'a' && c <= 'z') || is_number(c) || c == '_')) n[k] = '-';
        k++;
    }
    n[k] = 0; if (!k) copy(n, (u8 *)"room", 5);
    u8 date[60]; date[0] = 0; add_date(date);
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\pictures"); if (two_find()) make_folder((u8 *)"2:\\mantle\\pictures");
    for (u64 i = 1; i < 10; i++) {
        u8 t[110]; t[0] = 0; add(t, n); add(t, (u8 *)"_"); add(t, date);
        if (i > 1) { add(t, (u8 *)"-"); add_number(t, i, 0); }
        add(t, (u8 *)".png"); if (!exists(path_both(shot_path, (u8 *)"pictures", t))) return 1;
    }
    return 0;
}
// shot_end: everything that held the picture is wiped, and given back.
void shot_end()
{
    if (shot_raw) fill(shot_raw, 0, shot_all);
    if (shot_out) fill(shot_out, 0, shot_room);
    give(shot_raw); give(shot_out); shot_raw = 0; shot_out = 0; shot_all = 0; shot_room = 0;
}
// shot_room_now: take the picture of the room that is here. It stands still, but isn't paused: its connections stay as they are,
// and only its time is stopped. 1 = it's on the pendrive, at shot_path.
u64 shot_room_now()
{
    if (!room_note || !room_at || spoiled) return 0;
    if (engine_on) time_stops();
    alarm_clock(180); shot_raw = 0; shot_out = 0; u64 good = 0;
    if (picture_look()) good = shot_picture(); else good = shot_letters();
    if (good) good = shot_png();
    if (good) good = shot_names() && shot_write(shot_path);
    shot_end(); if (good) heard_room((u8 *)"pictured");
    alarm_clock(60); if (engine_on) { time_goes_on(); note_(0x2010, chip(C_SHIFT)); }
    shot_last = ticks(); return good;
}
// shot_key: F7 was pressed in the room, and it's ours. A key that is held comes again and again: that's one picture, not a
// hundred.
// What came out of it stands on the line under the room, which isn't on the picture.
u8 shot_line[120];
void shot_key()
{
    if (!may_pictured()) return;
    if (shot_last && (ticks() - shot_last) / ticks_ms < SHOT_AGAIN) { shot_last = ticks(); return; }
    if (!shot_room_now()) { screen_line((u8 *)" NO PICTURE: the pendrive is full, or can't be written to"); return; }
    shot_line[0] = 0; add(shot_line, (u8 *)" picture: "); add(shot_line, shot_path); screen_line(shot_line);
}
