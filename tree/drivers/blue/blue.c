// drivers/blue/blue.c: who is around, and the command blue
// (It belongs to drivers/blue/talk.c, which says what all of it is about.)

// ---- Who is around?

// Everyone we heard: 0 the address (last byte first), 6 low energy, 7 how quiet (dB below 0; 255 = not known), 8 what it is
// (three bytes), 11 and 12 how to call it quickly, 16 its name.
enum { B_EACH = 96, B_MOST = 64, B_NAME = 60 };
u8 *bl_all; u64 bl_many;
// bl_one: the place of the one with this address. New ones get a new place. 0 = the list is full.
u8 *bl_one(u8 *address, u64 low)
{
    for (u64 i = 0; i < bl_many; i++) if (same_bytes(bl_all + i * B_EACH, address, 6)) return bl_all + i * B_EACH;
    if (bl_many == B_MOST) return 0;
    u8 *b = bl_all + bl_many * B_EACH; bl_many++; fill(b, 0, B_EACH); copy(b, address, 6); b[6] = (u8)low; b[7] = 255; return b;
}
// bl_loud: how loud it is: a number below zero, which one byte holds as 256 less. We keep it without the minus. (127 means "not
// known".)
void bl_loud(u8 *b, u64 c) { if (c > 127) b[7] = (u8)(256 - c); }
// bl_named: keep a device's name. Signs that can't be shown become ?.
void bl_named(u8 *b, u8 *name, u64 n)
{
    if (n > B_NAME) n = B_NAME; fill(b + 16, 0, B_NAME + 1);
    for (u64 i = 0; i < n && name[i]; i++) { if (name[i] < 32 || name[i] > 126) b[16 + i] = '?'; else b[16 + i] = name[i]; }
}
// bl_leaflet: things tell about themselves in small notes: length, kind, content. Kind 9 is the whole name, 8 a shortened one.
void bl_leaflet(u8 *b, u8 *p, u64 n)
{
    u64 at = 0;
    while (at + 1 < n && p[at]) {
        u64 size = p[at]; if (at + 1 + size > n) return;
        if (p[at + 1] == 9 || (p[at + 1] == 8 && !b[16])) bl_named(b, p + at + 2, size - 1); at = at + 1 + size;
    }
}
// bl_heard: is the news in bl_e about somebody? 2: an ordinary answer. 0x22: with the loudness. 0x2f: with a leaflet too. 0x3e: a
// call from a low-energy thing.
void bl_heard()
{
    u64 k = bl_e[0]; u64 end = 2 + (u64)bl_e[1]; u64 many = bl_e[2]; u64 at = 3; if (!bl_all) return;
    if (k == 2 || k == 0x22 || k == 0x2f) {
        u64 each = 14; if (k == 0x22 && many && end - 3 == many * 15) each = 15;      // (some chips send one byte more)
        u64 extra = 0; if (k == 2 || each == 15) extra = 1;
        for (u64 i = 0; i < many && at + each <= end; i++) {
            u8 *p = bl_e + at; u8 *b = bl_one(p, 0); at = at + each; if (!b) return;
            b[6] = 0; b[11] = p[6]; copy(b + 8, p + 8 + extra, 3); copy(b + 12, p + 11 + extra, 2);
            if (k != 2) bl_loud(b, p[13 + extra]);
            if (k == 0x2f) { bl_leaflet(b, bl_e + at, end - at); return; }
        }
    }
    // (here the first byte says which kind of low-energy news it is; how many follow is the second)
    if (k == 0x3e && many == 2) {
        many = bl_e[3]; at = 4;
        for (u64 i = 0; i < many && at + 10 <= end; i++) {
            u64 n = bl_e[at + 8]; if (at + 10 + n > end) return;
            u8 *b = bl_one(bl_e + at + 2, 1); if (!b) return;
            bl_leaflet(b, bl_e + at + 9, n); bl_loud(b, bl_e[at + 9 + n]); at = at + 10 + n;
        }
    }
}
// bl_word: what it is, in words. Things tell it with a number: five bits for the big group, six for what exactly.
u8 *bl_word(u8 *b)
{
    u64 big = b[9] & 31; u64 small = b[8] >> 2;
    if (b[6]) return (u8 *)"low energy";
    if (big == 1) { if (small == 3) return (u8 *)"laptop"; return (u8 *)"computer"; }
    if (big == 2) return (u8 *)"phone"; if (big == 3) return (u8 *)"network box";
    if (big == 4) {
        if (small == 1 || small == 2) return (u8 *)"headphones with microphone"; if (small == 6) return (u8 *)"headphones";
        if (small == 5) return (u8 *)"loudspeaker"; if (small == 4) return (u8 *)"microphone";
        if (small == 8) return (u8 *)"car"; if (small == 9 || small == 14 || small == 15) return (u8 *)"television";
        return (u8 *)"something with sound or pictures";
    }
    if (big == 5) {
        if (small >> 4 == 1) return (u8 *)"keyboard"; if (small >> 4 == 2) return (u8 *)"mouse";
        if (small >> 4 == 3) return (u8 *)"keyboard with mouse"; return (u8 *)"game controller or remote";
    }
    if (big == 6) {
        if (small & 32) return (u8 *)"printer"; if (small & 16) return (u8 *)"scanner"; if (small & 8) return (u8 *)"camera";
        return (u8 *)"screen";
    }
    if (big == 7) { if (small == 1) return (u8 *)"watch"; return (u8 *)"something to wear"; }
    if (big == 8) return (u8 *)"toy"; if (big == 9) return (u8 *)"for health"; return (u8 *)"doesn't say what it is";
}
// bl_wait: wait for one kind of news. If "who" is given, it has to be about that one (its address stands behind the first byte).
u64 bl_wait(u64 kind, u8 *who, u64 most)
{
    alarm_set(most); while (bl_news()) { if (bl_e[0] == kind && (!who || same_bytes(bl_e + 3, who, 6))) return 1; bl_heard(); }
    return 0;
}
// bl_call_out: "who is there?", for ten seconds. Only things that want to be found answer: headphones while they're being paired,
// a phone while its Bluetooth page is open.
u64 bl_call_out()
{
    // we want to hear all of this news
    u8 q[16]; put32((u64)q, 0xfffbffff); put32((u64)q + 4, 0x3dbff807); if (!bl_do(0x0c01, q, 8)) return 0;
    q[0] = 2; bl_do(0x0c45, q, 1);                         // with loudness and leaflet, if it can
    // the call for everyone; 8 times 1.28 seconds; as many as there are
    q[0] = 0x33; q[1] = 0x8b; q[2] = 0x9e; q[3] = 8; q[4] = 0; if (!bl_ask(0x0401, q, 5, BL_BEGUN, 0, 2000)) return 0;
    if (!bl_wait(1, 0, 14000)) { u8 *why = bl_why; bl_do(0x0402, q, 0); bl_why = why; return 0; }
    // Those without a name are asked for it, one after another. Six at most: each one can take five seconds when it has gone.
    u64 asked = 0;
    for (u64 i = 0; i < bl_many && asked < 6; i++) {
        u8 *b = bl_all + i * B_EACH; if (b[16] || b[6]) continue;
        asked++; copy(q, b, 6); q[6] = b[11]; q[7] = 0; q[8] = b[12]; q[9] = (u8)(b[13] | 128);
        if (!bl_ask(0x0419, q, 10, BL_BEGUN, 0, 2000)) continue;
        // no answer: never mind
        if (bl_wait(7, b, 7000)) { if (!bl_e[2]) bl_named(b, bl_e + 9, (u64)bl_e[1] - 7); } else bl_do(0x041a, b, 6);
    }
    return 1;
}
// bl_listen_low: low-energy things (watches, tags, newer headphones) call out by themselves. Listen for five seconds, and ask
// each for its leaflet.
u64 bl_listen_low()
{
    u8 q[8]; q[0] = 1; q[1] = 0; bl_do(0x0c6d, q, 2);      // we understand low energy
    q[0] = 1; q[1] = 16; q[2] = 0; q[3] = 16; q[4] = 0; q[5] = 0; q[6] = 0; if (!bl_do(0x200b, q, 7)) return 0;
    q[0] = 1; q[1] = 1; if (!bl_do(0x200c, q, 2)) return 0;      // go, and tell each one only once
    alarm_set(5000); while (bl_news()) bl_heard();
    q[0] = 0; q[1] = 0; return bl_do(0x200c, q, 2);
}
// bl_show_all: the loudest first. In a report the names and the last half of the addresses stay out. Low-energy things without a
// name are only counted: there are often dozens.
void bl_show_all()
{
    u8 told[B_MOST]; fill(told, 0, B_MOST); u64 shown = 0; u64 nameless = 0;
    while (1) {
        u64 best = bl_many;
        for (u64 i = 0; i < bl_many; i++) if (!told[i]
            && (best == bl_many || bl_all[i * B_EACH + 7] < bl_all[best * B_EACH + 7])) best = i;
        if (best == bl_many) break;
        u8 *b = bl_all + best * B_EACH; told[best] = 1; if (b[6] && !b[16]) { nameless++; continue; }
        u8 t[200]; t[0] = 0; add(t, (u8 *)"  "); shown++;
        if (!b[16]) add(t, (u8 *)"(has no name)"); else if (record) add(t, (u8 *)"(name left out)"); else add(t, b + 16);
        while (length(t) < 34) add(t, (u8 *)" ");
        add(t, (u8 *)" "); add(t, bl_word(b)); while (length(t) < 63) add(t, (u8 *)" ");
        add(t, (u8 *)" "); bl_add_address(t, b);
        if (b[7] != 255) { add(t, (u8 *)"  -"); add_number(t, b[7], 0); add(t, (u8 *)" dB"); }
        show_line(t);
    }
    if (!shown) show_line((u8 *)"  Nobody with a name answered. Headphones only answer while they're being paired; a phone only while its Bluetooth page is open.");
    if (nameless) { show((u8 *)"  and "); show_number(nameless); show_line((u8 *)" low-energy things without a name"); }
}

