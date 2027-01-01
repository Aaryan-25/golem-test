// golem/seal/certificate.c: certificates: who is this computer, and who says so?
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// ---- Certificates
// The names we trust from the start (their public keys, on curve P-384). GitHub uses the first two today; the others are two
// more big ones it could move to. If it ever moves elsewhere, Golem says so, and a new Golem has to come by pendrive.
u64 trusted_count = 4;
// trusted: the public key of name number i, as 192 hex digits: 0 Sectigo E46, 1 USERTrust ECC, 2 DigiCert G3, 3 ISRG X2.
u8 *trusted(u64 i)
{
    // Sectigo Root E46
    if (i == 0) return (u8 *)"76fa99a96e20edf9d777e3073ba8db3d5f38e8ab55a6564fd648eaec7f2daac3b2c579ec99617f1079c7025af90437f534352b77ce7f208f52a30089ecd5a7a26d5be34b9293a080f50194dcf068071ecdeefe2552b520431c1bfeeb19ce43a3";
    // USERTrust ECC
    if (i == 1) return (u8 *)"1aac545aa9f96823e77ad5246f53c65ad84babc6d5b6d1e67371aedd9cd60c61fddba08903b80514ec57ceee5d3fe221b3cef7d48a79e0a3837e2d97d061c4f199dc259163ab7f30a3b470e2c7a1339cf3bf2e5c53b15fb37d327f8a34e37979";
    // DigiCert Global Root G3
    if (i == 2) return (u8 *)"dda7d9bb8ab80bfb0b7f21d2f0bebe73f3335d1abc34eadec69bbcd095f6f0ccd00bba615b51467e9e2d9fee8e630c17ec0770f5cf842e40839ce83f416d3badd3a4145936789d0343ee10136c72deae88a7a16bb543ce67dc23ff031ca3e23e";
    // ISRG Root X2 (Let's Encrypt)
    return (u8 *)"cd9bd59f80830aec094af3164a3e5ccf77acde67050d1d07b6dc16fb5a8b14dbe27160c4ba459511898eea06dff72a161ca4b9c5c532e003e01e8218388bd745d80a6a6ee60077fb02517d22d80a6e9a5b77dff0fa41ec39dc75ca68070c1fea";
}

// A certificate is boxes inside boxes: a kind, a size, the content. in_box opens the one at p (not past "end") and leaves
// where its content starts and ends. 0 = it doesn't fit, so something is wrong.
u8 *box, *box_end; u64 box_kind;
// in_box: a size below 128 is written as itself; for bigger ones the first byte says how many bytes the size has.
// in_box_kind: the same, but it must be of this kind (0x30 a list, 2 a number, 3 bits, 6 the name of a method).
u64 in_box(u8 *p, u8 *end)
{
    if (p + 2 > end) return 0;
    box_kind = p[0]; u64 n = p[1]; p = p + 2;
    if (n > 128) { u64 k = n - 128; if (k > 3 || p + k > end) return 0; n = 0; while (k > 0) { n = n << 8 | p[0]; p++; k--; } }
    else if (n == 128) return 0;
    if (n > (u64)(end - p)) return 0;
    box = p; box_end = p + n; return 1;
}
// in_box_kind: go into the next box of a certificate, but only if it's of the kind that has to come here.
u64 in_box_kind(u8 *p, u8 *end, u64 kind) { return in_box(p, end) && box_kind == kind; }

// What read_certificate finds out:
u8 *cert_signed, *cert_signed_end;                         // the part that is signed
u64 cert_sign_bits;                                        // signed with SHA-256 or SHA-384 (0 = a kind we don't know)
u64 cert_r[12], cert_s[12];                                // the signature
u64 cert_curve; u8 cert_key[96];                           // whose key it is about
u64 cert_may_sign;                                         // may this one sign others?
u64 cert_from, cert_to;                                    // valid from .. to, as 20261223
u64 cert_name_fits;                                        // is it for the name we asked for?

// signature_numbers: a signature is a list of two numbers, r and s. Zeros in front of them are skipped.
u64 signature_numbers(u8 *p, u8 *end, u64 *r, u64 *s)
{
    if (!in_box_kind(p, end, 0x30)) return 0;
    u8 *stop_ = box_end;
    if (!in_box_kind(box, stop_, 2)) return 0;
    while (box < box_end && !box[0]) box++;
    if (box_end - box > 48) return 0;
    number_from(r, box, box_end - box); if (!in_box_kind(box_end, stop_, 2)) return 0;
    while (box < box_end && !box[0]) box++;
    if (box_end - box > 48) return 0;
    number_from(s, box, box_end - box); return 1;
}

// cert_date: years written with two digits: below 50 is 20.., the others 19..
u64 cert_date()                                            // the date in the box: 261223... or 20261223...
{
    u8 *p = box; u64 y = 0; u64 n = 2; if (box_kind == 0x18) n = 4; else if (box_kind != 0x17) return 0;
    if ((u64)(box_end - box) < n + 4) return 0;
    for (u64 i = 0; i < n + 4; i++) { if (p[i] < '0' || p[i] > '9') return 0; y = y * 10 + p[i] - '0'; }
    if (n == 2) { if (y < 500000) y = y + 20000000; else y = y + 19000000; }
    return y;
}

