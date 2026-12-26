// count: counts words, letters or lines, always there on the bottom line
// touches: bar, open, change
// setting: show = words [words|letters|lines|all]  What it counts
// info: It counts again only when the text has changed.

u64 fresh, words_, lines_;                                 // fresh: 1 = what was counted is still right
// count_all: go once through the text, and count.
void count_all()
{
    words_ = 0; lines_ = 1; u64 inside = 0; fresh = 1;     // inside: are we in the middle of a word?
    for (u64 i = 0; i < text_length; i++) {
        u64 c = text[i]; if (c == '\n') lines_++; if (c <= ' ') inside = 0; else { if (!inside) words_++; inside = 1; }
    }
}
// put: add a number and its word, with a comma between.
void put(u8 *t, u64 n, u8 *what) { if (t[0]) add(t, (u8 *)", "); add_number(t, n, 0); add(t, what); }
// touch: when the bottom line is drawn: words, letters, lines. Counted again only after a change.
void touch(u64 when, u64 what)
{
    if (when != WHEN_BAR) { fresh = 0; return; }
    if (!fresh) count_all();
    u8 t[120]; t[0] = 0; u8 *s = setting((u8 *)"show"); u64 all = same(s, (u8 *)"all");
    if (all || same(s, (u8 *)"words")) put(t, words_, (u8 *)" words");
    if (all || same(s, (u8 *)"letters")) put(t, text_length, (u8 *)" letters");
    if (all || same(s, (u8 *)"lines")) put(t, lines_, (u8 *)" lines");
    bar(t);
}