// ---- The command

// blue_list: the command: which Bluetooth devices can be heard now?
void blue_list()
{
    if (!bl_all) bl_all = take(B_MOST * B_EACH);
    if (!bl_all) { show_line((u8 *)"blue: there isn't enough memory"); return; }
    bl_many = 0; if (!bl_begin()) return;
    if (!bl_wake()) bl_failed();
    else if (bl_start()) {
        show_line((u8 *)"Calling out, and listening. About 20 seconds, longer if some have to be asked for their names ...");
        bl_many = 0; alarm_clock(180);
        if (!bl_do(BL_RESET, bl_v, 0) || !bl_call_out()) bl_failed();
        if (!bl_listen_low()) bl_failed();
        bl_show_all(); bl_do(BL_RESET, bl_v, 0);           // and leave it quiet. (The repairs stay.)
    }
    bl_end();
}
u64 hd_command(u8 *w);                                     // further down: drivers/blue/headset.c
// blue: the command blue: which word was typed behind it?
void blue(u8 *words)
{
    if (hd_command(words)) return;
    if (same(words, (u8 *)"again")) { delete(bl_note()); show_line((u8 *)"blue: it may be tried again"); return; }
    if (same(words, (u8 *)"list")) { blue_list(); return; }
    if (words[0] && !same(words, (u8 *)"start")) {
        show_line((u8 *)"blue: blue, blue start, blue list, blue pair [NAME], blue tone, blue play FILE.wav, blue forget, blue again");
        return;
    }
    if (!bl_begin()) return;
    show_line((u8 *)"Bluetooth: 8087:0a2a, the Bluetooth half of Intel's 7265");
    if (!bl_wake()) bl_failed();
    else if (!words[0]) { if (!bl_tell()) bl_failed(); else show_line((u8 *)"  Next: blue list (who is around?)"); }
    else if (bl_start() && !bl_tell()) bl_failed();
    bl_end();
}
