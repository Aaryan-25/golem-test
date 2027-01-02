// mantle/walls/asked.c: the hatch in the second wall, from Golem's side: each question is looked at, and answered
//
// mantle/walls/hatch.c says what the hatch is. Here stands the clerk of the big side, who can reach everything. So he has one
// rule: WHOEVER ASKS MAY BE A MANTLE THAT WAS TRICKED. What comes through the hatch is copied or counted first and looked at
// after that; nothing that comes through is ever taken for a place in memory, for a place to jump to, or for a size that is
// believed. What he needs to know himself (where the room's memory lies, which files are open, what the room may do) he has from
// his own shared variables, which the small room can't see, and from his own copy of the places in the room's note
// (second_right, mantle/walls/second.c).

u64 asked_wrong;                                           // how many questions were refused, because something in them was wrong
// asked_eye: a line for Eye. Three texts, each at its place and no longer than its room, and only letters that can't spoil the
// record.
void asked_eye(u64 kind, u64 port, u64 size)
{
    if (kind) { heard_noise(); return; }
    u8 did[24]; u8 name[60]; ear_text(did, box_bytes(), 15); ear_text(name, box_bytes() + 64, 50);
    for (u64 i = 0; did[i]; i++) if (!(did[i] == ' ' || (did[i] >= 'a' && did[i] <= 'z'))) did[i] = '?';
    heard_place(did, name, port & 0xffff, size);
}
// asked_text: letters for the screen, all of them inside of it. 1000 = only the cursor, 1001 = may it blink, 1002 = empty the
// screen.
void asked_text(u64 n, u64 where_, u64 c)
{
    if (n == 1002) { color(NORMAL); clear(); return; }
    if (n == 1001) { ask(screen, 64, screen, where_ & 1, 0, 0, 0, 0); return; }
    u64 x = where_ & 0xffffffff; u64 y = where_ >> 32; if (x >= columns || y >= rows) { asked_wrong++; return; }
    if (n == 1000) { cursor(x, y); return; }
    if (n > 200 || (c != NORMAL && c != BRIGHT && c != TURNED) || n > columns - x) { asked_wrong++; return; }
    u8 t[204]; copy(t, box_bytes(), n); for (u64 i = 0; i < n; i++) if (t[i] < 32) t[i] = '.';
    cursor(x, y); color(c); show_n(t, n); if (c != NORMAL) color(NORMAL);
}
// asked_drive: is this a big disk of the room's, and has it this many pieces?
u64 asked_drive(u64 d) { return d < NO_DRIVE && drive_(d, D_AT) && drive_big(d); }

// WAYS OUT. Only the small side knows what the keys mean. But F12, a held Esc, and a pulled pendrive must always work, also if
// that Mantle was tricked. So the big side remembers what it handed out: if the rounds aren't over soon after that, it ends them
// itself (second_goes). And F5, F7, F9 and F10 only count if they were really pressed.
// (What it remembers: mantle/walls/hatch.c.)
// asked_sees: this key goes to the small side.
void asked_sees(u64 k)
{
    u64 t = ticks(); asked_last = t; if (k == ESC && !play) {
        if (t - asked_esc_last > 120 * ticks_ms) asked_esc = 0;
        asked_esc++; asked_esc_last = t; if (asked_esc > 20) k = HELD;
    }
    if (k == F7 && !may_pictured()) return;                // (then it's the room's)
    if (k != F5 && k != F7 && k != F9 && k != F10 && k != F12 && k != HELD && k != HURRY) return;
    asked_key = k; if (!asked_out) asked_out = t;
}
// hatch_does: the question that lies in the box. Its numbers are taken out once, and after that only these are looked at.
void hatch_does()
{
    u64 what = get64(hatch_box + BOX_WHAT); u64 a = get64(hatch_box + BOX_A); u64 b = get64(hatch_box + BOX_B);
    u64 c = get64(hatch_box + BOX_C); u64 r = 0; u64 more = hatch_box + BOX_MORE;
    if (what < ASK_KINDS) hatch_asked[what] = hatch_asked[what] + 1;
    if (what == ASK_MOMENT) { if (a > 10) a = 10; if (a) pause(a); }
    else if (what == ASK_KEY) { r = key_now(); asked_sees(r); put64(more, play_x); put64(more + 8, play_y); }
    else if (what == ASK_STATE) {
        if (a) r = play_over(); else r = hurry_now();
        if (r && a) asked_sees(HELD); else if (r) asked_sees(HURRY);
    }
    else if (what == ASK_MOUSE) {
        if (a < 5) r = mouse_hand(a);
        put64(more, hand_x); put64(more + 8, hand_y); put64(more + 16, hand_buttons);
    }
    else if (what == ASK_TIME) {
        u8 t[60]; fill(t, 0, 60); if (a) add_date(t); else if (!may_not_date()) r = time_reads(t); copy(box_bytes(), t, 48);
    }
    // (only from our own buffer, whose place and size this side knows; picture_hand looks at the rest)
    else if (what == ASK_SHOW) { if (!picture_hand(a & 0xffffffff, a >> 32, b & 0xffffffff, b >> 32, c)) asked_wrong++; }
    else if (what == ASK_TEXT) asked_text(a, b, c);
    // The first wall. Each of these works out by itself what belongs there.
    else if (what == ASK_OUTSIDE) r = outside(a, b);
    else if (what == ASK_STEPPED) outside_over();
    else if (what == ASK_PICTURE_WALL) picture_wall();
    else if (what == ASK_PICTURE_PAGE) r = picture_shows(a);
    else if (what == ASK_LEND) r = picture_lends(a);
    else if (what == ASK_HIDE) { if (a < PCI_MANY) pci_hide(a); else asked_wrong++; }
    // (which pages of the picture did the room write on? One bit for each; the place behind the last one is looked at in there)
    else if (what == ASK_WROTE) {
        r = wall_wrote(a, b); fill(box_bytes(), 0, 512);
        if (r) for (u64 i = a; i < b; i++) if (picture_wrote[i]) box_bytes()[i / 8] = box_bytes()[i / 8] | (u8)(1 << i % 8);
    }
    // Big disks: a drive, and the number of a piece or of a box.
    else if (what == ASK_CHUNK) {
        if (asked_drive(a) && b < big_chunks(drive_(a, D_SIZE))) { if (c > big_turn) big_turn = c; r = big_box(a, b) != 0; }
        else asked_wrong++;
    }
    else if (what == ASK_AWAY) { if (asked_drive(a) && b < drive_(a, D_BOXES)) r = big_put_away(a, b); else asked_wrong++; }
    else if (what == ASK_ONLINE) r = asked_online(a);
    else if (what == ASK_SEND) r = asked_sends(a);
    else if (what == ASK_NEXT) r = asked_next();
    else if (what == ASK_LOG) { if (may_internet()) log_writes(); }
    else if (what == ASK_EYE) asked_eye(a, b, c);
    else if (what == ASK_TONE) r = speaker_tells(a);
    // (sound: only so many bytes, and whole moments. Any bytes at all may be played)
    else if (what == ASK_VOICE) {
        if (a > TUNE_MOST * 4 || a & 3) asked_wrong++; else { copy(tune_box, box_bytes(), a); r = tune_gives(a); }
    }
    else asked_wrong++;
    put64(more + 24, wall_kind); put64(more + 32, wall_bank); put64(more + 40, wall_open);
    put64(hatch_box + BOX_ANSWER, r);
}
