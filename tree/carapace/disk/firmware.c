// carapace/disk/firmware.c: the firmware's list of what can be started
// (It belongs to carapace/disk/inside.c, which says what all of it is about.)

// ---- The firmware's list of what can be started
u8 name_global[16] = { 0x61, 0xdf, 0xe4, 0x8b, 0xca, 0x93, 0xd2, 0x11, 0xaa, 0x0d, 0x00, 0xe0, 0x98, 0x03, 0x2b, 0x8c };
u8 in_wide[64];
// in_word: a word the way the firmware's list wants it: two bytes for each letter. It lies in in_wide until the next call.
u8 *in_word(u8 *t)
{
    u64 i = 0;
    while (t[i] && i < 30) {
        put16((u64)in_wide + i * 2, t[i]); i++;
    }
    put16((u64)in_wide + i * 2, 0);
    return in_wide;
}
// in_entry: a line "Golem" that leads to our file on part 1, and it comes first. The other lines stay as they are, behind it. An
// older line of ours is used again.
u64 in_entry(u64 step)
{
    u8 *o = take(8192); if (!o) return 0; u8 s[8]; u8 a[8]; u64 free_ = 0x10000; u8 name[12];
    for (u64 k = 0; k < 256; k++) {
        name[0] = 0; add(name, (u8 *)"Boot");
        for (u64 d = 4; d > 0; d--) {
            u64 v = k >> ((d - 1) * 4) & 15; u8 c[2]; c[0] = (u8)('0' + v);
            if (v > 9) c[0] = (u8)('A' + v - 10);
            c[1] = 0; add(name, c);
        }
        put64((u64)s, 4096); u64 no = ask(runtime, 72, (u64)in_word(name), (u64)name_global, (u64)a, (u64)s, (u64)o, 0);
        if (!no && get16((u64)o + 6) == 'G' && get16((u64)o + 8) == 'o' && get16((u64)o + 10) == 'l' && get16((u64)o + 12) == 'e'
            && get16((u64)o + 14) == 'm' && !get16((u64)o + 16)) {
            free_ = k; break;
        }
        if ((no & 0xff) == 14 && free_ == 0x10000) free_ = k;      // (14: there is no such line)
    }
    if (free_ == 0x10000) { give(o); return 0; }
    u8 *path = (u8 *)"\\EFI\\BOOT\\BOOTX64.EFI"; u64 l = (length(path) + 1) * 2 + 4; u64 p = (u64)o; fill(o, 0, 512);
    put32(p, 1); put16(p + 4, 42 + l + 4); u8 *t = (u8 *)"Golem";
    for (u64 i = 0; i < 6; i++) put16(p + 6 + i * 2, t[i]);
    u64 at = 18; copy(o + at, (u8 *)step, 42); at = at + 42;
    o[at] = 4; o[at + 1] = 4; put16(p + at + 2, l);
    for (u64 i = 0; path[i]; i++) put16(p + at + 4 + i * 2, path[i]);
    at = at + l; o[at] = 0x7f; o[at + 1] = 0xff; put16(p + at + 2, 4); at = at + 4;
    name[0] = 0; add(name, (u8 *)"Boot");
    for (u64 d = 4; d > 0; d--) {
        u64 v = free_ >> ((d - 1) * 4) & 15; u8 c[2]; c[0] = (u8)('0' + v);
        if (v > 9) c[0] = (u8)('A' + v - 10);
        c[1] = 0; add(name, c);
    }
    // (7: kept without power, for the start and for running systems)
    if (ask(runtime, 88, (u64)in_word(name), (u64)name_global, 7, at, p, 0)) { give(o); return 0; }
    put64((u64)s, 4000); u64 n = 0;
    if (!ask(runtime, 72, (u64)in_word((u8 *)"BootOrder"), (u64)name_global, (u64)a, (u64)s, p + 4096, 0)) n = get64((u64)s) / 2;
    put16(p, free_); u64 k = 1;
    for (u64 i = 0; i < n; i++) if (get16(p + 4096 + i * 2) != free_) {
        put16(p + k * 2, get16(p + 4096 + i * 2)); k++;
    }
    u64 good_ = !ask(runtime, 88, (u64)in_word((u8 *)"BootOrder"), (u64)name_global, 7, k * 2, p, 0); give(o); return good_;
}
