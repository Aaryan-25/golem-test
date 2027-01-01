// fold: hides the inside of a function, and shows it again
// touches: view, change, open, key after, line, end
// key: fold = F8  Fold this piece away, or open it again
// key: all = none  Fold all functions away, or open all
// info: Only code with { and } can be folded. A + stands in front of a line that has something hidden under it.
// info: Nothing is changed in the text. When the cursor comes into a hidden piece (by find, say), it opens by itself.

// two numbers for each: the start of its first hidden line, and of the line after it
u64 *pieces; u64 count;
enum { MOST = 1000 };

// piece_of: which lines would be hidden under the line that starts at p? The line must end with a {, or the next one must be a {
// alone.
u64 from_, to_;
u64 piece_of(u64 p)
{
    u64 e = line_end(p); if (e >= text_length) return 0;
    u64 z = e; while (z > p && text[z - 1] <= ' ') z--;
    u64 k = z;
    if (z > p && text[z - 1] == '{') k = z - 1;
    else { k = e + 1; while (k < text_length && text[k] == ' ') k++; if (k >= text_length || text[k] != '{') return 0; }
    u64 deep = 0; while (k < text_length) { if (text[k] == '{') deep++; if (text[k] == '}') { deep--; if (!deep) break; } k++; }
    if (k >= text_length) return 0;
    from_ = e + 1; to_ = line_end(k) + 1; return to_ > from_ + 1;
}
// folded: is something folded that begins here? Then its number, plus one.
u64 folded(u64 from) { for (u64 i = 0; i < count; i++) if (pieces[i * 2] == from) return i + 1; return 0; }
// unfold: open that piece again.
void unfold(u64 i) { count--; pieces[i * 2] = pieces[count * 2]; pieces[i * 2 + 1] = pieces[count * 2 + 1]; }
// show_it: tell Needle which pieces it shouldn't show now.
void show_it() { hide(pieces, count); }

// touch: fold and unfold, a sign in front of a folded line, and after a change the pieces move along with the text.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give((u8 *)pieces); pieces = 0; return; }
    if (!pieces) { pieces = (u64 *)take(MOST * 16); if (!pieces) return; }
    // the + (or a space) to the left. "what" is the line's number, so find the line first
    if (when == WHEN_LINE) {
        if (!count) return;
        u64 p = 0; u64 n = what; while (n > 1 && line_end(p) < text_length) { p = line_end(p) + 1; n--; }
        if (folded(line_end(p) + 1)) margin((u8 *)"+ "); else margin((u8 *)"  ");
        return;
    }
    if (when == WHEN_OPEN) { count = 0; show_it(); }
    // what lies behind the change moves along; a piece that was changed itself opens
    if (when == WHEN_CHANGE && count) {
        u64 a = change_at(); u64 old = change_old_size(); u64 new_ = change_new_size();
        for (u64 i = count; i > 0; i--) {
            u64 *s = pieces + (i - 1) * 2; if (s[1] <= a) continue;
            if (s[0] >= a + old && s[0] > a) { s[0] = s[0] - old + new_; s[1] = s[1] - old + new_; } else unfold(i - 1);
        }
        show_it();
    }
    if (when == WHEN_KEY && count) {
        u64 some = 0;
        for (u64 i = count; i > 0; i--) if (at >= pieces[i * 2 - 2] && at < pieces[i * 2 - 1]) { unfold(i - 1); some = 1; }
        if (some) show_it();
    }
    if (when == WHEN_ACTION && what == 1) {
        u64 p = line_start(at); u64 i = folded(line_end(p) + 1); if (i) { unfold(i - 1); show_it(); return; }
        // Go up until a line that something belongs to with the cursor in it.
        while (1) {
            if (count < MOST && piece_of(p) && (p == line_start(at) || at < to_)) {
                pieces[count * 2] = from_; pieces[count * 2 + 1] = to_; count++; at = p; show_it(); return;
            }
            if (p == 0) { tell((u8 *)"there's nothing here to fold"); return; }
            p = line_start(p - 1);
        }
    }
    if (when == WHEN_ACTION && what == 2) {
        if (count) count = 0;
        else for (u64 p = 0; p < text_length && count < MOST;) {
            u64 c = text[p];
            if (c > ' ' && c != '/' && piece_of(p)) {
                pieces[count * 2] = from_; pieces[count * 2 + 1] = to_; count++; if (at >= from_ && at < to_) at = p; p = to_;
            }
            else p = line_end(p) + 1;
        }
        show_it();
    }
}
