// replace: finds words and puts others in their place
// touches: text, mark
// key: replace = Ctrl+R  Find words, and replace them
// setting: letters = same [same|differ]  Are big and small letters the same?
// setting: whole = off [off|on]  Only whole words, not pieces of longer ones
// setting: from = top [top|cursor]  Where it starts
// info: It asks for the words, then for the new ones (just Enter: nothing comes in their place).
// info: At every place it shows them, and you choose: y, n, or a for all that are left. Undo takes "a" back in one go.

// 1 = waiting for the old words, 2 = for the new ones, 3 = for y, n or a
u8 old_words[210]; u8 new_words[210]; u64 state;
u64 done;                                                  // how many were replaced
u64 here_;                                                 // the place it's at

// in_word: can this letter be part of a word?
u64 in_word(u64 c) { return (lower(c) >= 'a' && lower(c) <= 'z') || is_number(c) || c == '_'; }
// next_place: the next place from p on. text_length = there's none.
u64 next_place(u64 p)
{
    u64 n = length(old_words); u64 differ = setting_is((u8 *)"letters", (u8 *)"differ");
    u64 whole_ = setting_is((u8 *)"whole", (u8 *)"on");
    while (p + n <= text_length) {
        u64 i = 0; while (i < n && (text[p + i] == old_words[i] || (!differ && lower(text[p + i]) == lower(old_words[i])))) i++;
        if (i == n && !(whole_ && ((p > 0 && in_word(text[p - 1])) || (p + n < text_length && in_word(text[p + n]))))) return p;
        p++;
    }
    return text_length;
}

// finish: say how many were replaced.
void finish()
{
    state = 0; mark(0, 0); u8 t[80]; t[0] = 0; add_number(t, done, 0); add(t, (u8 *)" replaced"); tell(t);
}
// show_next: go to the next place, mark it, and ask.
void show_next(u64 p)
{
    here_ = next_place(p); if (here_ == text_length) { finish(); return; }
    at = here_; mark(here_, here_ + length(old_words)); state = 3;
    ask_key((u8 *)" Replace this one?  y: yes   n: no, the next   a: all that are left   Esc: stop ");
}

// all_left: everything from here on at once: the text is written again next to itself, and then put in its place.
void all_left()
{
    u64 n = length(old_words); u64 m = length(new_words); u64 many = 0; u64 p = next_place(here_);
    while (p < text_length) { many++; p = next_place(p + n); }
    u8 *out = take(text_length - here_ + many * m + 8); if (!out) { tell((u8 *)"not enough memory"); return; }
    u64 k = 0; u64 from = here_; p = next_place(here_);
    while (p < text_length) {
        copy(out + k, text + from, p - from); k = k + p - from; copy(out + k, new_words, m); k = k + m; from = p + n;
        p = next_place(from);
    }
    copy(out + k, text + from, text_length - from); k = k + text_length - from;
    if (change_text(here_, text_length - here_, out, k)) { done = done + many; at = here_; finish(); }
    else { state = 0; mark(0, 0); tell((u8 *)"there's no room for it: nothing more was replaced"); }
    give(out);
}

// touch: asks for the old words, for the new ones, and then for every place: yes, no, or all.
void touch(u64 when, u64 what)
{
    if (when == WHEN_ACTION && what == 1) { state = 1; done = 0; ask_words((u8 *)"Replace which words: "); }
    if (when != WHEN_ANSWER) return;
    if (state == 1) {
        if (what != 1) { state = 0; return; }
        put_short(old_words, answer(), 200); state = 2; ask_words((u8 *)"By what: ");
    }
    else if (state == 2) {
        if (what == 2) { state = 0; return; }
        put_short(new_words, answer(), 200); u64 p = 0; if (setting_is((u8 *)"from", (u8 *)"cursor")) p = at;
        show_next(p); if (!state) tell((u8 *)"not there");
    }
    else if (state == 3) {
        u64 n = length(old_words); u64 m = length(new_words); u64 k = lower(what); if (what > 255) k = 0;
        if (k == 'y') { if (!change_text(here_, n, new_words, m)) { finish(); return; } done++; show_next(here_ + m); }
        else if (k == 'n') show_next(here_ + n);
        else if (k == 'a') all_left();
        else finish();
    }
}
