// brackets: shows which bracket belongs to the one you are on
// touches: mark, key after, open
// setting: far = 2000 [100..20000]  How many lines it looks up or down
// info: Stand on a bracket, or right behind it: the other one is turned round. If none is, there's one missing.

// partner: which bracket closes this one, or opens it? Only those two are counted, so a ( never belongs to a }.
u64 partner(u64 c)
{
    if (c == '(') return ')'; if (c == ')') return '('; if (c == '[') return ']'; if (c == ']') return '[';
    if (c == '{') return '}'; return '{';
}
// is_open: does this letter open something?
u64 is_open(u64 c) { return c == '(' || c == '[' || c == '{'; }
// is_close: does it close something?
u64 is_close(u64 c) { return c == ')' || c == ']' || c == '}'; }
// touch: if you stand on a bracket, or just behind it: count through the nested ones to its partner, and mark that.
void touch(u64 when, u64 what)
{
    mark(0, 0); u64 p = at; if (!text_length) return;
    if (p >= text_length || (!is_open(text[p]) && !is_close(text[p]))) {
        if (p == 0) return; p--; if (!is_open(text[p]) && !is_close(text[p])) return;
    }
    // Walk away from it and count: one more for each that opens, one less for each that closes. At 0 it's the other one.
    u64 deep = 0; u64 lines = setting_number((u8 *)"far"); u64 down = is_open(text[p]); u64 same_ = text[p];
    u64 other = partner(same_);
    while (lines) {
        u64 c = text[p]; if (c == '\n') lines--;
        if (c == same_) deep++;
        if (c == other) { deep--; if (!deep) { mark(p, p + 1); return; } }
        if (down) { p++; if (p >= text_length) return; } else { if (p == 0) return; p--; }
    }
}
