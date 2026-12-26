// lantern/search.c: the bar: a command line over the menu, and the needle that is its cursor
//
// Under the menu a thread is stretched, with a blinking cursor on it. Type anything, and the cursor becomes a needle: the thread goes through its eye, and it
// makes a stitch with every letter. It works like the command line of Minecraft: the menu stays where it is, and a small list above the bar shows what fits.
// Tab fills it in, faint words behind the needle say what comes next, up and down bring back older lines, and Enter does it. Short answers appear as lines
// above the bar and fade; long ones get a page. Golem does its own commands while Lantern stays open; Needle's, and your extensions, go to Needle and come back.

// ---- What can be found --------------------------------------------------------------------------------------------------------------------
// The pool: one text, a line for each thing. A command: cmd NAME | WHO DOES IT | WHAT COMES BEHIND IT | EXPLANATION. (Who: g = Golem, meanwhile Lantern
// stays open. c = Golem, but it needs the whole screen, so Lantern closes. n = Needle.) All other things are written like the menu: word WORD | WHAT |
// EXPLANATION. It's made when you open the bar for the first time, and again after Needle did something.
// piece_line: one line of a text.
void piece_line(u8 *to, u8 *p, u64 most) { u64 n = 0; while (*p && *p != '\n' && *p != 13) { if (n < most) { to[n] = *p; n++; } p++; } to[n] = 0; }
// has: is this in that text? Big and small letters are the same.
u64 has(u8 *t, u8 *what) { for (u64 i = 0; t[i]; i++) { u64 k = 0; while (what[k] && lower(t[i + k]) == lower(what[k])) k++; if (!what[k]) return 1; } return !what[0]; }
u64 begins(u8 *t, u8 *what) { u64 k = 0; while (what[k] && lower(t[k]) == lower(what[k])) k++; return !what[k]; }
u8 *pool; enum { POOL_ROOM = 60000 }; u64 pool_size;
void pool_text(u8 *t) { u64 n = length(t); if (pool_size + n + 10 > POOL_ROOM) return; copy(pool + pool_size, t, n + 1); pool_size = pool_size + n; }
void pool_line(u8 *word, u8 *does, u8 *says) { pool_text((u8 *)"word "); pool_text(word); pool_text((u8 *)" | "); pool_text(does); pool_text((u8 *)" | "); pool_text(says); pool_text((u8 *)"\n"); }
// pool_folder: the texts in a folder. Enter on one opens it in the editor.
void pool_folder(u8 *name)
{
    u64 f = open(name, 1, 0, 0); if (!f) return;
    if (!get_info(f) || !(get64((u64)info + 72) & 16)) { close(f); return; }
    while (next_in(f)) {
        u64 n = length(found); if (n < 3 || n > 60 || get64((u64)info + 72) & 16) continue;
        if (!same(found + n - 2, (u8 *)".c") && !same(found + n - 3, (u8 *)".md") && !(n > 4 && same(found + n - 4, (u8 *)".txt"))) continue;
        if (starts(found, (u8 *)"token")) continue;
        u8 p[200]; p[0] = 0; if (name[0] != '\\') { add(p, name); add(p, (u8 *)"\\"); } add(p, found); u8 d[220]; d[0] = 0; add(d, (u8 *)"!edit "); add(d, p); pool_line(found, d, p);
    }
    close(f);
}
void cmd(u8 *line) { pool_text((u8 *)"cmd "); pool_text(line); pool_text((u8 *)"\n"); }
void pool_commands()
{
    cmd((u8 *)"update | g | | fetch what is new, now"); cmd((u8 *)"task | c | | run Claude's next task, now"); cmd((u8 *)"check | g | | is everything fine with this PC?");
    cmd((u8 *)"report | g | WORDS | write something to Claude; it goes to golem-reports"); cmd((u8 *)"photo | c | | send a photo of this screen"); cmd((u8 *)"log | g | | what tasks and updates did, and when");
    cmd((u8 *)"net | g | [NAME] | try the internet, step by step"); cmd((u8 *)"auto | g | [on, off, now] | tasks and updates by themselves"); cmd((u8 *)"list | g | [FOLDER] | what is on the pendrive");
    cmd((u8 *)"show | g | FILE | read a file"); cmd((u8 *)"info | g | | versions, memory, screen, clock"); cmd((u8 *)"help | g | | all commands"); cmd((u8 *)"health | c | [test] | how healthy every part of this PC is");
    cmd((u8 *)"eye | c | | who talks to whom, what hangs on what"); cmd((u8 *)"spider | c | | it hunts the pointer. W A S D: run"); cmd((u8 *)"mantle | c | [room] | rooms"); cmd((u8 *)"restart | c | | start again"); cmd((u8 *)"off | c | | switch the laptop off");
    cmd((u8 *)"alert | l | WORDS | the spider brings these words"); cmd((u8 *)"needle | l | | Needle's own command screen, as it was before");
    cmd((u8 *)"edit | n | FILE [LINE] | open a text, or a new one"); cmd((u8 *)"files | n | [FOLDER] | the file manager"); cmd((u8 *)"build | n | [golem, needle, lantern, eye, spider, mantle] | your changed code runs");
    cmd((u8 *)"extensions | n | | your extensions, on and off"); cmd((u8 *)"menu | n | | Needle's menu"); cmd((u8 *)"settings | n | | Needle's settings");
    // Your extensions: every one that is switched on (it has an .efi) and is a command. Its first line says what it's for.
    u64 f = open((u8 *)"extensions", 1, 0, 0); if (!f) return;
    while (next_in(f)) {
        u64 n = length(found); if (n < 6 || n > 40 || !same(found + n - 4, (u8 *)".efi")) continue;
        u8 name[60]; copy(name, found, n - 4); name[n - 4] = 0; u8 p[100]; p[0] = 0; add(p, (u8 *)"extensions\\"); add(p, name); add(p, (u8 *)".c");
        u8 *t = read_file(p); if (!t) continue;
        if (has(t, (u8 *)"void extension(")) { u8 *q = t; while (*q && *q != ':' && *q != '\n') q++; if (*q == ':') q++; u8 b[200]; piece_of(b, q, 120); pool_text((u8 *)"cmd "); pool_text(name); pool_text((u8 *)" | n | [WORDS] | "); pool_text(b); pool_text((u8 *)"\n"); }
        give(t);
    }
    close(f);
}
u64 pool_make()
{
    if (!pool) pool = take(POOL_ROOM);
    if (!pool) return 0;
    if (pool_size) return 1;
    pool[0] = 0; pool_commands(); pool_text(menu_text); pool_text((u8 *)"\n");
    for (u64 p = 0; p < 2; p++) for (u64 i = 0; set_row(p, i); i++) { u8 d[24]; d[0] = 0; add(d, (u8 *)"="); add_number(d, p, 0); add(d, (u8 *)" "); add_number(d, i, 0); u8 w[24]; put_text(w, set_name, 20); pool_line(w, d, set_says); }
        pool_line((u8 *)"BLACK AND WHITE", (u8 *)"flip", (u8 *)"turn the paper over"); pool_line((u8 *)"NOTICE", (u8 *)"@notice", (u8 *)"only one leg, for small things"); pool_line((u8 *)"NEEDLE INFO", (u8 *)"!info", (u8 *)"the editor, the files, building, extensions");
    for (u64 p = 0; p < INFO_PAGES; p++) { u8 d[24]; d[0] = 0; add(d, (u8 *)"@info"); add_number(d, p, 0); pool_line(info_name(p), d, (u8 *)"a page of the info"); }
    pool_folder((u8 *)"\\"); for (u64 i = 0; i < PROGRAMS; i++) pool_folder(program(i));
    pool_folder((u8 *)"carapace"); pool_folder((u8 *)"drivers"); pool_folder((u8 *)"extensions"); pool_folder((u8 *)"notes"); pool_folder((u8 *)"mine"); return 1;
}

