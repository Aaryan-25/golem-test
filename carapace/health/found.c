// carapace/health/found.c: health: what was found, and the page while it tests
// (It goes on in carapace/health/parts.c, carapace/health/whole.c, carapace/health/hands.c, carapace/health/drivers.c, carapace/health/health.c.)
//
// How healthy is every part of this PC, and who runs it? (Simple Trick: diagnostics)
//
// The command "health" tests everything, writes what it found to eye\health.txt, and opens Eye, which draws it
// (eye/pages/health.c). It changes nothing on the PC: it writes one file of 1 MB on the pendrive and takes it away again, and it
// only asks the disk inside for its own record.
//
// THE FILE, one line for each thing, its pieces apart by |
//   tested|2026-12-23_1840-10
//   health|VERDICT|PART|IN WORDS            the verdict: fine, look or unknown ("can't tell")
//   driver|WHO|PART|NUMBERS|IN WORDS|HOW HARD     who runs it: golem, firmware, nobody, or idle (it needs no driver)
//   raw|...                                 the disk's own numbers, for reports only

u8 *found_text; u64 found_size; enum { FOUND_ROOM = 60000 };
// found_put: add some text to what the test found (that becomes the file which Eye shows). When it's full, the rest is left out.
void found_put(u8 *t)
{
    u64 n = length(t); if (found_size + n + 8 > FOUND_ROOM) return; copy(found_text + found_size, t, n + 1);
    found_size = found_size + n;
}
// found_line: one line of that file, its first four fields with bars between them: what kind of line, which part, and two more.
void found_line(u8 *a, u8 *b, u8 *c, u8 *d)
{
    found_put(a); found_put((u8 *)"|"); found_put(b); found_put((u8 *)"|"); found_put(c); found_put((u8 *)"|"); found_put(d);
}

// h: the sentence that is being made.   say_, say_number: put more behind it.   health_says: it's finished; it goes into the file
// and on the screen.
u8 h[900];
// say_: put words into the row of health that is being written, as long as they fit.
void say_(u8 *t) { if (length(h) + length(t) < 890) add(h, t); }
// say_number: the same as say_, for a number.
void say_number(u64 n) { u8 t[24]; t[0] = 0; add_number(t, n, 0); say_(t); }
// THE LIST WHILE IT TESTS. Every part stands on the screen from the beginning, each with a place of its own: first "waiting",
// then "testing ...", then what was found. So you see what it's doing, and read the first ones while the others are still tested.
// (It's Eye's page HEALTH in plain letters: the verdict at the left, then the part, then the words.) In a task there is nobody
// who looks, so there everything is written one below the other, as before.
enum { TEST_PARTS = 9, TEST_WORDS = 36 };                  // how many parts; in which column the words begin
u64 tests_on;                                              // 1 = the list is on the screen
// test_part: the name of part number i, in the order they're tested.
u8 *test_part(u64 i)
{
    if (i == 0) return (u8 *)"Processor";
    if (i == 1) return (u8 *)"Its other cores";
    if (i == 2) return (u8 *)"Memory";
    if (i == 3) { if (on_disk()) return (u8 *)"Golem's disk"; return (u8 *)"Pendrive"; }
    if (i == 4) { if (on_disk()) return (u8 *)"All of Golem's disk"; return (u8 *)"Whole pendrive"; }
    if (i == 5) return (u8 *)"Battery";
    if (i == 6) return (u8 *)"Disk inside";
    if (i == 7) return (u8 *)"Internet";
    return (u8 *)"Golem itself";
}
// test_high: how many lines each part gets: as many as fit, at most 3. (The title needs 2 lines, the lowest one 2.)
u64 test_high()
{
    u64 n = 1; if (rows > TEST_PARTS + 4) n = (rows - 4) / TEST_PARTS;
    if (n > 3) n = 3;
    return n;
}
// test_put: a text at this place, and nothing of an older one behind it. It isn't part of a report.
void test_put(u64 x, u64 y, u8 *t, u64 wide_)
{
    u8 b[300]; if (x + 1 >= columns) return;
    if (x + wide_ >= columns) wide_ = columns - x - 1;
    if (wide_ > 290) wide_ = 290;
    u64 n = 0; while (t[n] && n < wide_) { b[n] = t[n]; n++; }
    while (n < wide_) { b[n] = ' '; n++; }
    b[n] = 0; u8 *r = record; record = 0; cursor(x, y); show(b); record = r;
}
// test_row: what stands beside this part now: a word at the left, and the sentence, broken at its spaces. (If it's too long for
// the place, the end is missing here. Eye shows all of it afterwards.)
void test_row(u64 i, u8 *state, u8 *t)
{
    u64 high_ = test_high(); u64 y = 2 + i * high_; u64 wide_ = columns - TEST_WORDS - 2; if (wide_ > 200) wide_ = 200;
    color(BRIGHT); test_put(2, y, state, 12); test_put(14, y, test_part(i), 21); color(NORMAL);
    for (u64 k = 0; k < high_; k++) {
        u64 n = 0; while (t[n] && n < wide_) n++;
        if (t[n]) { u64 m = n; while (m > 0 && t[m] != ' ') m--; if (m) n = m; }
        u8 one[220]; copy(one, t, n); one[n] = 0; t = t + n; while (*t == ' ') t++;
        // (one line between two parts stays empty, if there is room for three)
        if (k == 2) one[0] = 0;
        test_put(TEST_WORDS, y + k, one, wide_);
    }
}
// test_now: this part is being tested now.
void test_now(u64 i) { if (tests_on) test_row(i, (u8 *)"testing ...", (u8 *)""); }
// test_low: one line at the bottom, about what goes on.
void test_low(u8 *t) { if (tests_on) test_put(2, rows - 1, t, columns - 3); else show_line(t); }
// tests_begin: put the list there. Lantern's page isn't needed for it: this needs the whole screen.
void tests_begin()
{
    tests_on = !record || play; if (!tests_on) return;
    if (page_text) page_drop();
    color(NORMAL); clear(); ask(screen, 64, screen, 0, 0, 0, 0, 0);          // (no blinking cursor)
    color(BRIGHT); test_put(2, 0, (u8 *)"HEALTH", 12); color(NORMAL);
    test_put(14, 0, (u8 *)"every part of this PC, one after the other", columns - 16);
    for (u64 i = 0; i < TEST_PARTS; i++) test_row(i, (u8 *)"waiting", (u8 *)"");
}
// tests_end: from here on the screen is an ordinary one again.
void tests_end()
{
    if (!tests_on) return;
    tests_on = 0; cursor(0, rows - 1); ask(screen, 64, screen, 1, 0, 0, 0, 0);
}
// health_says: the verdict about one part: into the file for Eye, and onto the screen. "h" holds the sentence, and is empty again
// afterwards.
void health_says(u8 *verdict, u8 *part_)
{
    found_line((u8 *)"health", verdict, part_, h); found_put((u8 *)"\n");
    if (tests_on) {
        u8 *word = (u8 *)"CAN'T TELL";
        if (same(verdict, (u8 *)"fine")) word = (u8 *)"FINE";
        if (same(verdict, (u8 *)"look")) word = (u8 *)"LOOK";
        for (u64 i = 0; i < TEST_PARTS; i++) if (same(test_part(i), part_)) test_row(i, word, h);
        h[0] = 0; return;
    }
    if (same(verdict, (u8 *)"fine")) show((u8 *)"  ok    ");
    else if (same(verdict, (u8 *)"look")) show((u8 *)"  LOOK  ");
    else show((u8 *)"  ?     ");
    show(part_); show((u8 *)": "); show_line(h); h[0] = 0;
}
