// drivers/tongue/run.c: running it: names, numbers and places
// (It belongs to drivers/tongue/things.c, which says what all of it is about.)

// ---- Running
// A running program has a small table of its own, "own": 8 boxes for itself (0 to 7), 7 for what it was given (8 to 14), and
// where in the tree it is (15).
enum { OWN_GIVEN = 8, OWN_HERE = 15, OWN_ALL = 16 };
u64 t_answer;                                              // what a program gave back
u64 t_do(u64 own);                                         // further down: one order, as a line of its own
// t_lines: line after line until "end". 0 = came to the end, 1 = the program gives back something and stops, 2 = leave the loop,
// 3 = the next round of the loop
u64 t_lines(u64 own, u64 end) { u64 how = 0; while (t_at < end && !how && !t_wrong[0]) how = t_do(own); return how; }

// t_run: run a program from the tree. "given": a row of boxes with what it's given.
u64 t_run(u64 n, u64 given)
{
    // Every system answers yes here, otherwise laptops leave things out
    if (get64(n + N_KIND) == K_WINDOWS) {
        u64 x = plain_(get64(given)); u64 yes_ = 0;
        if (sort_(x) == T_TEXT && starts((u8 *)get64(x + 8), (u8 *)"Windows ")) yes_ = t_all; return number_(yes_);
    }
    if (t_deep >= DEEP_MOST) { t_stop((u8 *)"too many programs inside each other", 0); return 0; }
    u64 box[16]; for (u64 i = 0; i < 16; i++) box[i] = 0;
    for (u64 i = 0; i < get64(n + N_C); i++) box[OWN_GIVEN + i] = get64(given + i * 8);
    box[OWN_HERE] = n; u64 was = t_at; t_deep++; t_answer = 0; t_at = get64(n + N_A); t_lines((u64)box, get64(n + N_B)); t_deep--;
    t_at = was; u64 a = t_answer; t_answer = 0; return a;
}
// t_ask_name: what a name stands for. A program (that is given nothing) is run.
u64 t_ask_name(u64 n)
{
    n = name_real(n); if (!n) return 0;
    u64 k = get64(n + N_KIND); if (k == K_NAME) return get64(n + N_A);
    if (k == K_FIELD) return field_get(n);
    if (k == K_PIECE) return piece_get(n);
    if (k == K_PROGRAM && !get64(n + N_C)) return t_run(n, 0);
    return 0;
}

u64 t_term(u64 own);                                       // further down: one thing, or a sum that gives one
// t_number: the next thing in the program, as a number.
u64 t_number(u64 own) { return number_of(t_term(own)); }
// place_: a place where something can be put (a variable of these tables).
u64 place_(u64 sort, u64 which) { return thing(T_PLACE, sort, which); }
// t_place: where to put something. Read from the orders.
u64 t_place(u64 own)
{
    u64 c = *(u8 *)t_at; if (c == 0) { t_at++; return place_(P_NOWHERE, 0); }
    if (c >= 0x60 && c <= 0x67) { t_at++; return place_(P_BOX, own + (c - 0x60) * 8); }
    if (c >= 0x68 && c <= 0x6e) { t_at++; return place_(P_GIVEN, own + (OWN_GIVEN + c - 0x68) * 8); }
    if (c == 0x5b && *(u8 *)(t_at + 1) == 0x31) { t_at = t_at + 2; return place_(P_NOWHERE, 0); }
    if (is_name(c)) {
        u64 n = t_name(get64(own + OWN_HERE * 8), 0);
        if (!n) { t_stop((u8 *)"a name isn't there: ", t_lost); return place_(P_NOWHERE, 0); } return place_(P_NAME, n);
    }
    u64 x = t_term(own); if (sort_(x) == T_PLACE) return x;
    t_stop((u8 *)"a place was wanted, and there is none", 0); return place_(P_NOWHERE, 0);
}
// put_and_give: give back x, and also put it at the place that comes next: most sums also put their answer somewhere.
u64 put_and_give(u64 own, u64 x) { u64 p = t_place(own); store(p, x); return x; }

// t_list: a row of things in { }. Names in it stay names, they aren't asked yet.
u64 t_list(u64 own, u64 end, u64 n)
{
    if (n > 65535) { t_stop((u8 *)"a list is too long", 0); return 0; }
    u64 p = t_take(n * 8); for (u64 i = 0; i < n && t_at < end && !t_wrong[0]; i++) {
        u64 c = *(u8 *)t_at;
        if (is_name(c)) { u64 k = t_name(get64(own + OWN_HERE * 8), 0); if (k) put64(p + i * 8, place_(P_NAME, k)); }
        else put64(p + i * 8, t_term(own));
    }
    t_at = end; return thing(T_LIST, p, n);
}
// two_texts: two texts, or two rows of bytes, one behind the other. The first says which of both they become.
u64 two_texts(u64 a, u64 b)
{
    a = plain_(a); if (sort_(a) == T_TEXT) { b = text_of(b, 16); } else { a = bytes_of(a); b = bytes_of(b); }
    u64 n = get64(a + 16); u64 m = get64(b + 16); u64 p = t_take(n + m + 1); copy((u8 *)p, (u8 *)get64(a + 8), n);
    copy((u8 *)p + n, (u8 *)get64(b + 8), m); return thing(sort_(a), p, n + m);
}
// smaller: which of two is smaller, numbers or texts: 0 = the same, 1 = a is, 2 = b is.
u64 smaller(u64 a, u64 b)                                  // 0 = the same, 1 = a is smaller, 2 = a is bigger
{
    a = plain_(a);
    if (sort_(a) == T_NUMBER) { u64 x = number_of(a); u64 y = number_of(b); if (x == y) return 0; if (x < y) return 1; return 2; }
    if (sort_(a) == T_TEXT) b = text_of(b, 16); else { a = bytes_of(a); b = bytes_of(b); }
    u64 n = get64(a + 16); u64 m = get64(b + 16); u8 *p = (u8 *)get64(a + 8); u8 *q = (u8 *)get64(b + 8);
    for (u64 i = 0; i < n && i < m; i++) { if (p[i] < q[i]) return 1; if (p[i] > q[i]) return 2; }
    if (n == m) return 0;
    if (n < m) return 1;
    return 2;
}
// truth: yes or no as a number: yes is all bits 1.
u64 truth(u64 yes_) { if (yes_) return number_(t_all); return number_(0); }

// t_match: is there a thing in this list that fits two rules? The answer is its number. (Rules: 0 always, 1 the same, 2 not
// bigger, 3 smaller, 4 not smaller, 5 bigger)
// fits: does this one fit the rule?
u64 fits(u64 rule, u64 x, u64 v)
{
    u64 c = smaller(x, v); if (rule == 0) return 1; if (rule == 1) return c == 0; if (rule == 2) return c != 2;
    if (rule == 3) return c == 1; if (rule == 4) return c != 1; return c == 2;
}
