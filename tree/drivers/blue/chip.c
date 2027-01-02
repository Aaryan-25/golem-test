// drivers/blue/chip.c: who the chip is, and the file from its maker
// (It belongs to drivers/blue/talk.c, which says what all of it is about.)

// ---- Who is it?

// bl_version: Intel's own version bytes. Ten of them, the first is "it went well"; 37 is the family this script knows.
u64 bl_version()
{
    if (!bl_do(BL_INTEL_VERSION, bl_v, 0)) return 0;
    if (bl_e[1] != 13 || bl_e[6] != 0x37) { bl_why = (u8 *)"this isn't the kind of Intel chip that the script knows"; return 0; }
    copy(bl_v, bl_e + 5, 10); return 1;
}
// bl_wake: everything it was doing forgotten, then its version. The first order after the start sometimes gets no proper answer,
// so there are two tries.
u64 bl_wake() { if (!bl_do(BL_RESET, bl_v, 0) && !bl_do(BL_RESET, bl_v, 0)) return 0; return bl_version(); }

// bl_add_address: an address, behind a text. It comes last byte first. In a report the last half is left out: with it one could
// follow a person.
// On the screen it's whole, so then no photo is taken of it.
void bl_add_address(u8 *t, u8 *a)
{
    if (!record) token_shown = 1;
    for (u64 i = 0; i < 6; i++) {
        u64 n = length(t); if (i) { t[n] = ':'; n++; } u64 c = a[5 - i]; u64 high = c >> 4; u64 low = c & 15;
        if (record && i > 2) { t[n] = '-'; t[n + 1] = '-'; }
        else {
            if (high > 9) t[n] = (u8)('a' + high - 10); else t[n] = (u8)('0' + high);
            if (low > 9) t[n + 1] = (u8)('a' + low - 10); else t[n + 1] = (u8)('0' + low);
        }
        t[n + 2] = 0;
    }
}
// bl_hex: a number in hex without zeros in front, behind a text. The maker's files are named like that.
void bl_hex(u8 *t, u64 n)
{
    u64 k = length(t); if (n > 15) { bl_hex(t, n >> 4); k = length(t); } u64 d = n & 15;
    if (d > 9) t[k] = (u8)('a' + d - 10); else t[k] = (u8)('0' + d); t[k + 1] = 0;
}
// bl_add_version: add a version, with points between its numbers.
void bl_add_version(u8 *t, u64 from, u64 to)
{
    for (u64 i = from; i <= to; i++) { if (i > from) add(t, (u8 *)"."); bl_hex(t, bl_v[i]); }
}

// bl_tell: what it is, in three lines.
u64 bl_tell()
{
    u8 t[200]; t[0] = 0; add(t, (u8 *)"  it answers: hardware "); bl_add_version(t, 1, 3); add(t, (u8 *)", the program in it ");
    bl_add_version(t, 4, 8); add(t, (u8 *)", repairs "); bl_hex(t, bl_v[9]); show_line(t);
    if (!bl_do(BL_VERSION, bl_v, 0)) return 0;
    t[0] = 0; add(t, (u8 *)"  it speaks Bluetooth "); u64 v = bl_e[6];
    if (v == 6) add(t, (u8 *)"4.0");
    else if (v == 7) add(t, (u8 *)"4.1");
    else if (v == 8) add(t, (u8 *)"4.2");
    else if (v == 9) add(t, (u8 *)"5.0");
    else { add(t, (u8 *)"(version number "); add_number(t, v, 0); add(t, (u8 *)")"); }
    if (get16((u64)bl_e + 10) == 2) add(t, (u8 *)", and says Intel made it");
    else { add(t, (u8 *)", maker number "); add_number(t, get16((u64)bl_e + 10), 0); }
    show_line(t);
    if (!bl_do(BL_ADDRESS, bl_v, 0)) return 0;
    copy(bl_address, bl_e + 6, 6); t[0] = 0; add(t, (u8 *)"  its address "); bl_add_address(t, bl_address); show_line(t);
    return 1;
}

// ---- The maker's file

