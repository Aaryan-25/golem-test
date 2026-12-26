// drivers/usb/photo.c: a picture from the webcam
// (It belongs to drivers/usb/loud.c, which says what all of it is about.)

// ---- A picture from the webcam
// We take the plain kind (YUY2: for each dot one byte of light, and between them the colours, which Golem leaves out), 640 by
// 480. The first pictures are thrown away: the webcam needs a moment to get used to the light.
enum { PH_WIDE = 640, PH_HIGH = 480, PH_THROWN = 20, PH_ALL = 614400 };
u64 ph_kind, ph_which, ph_time, ph_setting, ph_pipe, ph_size, ph_times, ph_pace;
// ph_look: which number have that kind and that size?   ph_choose: the narrowest pipe that carries "need" bytes at a tick; if
// none does, the widest.
u64 ph_look()
{
    u64 at = 0; u64 ours = 0; u64 kind = 0; ph_which = 0;
    while (at + 2 <= us_row_size) {
        u8 *p = us_row + at; u64 l = p[0]; if (l < 2 || at + l > us_row_size) break; at = at + l;
        if (p[1] == 4 && l >= 9) ours = p[5] == 14 && p[6] == 2 && p[2] == us_number;
        else if (p[1] == 0x24 && ours && l >= 22 && p[2] == 4) { kind = 0; if (same_bytes(p + 5, (u8 *)"YUY2", 4)) kind = p[3]; }
        else if (p[1] == 0x24 && ours && l > 3 && (p[2] == 6 || p[2] == 16)) kind = 0;
        else if (p[1] == 0x24 && ours && kind && l >= 26 && p[2] == 5 && get16((u64)p + 5) == PH_WIDE
            && get16((u64)p + 7) == PH_HIGH) {
            ph_kind = kind; ph_which = p[3]; ph_time = get32((u64)p + 21);
        }
    }
    return ph_which != 0;
}
// ph_choose: which way of the camera fits best into the room the USB line has?
u64 ph_choose(u64 need)
{
    u64 at = 0; u64 ours = 0; u64 setting = 0; u64 best = 0; ph_pipe = 0;
    while (at + 2 <= us_row_size) {
        u8 *p = us_row + at; u64 l = p[0]; if (l < 2 || at + l > us_row_size) break; at = at + l;
        if (p[1] == 4 && l >= 9) { ours = p[5] == 14 && p[6] == 2 && p[2] == us_number; setting = p[3]; }
        else if (p[1] == 5 && l >= 7 && ours && (p[2] & 128) && (p[3] & 3) == 1) {
            u64 w = get16((u64)p + 4); u64 times = (w >> 11 & 3) + 1; u64 all = (w & 2047) * times;
            if (all > 4096 || times > 3) continue;
            u64 better = !best || (best < need && all > best) || (best > need && all >= need && all < best);
            if (!better) continue;
            best = all; ph_setting = setting; ph_pipe = p[2]; ph_size = w & 2047; ph_times = times; ph_pace = us_pace(p[6]);
        }
    }
    return ph_pipe != 0;
}
// ph_take: let it flow, and put the pieces together until picture number PH_THROWN + 1 is whole. In front of each piece stand a
// few bytes: how many, and marks (1 changes with every picture, 64 = something went wrong).
u64 ph_take(u8 *to)
{
    u64 full = ph_size * ph_times; u64 have = 0; u64 bad = 1; u64 mark = 2; u64 whole_ = 0; u64 came = 0;
    for (u64 i = 0; i < BE_MANY - 1; i++) be_add(full, ph_size);
    be_ring(); u64 s = ticks(); pause(20); ticks_each = (ticks() - s) / 20 + 1; s = ticks();
    while (since(s) < 8000) {
        u64 fresh = 0; u64 k;
        while (fresh < 256 && (k = be_done())) {
            u8 *p = (u8 *)be_piece(k - 1); u64 left = xa_state & 0xffffff; u64 n = 0;
            if (left <= full) n = full - left;
            u64 l = p[0];
            if (xh_code != 1 && xh_code != 13) { bad = 1; n = 0; }
            if (n >= 2 && l >= 2 && l <= n) {
                came = 1; if ((p[1] & 1) != mark) { mark = p[1] & 1; have = 0; bad = 0; }
                if (p[1] & 64) bad = 1;
                n = n - l; if (have + n > PH_ALL) bad = 1; else { copy(to + have, p + l, n); have = have + n; }
                if (n && have == PH_ALL && !bad) { whole_++; if (whole_ > PH_THROWN) return 1; }
            }
            be_add(full, ph_size); fresh++;
        }
        if (fresh) be_ring(); else pause(1);
        if (key_now() == ESC) { xh_why = (u8 *)"you stopped it"; return 0; }
    }
    xh_why = (u8 *)"no whole picture came in 8 seconds"; if (!came) xh_why = (u8 *)"nothing came from the webcam"; return 0;
}
// ph_keep: only the light of each dot, as a BMP with 256 greys (the lowest line first).
void ph_keep(u8 *from)
{
    u64 size = 1078 + PH_WIDE * PH_HIGH; u8 *f = take(size);
    if (!f) {
        show_line((u8 *)"cam: there isn't enough memory");
        return;
    }
    u64 b = (u64)f; f[0] = 'B'; f[1] = 'M'; put32(b + 2, size); put32(b + 10, 1078);
    put32(b + 14, 40); put32(b + 18, PH_WIDE); put32(b + 22, PH_HIGH); put16(b + 26, 1);
    put16(b + 28, 8);
    put32(b + 34, PH_WIDE * PH_HIGH); put32(b + 46, 256);
    for (u64 i = 0; i < 256; i++) put32(b + 54 + i * 4, i | i << 8 | i << 16);
    for (u64 y = 0; y < PH_HIGH; y++) for (u64 x = 0; x < PH_WIDE; x++) f[1078 + (PH_HIGH - 1 - y) * PH_WIDE + x] = from[(y * PH_WIDE + x) * 2];
    u8 name[80]; name[0] = 0; add(name, (u8 *)"photos\\"); add_date(name); add(name, (u8 *)".bmp"); make_folder((u8 *)"photos");
    if (write_file(name, f, size)) {
        show((u8 *)"The picture is there. To see it, in Needle: view "); show_line(name);
    } else show_line((u8 *)"cam: the picture couldn't be written to the pendrive");
    give(f);
}
// cam_photo: one photo. Only when you ask at the keys, never from a task.
void cam_photo()
{
    if (record || play) { show_line((u8 *)"cam photo: never from inside a task. Only you can ask for it."); return; }
    if (!us_find(14, 2)) { show((u8 *)"cam: "); show_line(xh_why); return; }
    u8 *to = take(PH_ALL);
    if (!to || !ph_look()) {
        if (to) show_line((u8 *)"cam: it has no plain pictures of 640 by 480");
        else show_line((u8 *)"cam: there isn't enough memory");
        give(to); give(us_row); us_row = 0;
        return;
    }
    if (!be_may()) { give(to); give(us_row); us_row = 0; return; }
    // The bargain: we say what we'd like, it says what it will do, and we say yes to that. (1 = try, 2 = so be it)
    u8 q[26]; fill(q, 0, 26); q[0] = 1; q[2] = (u8)ph_kind; q[3] = (u8)ph_which;
    put32((u64)q + 4, ph_time); xh_why = (u8 *)"it doesn't agree on a picture";
    u64 good = us_order(0x21, 1, 0x100, us_number, q, 26) && us_order(0xa1, 0x81, 0x100, us_number, q, 26) && q[2] == ph_kind
        && q[3] == ph_which && us_order(0x21, 1, 0x200, us_number, q, 26) && ph_choose(get32((u64)q + 22));
    if (good) good = be_begin(ph_pipe, ph_size, ph_times, ph_pace);
    if (good) {
        xh_why = (u8 *)"it doesn't take its setting";
        good = us_order(1, 11, ph_setting, us_number, q, 0);
        if (good) {
            show_line((u8 *)"The webcam's light goes on now. About two seconds ...");
            ear_part((u8 *)"cam", (u8 *)"switched on", (u8 *)"webcam", 0); good = ph_take(to);
            if (good) ear_part((u8 *)"cam", (u8 *)"took a photo by", (u8 *)"webcam", PH_ALL);
        }
        // (setting 0: nothing flows, and its light goes off)
        u8 *why = xh_why; us_order(1, 11, 0, us_number, q, 0); if (!be_end()) good = 0; else xh_why = why;
    }
    if (!good && !be_broken) { show((u8 *)"cam: "); show_line(xh_why); }
    be_over(); if (good) ph_keep(to); give(to); give(us_row); us_row = 0;
}
// cam_command: what happens when you type cam.
void cam_command(u8 *w)
{
    if (!*w) cam(); else if (same(w, (u8 *)"photo")) cam_photo();
    else show_line((u8 *)"cam: alone (what can it do?), or cam photo (take a picture)");
}
