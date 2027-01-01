// eye/pages/ring.c: the page LIVE: the ring
// (It belongs to eye/pages/top.c, which says what all of it is about.)

// ---- The ring
// flight_line: the curve from a to b. Every one of them is pulled towards the pupil of the eye in the middle.
void flight_line(u64 a, u64 b, u64 from, u64 to, u64 light)
{
    u64 p = ring_mid(a); u64 q = ring_mid(b); if (a == b) q = q + 60;
    curve(round_x(p, ring_in - 3), round_y(p, ring_in - 3), pupil_x(), pupil_y(), round_x(q, ring_in - 3),
        round_y(q, ring_in - 3), from, to, light);
}
// piece_full: fill one piece of the ring.
void piece_full(u64 i, u64 light)
{
    for (u64 r = ring_in + 3; r < ring_out - 2; r++) arc(ring_angle[i] + 4, ring_old[i] - 4, r, light);
}
u64 label_x[44]; u64 label_y[44]; u64 label_w[44]; u64 label_count;
// label: a name outside of the ring, next to its piece. must: also when it would lie over another one.
void label(u64 i, u64 must)
{
    u64 a = ring_mid(i) & 4095; u64 w = length(ring_name(i)) * 8; u64 x = round_x(a, ring_out + 12);
    u64 y = round_y(a, ring_out + 14) - 8; if (a > 1024 && a < 3072) x = x - w;
    if (a > 944 && a < 1104) x = round_x(a, ring_out) - w / 2;
    if (a > 2992 && a < 3152) x = round_x(a, ring_out) - w / 2;
    if (!must) {
        for (u64 k = 0; k < label_count; k++) if (x < label_x[k] + label_w[k] + 8 && label_x[k] < x + w + 8
            && y < label_y[k] + 15 && label_y[k] < y + 15) return;
        label_x[label_count] = x; label_y[label_count] = y; label_w[label_count] = w; label_count++;
        spot(S_RING, i, x - 6, y - 2, w + 12, 20);
    }
    box_empty(x - 3, y, w + 6, 16); if (must) words_turned(x - 4, y, ring_name(i), 23, w + 8); else words(x, y, ring_name(i), 23);
}
// ring_draw: everything that stands still: the web of all that was heard, the ring, the rays, the names.
void ring_draw()
{
    u64 lx = look_x; u64 ly = look_y; look_x = 0; look_y = 0;      // (the web stays where it is when the eye looks around)
    for (u64 a = 0; a < ring_count; a++) for (u64 b = 0; b < ring_count; b++) {
        u64 n = pairs[a * RING_MOST + b]; if (!n) continue;
        u64 light = 44 + root_of(n) * 6; if (light > 120) light = 120;
        if (live_on) { if (a + 1 == live_on || b + 1 == live_on) light = light + 110; else light = light / 3; }
        flight_line(a, b, 0, 256, light);
    }
    look_x = lx; look_y = ly; gaze_hole(); arc(0, 4095, ring_in, 256); arc(0, 4095, ring_in - 1, 256);
    arc(0, 4095, ring_out, 256); arc(0, 4095, ring_out + 4, 90);
    for (u64 i = 0; i < ring_count; i++) {
        ray(ring_angle[i], ring_in, ring_out + 6, 256); ray(ring_old[i], ring_in, ring_out + 6, 256);
        u64 deep = ring_out - ring_in - 6; u64 r = root_of(ring_times[i]);
        for (u64 a = ring_angle[i] + 8; a + 6 < ring_old[i]; a = a + 9) {
            u64 l = own_number(a, i); ray(a, ring_in + 4, ring_in + 4 + deep * l / 256, 200);
            if (l % 3 == 0) ray(a, ring_out + 6, ring_out + 8 + (r * 2 + 8) * (l & 63) / 64, 150);
        }
        if (live_on == i + 1) piece_full(i, 256);
    }
    label_count = 0; u8 done[44]; fill(done, 0, 44);
    for (u64 k = 0; k < ring_count; k++) {
        u64 best = RING_MOST;
        for (u64 i = 0; i < ring_count; i++) if (!done[i] && (best == RING_MOST || ring_times[i] > ring_times[best])) best = i;
        done[best] = 1; label(best, 0);
    }
    if (live_on) label(live_on - 1, 1);
}
