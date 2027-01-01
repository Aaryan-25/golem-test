// compare: shows what is different between two texts
// touches: end
// key: compare = none  Compare this text with another one
// setting: ahead = 200 [20..1000]  After a difference: how many lines on it looks for where they are the same again
// info: Just Enter compares with the file as it was saved last. original compares an extension with how it came with Needle.
// info: Or type a file's name. - is only in the other one, + only in yours. Enter on a row goes there.

u8 *b_; u64 b_size; u8 *rows_; u64 rows_size; u64 count; u64 *to_line; u64 waiting;
enum { ROWS_ROOM = 200000, MOST = 1500 };

// b_end: where a line of the other text ends.
u64 b_end(u64 p) { while (p < b_size && b_[p] != '\n') p++; return p; }
// same_line: is this line the same as that line of the other text?
u64 same_line(u64 p, u64 q)
{
    u64 e = line_end(p); u64 f = b_end(q); return e - p == f - q && same_bytes(text + p, b_ + q, e - p);
}
// ahead_a, ahead_b: where the next lines start, in ours and in the other one: written down once for each difference. (Walking
// there again for every pair of lines took so long, with "ahead" above 300, that Needle thought this extension was frozen.) The
// place behind the last one is there too, so line i goes from ahead_a[i] up to ahead_a[i + 1] - 1.
u64 *ahead_a; u64 *ahead_b; u64 many_a, many_b;            // many: how many lines there are
// put_row: one row of the page: a line of ours, and the other one beside it.
void put_row(u8 *sign, u64 line, u8 *t, u64 n)
{
    if (count >= MOST || rows_size + 220 > ROWS_ROOM) return;
    u8 r[240]; r[0] = 0; add(r, sign); add(r, (u8 *)" "); add_number(r, line, 0); while (length(r) < 9) add(r, (u8 *)" ");
    u64 l = length(r); if (n > 180) n = 180;
    copy(r + l, t, n); for (u64 i = l; i < l + n; i++) if (r[i] < 32) r[i] = ' ';
    copy(rows_ + rows_size, r, l + n); rows_size = rows_size + l + n; rows_[rows_size] = '\n'; rows_size++; rows_[rows_size] = 0;
    to_line[count] = line; count++;
}

// do_it: go down both texts at once. As long as the lines are the same, go on. If not, find the nearest place below where they
// are the same again (so many lines in the one, so many in the other), and everything before that is the difference.
void do_it()
{
    if (!rows_) {
        rows_ = take(ROWS_ROOM + 8); to_line = (u64 *)take(MOST * 8 + 8);
        ahead_a = (u64 *)take(8200); ahead_b = (u64 *)take(8200);
    }
    count = 0; rows_size = 0; if (!rows_ || !to_line || !ahead_a || !ahead_b) return;
    rows_[0] = 0; u64 p = 0; u64 q = 0; u64 line = 1; u64 far = setting_number((u8 *)"ahead");
    while ((p < text_length || q < b_size) && count < MOST) {
        if (p < text_length && q < b_size && same_line(p, q)) { p = line_end(p) + 1; q = b_end(q) + 1; line++; continue; }
        // so many lines of ours, and of the other one, belong to the difference
        u64 da = 0; u64 db = 0; u64 got = 0;
        ahead_a[0] = p; many_a = 0;
        while (many_a <= far && ahead_a[many_a] < text_length) {
            ahead_a[many_a + 1] = line_end(ahead_a[many_a]) + 1; many_a++;
        }
        ahead_b[0] = q; many_b = 0;
        while (many_b <= far && ahead_b[many_b] < b_size) {
            ahead_b[many_b + 1] = b_end(ahead_b[many_b]) + 1; many_b++;
        }
        for (u64 sum = 1; sum <= far && !got; sum++) for (u64 i = 0; i <= sum && i < many_a && !got; i++) {
            u64 k = sum - i; if (k >= many_b) continue;
            // (n counts the line's end too: only lines with 3 letters or more)
            u64 x = ahead_a[i]; u64 n = ahead_a[i + 1] - x; u64 y = ahead_b[k];
            if (n > 3 && ahead_b[k + 1] - y == n && same_bytes(text + x, b_ + y, n - 1)) { da = i; db = k; got = 1; }
        }
        if (!got) { da = MOST; db = MOST; }                // never the same again: all the rest
        while (db && q < b_size) { u64 e = b_end(q); put_row((u8 *)"-", line, b_ + q, e - q); q = e + 1; db--; }
        while (da && p < text_length) { u64 e = line_end(p); put_row((u8 *)"+", line, text + p, e - p); p = e + 1; line++; da--; }
    }
}

// touch: the action asks which text to compare with. Then for each line: does it stand in the other one too?
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) {
        give(rows_); give((u8 *)to_line); give((u8 *)ahead_a); give((u8 *)ahead_b); give(b_);
        rows_ = 0; b_ = 0;
        return;
    }
    if (when == WHEN_ACTION && what) {
        waiting = 1; ask_words((u8 *)"Compare with (Enter: as it was saved last, original, or a file): "); return;
    }
    if (when != WHEN_ANSWER) return;
    if (waiting == 1) {
        waiting = 0; if (what == 2) return;
        u8 name[300]; name[0] = 0; put_short(name, file_name(), 250);
        if (what == 1 && same(answer(), (u8 *)"original")) {
            u64 i = length(name); while (i > 0 && name[i - 1] != '\\' && name[i - 1] != '/') i--; u8 n[60];
            put_short(n, name + i, 50); name[0] = 0; add(name, (u8 *)"extensions\\given\\"); add(name, n);
        }
        else if (what == 1) put_short(name, answer(), 250);
        give(b_); b_ = read_file(name); if (!b_) { tell((u8 *)"that one can't be read"); return; }
        b_size = 0; for (u64 i = 0; i < file_size; i++) if (b_[i] != 13) { b_[b_size] = b_[i]; b_size++; }
        do_it(); if (!count) { tell((u8 *)"they are the same"); return; }
        waiting = 2; ask_list((u8 *)" Different", rows_);
    }
    else if (waiting == 2) {
        waiting = 0;
        if (what && what <= count) {
            u64 n = to_line[what - 1]; at = 0; while (n > 1 && line_end(at) < text_length) { at = line_end(at) + 1; n--; }
        }
    }
}
