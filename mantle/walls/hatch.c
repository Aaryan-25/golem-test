// mantle/walls/hatch.c: the hatch in the second wall: what the small room asks for, and how
//
// THE SECOND WALL stands around Mantle itself while it answers a room (mantle/walls/second.c). Mantle sits in a small room then:
// the memory of the room it looks after is there, its parts, and Mantle's own program. Golem isn't there, nor the firmware, nor
// your files, nor the lists of the first wall. Whoever tricks Mantle into reading or writing at a wrong place only reaches what
// is in the small room.
//
// But now and then an answer needs something from outside: a key, a piece of a big disk, the time. For that there's ONE HATCH. On
// this side a question is a number, up to three more numbers, and sometimes a few bytes. They're laid into a box (one page), and
// then the processor goes over to the big side. There the question is looked at, answered (mantle/walls/asked.c), and the answer
// comes back in the same box. No question ever says at which place in memory something lies. Only Golem's side knows places.
//
// HOW TO READ THE OTHER SCRIPTS: where something needs the big side there's a line like
//     if (small_side) return hatch(ASK_KEY, 0, 0, 0);
// Without the second wall small_side is always 0, and everything is done at once, as it always was.

// 1 = this is the Mantle in the small room. (In the small room every shared variable is another one than on the big side: a copy,
// at the same place. So this one is 1 there and 0 here, at the same time.)
u64 small_side;
// 1 = this room's Mantle was caught at the second wall: nothing of the room is believed any more, and nothing is kept.
u64 spoiled;
// (mantle/walls/second.c) the bridge: 0 = no second wall stands now.   1 = the small room is new, and gets all variables
u64 second_at; u64 second_fresh;
// (mantle/walls/asked.c, asked_sees) The keys that the big side handed out:
u64 asked_key, asked_out, asked_last;                      // the last such key; when; when the small side asked for keys last
u64 asked_esc, asked_esc_last;                             // an Esc that repeats itself: how often, and when last
u64 hatch_open;                                            // where the way out begins (0 = there's no small tree: only for tests)
u64 hatch_test;                                            // 1 = a test wants the questions asked, without the small room
u64 hatch_box;                                             // the box: one page that both sides can see
// what lies where in the box: the question's number; its three numbers; the answer; more numbers of it; and bytes
enum { BOX_WHAT = 0, BOX_A = 8, BOX_B = 16, BOX_C = 24, BOX_ANSWER = 32, BOX_MORE = 40, BOX_BYTES = 256, BOX_ROOM = 2048,
    BOX_SIZE = 4096 };
// The questions. (What is looked at before each of them is done: mantle/walls/asked.c)
enum { ASK_OVER = 1, ASK_MOMENT = 2, ASK_KEY = 3, ASK_STATE = 4, ASK_MOUSE = 5, ASK_TIME = 6, ASK_SHOW = 7, ASK_TEXT = 8,
    ASK_OUTSIDE = 9, ASK_STEPPED = 10, ASK_PICTURE_WALL = 11, ASK_PICTURE_PAGE = 12, ASK_LEND = 13, ASK_HIDE = 14,
    ASK_WROTE = 15, ASK_CHUNK = 16, ASK_AWAY = 17, ASK_ONLINE = 18, ASK_SEND = 19, ASK_NEXT = 20, ASK_LOG = 21, ASK_EYE = 22,
    ASK_TONE = 23, ASK_KINDS = 24 };
u64 hatch_asked[24];                                       // how often each was asked (for the tests, and mantle measure)

void film_look();  // further down: mantle/view/film.c: is the next picture of the film due?
void hatch_does();                                         // further down: mantle/walls/asked.c: the big side answers
// hatch: ask the big side. The answer is one number; if there's more, it lies in the box.
u64 hatch(u64 what, u64 a, u64 b, u64 c)
{
    put64(hatch_box + BOX_WHAT, what); put64(hatch_box + BOX_A, a); put64(hatch_box + BOX_B, b); put64(hatch_box + BOX_C, c);
    put64(hatch_box + BOX_ANSWER, 0);
    if (hatch_open) { firmware_function go = (firmware_function)hatch_open; go(0, 0, 0, 0, 0, 0, 0, 0, 0, 0); }
    // (only for tests: no small tree, but the same questions, looked at in the same way)
    else { small_side = 0; hatch_does(); small_side = 1; }
    return get64(hatch_box + BOX_ANSWER);
}
// box_more: number i of the answer.
u64 box_more(u64 i) { return get64(hatch_box + BOX_MORE + i * 8); }
// box_bytes: where the bytes lie.
u8 *box_bytes() { return (u8 *)hatch_box + BOX_BYTES; }
// box_text: a text into the box, at most so many letters of it, and a 0. "at" is how far behind the beginning of the bytes.
void box_text(u64 at, u8 *t, u64 most) { ear_text(box_bytes() + at, t, most); }

// ---- What the other scripts of Mantle say when they need the big side. Each works on both sides.
// lets_wait: wait so many thousandths of a second. 0 = only let the firmware have a moment for itself. (On the small side nobody
// can interrupt. If the PC itself wanted something, the room stops, and then this is asked.)
void lets_wait(u64 ms) { if (small_side) hatch(ASK_MOMENT, ms, 0, 0); else if (ms) pause(ms); }
// key_looks: the key that waits, or 0.
u64 key_looks()
{
    if (!small_side) { film_look(); return key_now(); }
    u64 k = hatch(ASK_KEY, 0, 0, 0); play_x = box_more(0); play_y = box_more(1); return k;
}
// play_ends: has a task pressed everything it wanted to?
u64 play_ends() { if (small_side) return hatch(ASK_STATE, 1, 0, 0); return play_over(); }
// time_reads: the PC's clock, 16 bytes as the firmware has them. 1 = it says something.   time_says: the date and the time as a
// text, behind what is there already.
u64 time_reads(u8 *t)
{
    if (!small_side) return ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0) == 0;
    u64 r = hatch(ASK_TIME, 0, 0, 0); copy(t, box_bytes(), 16); return r;
}
void time_says(u8 *t)
{
    if (!small_side) { add_date(t); return; }
    hatch(ASK_TIME, 1, 0, 0); u8 *b = box_bytes(); b[40] = 0; add(t, b);
}
// text_says: write n letters on our screen, at this place, in this colour (the firmware's own letters: for screens that can't
// show pictures, and for the line at the bottom).
// text_cursor: the cursor stands here.   text_blinks: it may blink, or not.   text_clears: the screen is emptied.
void text_says(u64 x, u64 y, u64 c, u8 *t, u64 n)
{
    if (x < columns && n > columns - x) n = columns - x;
    if (!small_side) { cursor(x, y); color(c); show_n(t, n); if (c != NORMAL) color(NORMAL); return; }
    if (n > 200) n = 200;
    copy(box_bytes(), t, n); hatch(ASK_TEXT, n, x | y << 32, c);
}
void text_cursor(u64 x, u64 y) { if (small_side) hatch(ASK_TEXT, 1000, x | y << 32, 0); else cursor(x, y); }
void text_blinks(u64 on) { if (small_side) hatch(ASK_TEXT, 1001, on, 0); else ask(screen, 64, screen, on, 0, 0, 0, 0); }
void text_clears() { if (small_side) hatch(ASK_TEXT, 1002, 0, 0); else { color(NORMAL); clear(); } }
