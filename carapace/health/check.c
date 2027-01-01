// carapace/health/check.c: is everything fine with this PC?
// It changes nothing: it writes one small file to the pendrive and takes it away again.

u64 problems;                                              // how many things weren't fine
// fine and look: the start of a line that says something is all right, or that you should look at it. look also counts.
void fine(u8 *t) { show((u8 *)"  ok    "); show(t); }
// look: something you should look at: it's shown with LOOK in front, and counted, so the page can say at the end how many there
// are.
void look(u8 *t) { show((u8 *)"  LOOK  "); show(t); problems++; }

// A stopwatch: the processor counts its ticks; first see how many go into a thousandth of a second.
u64 ticks_each;
// ticks: how many the processor has counted since it was switched on.   since: how long ago was that, in thousandths of a
// second?   show_time: the same, shown behind a line.
u64 ticks() { return do_order(32, 0, 0); }
u64 since(u64 start) { return (ticks() - start) / ticks_each; }       // thousandths of a second
// show_time: how many thousandths of a second have passed since "start", behind the line that is being shown.
void show_time(u64 start) { show((u8 *)", "); show_number(since(start)); show_line((u8 *)" ms"); }

u8 name_file_room[16] = { 0x93, 0x6e, 0x57, 0x09, 0x3f, 0x6d, 0xd2, 0x11, 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b };
u8 name_disk[16]      = { 0x21, 0x5b, 0x4e, 0x96, 0x59, 0x64, 0xd2, 0x11, 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b };
u8 name_chip[16]      = { 0x00, 0xb2, 0xf5, 0x4c, 0xb8, 0x68, 0xa5, 0x4c, 0x9e, 0xec, 0xb2, 0x3e, 0x3f, 0x50, 0x02, 0x9a };
u8 name_picture[16]   = { 0xde, 0xa9, 0x42, 0x90, 0xdc, 0x23, 0x38, 0x4a, 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a };

// check_processor: which one it is, and how hot. The processor answers a few questions about itself (the order "cpuid"), and
// Intel ones keep their heat as "so many degrees below too hot".
void check_processor()
{
    u8 t[64]; fill(t, 0, 64); do_order(48, 0x80000000, (u64)t);
    if (get32((u64)t) >= 0x80000004) {                     // it tells its own name, in three pieces
        for (u64 i = 0; i < 3; i++) do_order(48, 0x80000002 + i, (u64)t + i * 16);
        t[48] = 0; u8 *n = t; while (*n == ' ') n++;
        fine((u8 *)"processor: "); show_line(n);
    }
    // Its heat: how far it is below the point where it gets too hot. Only asked if it says it can tell.
    u8 c[16]; do_order(48, 0, (u64)c); if (get32((u64)c) < 6) return;
    do_order(48, 6, (u64)c); if (!(c[0] & 1)) return;
    u64 most = do_order(80, 0x1a2, 0) >> 16 & 127; u64 below = do_order(80, 0x19c, 0) >> 16 & 127; if (most < 50) return;
    if (below > 10) fine((u8 *)"heat: "); else look((u8 *)"very hot: ");
    show_number(most - below); show((u8 *)" C (too hot is "); show_number(most); show_line((u8 *)" C)");
}

