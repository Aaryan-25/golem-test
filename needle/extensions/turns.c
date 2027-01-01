// needle/extensions/turns.c: the turns: every moment that extensions are told about
// (It belongs to needle/extensions/live.c, which says what all of it is about.)

// live_once: call one of them, and see to everything it did. The answer: did it say skip()? What it wants to ask is left in
// live_want.
u8 live_words[410];                                        // the words that go along with an answer
u64 live_want; u8 live_question[210]; u64 live_is_after;
u64 peek_text, peek_size, peek_at; u64 live_list;
u64 live_once(u64 i, u64 when, u64 what, u64 deep)
{
    note_write(); put64((u64)note + NOTE_WHEN, when); put64((u64)note + NOTE_WHAT, what);
    put64((u64)note + NOTE_NAME, (u64)live_file); put64((u64)note + NOTE_CHANGED, live_changed);
    put64((u64)note + NOTE_PLAY, play);
    put64((u64)note + NOTE_WANT, 0); put64((u64)note + NOTE_WAS, 0); put64((u64)note + NOTE_SKIP, 0);
    put64((u64)note + NOTE_PEEK, 0); put64((u64)note + NOTE_AFTER, live_is_after);
    put64((u64)note + NOTE_MARK_FROM, live_from[i]); put64((u64)note + NOTE_MARK_TO, live_to[i]);
    put64((u64)note + NOTE_PLAIN, live_plain); put64((u64)note + NOTE_NARROW, live_narrow);
    put64((u64)note + NOTE_WRAP, live_wrap); put64((u64)note + NOTE_HIDE, (u64)live_hide);
    put64((u64)note + NOTE_HIDE_COUNT, live_hides); put64((u64)note + NOTE_REDRAW, 0);
    put64((u64)note + NOTE_KEY_COUNT, 0); put64((u64)note + NOTE_WIDE, 0); put64((u64)note + NOTE_ROW_LOOK, 0);
    note[NOTE_ROW] = 0; put64((u64)note + NOTE_MARKED, any_marked()); put64((u64)note + NOTE_LINES, text_lines);
    put64((u64)note + NOTE_SETTINGS, (u64)live_settings[i]); note[NOTE_TELL] = 0; note[NOTE_MARGIN] = 0; note[NOTE_BAR] = 0;
    put64((u64)note + NOTE_HOLD, live_holds == i); put64((u64)note + NOTE_FROM, 0); put64((u64)note + NOTE_TO, 0);
    // (what any_marked means)
    // What the extension should know: which letters are marked, what was tried, and your answer.
    for (u64 k = 1; k < ext_count; k++) if (live_to[k] && ext_before[k] >> WHEN_KEY & 1) {
        put64((u64)note + NOTE_FROM, live_from[k]); put64((u64)note + NOTE_TO, live_to[k]);
    }
    put64((u64)note + NOTE_AGAIN, 0); put64((u64)note + NOTE_LIST, live_tried);
    put_short(note + NOTE_WORDS, live_words, 400);
    // Call it. (A net lies under it: if it does something forbidden, it's switched off, and Needle goes on.)
    u8 *text_was = text; u64 length_was = text_length; u64 at_was = at; u64 after_was = live_is_after; live_call_raw(i);
    text_length = get64((u64)note + NOTE_LENGTH); at = get64((u64)note + NOTE_AT); live_changed = get64((u64)note + NOTE_CHANGED);
    // It wants a line to be drawn again. Those between are drawn along with it.
    u64 again_ = get64((u64)note + NOTE_AGAIN);
    if (again_) {
        again_--;
        if (dirty_from == dirty_to) {
            dirty_from = again_; dirty_to = again_ + 1;
        } else {
            if (again_ < dirty_from) dirty_from = again_;
            if (again_ + 1 > dirty_to) dirty_to = again_ + 1;
        }
    }
    // What does it want now? Keys to be pressed, another text, a question, a list, a page ...
    live_mark(i); live_view(i); if (get64((u64)note + NOTE_HOLD)) live_holds = i; else if (live_holds == i) live_holds = 0;
    u64 *kp = (u64 *)get64((u64)note + NOTE_KEYS); u64 kn = get64((u64)note + NOTE_KEY_COUNT);
    if (kn && kn <= 2000) { live_key_at = 0; live_key_count = kn; for (u64 k = 0; k < kn; k++) live_keys[k] = kp[k]; }
    u64 line_ = get64((u64)note + NOTE_LINE); u64 list_ = get64((u64)note + NOTE_LIST);
    u64 want = get64((u64)note + NOTE_WANT); u64 skips = get64((u64)note + NOTE_SKIP);
    u8 *was = (u8 *)get64((u64)note + NOTE_WAS); u64 was_size = get64((u64)note + NOTE_WAS_SIZE); u8 question[210];
    copy(question, note + NOTE_QUESTION, 208); question[208] = 0;
    u64 pt = get64((u64)note + NOTE_PEEK); u64 pn = get64((u64)note + NOTE_PEEK_SIZE); u64 pa = get64((u64)note + NOTE_PEEK_AT);
    if (note[NOTE_TELL]) put_short(live_said, note + NOTE_TELL, 200);
    // It may have changed the text. Only those are allowed to that say so in their head. For the others the old text is put back.
    text = text_was; if (text_length + 8 > text_room) text_length = length_was;
    live_is_after = 0;
    if (was) {
        if (!ext_text[i] || deep > 4) {
            copy(text, was, was_size); text_length = was_size; at = at_was; put_short(live_said, ext_called(i), 40);
            add(live_said, (u8 *)" may not change the text, so it was put back");
        }
        else {  // (a save that takes spaces away has saved them too: not "changed")
            u64 clean = when == WHEN_SAVE && !live_changed; live_compare(i, was, was_size, deep); if (clean) live_changed = 0;
        }
        give(was); live_all = 1;
    // changed behind our back: start again
    } else if (text_length != length_was) { live_changed = 1; live_all = 1; live_moment(WHEN_OPEN, 0, 0, deep + 1); }
    if (at > text_length) at = text_length;
    if (want == WANT_SAVE) live_save();
    if (want == WANT_LEAVE) live_leaves = 1;
    if (want == WANT_GO) live_go_to(question, line_);
    if (want == WANT_BUILD) live_build();
    if (want == WANT_TRY && deep < 4) { live_try(i, deep); want = 0; }
    live_is_after = after_was; live_want = want; copy(live_question, question, 210); live_list = list_; peek_text = pt;
    peek_size = pn; peek_at = pa; return skips;
}

