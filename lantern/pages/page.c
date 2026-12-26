// lantern/pages/page.c: a page: what a command showed (check, log, update ...), to read inside Lantern
//
// Golem ran the command and put what it showed on the desk (golem/open/program.c). Here it's cut into lines, and drawn from line
// "read_top" on. If it ends with a question, y or n answers it, and Golem goes on with the command.

enum { DESK_PAGE = 5400, DESK_PAGE_SIZE = 5408, DESK_PAGE_NEW = 5416, DESK_ASKS = 5424, DESK_KNOWS = 5432, DESK_FACE = 5440,
    DESK_TITLE = 5448 };
u8 *read_text; u64 read_size;                              // the text (0 = there is none) and how long it is
u64 read_asks;                                             // 1 = it ends with a question
u64 read_count, read_top;                                  // how many lines it has, and the first one you see
u8 read_title[24];                                         // the big word above it

// The same text can stand on a page of its own, or as an answer at the right of the text box (lantern/box/answer.c). Only its
// place is another one then.
u64 answer_on;                                             // 1 = it's an answer
enum { ANSWER_LINES = 6 };                                 // so many lines of an answer you see at once
u64 bar_x();                                               // further down: lantern/box/box.c: where the text box begins
// answer_col: the column where an answer begins, right of the box.
u64 answer_col() { return bar_x() + 66; }                  // (the box is 60 letters wide, and there's a gap)
// page_wide: how many letters fit into a line of it.
u64 page_wide() { if (answer_on) return columns - answer_col() - 4; return right_wide(); }
// page_high: how many lines of it you see at once.
u64 page_high() { if (answer_on) return ANSWER_LINES; return right_lines(); }
// page_col: the column where it begins.
u64 page_col() { if (answer_on) return answer_col(); return right_col; }
// page_row: the line where it begins.
u64 page_row() { if (answer_on) return bar_row - 4; return 1; }
// page_next: where the line after this one begins. A line that is too long goes on in the next.
u64 page_next(u64 at_)
{
    u64 n = 0; while (at_ + n < read_size && read_text[at_ + n] != '\n' && n < page_wide()) n++;
    // (broken at a space)
    if (n == page_wide() && at_ + n < read_size && read_text[at_ + n] != '\n') {
        u64 k = n;
        while (k > n / 2 && read_text[at_ + k - 1] != ' ') k--;
        if (k > n / 2) n = k;
    }
    at_ = at_ + n; if (at_ < read_size && read_text[at_] == '\n') at_++; return at_;
}
// page_load: take it from the desk, as it is.
void page_load(u8 *desk_)
{
    u64 d = (u64)desk_; read_text = (u8 *)get64(d + DESK_PAGE);
    read_size = get64(d + DESK_PAGE_SIZE); read_asks = get64(d + DESK_ASKS); read_count = 0;
    read_top = 0;
    if (!read_text) return;
    while (read_size > 0 && read_text[read_size - 1] <= ' ') read_size--;                    // empty lines at the end
    for (u64 i = 0; i < 20; i++) { u64 c = desk_[DESK_TITLE + i]; if (c >= 'a' && c <= 'z') c = c - 32; read_title[i] = (u8)c; }
}
// page_count: how many lines is it? (Only known when its place is.)
void page_count() { read_count = 0; if (read_text) for (u64 p = 0; p < read_size; p = page_next(p)) read_count++; }
// page_last: how far down can you go?   page_go: to this line.
u64 page_last() { if (read_count > page_high()) return read_count - page_high(); return 0; }
// page_go: show the page from this line on, but never beyond its last screenful.
void page_go(u64 top) { if (top > page_last()) top = page_last(); read_top = top; }
// page_draw: write the lines that fit now. A long line goes on in the next one.
void page_draw()
{
    u64 p = 0; for (u64 i = 0; i < read_top; i++) p = page_next(p);
    for (u64 i = 0; i < page_high(); i++) {
        u8 t[200]; u64 to = page_next(p); u64 n = 0;
        while (p + n < to && read_text[p + n] != '\n') {
            t[n] = read_text[p + n]; n++;
        }
        t[n] = 0; put_at(page_col(), page_row() + i, t, page_wide(), BRIGHT); p = page_next(p);
    }
}
// page_where: which lines you see, if they aren't all there.
void page_where(u8 *t)
{
    t[0] = 0; if (read_asks) { add(t, (u8 *)"y: yes     n: no"); return; }
    if (!page_last()) return;
    add(t, (u8 *)"lines "); add_number(t, read_top + 1, 0); add(t, (u8 *)" to ");
    add_number(t, read_top + page_high(), 0); add(t, (u8 *)" of "); add_number(t, read_count, 0);
}