// check_pendrive: is there room left, can it be written to, and does it give back what it was given?
void check_pendrive()
{
    u8 size[8]; put64((u64)size, 1200); u64 top = root;
    if (root_pc) {  // (Golem's own pendrive. Your files are on the PC, and those are tried below)
        fine((u8 *)"Golem's own pendrive is there"); ask(root, 64, root, (u64)name_file_room, (u64)size, (u64)info, 0, 0);
        if (info[8]) show((u8 *)", locked");
        show((u8 *)"\n"); top = root_pc; put64((u64)size, 1200);
    }
    if (ask(top, 64, top, (u64)name_file_room, (u64)size, (u64)info, 0, 0) == 0) {
        u64 free_ = get64((u64)info + 24) / 1048576;
        if (free_ > 5) fine(lives_on()); else look(lives_on());
        if (free_ > 5) show((u8 *)": "); else show((u8 *)" nearly full: ");
        show_number(free_); show((u8 *)" MB free of "); show_number(get64((u64)info + 16) / 1048576); show_line((u8 *)" MB");
        if (info[8]) look((u8 *)"it can't be written to (locked?)\n");
    }
    u8 *t = take(262144); if (!t) return;                  // write 256 KB and read it back (write_file compares every byte)
    for (u64 i = 0; i < 262144; i++) t[i] = (u8)(i * 7 + i / 256);
    u64 s = ticks();
    if (write_file((u8 *)"golem\\check", t, 262144)) fine((u8 *)"wrote 256 KB and read it back the same");
    else look((u8 *)"what was written didn't come back the same");
    show_time(s); delete((u8 *)"golem\\check"); give(t);
}

// check_disks: every disk the firmware sees, and how big it is. Only that one question is asked: nothing on them is read or
// written.
void check_disks()
{
    u64 count = 0; u64 all = 0; u64 disk = 0;
    if (ask(boot, 312, 2, (u64)name_disk, 0, (u64)&count, (u64)&all, 0)) return;
    // (is one of them the disk that Golem lives on? Its way is the beginning of the way to Golem's part)
    u64 lives = get64(me + 24); if (root_pc) lives = get64(ears + EAR_PC);
    u64 mine = way_of(lives); u64 n = way_last(mine);
    for (u64 i = 0; i < count; i++) {
        if (ask(boot, 152, get64(all + i * 8), (u64)name_disk, (u64)&disk, 0, 0, 0)) continue;
        u64 w = way_of(get64(all + i * 8)); u64 home = w && n && same_bytes((u8 *)w, (u8 *)mine, n) && way_ends(w + n);
        u8 *m = (u8 *)get64(disk + 8); if (m[6] || !m[5]) continue;                // a part of a disk, or nothing in it
        if (m[4]) fine((u8 *)"disk you can pull out: ");
        else if (home) fine((u8 *)"disk inside the PC (your files are on it): ");
        else fine((u8 *)"disk inside the PC (only looked at, never touched): ");
        show_number((get64((u64)m + 24) + 1) * get32((u64)m + 12) / 1000000000); show_line((u8 *)" GB");
    }
    give((u8 *)all);
}

// check_chips: go through all the chips on the board and ask each for its kind and its two numbers (who made it, which one it
// is).
// Those numbers tell which driver a chip would need one day.
void check_chips()
{
    u64 count = 0; u64 all = 0; u64 chip = 0; u64 others = 0;
    if (ask(boot, 312, 2, (u64)name_chip, 0, (u64)&count, (u64)&all, 0)) return;
    for (u64 i = 0; i < count; i++) {
        u8 c[16]; if (ask(boot, 152, get64(all + i * 8), (u64)name_chip, (u64)&chip, 0, 0, 0)) continue;
        if (ask(chip, 48, chip, 2, 0, 4, (u64)c, 0)) continue;
        u64 kind = get16((u64)c + 10); u8 *t = 0;          // 2 = network, 80 = of another kind than cable, and so on
        if (kind == 0x0280) t = (u8 *)"Wi-Fi";
        else if (kind >> 8 == 2) t = (u8 *)"cable network";
        else if (kind >> 8 == 3) t = (u8 *)"graphics";
        else if (kind == 0x0108) t = (u8 *)"disk (NVMe)";
        else if (kind >> 8 == 1) t = (u8 *)"disk";
        else if (kind >> 8 == 4) t = (u8 *)"sound";
        else if (kind == 0x0c03) t = (u8 *)"USB";
        if (!t) { others++; continue; }
        fine((u8 *)"chip: "); show(t); show((u8 *)"  "); show_hex(get16((u64)c), 4); show((u8 *)":");
        show_hex(get16((u64)c + 2), 4); show((u8 *)"\n");
    }
    fine((u8 *)"other chips: "); show_number(others); show((u8 *)"\n"); give((u8 *)all);
}