// ---- Looking ------------------------------------------------------------------------------------------------------------------------------
u64 searching;                                             // 1 = you are typing in the bar
u8 find[64]; u64 find_size;                                // what you typed

// bar_can: what the bar may run, from your lantern.txt: 0 = nothing, 1 = Golem's commands, 2 = Needle's too.
u64 bar_can() { for (u8 *p = menu_text; *p; p = line_after(p)) { u8 *w = word_here(p, (u8 *)"bar"); if (!w) continue; if (starts(w, (u8 *)"search")) return 0; if (starts(w, (u8 *)"golem")) return 1; return 2; } return 2; }

// THE LIST above the bar. For each row: what Tab fills in, what Enter does ("" = run it as a command), and the explanation.
enum { TIPS = 7, TIP_FILL = 0, TIP_DOES = 100, TIP_SAYS = 300, TIP_WIDE = 500 };
u8 *tips; u64 tip_count, tip_on;                           // tip_on: the one that Tab or Enter takes
u8 stem[64];                                               // what you typed yourself: the list stays the same while Tab goes through it
u64 tabbed;                                                // 1 = what stands in the bar was filled in by Tab
u8 *tip(u64 i, u64 what) { return tips + i * TIP_WIDE + what; }
void tip_put(u8 *fill_, u8 *does, u8 *says)
{
    if (tip_count >= TIPS) return;
    for (u64 i = 0; i < tip_count; i++) if (same(tip(i, TIP_FILL), fill_) || (does[0] && same(tip(i, TIP_DOES), does))) return;
    put_text(tip(tip_count, TIP_FILL), fill_, 60); put_text(tip(tip_count, TIP_DOES), does, 190); put_text(tip(tip_count, TIP_SAYS), says, 190); tip_count++;
}
// first_word: the first word of a line, in small letters. The answer: where the rest begins.
u64 first_word(u8 *line, u8 *w) { u64 n = 0; while (line[n] && line[n] != ' ' && n < 60) { w[n] = lower(line[n]); n++; } w[n] = 0; while (line[n] == ' ') n++; return n; }
// cmd_find: is this word a command? Then its three pieces are in cmd_who, cmd_args and cmd_says.
u8 cmd_who[8]; u8 cmd_args[80]; u8 cmd_says[200];
u64 cmd_read(u8 *w, u8 *name) { w = piece_of(name, w, 60); w = piece_of(cmd_who, w, 6); w = piece_of(cmd_args, w, 70); piece_of(cmd_says, w, 190); if (cmd_who[0] == 'l') return 1; if (cmd_who[0] == 'n') return bar_can() == 2; return bar_can() > 0; }
u64 cmd_find(u8 *word) { u8 name[64]; for (u8 *p = pool; *p; p = line_after(p)) { u8 *w = word_here(p, (u8 *)"cmd"); if (w && cmd_read(w, name) && same(name, word)) return 1; } cmd_who[0] = 0; cmd_args[0] = 0; return 0; }

