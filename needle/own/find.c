// find: looks for words in the text
// key: find = Ctrl+F  Look for words
// key: next = F3  The next place
// key: before = F5  The place before
// setting: letters = same [same|differ]  Are big and small letters the same?
// setting: around = on [on|off]  At the end of the text, go on at its start
// info: The words you looked for last are still there: press the key and just Enter.

u8 words[210];                                             // what it looks for

// fits: are they at this place?
u64 fits(u64 p)
{
    u64 n = length(words); if (p + n > text_length) return 0;
    u64 differ = setting_is((u8 *)"letters", (u8 *)"differ");
    for (u64 i = 0; i < n; i++) {
        u64 a = text[p + i]; u64 b = words[i]; if (!differ) { a = lower(a); b = lower(b); } if (a != b) return 0;
    }
    return 1;
}

// look: go through the text from the cursor, one place at a time. The setting is asked for once for the whole way, so it's quick.
void look(u64 back)
{
    if (!words[0]) { ask_words((u8 *)"Look for: "); return; }
    u64 p = at; u64 around = setting_is((u8 *)"around", (u8 *)"on"); u64 wrapped = 0; u64 first = lower(words[0]);
    for (u64 i = 0; i <= text_length; i++) {
        if (back) { if (p == 0) { if (!around) break; p = text_length; wrapped = 1; } else p--; }
        else { if (p >= text_length) { if (!around) break; p = 0; wrapped = 1; } else p++; }
        if (p < text_length && lower(text[p]) == first && fits(p)) {
            at = p; if (wrapped) tell((u8 *)"found it, once around the text"); else tell((u8 *)"found it"); return;
        }
    }
    u8 t[260]; t[0] = 0; add(t, (u8 *)"not there: "); add(t, words); tell(t);
}

// touch: the first key asks for the words, the second goes on to the next place.
void touch(u64 when, u64 what)
{
    if (when == WHEN_ACTION && what == 1) {
        u8 q[260]; q[0] = 0; add(q, (u8 *)"Look for");
        if (words[0]) { add(q, (u8 *)" (Enter: "); add(q, words); add(q, (u8 *)")"); } add(q, (u8 *)": "); ask_words(q);
    }
    if (when == WHEN_ACTION && what == 2) look(0);
    if (when == WHEN_ACTION && what == 3) look(1);
    if (when == WHEN_ANSWER && what != 2) { if (what) put_short(words, answer(), 200); if (words[0]) look(0); }
}
