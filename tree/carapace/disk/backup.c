// carapace/disk/backup.c: backup: your own files onto a second pendrive
// (It belongs to carapace/disk/inside.c, which says what all of it is about.)

// ---- backup
// The other pendrive: something at a USB socket that can be pulled out, with a file system the firmware can read, and not the one
// Golem runs from.
// backup: the command: copy what is yours onto another pendrive, after a yes. Never from a task.
void backup(u8 *w)
{
    if (record || play || quiet) {
        show_line((u8 *)"backup: only you, at the keys. Never from a task.");
        return;
    }
    if (*w) {
        show_line((u8 *)"backup: alone. It asks what to take.");
        return;
    }
    if (page_text) page_drop();
    usb_look(0); u64 count = 0; u64 all = 0; u64 it = 0; u64 many = 0;
    u64 mine = way_of(get64(me + 24)); u64 n = way_last(mine);
    if (!ask(boot, 312, 2, (u64)name_file_system, 0, (u64)&count, (u64)&all, 0)) for (u64 i = 0; i < count; i++) {
        u64 h = get64(all + i * 8); u64 x = way_of(h); u64 usb_ = 0;
        if (!x || h == get64(me + 24) || (way_last(x) == n && same_bytes((u8 *)x, (u8 *)mine, n))) continue;
        for (u64 at = 0; at < 1000 && !way_ends(x + at); at = at + get16(x + at + 2)) {
            if (get16(x + at) == 0x503) usb_ = 1;
            if (get16(x + at + 2) < 4) break;
        }
        u64 d = 0;
        if (!usb_ || ask(boot, 152, h, (u64)name_disk, (u64)&d, 0, 0, 0)) continue;
        u8 *m = (u8 *)get64(d + 8);
        if (!m[4] || m[7]) continue;
        many++; it = h;
    }
    give((u8 *)all);
    if (!many) {
        show_line((u8 *)"backup: plug in a second pendrive (FAT32; Golem can't use NTFS or exFAT)");
        return;
    }
    if (many > 1) {
        show_line((u8 *)"backup: there are several other pendrives. Leave only one in.");
        return;
    }
    u64 to = part_top(it); if (!to || !in_memory()) { show_line((u8 *)"backup: it can't be opened"); return; }
    show_line((u8 *)"A second pendrive is there. Nothing on it is changed; the backup goes into a new folder.");
    in_only_yours = !in_yes((u8 *)"Everything, with Golem itself? (n: only your texts, extensions and settings)");
    in_secrets = in_yes((u8 *)"Your token and Wi-Fi keys too? (Whoever finds that pendrive can read them)");
    u8 u[80]; u[0] = 0; add(u, (u8 *)"golem-backup"); u64 f = open_in(to, u, 3, 1, 1);
    if (f) close(f);
    add(u, (u8 *)"\\"); add_date(u); f = open_in(to, u, 3, 1, 1);
    if (!f) {
        ask(to, 16, to, 0, 0, 0, 0, 0);
        show_line((u8 *)"backup: nothing can be written there (full, or locked?)");
        return;
    }
    close(f);
    in_files = 0; in_bytes = 0; in_bad = 0; show((u8 *)"Copying, and comparing each file ");
    u64 from = root; if (root_pc) from = root_pc;          // (your files lie on the PC, when Golem has a pendrive of its own)
    in_all(from, to, (u8 *)"", u, 0); ask(to, 16, to, 0, 0, 0, 0, 0); alarm_clock(0);
    show((u8 *)"\n  "); show_number(in_files); show((u8 *)" files are in "); show_line(u);
    if (in_bad) { show_number(in_bad); show_line((u8 *)" could not be copied."); }
}