// tips_make: the list for what you typed. Commands come first, then what begins with it, then what has it anywhere.
void tips_make()
{
    tip_count = 0; tip_on = 0; u8 w[64]; u64 rest = first_word(stem, w); u8 name[64]; u8 b[200]; u8 c[200]; u8 t[100]; if (!stem[0]) return;
    if (has(stem, (u8 *)" ")) {                            // a command, and something behind it: what could that be?
        u64 texts = same(w, (u8 *)"edit") || same(w, (u8 *)"show") || same(w, (u8 *)"report"); if (!cmd_find(w)) return;
        if (texts && stem[rest]) for (u64 round = 0; round < 2; round++) for (u8 *p = pool; *p; p = line_after(p)) {
            u8 *q = word_here(p, (u8 *)"word"); if (!q) continue;
            q = piece_of(name, q, 40); q = piece_of(b, q, 180); if (!starts(b, (u8 *)"!edit ")) continue;
            if ((!round && begins(name, stem + rest)) || (round && has(b + 6, stem + rest))) { t[0] = 0; add(t, w); add(t, (u8 *)" "); put_text(t + length(t), b + 6, 50); tip_put(t, (u8 *)"", cmd_says); }
        }
        if (!texts && cmd_args[0] == '[') for (u8 *p = cmd_args + 1; *p && *p != ']';) {      // [on, off, now]: these words
            u64 n = 0; while (*p && *p != ',' && *p != ']' && n < 30) { name[n] = *p; n++; p++; } name[n] = 0; while (*p == ',' || *p == ' ') p++;
            if (name[0] >= 'a' && name[0] <= 'z' && begins(name, stem + rest)) { t[0] = 0; add(t, w); add(t, (u8 *)" "); add(t, name); tip_put(t, (u8 *)"", cmd_says); }
        }
        return;
    }
    for (u8 *p = pool; *p; p = line_after(p)) { u8 *q = word_here(p, (u8 *)"cmd"); if (q && cmd_read(q, name) && begins(name, stem)) tip_put(name, (u8 *)"", cmd_says); }
    u64 tip_count_before = 0;                              // (the explanations are only looked through if no name fits)
    for (u64 round = 0; round < 3; round++) { if (round == 2) tip_count_before = tip_count; for (u8 *p = pool; *p && tip_count < TIPS; p = line_after(p)) {
        u8 *q = word_here(p, (u8 *)"word"); if (!q) continue;
        q = piece_of(name, q, 40); q = piece_of(b, q, 180); piece_of(c, q, 180);
        if ((!round && begins(name, stem)) || (round == 1 && has(name, stem)) || (round == 2 && !tip_count_before && has(c, stem))) { for (u64 k = 0; name[k]; k++) name[k] = lower(name[k]); if (b[0] != '!' || bar_can() == 2) tip_put(name, b, c); }
    } }
}

