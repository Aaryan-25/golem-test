// texts: goes from one text to another
// needs: reopen
// touches: end
// key: last = Ctrl+N  To the text you had open before this one
// key: list = F11  Choose from the texts you had open
// info: Ctrl+N again brings you back, so two texts are always one key apart. The cursor is where you left it.
// info: Leaving a text asks if it isn't saved. Undo begins anew in each text you go to.

u8 *rows_; u64 waiting;
// touch: the first key goes back to the text before, the second one shows a list of all.
void touch(u64 when, u64 what)
{
    if (when == WHEN_END) { give(rows_); rows_ = 0; return; }
    u8 n[210];
    if (when == WHEN_ACTION && what == 1) { if (recent(n, 0)) please_go(n, 0); else tell((u8 *)"there was no other text yet"); }
    if (when == WHEN_ACTION && what == 2) {
        if (!rows_) rows_ = take(24000);
        if (!rows_) return;
        rows_[0] = 0; for (u64 i = 0; i < 100 && recent(n, i); i++) { add(rows_, n); add(rows_, (u8 *)"\n"); }
        if (rows_[0]) { waiting = 1; ask_list((u8 *)" Texts", rows_); } else tell((u8 *)"there was no other text yet");
    }
    if (when == WHEN_ANSWER && waiting) { waiting = 0; if (what && recent(n, what - 1)) please_go(n, 0); }
}