// The files that can fit the Dell's chip, and their fingerprints (SHA-256), one after another. The last one is for all other
// versions of the same hardware.
// bl_known: the name of the file number k.
u8 *bl_known(u64 k)
{
    if (k == 0) return (u8 *)"ibt-hw-37.8.10-fw-22.50.19.14.f.bseq";
    if (k == 1) return (u8 *)"ibt-hw-37.8.10-fw-1.10.3.11.e.bseq";
    if (k == 2) return (u8 *)"ibt-hw-37.8.10-fw-1.10.2.27.d.bseq"; return (u8 *)"ibt-hw-37.8.bseq";
}
u8 bl_prints[128] = {
    0x4a, 0x95, 0xc2, 0x0b, 0x26, 0xd1, 0x59, 0x45, 0x2c, 0x56, 0xef, 0x88, 0x8a, 0x18, 0xc6, 0xe0, 0x8f, 0x9b, 0x71, 0x61, 0x1d,
        0x2c, 0xd6, 0x6d, 0x02, 0xc6, 0xe2, 0x72, 0x57, 0x67, 0xde, 0x61,
    0x25, 0xc9, 0x25, 0x60, 0x5e, 0xbb, 0x06, 0x75, 0x17, 0x19, 0xa1, 0x75, 0x43, 0xf4, 0x42, 0x1f, 0x7d, 0xc2, 0x6c, 0x5f, 0x40,
        0x74, 0xab, 0xce, 0x0e, 0xc6, 0xfb, 0xe6, 0x7f, 0xee, 0xb8, 0xe1,
    0xc5, 0xa5, 0x2c, 0xa5, 0xef, 0x57, 0x86, 0x69, 0xcf, 0x36, 0x96, 0x09, 0x65, 0x41, 0xf2, 0x60, 0x8b, 0xa1, 0x2a, 0xf7, 0x92,
        0xdc, 0xcf, 0x32, 0xa9, 0xac, 0xca, 0xa8, 0x06, 0x96, 0x4f, 0x94,
    0xd2, 0xb4, 0x2d, 0x74, 0x56, 0xfd, 0xb7, 0x0c, 0xea, 0xd0, 0x60, 0xb4, 0xe1, 0x69, 0x13, 0x5f, 0x48, 0x72, 0x33, 0x9a, 0x33,
        0x35, 0xdb, 0x57, 0x34, 0xa6, 0xf0, 0xf1, 0x62, 0x6a, 0xaf, 0x43
};
u8 *bl_file; u64 bl_file_size;
// bl_real: is this file for the chip really the one we know? By its fingerprint.
u64 bl_real(u64 k, u8 *p, u64 n) { u8 h[32]; sha256(h, p, n); return same_bytes(h, bl_prints + k * 32, 32); }

// bl_need_file: the file that fits this version into memory; from the pendrive, or the first time from GitHub, and then it stays
// on the pendrive. 1 = it's there, and it's the right one.
u64 bl_need_file()
{
    u8 t[80]; t[0] = 0; add(t, (u8 *)"ibt-hw-"); bl_add_version(t, 1, 3); add(t, (u8 *)"-fw-"); bl_add_version(t, 4, 8);
    add(t, (u8 *)".bseq");
    u64 k = 0; while (k < 3 && !same(t, bl_known(k))) k++;
    if (k == 3 && bl_v[2] != 8) { bl_why = (u8 *)"there is no file for this version"; return 0; }
    u8 path[100]; path[0] = 0; add(path, (u8 *)"drivers\\"); add(path, bl_known(k));
    show((u8 *)"  its repairs: "); show_line(bl_known(k));
    bl_file = read_file(path); bl_file_size = file_size; if (bl_file && bl_real(k, bl_file, bl_file_size)) return 1;
    give(bl_file); bl_file = 0; show_line((u8 *)"  They aren't on the pendrive yet. Fetching them (small, only once) ...");
    u8 far[120]; far[0] = 0; add(far, (u8 *)"drivers/"); add(far, bl_known(k)); add(far, (u8 *)"?ref=main");
    if (!github((u8 *)"GET", golem_repo(), far, (u8 *)".raw", 0, 0)) { bl_why = (u8 *)"the file couldn't be fetched"; return 0; }
    if (!bl_real(k, answer, answer_size)) { bl_why = (u8 *)"what came isn't Intel's file"; return 0; }
    make_folder((u8 *)"drivers");
    if (!write_file(path, answer, answer_size)) show_line((u8 *)"(it couldn't be kept on the pendrive)");
    bl_file = take(answer_size); if (!bl_file) { bl_why = (u8 *)"there isn't enough memory"; return 0; }
    copy(bl_file, answer, answer_size); bl_file_size = answer_size; return 1;
}

