// drivers/tongue/values.c: what is in a place, and one sort of thing as another
// (It belongs to drivers/tongue/things.c, which says what all of it is about.)

// ---- Things: what is in a place, and one sort as another
// what_is_at: what lies in the place p (a T_PLACE).
u64 what_is_at(u64 p)                                      // p is a T_PLACE
{
    u64 k = get64(p + 8); u64 w = get64(p + 16);
    if (k == P_NAME) return t_ask_name(w);
    if (k == P_BYTE) return number_(*(u8 *)w);
    if (k == P_BOX || k == P_GIVEN) return get64(w);
    return 0;
}
// plain_: follow places until there's a real thing
u64 plain_(u64 x) { for (u64 i = 0; i < 8 && sort_(x) == T_PLACE; i++) x = what_is_at(x); return x; }
// number_of: anything as a number.
u64 number_of(u64 x)
{
    x = plain_(x); u64 k = sort_(x); if (k == T_NUMBER) return get64(x + 8);
    if (k == T_BYTES) {
        u8 *b = (u8 *)get64(x + 8); u64 n = 0; for (u64 i = 0; i < get64(x + 16) && i < 8; i++) n = n | (u64)b[i] << (i * 8);
        return n & t_all;
    }
    if (k == T_TEXT) {
        u8 *b = (u8 *)get64(x + 8); u64 n = 0; if (b[0] == '0' && lower(b[1]) == 'x') b = b + 2;
        while (is_number(*b) || (lower(*b) >= 'a' && lower(*b) <= 'f')) { n = n * 16 + hex_value(lower(*b)); b++; }
        return n & t_all;
    }
    t_stop((u8 *)"a number was wanted, and there is none", 0); return 0;
}
// bytes_of: anything as a row of bytes.
u64 bytes_of(u64 x)
{
    x = plain_(x); u64 k = sort_(x); if (k == T_BYTES) return x;
    if (k == T_TEXT) return thing(T_BYTES, get64(x + 8), get64(x + 16) + 1);
    u64 p = t_take(8); u64 n = 8; if (t_all == 0xffffffff) n = 4;
    put64(p, number_of(x)); return thing(T_BYTES, p, n);
}
// text_of: any thing as a text. Numbers are written with 16 or with 10 digits ("as").
u64 text_of(u64 x, u64 as)
{
    x = plain_(x); u64 k = sort_(x); if (k == T_TEXT) return x;
    if (k == T_BYTES) {
        u64 n = get64(x + 16); u64 p = t_take(n + 1); copy((u8 *)p, (u8 *)get64(x + 8), n);
        return thing(T_TEXT, p, length((u8 *)p));
    }
    u64 v = number_of(x); u64 p = t_take(32); u8 *t = (u8 *)p;
    if (as == 10) add_number(t, v, 0);
    else {
        u64 d = 16; if (t_all == 0xffffffff) d = 8;
        for (u64 i = 0; i < d; i++) {
            u64 h_ = v >> ((d - 1 - i) * 4) & 15; t[i] = (u8)('0' + h_); if (h_ > 9) t[i] = (u8)('A' + h_ - 10);
        }
    }
    return thing(T_TEXT, p, length(t));
}
// another: a second one of the same, so that changing one doesn't change the other.
u64 another(u64 x)
{
    u64 k = sort_(x);
    if (k == T_TEXT || k == T_BYTES) {
        u64 n = get64(x + 16); u64 p = t_take(n + 1); copy((u8 *)p, (u8 *)get64(x + 8), n); return thing(k, p, n);
    }
    if (k == T_LIST) {
        u64 n = get64(x + 16); u64 p = t_take(n * 8);
        for (u64 i = 0; i < n; i++) put64(p + i * 8, another(get64(get64(x + 8) + i * 8))); return thing(k, p, n);
    }
    if (k == T_NOTHING) return 0;
    return thing(k, get64(x + 8), get64(x + 16));
}
// store: put a thing into a place. What was there decides a little: a number stays a number, and bytes stay as long as they were.
void store(u64 p, u64 x)
{
    if (sort_(p) != T_PLACE) { t_stop((u8 *)"nothing can be put there", 0); return; }
    u64 k = get64(p + 8); u64 w = get64(p + 16); if (k == P_NOWHERE) return;
    if (k == P_BYTE) { u8 *b = (u8 *)w; b[0] = (u8)number_of(x); return; }
    if (k == P_BOX) { put64(w, another(x)); return; }
    if (k == P_GIVEN) { if (sort_(get64(w)) == T_PLACE) store(get64(w), x); else put64(w, another(x)); return; }
    u64 kind = get64(w + N_KIND); if (kind == K_FIELD) { field_set(w, x); return; }
    if (kind == K_PIECE) { piece_set(w, x); return; }
    if (kind != K_NAME) { t_stop((u8 *)"nothing can be put into ", get64(w)); return; }
    u64 old = sort_(get64(w + N_A)); x = plain_(x);
    if (old == T_NUMBER) put64(w + N_A, number_(number_of(x)));
    else if (old == T_TEXT) put64(w + N_A, another(text_of(x, 16)));
    else if (old == T_BYTES && sort_(x) != T_LIST) {
        u64 o = get64(w + N_A); x = bytes_of(x); u64 n = get64(o + 16);
        if (!n) put64(w + N_A, another(x));
        else {
            u64 m = get64(x + 16); if (m > n) m = n; fill((u8 *)get64(o + 8), 0, n);
            copy((u8 *)get64(o + 8), (u8 *)get64(x + 8), m);
        }
    }
    else put64(w + N_A, another(x));
}
