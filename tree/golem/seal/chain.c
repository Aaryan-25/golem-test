// golem/seal/chain.c: the chain of certificates, up to a name we trust
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// chain_real: the certificates the other side sent, as TLS packs them. 0 = fine; otherwise what's wrong. The first one's key
// is left in server_curve and server_key.
u64 server_curve; u8 server_key[96];
// chain_seen: the fingerprint of the row of certificates that was found good last, for which name, and on which day. Golem looks
// on GitHub every half minute, and GitHub shows the same row every time: to go through all of it again (a dozen signatures, each
// some thousand big sums) would tell nothing new. If one byte is different, or it's another name or another day, everything is
// looked at as before.
// What is NEVER left out: the other side has to sign this very conversation with the key of its certificate (the end of
// tls_talk). A copied certificate alone doesn't help anybody.
u8 chain_seen[32]; u64 chain_name, chain_day;
// key_signed: did this key sign the certificate that was just read?
u64 key_signed(u64 curve_, u8 *k)
{
    u8 print[48]; u64 size = cert_signed_end - cert_signed;
    if (!cert_sign_bits || !curve_) return 0;
    if (cert_sign_bits == 256) sha256(print, cert_signed, size); else sha384(print, cert_signed, size);
    return signature_real(curve_, k, print, cert_sign_bits / 8, cert_r, cert_s);
}
// today: the date as one number, such as 20261223.
u64 today()                                                // 20261223
{
    u8 t[16]; if (ask(runtime, 24, (u64)t, 0, 0, 0, 0, 0)) return 0;
    return get16((u64)t) * 10000 + t[2] * (u64)100 + t[3];
}

// For each certificate: is it whole, is today between its dates, is it for our name (the first one) or may it sign others (the
// next ones)? Then: did one of our trusted names sign it? If not, the next one in the row must have signed it, and that
// one is looked at in the same way.
u8 *chain_real(u8 *p, u8 *end, u8 *name)
{
    u64 now = today(); u64 which = 0;
    while (p + 3 <= end && which < 6) {
        u64 n = (u64)p[0] << 16 | big16(p + 1); p = p + 3; if (n > (u64)(end - p)) return (u8 *)"its certificate is cut off";
        if (!read_certificate(p, n, name)) return (u8 *)"its certificate can't be read";
        p = p + n; if (p + 2 > end) return (u8 *)"its certificate is cut off";
        u64 extra = big16(p); p = p + 2; if (extra > (u64)(end - p)) return (u8 *)"its certificate is cut off";
        p = p + extra;
        // The clock may be on local time, so one day more or less is fine.
        if (now + 1 < cert_from || now > cert_to + 1) {
            show((u8 *)"(this PC's clock says "); show_number(now); show((u8 *)", the certificate is for ");
            show_number(cert_from); show((u8 *)" to "); show_number(cert_to); show_line((u8 *)")");
            return (u8 *)"its certificate isn't valid today (is this PC's clock right?)";
        }
        if (which == 0) {
            if (!cert_name_fits) return (u8 *)"its certificate is for another name";
            if (!cert_curve) return (u8 *)"its key is of a kind we don't know";
            server_curve = cert_curve; copy(server_key, cert_key, 96);
        } else if (!cert_may_sign) return (u8 *)"it was signed by someone who may not sign";
        // Signed by a name we trust? Then the whole chain is good.
        for (u64 i = 0; i < trusted_count; i++) {
            u8 k[96]; u8 *t = trusted(i);
            for (u64 j = 0; j < 96; j++) k[j] = (u8)(hex_value(t[j * 2]) * 16 + hex_value(t[j * 2 + 1]));
            if (key_signed(384, k)) return 0;
        }
        // If not, it must be signed by the next one in the row.
        if (p + 3 > end) return (u8 *)"nobody we trust stands behind it";
        u64 r[12]; u64 s[12]; u8 *from = cert_signed; u8 *to = cert_signed_end; u64 bits = cert_sign_bits; number_copy(r, cert_r);
        number_copy(s, cert_s);
        n = (u64)p[0] << 16 | big16(p + 1);
        if (n > (u64)(end - p - 3) || !read_certificate(p + 3, n, name)) return (u8 *)"its certificate can't be read";
        cert_signed = from; cert_signed_end = to; cert_sign_bits = bits; number_copy(cert_r, r); number_copy(cert_s, s);
        if (!key_signed(cert_curve, cert_key)) return (u8 *)"a signature in its certificates is false";
        which++;
    }
    return (u8 *)"nobody we trust stands behind it";
}