// live_call: the same, and as long as it asks you something: ask, and call it again with the answer. The screen is drawn first,
// so you see what the question is about (or the other text, if it said peek).
void draw_text();                                          // further down: needle/editor/draw.c
u64 live_call(u64 i, u64 when, u64 what, u64 deep)
{
    if (!live_go[i] || deep > 6) return 0;
    u64 skips = live_once(i, when, what, deep);
    while (live_want == WANT_WORDS || live_want == WANT_KEY || live_want == WANT_LIST) {
        if (live_want == WANT_LIST) {
            u8 title[210]; copy(title, live_question, 210); u64 which = list_ask(title, (u8 *)live_list); live_all = 1;
            if (live_once(i, WHEN_ANSWER, which, deep)) skips = 1; continue;
        }
        u64 words_ = live_want == WANT_WORDS; u64 got = 0; u8 question[210]; copy(question, live_question, 210);
        if (peek_text && !words_) {                        // another text for a moment: draw that one, and take ours back
            u8 *t = text; u64 n = text_length; u64 a = at; u64 o = top; text = (u8 *)peek_text; text_length = peek_size;
            at = peek_at; if (at > text_length) at = text_length;
            top = at; live_all = 1; live_peeks = 1; draw_text(); live_peeks = 0; text = t; text_length = n; at = a; top = o;
            live_all = 1;
        } else draw_text();
        live_words[0] = 0;
        if (words_) { got = ask_text(question, live_words, 200); if (asked_esc) got = 2; }
        else { draw_bar(rows - 1, question, BRIGHT); got = key(); if (play_over()) got = ESC; }
        live_all = 1; if (live_once(i, WHEN_ANSWER, got, deep)) skips = 1;
        live_words[0] = 0;
    }
    return skips;
}

