// words: moves by whole words, and deletes them
// touches: text
// key: next = Ctrl+W  To the next word
// key: before = Ctrl+Q  To the word before
// key: delete = Ctrl+K  Delete the word before the cursor
// info: Ctrl with the arrows would be nicer, but the PC's firmware doesn't tell Golem about that.

// in_word: can this letter be part of a word? Letters with signs on them count too.
u64 in_word(u64 c) { return (lower(c) >= 'a' && lower(c) <= 'z') || is_number(c) || c == '_' || c > 126; }
// word_before: where does the word to the left of p start? First over everything that isn't a word, then over the word.
u64 word_before(u64 p) { while (p > 0 && !in_word(text[p - 1])) p--; while (p > 0 && in_word(text[p - 1])) p--; return p; }

// touch: steps from word to word, and takes away the word before you.
void touch(u64 when, u64 what)
{
    if (when != WHEN_ACTION) return;
    if (what == 1) { while (at < text_length && in_word(text[at])) at++; while (at < text_length && !in_word(text[at])) at++; }
    if (what == 2) at = word_before(at);
    if (what == 3) { u64 p = word_before(at); if (p < at) change_text(p, at - p, (u8 *)"", 0); }
}