// bl_mode: into the maker's mode (1, 0), or out of it: (0, 0) just out; (0, 1) out, start anew and forget the repairs; (0, 2)
// out, start anew with the repairs.
u64 bl_mode(u64 in, u64 how) { u8 p[2]; p[0] = (u8)in; p[1] = (u8)how; return bl_do(BL_MODE, p, 2); }

// bl_repair: carry the file's orders to the chip, one by one. In the file a 1 stands before an order, a 2 before news that has to
// come back; if there are several news, the last one counts, and it has to be the same, byte for byte. 1 = all of it is in.
// bl_loaded: there were real repairs in it (the file for "all other versions" only has a setting).
u64 bl_loaded, bl_orders;
u64 bl_repair()
{
    u8 *p = bl_file; u64 n = bl_file_size; u64 at = 0; bl_loaded = 0; bl_orders = 0;
    while (at < n) {
        bl_why = (u8 *)"the file is broken"; if (at + 4 > n || p[at] != 1) return 0;
        u64 order = get16((u64)p + at + 1); u64 size = p[at + 3]; u8 *what = p + at + 4; at = at + 4 + size; if (at > n) return 0;
        u8 *back = 0; while (at + 3 <= n && p[at] == 2) { back = p + at + 1; at = at + 3 + p[at + 2]; if (at > n) return 0; }
        if (!back) return 0;
        if (order == BL_REPAIR) bl_loaded = 1;
        if (!bl_ask(order, what, size, back[0], back[2], 5000)) return 0;
        if (bl_e[1] != back[1] || !same_bytes(bl_e + 2, back + 2, back[1])) {
            bl_why = (u8 *)"the chip's answer isn't the one in the file"; return 0;
        }
        bl_orders++;
    }
    return 1;
}

// bl_start: give it its repairs, if it needs any. 1 = the chip can be used, with or without them. Only when it can't be led out
// of the maker's mode, or doesn't answer any more, it's 0.
u64 bl_start()
{
    if (bl_v[9]) show_line((u8 *)"  It has its repairs already (they last until the PC is switched off).");
    else {
        alarm_clock(300); u64 there = bl_need_file(); alarm_clock(120);      // (fetching can take a while)
        if (!there) { show((u8 *)"  "); show(bl_why); show_line((u8 *)", so it works without repairs"); }
        else {
            bl_orders = 0; u64 good = bl_mode(1, 0); if (good) good = bl_repair();
            if (!good) bl_failed();
            u64 how = 1; if (good) { how = 0; if (bl_loaded) how = 2; }
            // always out again, even if going in seemed to fail: perhaps only its answer was lost
            u64 out_ = bl_mode(0, how); if (!out_) out_ = bl_mode(0, how);
            give(bl_file); bl_file = 0;
            if (!out_) {
                bl_failed();
                show_line((u8 *)"  It may still be in its maker's mode. Switch the PC off and on again: that clears it.");
                return 0;
            }
            if (!bl_version()) { bl_failed(); return 0; }
            show((u8 *)"  "); show_number(bl_orders); show((u8 *)" orders carried over. ");
            if (!good) show_line((u8 *)"The repairs were not taken, so it goes on without them.");
            else if (!bl_loaded) show_line((u8 *)"This version needs no repairs, only a setting.");
            else { show((u8 *)"It started anew, and says: repairs "); show_hex(bl_v[9], 2); show((u8 *)"\n"); }
        }
    }
    // Which of Intel's own news we want: the same ones as Linux. If it refuses, nothing is lost.
    u8 m[8]; fill(m, 0, 8); m[0] = 0x87; m[1] = 0x0c; bl_do(BL_INTEL_NEWS, m, 8); return 1;
}
