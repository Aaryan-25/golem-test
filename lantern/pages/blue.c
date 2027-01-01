// lantern/pages/blue.c: the page BLUETOOTH: your headphones, and everything that is around. Made like the page WI-FI (lantern/pages/air.c).
//
// His words, 26 Dec 2026: "do bluetooth the same way it is for wifi. Dedicated proper space". SIMPLE TRICK, BLUETOOTH opens it,
// or just type:
// blue
// Lantern has no radio of its own. Golem does the work (drivers/blue/), with the same commands you can type: blue list, blue pair
// NAME, blue tone, blue forget. What blue list shows is taken apart here, line by line: a name, what it is, its address, how
// loud.
// Golem only talks to headphones and loudspeakers. Whatever else is around stands here too, but can't be chosen.
// While a task presses the keys, the lines are called "device 1", "device 2": names tell whose things are near.
enum { PANEL_BLUE = 6, BLUE_MOST = 40, BLUE_NAME = 64, BLUE_WHAT = 32, BLUE_EACH = 104, BLUE_KEPT = 4 };
// what was heard: for each its name (64 letters), what it is (32), and how much was lost on the way (at 96; 0 = it didn't say)
u8 *blue_all; u64 blue_many;
u8 blue_mine[256]; u64 blue_mine_many;                     // the names of the headphones that are paired
u64 blue_drops;                                            // 1 = "forget them?" was asked
u64 blue_heard;                                            // 1 = it has listened since this page opened