// OLDER LINES: the same 16 that Golem and Needle keep on the desk ("history", golem/screen.c). They're also in a file, so they're there after a restart.
u64 older;                                                 // 0 = the line you're typing, 1 = the last one, and so on
u8 *older_file() { return (u8 *)"lantern\\lines.txt"; }
void older_read()
{
    if (!history || history[0]) return;
    u8 *t = read_file(older_file()); u8 *p = t; for (u64 i = 0; p && *p && i < 16; i++) { piece_line(history + i * 256, p, 250); p = line_after(p); } give(t);
}
void older_add(u8 *line)
{
    if (!history || !line[0]) return;
    if (!same(line, history)) { copy(history + 256, history, 3840); put_text(history, line, 250); }
    u8 *t = take(4400); if (!t) return;
    for (u64 i = 0; i < 16 && history[i * 256]; i++) { add(t, history + i * 256); add(t, (u8 *)"\n"); } write_file(older_file(), t, length(t)); give(t);
}

// ---- The bar, and the needle --------------------------------------------------------------------------------------------------------------
enum { BAR_WIDE = 60 };                                    // so many letters
u64 bar_x() { return (columns - BAR_WIDE) / 2; }
u64 needle_part;                                           // 0 = a blinking block, 256 = a needle
u64 needle_x;                                              // where it is, in 16ths of a dot
u64 stitch;                                                // thousandths of a second left of the stitch it's making
u64 pluck;                                                 // the thread was plucked: it swings, less and less
u64 bar_left() { u64 left = 0; if (screen_wide > columns * 8) left = (screen_wide - columns * 8) / 2; return (left + bar_x() * 8) / pair - left_ / pair; }
void bar_text()
{
    u64 w = BAR_WIDE; if (searching && needle_part) w = find_size + 1; put_at(bar_x(), bar_row, find, w, BRIGHT);      // (while the needle is there, only the letters: else its middle is wiped out)
    if (!searching || needle_part < 256 || find_size + 14 > BAR_WIDE) return;
    // Behind the needle, faint: what comes next. First the rest of the word that Tab would fill in, then what the command wants to know.
    u8 t[100]; t[0] = ' '; t[1] = 0; u8 word_[64]; u64 rest = first_word(find, word_);
    if (tip_count && !tabbed && begins(tip(tip_on, TIP_FILL), find)) add(t, tip(tip_on, TIP_FILL) + find_size);
    else if (cmd_find(word_) && !find[rest]) add(t, cmd_args);
    thin = 1; put_at(bar_x() + find_size + 8, bar_row, t, BAR_WIDE - find_size - 8, BRIGHT); thin = 0;
}
u64 bar_again;                                             // 1 = write them after this picture
u64 bar_wiped;                                             // the needle passed over the letters: write them again when it stands
// bar_draw: the thread, and the cursor. "ms": how long since the last picture. "on_": is there a bar on this page?
u64 bar_draw(u64 ms, u64 on_)
{
    u64 want = searching * 256; u64 step = ms * 256 / 420 + 1; if (!on_) { needle_part = 0; return 0; }
    if (needle_part < want) { needle_part = needle_part + step; if (needle_part > want) needle_part = want; } else if (needle_part > want) { if (needle_part > step) needle_part = needle_part - step; else needle_part = 0; }
    if (stitch > ms) stitch = stitch - ms; else stitch = 0;
    if (pluck > ms) pluck = pluck - ms; else pluck = 0;
    u64 left = bar_left(); u64 end = left + BAR_WIDE * 8 / pair; u64 to = (left + (find_size * 8 + 46) / pair) * 16; if (!searching) to = (left + 4) * 16;
    if (!needle_x) needle_x = to;
    if (searching && needle_x < to && needle_part == 256) { needle_x = to; bar_wiped = 2; }       // (it never glides over what you typed)
    needle_x = nearer(needle_x, to); if (needle_x + 80 < to || needle_x > to + 80 || needle_part != want) bar_wiped = 1; else if (bar_wiped) { bar_wiped--; bar_again = !bar_wiped; } u64 x0 = needle_x / 16; u64 down = 0; if (stitch) down = (wave(stitch * 512 / 180) * 9) >> 8;
    u64 e = eases[needle_part * 4];                        // 0 to 4096
    // The thread. Before the needle it hangs a little and goes up into the eye; behind it, it lies straight. A pluck makes it swing.
    u64 hole = x0; if (needle_part > 200) hole = x0 + 13;       // (where the thread ends: in the needle's eye)
    for (u64 x = left; x < end; x++) {
        u64 y = bar_base * 16; u64 swing = 0; if (pluck) swing = less(wave((x - left) * 512 / (end - left)) * wave(pluck * 14), 9); swing = less(swing * pluck, 10);
        if (x < hole && x + 44 > hole && hole > left + 40) { u64 part = (x + 44 - hole) * 1024 / 44; u64 up = part * part / 1024; y = y - less((e * up * 30) >> 10, 12) * 16; }
        y = y + less(swing * 10, 4); if (x < hole || x % 3 == 0) dot(x, y >> 4);
    }
    if (!searching && !needle_part && time_ % 1100 > 600) return pluck != 0;           // it blinks
    for (u64 n = 0; n < 160; n++) {
        u64 bx = x0 + n % 8; u64 by = bar_base - 18 + n / 8 % 16;                       // its place in the block
        u64 r = n / 4; u64 side = n % 4; u64 nx = x0 + 6 + (38 - r) / 5; u64 ny = bar_base - 36 + r + down;      // its place in the needle: it leans a little, the point is below
        if (r < 2) nx = nx + 1 + side % 2; else if (r < 11) { if (side > 1) nx = nx + 3; if (r == 10) nx = nx + side; } else if (r < 32) nx = nx + side % 3; else if (r < 37) nx = nx + side % 2;
        dot(less(bx * (4096 - e) + nx * e, 12), less(by * (4096 - e) + ny * e, 12));
    }
    return stitch || pluck || (needle_part != want);
}
