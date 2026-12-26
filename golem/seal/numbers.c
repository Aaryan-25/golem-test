// golem/seal/numbers.c: sums with very big numbers
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// ---- Big numbers, and ECDSA: is this signature real?
// Numbers of 256 or 384 bits, as pieces of 32 bits, smallest first. All of this only checks public things, so it doesn't
// matter if someone could time it.
u64 pieces;                  // how many: 8 or 12
u64 mod[12], mod_once, mod_two[12];      // the number we count around (like 12 on a clock), and two helpers made from it

// number_from: a big number from its bytes (biggest first).   number_hex: the same from hex text.
void number_from(u64 *to, u8 *p, u64 n)
{
    for (u64 i = 0; i < 12; i++) { to[i] = 0; }
    for (u64 i = 0; i < n; i++) to[i / 4] = to[i / 4] | (u64)p[n - 1 - i] << (i % 4 * 8);
}
// number_hex: a long number, written with signs from 0 to f, into pieces that we can work with.
void number_hex(u64 *to, u8 *t)
{
    u8 b[48]; u64 n = length(t) / 2; for (u64 i = 0; i < n; i++) b[i] = (u8)(hex_value(t[i * 2]) * 16 + hex_value(t[i * 2 + 1]));
    number_from(to, b, n);
}
// number_copy, is_zero, less (is a smaller than b?): what they say.
// number_copy: copy a big number.
void number_copy(u64 *to, u64 *a) { for (u64 i = 0; i < 12; i++) to[i] = a[i]; }
// is_zero: is a long number 0? It looks at all pieces, always.
u64 is_zero(u64 *a) { u64 x = 0; for (u64 i = 0; i < pieces; i++) x = x | a[i]; return x == 0; }
// less: is the long number a smaller than b? The biggest piece decides, so it begins there.
u64 less(u64 *a, u64 *b) { for (u64 i = pieces; i > 0;) { i--; if (a[i] != b[i]) return a[i] < b[i]; } return 0; }
// number_add and number_sub: piece by piece, and take the 1 along to the next piece. They give back what was left over.
u64 number_add(u64 *o, u64 *a, u64 *b)
{
    u64 c = 0; for (u64 i = 0; i < pieces; i++) { c = c + a[i] + b[i]; o[i] = c & 0xffffffff; c = c >> 32; } return c;
}
// number_sub: a - b for long numbers, with borrowing from piece to piece. The answer is what had to be borrowed at the end: 1 = b
// was bigger.
u64 number_sub(u64 *o, u64 *a, u64 *b)
{
    u64 c = 0; for (u64 i = 0; i < pieces; i++) { u64 d = a[i] - b[i] - c; o[i] = d & 0xffffffff; c = d >> 63; } return c;
}
// mod_add and mod_sub: like the hours on a clock: when the sum gets past "mod", take mod away once; below 0, add it once.
void mod_add(u64 *o, u64 *a, u64 *b) { u64 c = number_add(o, a, b); if (c || !less(o, mod)) number_sub(o, o, mod); }
// mod_sub: a - b, but always a number between 0 and the curve's own number: if it went below 0, that number is added once.
void mod_sub(u64 *o, u64 *a, u64 *b) { if (number_sub(o, a, b)) number_add(o, o, mod); }
// mod_times: (Montgomery's way) a * b, divided by 2^(32 * pieces). Numbers are kept multiplied by that, so it cancels out.
void mod_times(u64 *o, u64 *a, u64 *b)
{
    u64 t[14]; for (u64 i = 0; i < 14; i++) t[i] = 0;
    for (u64 i = 0; i < pieces; i++) {
        u64 c = 0;
        for (u64 j = 0; j < pieces; j++) { c = c + t[j] + a[j] * b[i]; t[j] = c & 0xffffffff; c = c >> 32; }
        c = c + t[pieces]; t[pieces] = c & 0xffffffff; t[pieces + 1] = c >> 32;
        u64 m = (t[0] * mod_once) & 0xffffffff;
        c = (t[0] + m * mod[0]) >> 32;
        for (u64 j = 1; j < pieces; j++) { c = c + t[j] + m * mod[j]; t[j - 1] = c & 0xffffffff; c = c >> 32; }
        c = c + t[pieces]; t[pieces - 1] = c & 0xffffffff; t[pieces] = t[pieces + 1] + (c >> 32);
    }
    if (t[pieces] || !less(t, mod)) number_sub(t, t, mod);
    for (u64 i = 0; i < pieces; i++) o[i] = t[i];
}
// mod_set: choose the number to count around
void mod_set(u64 *m)
{
    number_copy(mod, m); u64 x = 1; for (u64 i = 0; i < 6; i++) x = (x * (2 - m[0] * x)) & 0xffffffff;
    mod_once = (0 - x) & 0xffffffff;
    for (u64 i = 0; i < 12; i++) mod_two[i] = 0;
    mod_two[0] = 1; for (u64 i = 0; i < 64 * pieces; i++) mod_add(mod_two, mod_two, mod_two);
}

// mod_in and mod_out: into that way of writing numbers, and back out of it.
void mod_in(u64 *o, u64 *a) { mod_times(o, a, mod_two); }
// mod_out: out of the quick way of writing numbers (Montgomery's) and back to the ordinary one: that is a multiplication by 1.
void mod_out(u64 *o, u64 *a) { u64 one[12]; for (u64 i = 0; i < 12; i++) one[i] = 0; one[0] = 1; mod_times(o, a, one); }
// mod_divide: 1 / a, counted around that number: a to the power (mod - 2).
void mod_divide(u64 *o, u64 *a)
{
    u64 e[12]; u64 two[12]; u64 r[12]; for (u64 i = 0; i < 12; i++) { two[i] = 0; r[i] = 0; }
    two[0] = 2; number_sub(e, mod, two); r[0] = 1; mod_in(r, r);
    for (u64 i = 32 * pieces; i > 0;) { i--; mod_times(r, r, r); if (e[i / 32] >> (i % 32) & 1) mod_times(r, r, a); }
    number_copy(o, r);
}
