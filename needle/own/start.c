// start: a page to begin with: the texts you had open last
// needs: reopen
// setting: most = 9 [3..20]  How many texts it shows
// info: Type start. Then up, down and Enter, or a text's number.

// extension: a page with the texts you had open last. Enter opens one.
void extension(u8 *words)
{
    u64 most = setting_number((u8 *)"most"); u64 count = 0; u64 here_ = 0; u8 n[210];
    while (count < most && recent(n, count)) count++;
    if (!count) { show_line((u8 *)"You had no text open yet. To make one: edit NAME"); return; }
    if (page_text) page_drop();                            // (it needs the whole screen)
    clear(); while (1) {
        u64 y = rows / 2 - count / 2 - 3; u64 x = columns / 2 - 24; cursor(x, y); color(BRIGHT); show((u8 *)"N E E D L E");
        color(NORMAL); cursor(x, y + 1); show((u8 *)"where were you?");
        for (u64 i = 0; i < count; i++) {
            recent(n, i); u8 t[80]; t[0] = 0; add(t, (u8 *)" "); if (i < 9) add_number(t, i + 1, 0); else add(t, (u8 *)" ");
            add(t, (u8 *)"  "); put_short(t + length(t), n, 44); while (length(t) < 50) add(t, (u8 *)" ");
            cursor(x, y + 3 + i); if (i == here_) color(TURNED);
            show(t); color(NORMAL);
        }
        cursor(x, y + 4 + count); show((u8 *)"Enter: open it   Esc: back");
        u64 k = key(); if (k == ESC) break;
        if (k == UP && here_) here_--;
        if (k == DOWN && here_ + 1 < count) here_++;
        if (k >= '1' && k <= '9' && k - '1' < count) { here_ = k - '1'; k = 13; }
        if (k == 13) { recent(n, here_); please_go(n, 0); break; }
    }
    clear();
}
