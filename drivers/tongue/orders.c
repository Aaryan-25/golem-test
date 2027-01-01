// drivers/tongue/orders.c: every order: if, while, a new name
// (It belongs to drivers/tongue/things.c, which says what all of it is about.)

// t_fields: the list of fields in a block: for each one its letters and how many bits. Some entries are only gaps, or change how
// the next ones are read.
void t_fields(u64 here, u64 end, u64 region, u64 how, u64 special)
{
    u64 bit = 0;
    while (t_at < end && !t_wrong[0]) {
        u64 c = *(u8 *)t_at;
        if (c == 0) { t_at++; bit = bit + t_length(); }
        else if (c == 1) { how = (how & 0xf0) | (*(u8 *)(t_at + 1) & 15); t_at = t_at + 3; }
        else if (c == 3) { how = (how & 0xf0) | (*(u8 *)(t_at + 1) & 15); t_at = t_at + 4; }
        else if (c == 2) { t_at++; if (is_name(*(u8 *)t_at)) t_name(here, 0); else { t_at++; u64 e = t_end(); t_at = e; } }
        else {
            u64 l = get32(t_at); t_at = t_at + 4; u64 bits = t_length(); u64 n = name_make(here, l, K_FIELD);
            put64(n + N_A, region); put64(n + N_B, bit); put64(n + N_C, bits); put64(n + N_D, how); put64(n + N_E, special);
            bit = bit + bits;
        }
    }
    t_at = end;
}
// t_inside: a block of the tree with a name: everything in it lies below that name.
void t_inside(u64 own, u64 n, u64 end)
{
    u64 was = get64(own + OWN_HERE * 8);
    if (n) { put64(own + OWN_HERE * 8, n); t_lines(own, end); put64(own + OWN_HERE * 8, was); } t_at = end;
}

// t_do: one line. First the orders that make names, then if and while. Everything else is a sum whose answer nobody wants.
u64 t_do(u64 own)
{
    u64 from = t_at; u64 o = t_byte(); u64 here = get64(own + OWN_HERE * 8); if (o == 0x5b) o = 0x5b00 | t_byte();
    if (o == 0xa3 || o == 0xcc) return 0;
    if (o == 0x08) {
        u64 n = t_name(here, 1); u64 x = t_term(own); put64(n + N_KIND, K_NAME); put64(n + N_A, another(x)); return 0;
    }
    if (o == 0x06) {
        u64 a = t_name(here, 0); u64 n = t_name(here, 1); if (a) { put64(n + N_KIND, K_ALSO); put64(n + N_A, a); } return 0;
    }
    // (a name of another table that this PC doesn't have: go past it)
    if (o == 0x10) { u64 end = t_end(); u64 n = t_name(here, 0); t_inside(own, n, end); return 0; }
    // A program: it isn't run now, only remembered with its name.
    if (o == 0x14) {
        u64 end = t_end(); u64 n = t_name(here, 1); u64 f = t_byte(); put64(n + N_KIND, K_PROGRAM); put64(n + N_A, t_at);
        put64(n + N_B, end); put64(n + N_C, f & 7); t_at = end; return 0;
    }
    // These only announce a name.
    if (o == 0x15) { t_name(here, 0); t_at = t_at + 2; return 0; }
    if (o == 0x5b01) { t_name(here, 1); t_at++; return 0; }
    if (o == 0x5b02) { t_name(here, 1); return 0; }
    if (o == 0x5b80) {
        // A region: a stretch of memory, of doors, or of a chip's card.
        u64 n = t_name(here, 1); u64 sort = t_byte(); u64 a = t_number(own); u64 l = t_number(own); put64(n + N_KIND, K_REGION);
        put64(n + N_A, sort); put64(n + N_B, a); put64(n + N_C, l); return 0;
    }
    if (o == 0x5b81) {
        // The fields of a region: which bits of it have which name.
        u64 end = t_end(); u64 r = t_name(here, 0); u64 how = t_byte(); if (r) t_fields(here, end, r, how, 0); t_at = end;
        return 0;
    }
    if (o == 0x5b86) {
        // Fields behind a number and a door: first the number is written, then the door has the value. (5b87 is the same with
        // banks.)
        u64 end = t_end(); u64 a = t_name(here, 0); u64 b = t_name(here, 0); u64 how = t_byte(); u64 e = t_take(32); put64(e, 1);
        put64(e + 8, a); put64(e + 16, b); if (a && b) t_fields(here, end, 0, how, e); t_at = end; return 0;
    }
    if (o == 0x5b87) {
        u64 end = t_end(); u64 r = t_name(here, 0); u64 a = t_name(here, 0); u64 e = t_take(32); put64(e, 2); put64(e + 8, a);
        put64(e + 24, t_number(own)); u64 how = t_byte(); if (r && a) t_fields(here, end, r, how, e); t_at = end; return 0;
    }
    // Devices and the like: go inside, they have names of their own.
    if (o == 0x5b82 || o == 0x5b85) { u64 end = t_end(); u64 n = t_name(here, 1); t_inside(own, n, end); return 0; }
    if (o == 0x5b83) { u64 end = t_end(); u64 n = t_name(here, 1); t_at = t_at + 6; t_inside(own, n, end); return 0; }
    if (o == 0x5b84) { u64 end = t_end(); u64 n = t_name(here, 1); t_at = t_at + 3; t_inside(own, n, end); return 0; }
    // give a name to some bits in a row of bytes
    if ((o >= 0x8a && o <= 0x8d) || o == 0x8f || o == 0x5b13) {
        u64 x = plain_(t_term(own)); u64 i = t_number(own); u64 bits = 32; if (o == 0x8b) bits = 16; if (o == 0x8c) bits = 8;
        if (o == 0x8d) bits = 1; if (o == 0x8f) bits = 64; if (o == 0x5b13) bits = t_number(own); else if (o != 0x8d) i = i * 8;
        u64 n = t_name(here, 1); if (sort_(x) != T_BYTES) { t_stop((u8 *)"bytes were wanted, and there are none", 0); return 0; }
        put64(n + N_KIND, K_PIECE); put64(n + N_A, x); put64(n + N_B, i); put64(n + N_C, bits); return 0;
    }
    if (o == 0xa0) {                                       // if, and the else that may stand behind it
        u64 end = t_end(); u64 yes_ = t_number(own); u64 how = 0; if (yes_ && !t_wrong[0]) how = t_lines(own, end);
        t_at = end;
        if (*(u8 *)t_at == 0xa1 && !how) { t_at++; end = t_end(); if (!yes_ && !t_wrong[0]) how = t_lines(own, end); t_at = end; }
        return how;
    }
    // (an else whose if left the loop: never reached)
    if (o == 0xa1) { u64 end = t_end(); t_at = end; return 0; }
    if (o == 0xa2) {
        u64 end = t_end(); u64 again = t_at;
        while (!t_wrong[0]) {
            t_at = again; if (!t_number(own)) break; u64 how = t_lines(own, end); if (how == 1) return 1; if (how == 2) break;
            t_steps++;
        }
        t_at = end; return 0;
    }
    if (o == 0xa4) { t_answer = t_term(own); return 1; }
    if (o == 0xa5) return 2;
    if (o == 0x9f) return 3;
    t_at = from; t_term(own); return 0;
}
