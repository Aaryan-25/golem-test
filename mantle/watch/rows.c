// mantle/watch/rows.c: what the room did, as rows, and which of them count most
// (It belongs to mantle/watch/pieces.c, which says what all of it is about; the table itself is explained in mantle/watch/table.c.)

// trace_has: does this path have these letters anywhere in it? (Big or small; "what" is written small.)
u64 trace_has(u8 *t, u8 *what)
{
    for (u64 i = 0; t[i]; i++) { u64 k = 0; while (what[k] && lower(t[i + k]) == what[k]) k++; if (!what[k]) return 1; }
    return 0;
}
// trace_ends_with: does the path end in one of these? They stand in one text, each with a space behind it.
u64 trace_ends_with(u8 *t, u8 *ends)
{
    u8 one[24]; u64 k = 0; for (u64 i = 0; ends[i]; i++) {
        if (ends[i] != ' ') { if (k < 23) { one[k] = ends[i]; k++; } continue; }
        one[k] = 0; if (k && ends_with(t, one)) return 1;
        k = 0;
    }
    return 0;
}
// trace_has_one: the same for letters anywhere in it.
u64 trace_has_one(u8 *t, u8 *list)
{
    u8 one[48]; u64 k = 0; for (u64 i = 0; list[i]; i++) {
        if (list[i] != '|') { if (k < 47) { one[k] = list[i]; k++; } continue; }
        one[k] = 0; if (k && trace_has(t, one)) return 1;
        k = 0;
    }
    return 0;
}
// trace_starts: is this a place where a system looks when it starts, or when somebody logs in? Windows first, then Linux, then
// the oldest ones. A long list, but never a whole one: there are always more ways than anybody knows.
u64 trace_starts(u8 *t)
{
    if (trace_has_one(t, (u8 *)"\\start menu\\programs\\startup\\|\\windows\\tasks\\|\\system32\\tasks\\|\\system32\\drivers\\|\\system32\\grouppolicy\\|\\windows\\system32\\wbem\\repository\\|")) return 1;
    if (trace_has(t, (u8 *)"\\system32\\config\\")
        && !trace_ends_with(t, (u8 *)".evt .evtx .log .log1 .log2 .blf .regtrans-ms .sav ")) return 1;
    if (trace_ends_with(t, (u8 *)"\\ntuser.dat \\autorun.inf \\boot.ini \\ntldr \\ntdetect.com \\bootmgr \\bcd \\win.ini \\system.ini \\winstart.bat \\autoexec.bat \\config.sys \\io.sys \\msdos.sys \\command.com \\freeldr.sys \\freeldr.ini ")) return 1;
    if (trace_has_one(t, (u8 *)"/etc/init|/etc/rc|/etc/cron|/etc/systemd/|/etc/xdg/autostart/|/etc/profile|/etc/ld.so.|/etc/modules|/etc/udev/|/lib/systemd/|/lib/modules/|/var/spool/cron/|/.config/autostart/|/.config/systemd/|")) return 1;
    if (starts(t, (u8 *)"/boot/") || trace_has(t, (u8 *)"\\efi\\boot\\") || trace_has(t, (u8 *)"\\efi\\microsoft\\")) return 1;
    return trace_ends_with(t, (u8 *)"/.bashrc /.profile /.bash_profile /.bash_login /.zshrc /.xinitrc /.xprofile /.ssh/authorized_keys /etc/inittab /etc/crontab /etc/environment /etc/passwd /etc/shadow /etc/sudoers /etc/bash.bashrc ");
}
// trace_programs: does a file with this name run if somebody opens it?
u64 trace_programs(u8 *t)
{
    return trace_ends_with(t, (u8 *)".exe .dll .sys .com .scr .bat .cmd .pif .cpl .ocx .drv .vbs .vbe .js .jse .wsf .ps1 .hta .msi .lnk .jar .efi .sh .py .so .ko .reg .inf .chm ");
}
// trace_runs: do these first bytes of a file say that it's a program? (Windows and DOS, Linux, a script with its reader's name.)
u64 trace_runs(u8 *p)
{
    return (p[0] == 'M' && p[1] == 'Z') || (p[0] == 127 && p[1] == 'E' && p[2] == 'L' && p[3] == 'F')
        || (p[0] == '#' && p[1] == '!');
}
// trace_text: a path from the disk, for people: only plain letters, and if it's too long the beginning goes, because the end
// says what it is.
void trace_text(u8 *to, u8 *from, u64 most)
{
    u64 n = length(from); u64 i = 0; u64 k = 0; if (n > most) { i = n - most + 2; to[0] = '.'; to[1] = '.'; k = 2; }
    while (from[i] && k < most) { u8 c = from[i]; if (c < ' ' || c > 126 || c == '|') c = '?'; to[k] = c; k++; i++; }
    to[k] = 0;
}
// which partition it is now, and what stands in front of each path: nothing, or "2:" for the second one
u64 trace_nr; u8 trace_part_[24];
u64 trace_row_;                                            // the row that trace_put made last. 0 = its shelf was full
// trace_put: one more row. "old": its path before, or nothing.
void trace_put(u64 kind, u64 flags, u8 *path, u8 *old, u64 was, u64 now, u64 wrote, u64 id)
{
    u64 shelf = 2; if (flags & WF_PROGRAM || kind == WK_RAN || flags & WF_MASKED) shelf = 1;
    if (flags & WF_START || kind == WK_START) shelf = 0;
    u64 n = get64(trace_at + W_MANY + shelf * 8); trace_row_ = 0;
    if (n >= watch_room(shelf)) { u64 l = trace_at + W_LOST + shelf * 8; put64(l, get64(l) + 1); return; }
    u64 r = watch_row(trace_at, shelf, n); fill((u8 *)r, 0, WR_SIZE); put64(trace_at + W_MANY + shelf * 8, n + 1); trace_row_ = r;
    put64(r + WR_KIND, kind); put64(r + WR_FLAGS, flags); put64(r + WR_WAS, was);
    put64(r + WR_NOW, now); put64(r + WR_WROTE, wrote);
    put64(r + WR_ID, id); trace_text((u8 *)r + WR_PATH, path, WR_LETTERS); trace_text((u8 *)r + WR_OLD, old, WR_LETTERS);
}
// trace_ran: does this file say that a program was started? Windows keeps a note about each
// (\Windows\Prefetch\NAME.EXE-12345678.pf), and writes it again at each start. Then a row with the program's name.
void trace_ran(u64 kind, u8 *path)
{
    if (kind != WK_NEW && kind != WK_CHANGED) return;
    if (!trace_has(path, (u8 *)"\\windows\\prefetch\\") || !ends_with(path, (u8 *)".pf")) return;
    u64 n = length(path); u64 from = n; while (from && path[from - 1] != '\\') from--;
    u64 end = n - 3; for (u64 i = from; i < n; i++) if (path[i] == '-') end = i;
    u8 t[300]; u64 k = 0; while (from + k < end && k < 299) { t[k] = path[from + k]; k++; }
    t[k] = 0; if (k) trace_put(WK_RAN, 0, t, (u8 *)"", 0, 0, 0, 0);
}
// trace_file_row: a file (or a folder) that is different: what it is, and then its row. "head": its first four bytes, as it is
// now (or was, if it's gone).
void trace_file_row(u64 kind, u64 flags, u8 *path, u8 *old, u64 was, u64 now, u64 wrote, u64 id, u8 *head)
{
    if (trace_starts(path) || (old[0] && trace_starts(old))) flags = flags | WF_START;
    if (!(flags & WF_FOLDER)) {
        u64 named_ = trace_programs(path); u64 runs = trace_runs(head);
        if (named_ || runs) flags = flags | WF_PROGRAM;
        // (a program of Linux has no ending, and a font or a screen that says MZ has one. So only an ending that promises
        // something else)
        if (runs && head[0] == 'M' && trace_ends_with(path,
            (u8 *)".jpg .jpeg .png .gif .bmp .txt .pdf .doc .docx .xls .xlsx .mp3 .mp4 .avi .zip .rar .htm .html .log .tmp .dat "))
            flags = flags | WF_MASKED;
    }
    trace_put(kind, flags, path, old, was, now, wrote, id); u64 r = trace_row_; trace_ran(kind, path); trace_row_ = r;
}
// trace_start_row: something at the start of the disk or of a partition is different, where no file is.
void trace_start_row(u8 *what, u64 pieces) { if (pieces) trace_put(WK_START, WF_START, what, (u8 *)"", 0, 0, pieces, 0); }