// memory_mb: how much memory this PC has, in MB. It goes through the firmware's list of memory pieces and adds up the ordinary
// ones.
u64 memory_mb()
{
    u8 size[8]; u8 key_[8]; u8 each[8]; u8 version[8]; u64 pages = 0;
    u8 *map = take(65536); if (!map) return 0;
    put64((u64)size, 65536);
    if (ask(boot, 56, (u64)size, (u64)map, (u64)key_, (u64)each, (u64)version, 0) == 0) {
        for (u64 i = 0; i < get64((u64)size); i = i + get64((u64)each)) {
            u64 kind = get32((u64)map + i);
            if ((kind >= 1 && kind <= 7) || kind == 9) pages = pages + get64((u64)map + i + 24);
        }
    }
    give(map); return pages / 256;
}

u64 wifi_fits_kept();                                      // further down: drivers/wifi/pick.c
// check_internet: one step after the other, each with a stopwatch: the phone, a name, a sealed connection to GitHub. It stops at
// the first step that fails, so you see exactly where the trouble is.
void check_internet()
{
    show_line((u8 *)"  USB:"); usb_look(1);
    if (!control && !wifi_fits_kept()) {
        fine((u8 *)"no phone plugged in and no Wi-Fi kept, so the internet wasn't tried\n");
        return;
    }
    u64 s = ticks(); if (!go_online(0)) { look((u8 *)"the phone or the Wi-Fi gives no internet\n"); return; }
    fine((u8 *)"address from the phone or the Wi-Fi box: "); if (!record) show_ip(our_ip); show_time(s);
    s = ticks(); u64 ip = find((u8 *)"api.github.com"); if (!ip) { look((u8 *)"names can't be looked up\n"); return; }
    fine((u8 *)"name looked up"); show_time(s);
    s = ticks();
    if (!tls_open((u8 *)"api.github.com")) { look((u8 *)"no sealed connection to GitHub: "); show_line(trouble); return; }
    fine((u8 *)"sealed connection to GitHub"); show_time(s); tls_close();
}

// check: all of it. First it measures how fast the processor counts (for the stopwatch), then it goes through the list.
void check()
{
    if (!orders_start()) { show_line((u8 *)"check: not enough memory"); return; }
    u64 s = ticks(); pause(50); ticks_each = (ticks() - s) / 50 + 1; problems = 0; u8 t[64]; t[0] = 0; add_date(t);
    show((u8 *)"Golem 6 check, version "); show_number(VERSION); show((u8 *)", "); show_line(t);
    if (exists((u8 *)"golem\\failed")) look((u8 *)"the newest Golem didn't finish starting; ");
    else fine((u8 *)"the last start went well; ");
    show((u8 *)"this is "); show_line(who_started());
    if (exists((u8 *)"golem\\built")) fine((u8 *)"this Golem was built here, with build\n");
    for (u64 i = 1; i < PROGRAMS; i++) {                   // the programs Golem opens
        u8 *n = installed(program(i)); u8 v[24]; version_of(v, n, file_size); give(n);
        if (!n || v[0] == '?') { look((u8 *)"not there: "); show_line(program(i)); }
        else if (exists(in_folder(program(i), (u8 *)"failed"))) {
            look((u8 *)"the newest one didn't open, so the one before it is used: "); show_line(program(i));
        }
        else { fine(program(i)); show((u8 *)", version "); show_line(v); }
    }
    fine((u8 *)"memory: "); show_number(memory_mb()); show_line((u8 *)" MB");
    check_processor(); check_pendrive(); check_disks(); check_chips();
    fine((u8 *)"screen: "); show_number(columns); show((u8 *)" by "); show_number(all_rows); show_line((u8 *)" letters");
    check_internet();
    if (problems) { show_number(problems); show_line((u8 *)" to look at."); } else show_line((u8 *)"Everything is fine.");
}