// live_moment: a moment without an answer: tell everyone who wants to know (but one).
void live_moment(u64 when, u64 what, u64 but, u64 deep)
{
    for (u64 i = 1; i < ext_count; i++) if (i != but && (ext_before[i] | ext_instead[i] | ext_after[i]) >> when & 1) live_call(i,
        when, what, deep);
}

// live_change: the text was changed: here were old_size letters, and now there are new_size.
void live_change(u64 but, u64 place_, u8 *old, u64 old_size, u64 new_size, u64 deep)
{
    live_changed = 1;
    for (u64 i = 1; i < ext_count; i++) {
        if (i == but || !live_go[i] || !((ext_before[i] | ext_instead[i] | ext_after[i]) >> WHEN_CHANGE & 1)) continue;
        put64((u64)note + NOTE_CHANGE_AT, place_); put64((u64)note + NOTE_OLD, (u64)old);
        put64((u64)note + NOTE_OLD_SIZE, old_size); put64((u64)note + NOTE_NEW_SIZE, new_size);
        put64((u64)note + NOTE_BY, (u64)ext_called(but)); live_call(i, WHEN_CHANGE, 0, deep);
    }
}

// live_before: a moment that can be stopped, or done by one of them. 0 = Needle does its own thing now, 1 = one did it instead,
// 2 = one said skip().   live_after: when it's done.
u64 live_before(u64 when, u64 what)
{
    u64 bit = (u64)1 << when;
    // Does one of them have the keys now (the list of files at the left)? Then it's asked first, and what it takes the others
    // never see.
    u64 first = 0; if (when == WHEN_KEY) first = live_holds; if (first && live_call(first, when, what, 0)) return 2;
    for (u64 i = 1; i < ext_count; i++) if (i != first && ext_before[i] & bit && live_call(i, when, what, 0)) return 2;
    for (u64 i = 1; i < ext_count; i++) if (ext_instead[i] & bit && live_go[i]) {
        if (live_call(i, when, what, 0)) return 2; return 1;
    }
    return 0;
}
// live_after: call every extension that wants to know that this has just happened.
void live_after(u64 when, u64 what)
{
    for (u64 i = 1; i < ext_count; i++) if (ext_after[i] >> when & 1) {
        live_is_after = 1; live_call(i, when, what, 0); live_is_after = 0;
    }
}

// live_save: save the text. Needle can't do that itself: one of the extensions does.
void live_save()
{
    u64 r = live_before(WHEN_SAVE, 0);
    if (r == 0) put_short(live_said, (u8 *)"nothing here can save: switch on the extension save", 200);
    if (r == 1) live_after(WHEN_SAVE, 0);
}

// live_key: does this key belong to one of them? Then it's its turn, and the answer is 1.
u64 live_key(u64 k)
{
    if (!key_free(k)) return 0;
    for (u64 i = 1; i < ext_count; i++) if (live_go[i]) for (u64 w = 1; w < 40; w++) {
        u64 its = key_of(i, w); if (!key_line_there) break; if (its == k) { live_call(i, WHEN_ACTION, w, 0); return 1; }
    }
    return 0;
}
// live_set: a setting of this one was changed: tell it.
void live_set(u64 i)
{
    if (!live_go[i]) return; give(live_settings[i]); live_settings[i] = note_settings(i); live_call(i, WHEN_SETTINGS, 0, 0);
}
