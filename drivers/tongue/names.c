// drivers/tongue/names.c: reading names and lengths
// (It belongs to drivers/tongue/things.c, which says what all of it is about.)

// ---- Reading names and lengths
// t_byte: the next byte of the program that is being read.
u64 t_byte() { u8 *p = (u8 *)t_at; t_at++; return p[0]; }
// t_length: a length is written in one to four bytes; the first two bits say in how many more. t_end: the place where a block
// ends (its length counts from its own first byte).
u64 t_length()
{
    u64 b = t_byte(); u64 n = b >> 6; if (!n) return b & 63; u64 l = b & 15;
    for (u64 i = 0; i < n; i++) l = l | t_byte() << (4 + i * 8); return l;
}
// t_end: where this piece ends: its length stands in front of it.
u64 t_end() { u64 from = t_at; return from + t_length(); }
// is_name: may a name in the tables begin with this letter? (92 is the sign \ for the top)
u64 is_name(u64 c) { return (c >= 'A' && c <= 'Z') || c == '_' || c == 92 || c == '^' || c == 0x2e || c == 0x2f; }
// t_name: read a name, and find it in the tree. make 0: it must be there; 1: make the last part of it new. "here" is where in the
// tree we are.
//   \ = from the top   ^ = one up   one part alone: look here, then one up, and so on, until it's found
u64 t_lost;                                                // the letters of the last name that wasn't there
u64 t_name(u64 here, u64 make)
{
    u64 n = here; u64 plain = 1; u8 *p = (u8 *)t_at;
    if (*p == 92) { n = t_root; plain = 0; t_at++; }
    else while (*p == '^') { if (get64(n + N_ABOVE)) n = get64(n + N_ABOVE); plain = 0; t_at++; p++; }
    p = (u8 *)t_at; u64 many = 1; if (*p == 0) { t_at++; return n; }
    if (*p == 0x2e) { many = 2; t_at++; } else if (*p == 0x2f) { many = p[1]; t_at = t_at + 2; }
    for (u64 i = 0; i < many; i++) {
        u64 l = get32(t_at); t_at = t_at + 4; if (!n) continue;
        if (make && i + 1 == many) return name_make(n, l, K_PLAIN);
        u64 k = name_below(n, l);
        if (plain && many == 1) while (!k && get64(n + N_ABOVE)) { n = get64(n + N_ABOVE); k = name_below(n, l); }
        if (!k) t_lost = l;
        n = name_real(k);
    }
    // (the place it belongs to isn't there: a name that nobody can find, but never the address 0)
    if (make && !n) { n = t_take(N_SIZE); put64(n + N_ABOVE, t_root); }
    return n;
}