// name_fits: a * stands for exactly one piece of the name, so *.github.com does not fit a.b.github.com.
u64 name_fits(u8 *p, u64 n, u8 *name)                      // "api.github.com" fits itself and "*.github.com"
{
    if (n > 2 && p[0] == '*' && p[1] == '.') { while (*name && *name != '.') name++; p++; n--; }
    if (length(name) != n) return 0;
    for (u64 i = 0; i < n; i++) if (lower(p[i]) != lower(name[i])) return 0;
    return 1;
}

// read_certificate: open the boxes one after the other, in the order the standard says, and note what we need. If any box is not
// what it should be: 0, and the whole certificate is refused.
u64 read_certificate(u8 *p, u64 n, u8 *name)
{
    cert_curve = 0; cert_may_sign = 0; cert_name_fits = 0; cert_sign_bits = 0;
    if (!in_box_kind(p, p + n, 0x30)) return 0;
    u8 *end = box_end; u8 *inside = box; if (!in_box_kind(inside, end, 0x30)) return 0;
    cert_signed = inside; cert_signed_end = box_end; u8 *t = box; u8 *t_end = box_end;
    // After the signed part: how it was signed, and the signature.
    if (!in_box_kind(t_end, end, 0x30)) return 0;
    u8 *after = box_end; u8 *how = box; u64 how_size = box_end - box;
    if (how_size >= 10 && same_bytes(how, (u8 *)"\x06\x08\x2a\x86\x48\xce\x3d\x04\x03\x02", 10)) cert_sign_bits = 256;
    if (how_size >= 10 && same_bytes(how, (u8 *)"\x06\x08\x2a\x86\x48\xce\x3d\x04\x03\x03", 10)) cert_sign_bits = 384;
    if (!in_box_kind(after, end, 3) || box == box_end || box[0]) return 0;
    if (cert_sign_bits && !signature_numbers(box + 1, box_end, cert_r, cert_s)) return 0;
    // Inside: version, number, kind of signature, who signed, the dates, who it's about, their key, more.
    if (!in_box(t, t_end)) return 0;
    if (box_kind == 0xa0) { t = box_end; if (!in_box(t, t_end)) return 0; }
    t = box_end; if (!in_box_kind(t, t_end, 0x30)) return 0;
    if ((u64)(box_end - box) != how_size || !same_bytes(box, how, how_size)) return 0;
    t = box_end; if (!in_box_kind(t, t_end, 0x30)) return 0;
    t = box_end; if (!in_box_kind(t, t_end, 0x30)) return 0;
    u8 *dates_end = box_end; if (!in_box(box, dates_end)) return 0;
    cert_from = cert_date(); if (!in_box(box_end, dates_end)) return 0;
    cert_to = cert_date(); if (!cert_from || !cert_to) return 0;
    t = dates_end; if (!in_box_kind(t, t_end, 0x30)) return 0;
    t = box_end; if (!in_box_kind(t, t_end, 0x30)) return 0;
    u8 *next = box_end; u8 *key_end = box_end;
    if (!in_box_kind(box, key_end, 0x30)) return 0;
    u8 *kind = box; u64 kind_size = box_end - box;
    if (!in_box_kind(box_end, key_end, 3)) return 0;
    if (kind_size == 19 && same_bytes(kind, (u8 *)"\x06\x07\x2a\x86\x48\xce\x3d\x02\x01\x06\x08\x2a\x86\x48\xce\x3d\x03\x01\x07",
        19) && box_end - box == 66 && box[1] == 4) {
        cert_curve = 256; copy(cert_key, box + 2, 64);
    }
    if (kind_size == 16 && same_bytes(kind, (u8 *)"\x06\x07\x2a\x86\x48\xce\x3d\x02\x01\x06\x05\x2b\x81\x04\x00\x22", 16)
        && box_end - box == 98 && box[1] == 4) {
        cert_curve = 384; copy(cert_key, box + 2, 96);
    }
    // "More": we need two things from it, whether it may sign others (2.5.29.19) and which names it's for (2.5.29.17).
    // What comes after the key is optional. Look for the box 0xa3: in it are the extensions.
    while (next < t_end) {
        if (!in_box(next, t_end)) return 0;
        next = box_end; if (box_kind != 0xa3) continue;
        u8 *more_end = box_end; if (!in_box_kind(box, more_end, 0x30)) return 0;
        // Each extension is a box with its name in it, maybe a yes or no, and then its value.
        more_end = box_end; u8 *one = box;
        while (one < more_end) {
            if (!in_box_kind(one, more_end, 0x30)) return 0;
            one = box_end; u8 *one_end = box_end;
            if (!in_box_kind(box, one_end, 6)) return 0;
            u64 what = 0; if (box_end - box == 3 && box[0] == 0x55 && box[1] == 0x1d) what = box[2];
            if (!in_box(box_end, one_end)) return 0;
            if (box_kind == 1 && !in_box(box_end, one_end)) return 0;
            if (box_kind != 4) return 0;
            u8 *value_end = box_end;
            // 19: may this certificate vouch for others?
            if (what == 19) {
                if (!in_box_kind(box, value_end, 0x30)) return 0;
                if (box_end - box >= 3 && box[0] == 1 && box[1] == 1 && box[2]) cert_may_sign = 1;
            }
            // 17: for which names is it good? One of them has to be the one we wanted to talk to.
            if (what == 17) {
                if (!in_box_kind(box, value_end, 0x30)) return 0;
                u8 *names_end = box_end; u8 *q = box;
                while (q < names_end) {
                    if (!in_box(q, names_end)) return 0;
                    if (box_kind == 0x82 && name_fits(box, box_end - box, name)) cert_name_fits = 1; q = box_end;
                }
            }
        }
    }
    return 1;
}
