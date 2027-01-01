// golem/seal/signature.c: ECDSA: is this signature real?
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// Points on the curve: x, y, z behind each other (12 pieces each). z = 0 is "nowhere", the point that adds nothing.
// point_double: a point added to itself.   point_add: two points added. Drawn on paper: put a straight line through the two
// points, see where it meets the curve again, and mirror that. Here it is done with sums. The third number (z) is there so that
// we only have to divide once, at the very end, because dividing is slow.
void point_double(u64 *o, u64 *p)
{
    u64 d[12]; u64 g[12]; u64 b[12]; u64 a[12]; u64 t[12]; u64 u[12];
    mod_times(d, p + 24, p + 24); mod_times(g, p + 12, p + 12); mod_times(b, p, g);
    mod_sub(t, p, d); mod_add(u, p, d); mod_times(a, t, u); mod_add(t, a, a); mod_add(a, a, t);
    mod_add(t, p + 12, p + 24); mod_times(t, t, t); mod_sub(t, t, g); mod_sub(o + 24, t, d);
    mod_add(b, b, b); mod_add(b, b, b); mod_times(t, a, a); mod_sub(t, t, b); mod_sub(o, t, b);
    mod_sub(t, b, o); mod_times(t, a, t); mod_times(g, g, g); mod_add(g, g, g); mod_add(g, g, g); mod_add(g, g, g);
    mod_sub(o + 12, t, g);
}
// point_add: add two points of a curve. If one is the "nowhere" point, the answer is the other one. The formula works without a
// division, which would be slow.
void point_add(u64 *o, u64 *p, u64 *q)
{
    if (is_zero(p + 24)) { for (u64 i = 0; i < 36; i++) o[i] = q[i]; return; }
    if (is_zero(q + 24)) { for (u64 i = 0; i < 36; i++) o[i] = p[i]; return; }
    u64 a[12]; u64 b[12]; u64 u[12]; u64 h[12]; u64 s[12]; u64 r[12]; u64 t[12]; u64 z[12];
    mod_times(a, q + 24, q + 24); mod_times(b, p + 24, p + 24); mod_times(u, p, a); mod_times(h, q, b); mod_sub(h, h, u);
    mod_times(s, p + 12, a); mod_times(s, s, q + 24); mod_times(r, q + 12, b); mod_times(r, r, p + 24); mod_sub(r, r, s);
    if (is_zero(h)) { if (is_zero(r)) point_double(o, p); else for (u64 i = 0; i < 36; i++) o[i] = 0; return; }
    mod_times(z, p + 24, q + 24); mod_times(o + 24, z, h);
    mod_times(a, h, h); mod_times(b, a, h); mod_times(u, u, a);
    mod_times(t, r, r); mod_sub(t, t, b); mod_sub(t, t, u); mod_sub(o, t, u);
    mod_sub(t, u, o); mod_times(t, r, t); mod_times(s, s, b); mod_sub(o + 12, t, s);
}

// The two curves in use, P-256 and P-384 (FIPS 186-4): the prime, the number of points, the starting point.
// curve: one number of one curve: bits says which curve, "which" says which number.
u8 *curve(u64 bits, u64 which)
{
    if (bits == 256) {
        if (which == 0) return (u8 *)"ffffffff00000001000000000000000000000000ffffffffffffffffffffffff";
        if (which == 1) return (u8 *)"ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551";
        if (which == 2) return (u8 *)"6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296";
        return (u8 *)"4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5";
    }
    if (which == 0) return (u8 *)"fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffeffffffff0000000000000000ffffffff";
    if (which == 1) return (u8 *)"ffffffffffffffffffffffffffffffffffffffffffffffffc7634d81f4372ddf581a0db248b0a77aecec196accc52973";
    if (which == 2) return (u8 *)"aa87ca22be8b05378eb1c71ef320ad746e1d3b628ba79b9859f741e082542a385502f25dbf55296c3a545e3872760ab7";
    return (u8 *)"3617de4a96262c6f5d9e98bf9292dc29f8f41dbd289a147ce9da3113b5f0b8c00a60b1ce1d7e819d7a431d7c90ea0e5f";
}

// signature_real: did the owner of public key x,y (bytes, one after the other) sign this fingerprint? r and s are the signature.
u64 signature_real(u64 bits, u8 *key_, u8 *print, u64 print_size, u64 *r, u64 *s)
{
    u64 p[12]; u64 n[12]; u64 e[12]; u64 u[12]; u64 v[12]; u64 g[36]; u64 q[36]; u64 both[36]; u64 sum_[36]; u64 one[12];
    pieces = bits / 32; u64 size = bits / 8; number_hex(p, curve(bits, 0)); number_hex(n, curve(bits, 1));
    for (u64 i = pieces; i < 12; i++) if (r[i] || s[i]) return 0;       // bigger than it can be
    if (is_zero(r) || is_zero(s) || !less(r, n) || !less(s, n)) return 0;
    if (print_size > size) print_size = size;
    mod_set(n); number_from(e, print, print_size); if (!less(e, n)) number_sub(e, e, n);
    mod_in(v, s); mod_divide(v, v); mod_times(u, e, v); mod_times(v, r, v);        // u = e / s, v = r / s
    mod_set(p);
    for (u64 i = 0; i < 12; i++) one[i] = 0;
    one[0] = 1; mod_in(one, one);
    number_hex(g, curve(bits, 2)); mod_in(g, g); number_hex(g + 12, curve(bits, 3)); mod_in(g + 12, g + 12);
    number_copy(g + 24, one);
    number_from(q, key_, size); number_from(q + 12, key_ + size, size); if (!less(q, p) || !less(q + 12, p)) return 0;
    mod_in(q, q); mod_in(q + 12, q + 12); number_copy(q + 24, one);
    point_add(both, g, q);
    for (u64 i = 0; i < 36; i++) sum_[i] = 0;
    for (u64 i = bits; i > 0;) {                           // u times the starting point plus v times the key
        i--; point_double(sum_, sum_);
        u64 a = u[i / 32] >> (i % 32) & 1; u64 b = v[i / 32] >> (i % 32) & 1;
        if (a && b) point_add(sum_, sum_, both); else if (a) point_add(sum_, sum_, g); else if (b) point_add(sum_, sum_, q);
    }
    if (is_zero(sum_ + 24)) return 0;
    mod_divide(e, sum_ + 24); mod_times(e, e, e); mod_times(e, sum_, e); mod_out(e, e);       // its x, as an ordinary number
    if (!less(e, n)) number_sub(e, e, n);
    for (u64 i = 0; i < pieces; i++) if (e[i] != r[i]) return 0;
    return 1;
}
