// drivers/tongue/words.c: every word of the language that gives a value
// (It belongs to drivers/tongue/things.c, which says what all of it is about.)

// t_term: one thing. The first byte says which order it is; a few have two bytes, the first one is 5b.
u64 t_term(u64 own)
{
    t_steps++; if (t_steps > STEPS_MOST) t_stop((u8 *)"it runs too long", 0);
    if (t_wrong[0]) return 0;
    u64 o = *(u8 *)t_at; u64 here = get64(own + OWN_HERE * 8);
    if (is_name(o)) {                                      // a name. If it's a program: what it's given comes right behind it
        u64 n = t_name(here, 0); if (!n) { t_stop((u8 *)"a name isn't there: ", t_lost); return 0; }
        // It was a name. What stands behind it: a program to run, a value to read, or only a place?
        u64 k = get64(n + N_KIND);
        if (k == K_PROGRAM || k == K_WINDOWS) {
            u64 given[8]; for (u64 i = 0; i < get64(n + N_C); i++) given[i] = t_term(own); if (t_wrong[0]) return 0;
            return t_run(n, (u64)given);
        }
        if (k == K_NAME || k == K_FIELD || k == K_PIECE) return t_ask_name(n);
        return place_(P_NAME, n);
    }
    // Else the first byte says what comes. First plain values: 0, 1, all bits, numbers of 1, 2, 4, 8 bytes, a text.
    t_at++;
    if (o == 0) return number_(0);
    if (o == 1) return number_(1);
    if (o == 0xff) return number_(t_all);
    if (o == 0x0a) return number_(t_byte());
    if (o == 0x0b) { t_at = t_at + 2; return number_(get16(t_at - 2)); }
    if (o == 0x0c) { t_at = t_at + 4; return number_(get32(t_at - 4)); }
    if (o == 0x0e) { t_at = t_at + 8; return number_(get64(t_at - 8)); }
    if (o == 0x0d) { u64 p = t_at; u64 n = length((u8 *)p); t_at = t_at + n + 1; return thing(T_TEXT, p, n); }
    // A row of bytes, and lists of things.
    if (o == 0x11) {
        u64 end = t_end(); u64 n = t_number(own); u64 m = 0; if (t_at < end) m = end - t_at; if (m > n) n = m;
        if (n > 1048576) { t_stop((u8 *)"bytes that are too long", 0); return 0; } u64 p = t_take(n + 1);
        copy((u8 *)p, (u8 *)t_at, m); t_at = end; return thing(T_BYTES, p, n);
    }
    if (o == 0x12) { u64 end = t_end(); u64 n = t_byte(); return t_list(own, end, n); }
    if (o == 0x13) { u64 end = t_end(); u64 n = t_number(own); return t_list(own, end, n); }
    // The boxes of a running program: its own ones, and what it was given.
    if (o >= 0x60 && o <= 0x6e) {
        u64 x = get64(own + (o - 0x60) * 8); if (!x) t_stop((u8 *)"an empty box was read", 0); return x;
    }
    // Putting something somewhere, and pointing at a place.
    if (o == 0x70) { u64 x = t_term(own); store(t_place(own), x); return x; }
    if (o == 0x9d) {
        u64 x = t_term(own); u64 p = t_place(own);
        if (sort_(p) == T_PLACE && get64(p + 8) == P_NAME && get64(get64(p + 16) + N_KIND) == K_NAME) put64(get64(p + 16) + N_A,
            another(x));
        else store(p, x);
        return x;
    }
    if (o == 0x71) return t_place(own);
    if (o == 0x83) {
        u64 x = t_term(own);
        if (sort_(x) == T_TEXT) {
            u8 *w = (u8 *)get64(x + 8); u64 n = name_below(t_root, get32((u64)w)); if (n) return t_ask_name(n);
        }
        if (sort_(x) == T_PLACE) return what_is_at(x); return x;
    }
    // Sums with two numbers, and where the answer goes.
    if (o == 0x72 || o == 0x74 || o == 0x77 || (o >= 0x79 && o <= 0x7f) || o == 0x85) {
        // Sums. They all have the same form: two numbers, and where the answer goes.
        u64 a = t_number(own); u64 b = t_number(own); u64 x = 0;
        if (o == 0x72) x = a + b;
        else if (o == 0x74) x = a - b;
        else if (o == 0x77) x = a * b;
        else if (o == 0x79) { if (b < 64) x = a << b; }
        else if (o == 0x7a) { if (b < 64) x = a >> b; }
        else if (o == 0x7b) x = a & b;
        else if (o == 0x7c) x = flip(a & b);
        else if (o == 0x7d) x = a | b;
        else if (o == 0x7e) x = flip(a | b);
        else if (o == 0x7f) x = a ^ b;
        else { if (!b) { t_stop((u8 *)"divided by nothing", 0); return 0; } x = a % b; }
        return put_and_give(own, number_(x));
    }
    if (o == 0x78) {
        // Dividing gives two answers, so it has two places.
        u64 a = t_number(own); u64 b = t_number(own); if (!b) { t_stop((u8 *)"divided by nothing", 0); return 0; }
        store(t_place(own), number_(a % b)); return put_and_give(own, number_(a / b));
    }
    if (o == 0x80) return put_and_give(own, number_(flip(t_number(own))));
    // The highest bit that is set, and the lowest one.
    if (o == 0x81) { u64 a = t_number(own); u64 n = 0; while (a) { n++; a = a >> 1; } return put_and_give(own, number_(n)); }
    if (o == 0x82) {
        u64 a = t_number(own); u64 n = 0; if (a) { n = 1; while (!(a & 1)) { n++; a = a >> 1; } }
        return put_and_give(own, number_(n));
    }
    if (o == 0x75 || o == 0x76) {
        // One more, one less, and two texts put together.
        u64 p = t_place(own); u64 n = number_of(p); if (o == 0x75) n++; else n = n - 1; u64 x = number_(n); store(p, x); return x;
    }
    if (o == 0x73) { u64 a = t_term(own); u64 b = t_term(own); return put_and_give(own, two_texts(a, b)); }
    // two lists of resources: the first one's end mark (2 bytes) goes
    if (o == 0x84) {
        u64 a = bytes_of(t_term(own)); u64 b = bytes_of(t_term(own)); u64 n = get64(a + 16); if (n >= 2) n = n - 2;
        return put_and_give(own, two_texts(thing(T_BYTES, get64(a + 8), n), b));
    }
    // "tell the system": we're the system, and we know
    if (o == 0x86) { t_place(own); t_term(own); return 0; }
    if (o == 0x87) {
        u64 x = plain_(t_place(own)); u64 k = sort_(x);
        if (k == T_TEXT || k == T_BYTES || k == T_LIST) return number_(get64(x + 16)); return number_(8);
    }
    if (o == 0x8e) {
        u64 p = t_place(own); u64 k = sort_(plain_(p));
        if (get64(p + 8) == P_NAME) {
            u64 n = get64(get64(p + 16) + N_KIND); if (n == K_PLAIN) return number_(6); if (n == K_PROGRAM) return number_(8);
            if (n == K_FIELD) return number_(5); if (n == K_REGION) return number_(10);
        }
        return number_(k);
    }
    if (o == 0x88) {                                       // number i in a list, bytes or text
        // One thing out of a list, out of bytes, or a letter out of a text.
        u64 x = plain_(t_term(own)); u64 i = t_number(own); u64 k = sort_(x); u64 p = 0;
        if (k != T_LIST && k != T_BYTES && k != T_TEXT) { t_stop((u8 *)"a list was wanted, and there is none", 0); return 0; }
        if (i >= get64(x + 16)) { t_stop((u8 *)"a list isn't that long", 0); return 0; }
        if (k == T_LIST) p = place_(P_BOX, get64(x + 8) + i * 8); else p = place_(P_BYTE, get64(x + 8) + i);
        return put_and_give(own, p);
    }
    if (o == 0x89) {
        // Search in a list: the first thing that fits both conditions.
        u64 x = plain_(t_term(own)); u64 r1 = t_byte(); u64 a = t_term(own); u64 r2 = t_byte(); u64 b = t_term(own);
        u64 i = t_number(own); if (sort_(x) != T_LIST) { t_stop((u8 *)"a list was wanted, and there is none", 0); return 0; }
        while (i < get64(x + 16)) {
            u64 e = plain_(get64(get64(x + 8) + i * 8));
            if (sort_(e) == sort_(plain_(a)) && fits(r1, e, a) && fits(r2, e, b)) return number_(i); i++;
        }
        return number_(t_all);
    }
    // Yes and no: and, or, not, and comparing.
    if (o == 0x90) { u64 a = t_number(own); u64 b = t_number(own); return truth(a && b); }
    if (o == 0x91) { u64 a = t_number(own); u64 b = t_number(own); return truth(a || b); }
    if (o == 0x92) return truth(!t_number(own));
    if (o >= 0x93 && o <= 0x95) {
        u64 a = t_term(own); u64 b = t_term(own); if (t_wrong[0]) return 0; u64 c = smaller(a, b);
        if (o == 0x93) return truth(c == 0); if (o == 0x94) return truth(c == 2); return truth(c == 1);
    }
    // Making one kind of thing into another.
    if (o == 0x96) return put_and_give(own, another(bytes_of(t_term(own))));
    if (o == 0x97) return put_and_give(own, text_of(t_term(own), 10));
    if (o == 0x98) return put_and_give(own, text_of(t_term(own), 16));
    if (o == 0x99) return put_and_give(own, number_(number_of(t_term(own))));
    if (o == 0x9c) {
        u64 x = bytes_of(t_term(own)); u64 most = t_number(own); u64 n = get64(x + 16); if (most < n) n = most;
        u64 p = t_take(n + 1); copy((u8 *)p, (u8 *)get64(x + 8), n); return put_and_give(own, thing(T_TEXT, p, length((u8 *)p)));
    }
    if (o == 0x9e) {
        // A piece out of the middle.
        u64 x = plain_(t_term(own)); if (sort_(x) == T_NUMBER) x = bytes_of(x); u64 i = t_number(own); u64 n = t_number(own);
        u64 m = get64(x + 16); if (i > m) i = m; if (n > m - i) n = m - i; u64 p = t_take(n + 1);
        copy((u8 *)p, (u8 *)get64(x + 8) + i, n); return put_and_give(own, thing(sort_(x), p, n));
    }
    if (o == 0x5b) {
        o = t_byte();
        // is it there? Then where
        if (o == 0x12) {
            u8 *p = (u8 *)t_at;
            if (is_name(*p)) {
                u64 n = t_name(here, 0); if (!n) { t_place(own); return number_(0); } store(t_place(own), place_(P_NAME, n));
                return number_(t_all);
            }
            u64 x = t_place(own); store(t_place(own), x); return number_(t_all);
        }
        // wait, in millionths
        if (o == 0x21) { u64 n = t_number(own); if (n > 1000) n = 1000; ask(boot, 248, n, 0, 0, 0, 0, 0); return 0; }
        // wait, in thousandths
        if (o == 0x22) { u64 n = t_number(own); if (n > 1000) n = 1000; t_steps = t_steps + n * 100; pause(n); return 0; }
        // "nobody else now": nobody else is there. The answer 0 means "you have it"
        if (o == 0x23) { t_place(own); t_at = t_at + 2; return number_(0); }
        if (o == 0x27 || o == 0x24 || o == 0x26) { t_place(own); return 0; }
        if (o == 0x25) { t_place(own); t_term(own); return number_(0); }
        if (o == 0x28 || o == 0x29) {
            u64 a = t_number(own); u64 x = 0; u64 m = 1;
            while (a) {
                if (o == 0x28) { x = x + (a & 15) * m; a = a >> 4; m = m * 10; }
                else { x = x | (a % 10) * m; a = a / 10; m = m * 16; }
            }
            return put_and_give(own, number_(x));
        }
        if (o == 0x30) return number_(2);
        if (o == 0x31) return place_(P_NOWHERE, 0);
        if (o == 0x33) return number_(ticks() / 100);
        o = 0x5b00 | o;
    }
    t_stop_order(o); return 0;
}
