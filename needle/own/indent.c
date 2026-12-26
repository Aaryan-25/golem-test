// indent: moves the marked lines to the right or to the left, all at once
// touches: text
// key: right = none  Move the marked lines to the right
// key: left = none  Move them to the left
// setting: step = 4 [1..8]  How far each time
// info: Mark some lines first (Ctrl+B, and move), then choose it. With nothing marked it moves the line you are on.
// info: Do it again right away, and the same lines go further. Empty lines stay empty. Undo takes it back.

u64 again_from, again_to, again_at, again_long;            // which lines it was last time, so you can press it a few times
// shift_lines: move all marked lines (or the one you're on) one step to the right or left.
void shift_lines(u64 to_right)
{
    u64 step = setting_number((u8 *)"step"); if (!step) step = 4;
    u64 a = at; u64 z = at;
    if (marked()) { a = marked_from(); z = marked_to(); if (z > a && z <= text_length && text[z - 1] == '\n') z--; }
    else if (again_to && again_at == at && again_long == text_length) { a = again_from; z = again_to; }
    if (a > text_length || z > text_length) return;
    a = line_start(a); z = line_end(z);
    // The new lines are made beside the text, and put in with one go, so one undo takes all of it back.
    u64 lines = 1; for (u64 i = a; i < z; i++) if (text[i] == '\n') lines++;
    u8 *out = take(z - a + lines * step + 8); if (!out) { tell((u8 *)"not enough memory"); return; }
    u64 n = 0; u64 p = a; u64 moved = 0; u64 cur = at; if (cur > z) cur = z;
    u64 new_at = 0;
    while (p <= z) {
        u64 e = line_end(p); u64 skip_ = 0;
        if (to_right) { if (e > p) { fill(out + n, ' ', step); n = n + step; moved++; } }
        else {
            while (skip_ < step && p + skip_ < e && text[p + skip_] == ' ') skip_++;
            if (!skip_ && p < e && text[p] == 9) skip_ = 1;
            if (skip_) moved++;
        }
        if (cur >= p && cur <= e) { u64 in = cur - p; if (in > skip_) in = in - skip_; else in = 0; new_at = a + n + in; }
        copy(out + n, text + p + skip_, e - p - skip_); n = n + e - p - skip_;
        if (e >= z) break;
        out[n] = '\n'; n++; p = e + 1;
    }
    if (!moved) tell((u8 *)"nothing to move");
    else if (change_text(a, z - a, out, n)) {
        at = new_at; again_from = a; again_to = a + n; again_at = at; again_long = text_length;
        u8 b[60]; b[0] = 0; add_number(b, moved, 0); add(b, (u8 *)" lines moved"); tell(b);
    }
    else tell((u8 *)"there's no room for it");
    give(out);
}
// touch: one key moves the line, or all marked ones, to the right, the other one to the left.
void touch(u64 when, u64 what) { if (when == WHEN_ACTION) shift_lines(what == 1); }