// blue_kept: which headphones are paired? Golem keeps them in a file with their secrets (drivers/blue/pipes.c: four of 64 bytes,
// 24 "in use", 25 the name). Only the names are taken out, and the rest is wiped from memory at once. (A task can't read that
// file.)
void blue_kept()
{
    blue_mine_many = 0; u8 *t = read_file((u8 *)"golem\\token-blue.txt"); u64 n = file_size; if (!t) return;
    for (u64 i = 0; n == 256 && i < BLUE_KEPT; i++) {
        u8 *k = t + i * 64; if (k[24] != 1) continue;
        put_text(blue_mine + blue_mine_many * 64, k + 25, 38); blue_mine_many++;
    }
    fill(t, 0, n); give(t);
}
// blue_is_mine: is one with this name paired?
u64 blue_is_mine(u8 *name)
{
    for (u64 i = 0; i < blue_mine_many; i++) if (name[0] && same(blue_mine + i * 64, name)) return 1;
    return 0;
}
// blue_sounds: does it say of itself that it makes sound?
u64 blue_sounds(u8 *what)
{
    return starts(what, (u8 *)"headphones") || same(what, (u8 *)"loudspeaker") || same(what, (u8 *)"car");
}
// blue_take: one line of blue list: "  NAME      WHAT IT IS      aa:bb:cc:dd:ee:ff  -61 dB". The names begin at 2, what it is at
// 35. (A name longer than its column pushes the rest to the right: then only a space is between the two, and what it is stays
//     unknown.)
void blue_take(u8 *l, u64 n)
{
    // the address: the first place with five : in a row, two letters apart
    u64 a = 0; for (u64 i = 4; i + 15 < n && !a; i++) {
        u64 k = 0; while (k < 5 && l[i + 2 + k * 3] == ':') k++;
        if (k == 5) a = i;
    }
    if (!a || blue_many >= BLUE_MOST) return;
    u8 *b = blue_all + blue_many * BLUE_EACH; fill(b, 0, BLUE_EACH); u64 e = a; while (e > 2 && l[e - 1] == ' ') e--;
    u64 cut = e;
    if (l[34] == ' ' && a == 64) {
        cut = 34; u64 k = 0;
        while (35 + k < e && k < BLUE_WHAT - 1) {
            b[BLUE_NAME + k] = l[35 + k]; k++;
        }
    }
    // (a long name: is one of the kinds we can talk to at the end?)
    else for (u64 w = 0; w < 3; w++) {
        u8 *t = (u8 *)" headphones with microphone"; if (w == 1) t = (u8 *)" headphones";
        if (w == 2) t = (u8 *)" loudspeaker";
        u64 k = length(t); if (cut != e || e < k + 2 || !same_bytes(l + e - k, t, k)) continue;
        copy(b + BLUE_NAME, t + 1, k); cut = e - k;
    }
    while (cut > 2 && l[cut - 1] == ' ') cut--;
    for (u64 k = 0; 2 + k < cut && k < BLUE_NAME - 1; k++) b[k] = l[2 + k];
    u64 loud = 0; for (u64 i = a + 17; i < n; i++) if (is_number(l[i])) loud = loud * 10 + l[i] - '0';
    b[96] = (u8)loud; if (same(b, (u8 *)"(has no name)") || starts(b, (u8 *)"(name")) b[0] = 0;
    if (!blue_is_mine(b)) blue_many++;                     // (the paired ones have a line of their own already)
}
// blue_row: line i of the page: first your headphones, then what was heard, then what can be done.
u64 blue_row(u64 i)
{
    u8 name[70]; u8 t[200]; name[0] = 0; t[0] = 0; u8 *does = (u8 *)"%blue"; if (i < blue_mine_many + blue_many) {
        u64 mine = i < blue_mine_many; u8 *b = blue_all + (i - blue_mine_many) * BLUE_EACH; u8 *says = (u8 *)"";
        if (play) { add(name, (u8 *)"device "); add_number(name, i + 1, 0); }
        else if (mine) put_text(name, blue_mine + i * 64, 40); else put_text(name, b, 40);
        if (!name[0]) add(name, (u8 *)"(no name)");
        if (mine) {
            add(t, (u8 *)"paired"); says = (u8 *)"Enter: a tone in them     Delete: forget them";
            if (blue_drops && i == line_on) says = (u8 *)"Forget all paired headphones?   y: yes     n: no";
        } else {
            add(t, b + BLUE_NAME); if (!t[0]) add(t, (u8 *)"doesn't say what it is");
            while (length(t) < 30) add(t, (u8 *)" ");
            if (b[96]) add(t, air_loud(b[96])); says = (u8 *)"Golem can only talk to headphones and loudspeakers";
            if (blue_sounds(b + BLUE_NAME)) says = (u8 *)"Enter: pair them";
        }
        row_put(name, t, says, does); return 1;
    }
    if (i == blue_mine_many + blue_many) {
        row_put((u8 *)"Look for devices", (u8 *)"Enter: listen",
            (u8 *)"about twenty seconds. Headphones only answer while they blink, a phone only while its Bluetooth page is open", does);
        return 1;
    }
    return 0;
}
// blue_golem: let Golem do this order. What it says is kept for a moment: "last" gets its last line, and the lines of a list are
// taken apart. 1 = Lantern has to close now.
u64 blue_golem(u8 *order_, u8 *meanwhile, u8 *last)
{
    copy(desk + DESK_LINE, order_, length(order_) + 1); trouble[0] = 0; last[0] = 0; u64 lists = same(order_, (u8 *)"blue list");
    say(rows - 2, (u8 *)"", ink_plain()); say(rows - 1, meanwhile, ink_plain()); u64 r = golem_call(1); page_load(desk);
    if (lists) blue_many = 0;
    for (u64 p = 0; read_text && p < read_size;) {
        u64 n = 0; while (p + n < read_size && read_text[p + n] != '\n') n++;
        u64 was = blue_many; if (lists) blue_take(read_text + p, n);
        if (n && blue_many == was) { u8 *q = read_text + p; while (*q == ' ') q++; piece_line(last, q, 180); }
        p = p + n + 1;
    }
    read_text = 0; if (r & 2) wipe();
    if (r & 4) { lantern_says(7); return 1; }              // (7: WANTS_AGAIN)
    return 0;
}
// blue_listens: who is around?
u64 blue_listens()
{
    u8 last[200]; if (blue_golem((u8 *)"blue list", (u8 *)"Listening for devices. About twenty seconds ...", last)) return 1;
    blue_heard = 1; line_on = 0; if (blue_many) air_tell((u8 *)""); else air_tell(last); say_all(); return 0;
}
// open_blue: the page. Nothing paired yet: then it listens right away.
u64 open_blue()
{
    look_keep(); if (!blue_all) blue_all = take(BLUE_MOST * BLUE_EACH);
    if (!blue_all || !get64((u64)desk + DESK_CALL)) {
        air_tell((u8 *)"this needs more memory, or a newer Golem: update"); say_all();
        return 0;
    }
    blue_drops = 0; blue_kept(); open_panel(PANEL_BLUE, 0); if (!blue_mine_many) return blue_listens();
    return 0;
}
// blue_pairs: get to know the headphones on this line.
u64 blue_pairs()
{
    u8 *b = blue_all + (line_on - blue_mine_many) * BLUE_EACH; u8 l[90]; u8 last[200]; l[0] = 0; add(l, (u8 *)"blue pair ");
    put_text(l + length(l), b, BLUE_NAME);
    if (blue_golem(l, (u8 *)"Pairing. Keep them blinking. About half a minute ...", last)) return 1;
    u64 was = blue_mine_many; blue_kept();
    if (starts(last, (u8 *)"Paired")) put_text(last, (u8 *)"Paired. Enter: a tone in them.", 60);
    if (blue_mine_many != was) { blue_many = 0; line_on = 0; }        // (they have a line on top now)
    air_tell(last); say_all(); return 0;
}
// blue_key: a key on this page. 1 = Lantern has to close now.
u64 blue_key(u64 k)
{
    u64 all = set_count(4); u8 last[200]; if (blue_drops) {
        blue_drops = 0; if (lower(k) != 'y') { say_all(); return 0; }
        if (blue_golem((u8 *)"blue forget", (u8 *)"one moment ...", last)) return 1;
        blue_kept(); line_on = 0; air_tell((u8 *)"Forgotten."); say_all(); return 0;
    }
    if (k == ESC || k == 8 || k == LEFT) { open_home((u8 *)"%blue"); return 0; }
    if (k == UP) { if (line_on) line_on--; else line_on = all - 1; }
    if (k == DOWN) { line_on++; if (line_on >= all) line_on = 0; }
    if (k == DELETE && line_on < blue_mine_many) blue_drops = 1;
    if (k == 13 || k == RIGHT) {
        if (line_on + 1 == all) return blue_listens();
        if (line_on < blue_mine_many) {
            if (blue_golem((u8 *)"blue tone", (u8 *)"Calling them. About ten seconds ...     Esc: stop", last)) return 1;
            air_tell(last);
        }
        else if (blue_sounds(blue_all + (line_on - blue_mine_many) * BLUE_EACH + BLUE_NAME)) return blue_pairs();
        else air_tell((u8 *)"Golem can only talk to headphones and loudspeakers.");
    }
    say_all(); return 0;
}
