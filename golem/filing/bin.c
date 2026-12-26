// golem/filing/bin.c: the bin: what you deleted
// (It belongs to golem/filing/paths.c, which says what all of it is about.)

// disk_drop: a disk of the rooms that you made or fetched (2:\mantle\disks\NAME.img, or in mantle\disks). It's far too big for
// the bin, so it goes for good, and only after your yes. A task may not.
// 1 = it was one of those, so there's nothing more to do.
u64 disk_drop(u8 *p)
{
    u8 l[401]; lower_all(l, p); u8 *q = l; if (starts(q, (u8 *)"2:")) { q = q + 2; while (*q == '\\') q++; }
    if (!starts(q, (u8 *)"mantle\\disks\\") || !q[13] || last_part(q) != q + 13 || is_folder(p)) return 0;
    if (record || quiet) { show_line((u8 *)"delete: a disk of a room only goes by your own hand"); return 1; }
    if (page_text) page_drop();
    show(p); show((u8 *)" is a disk of your rooms. It's too big for the bin, so it goes for good.");
    if (!yes()) {
        show_line((u8 *)"nothing was deleted");
        return 1;
    }
    if (delete(p)) show_line((u8 *)"it's gone"); else show_line((u8 *)"delete: it couldn't be taken away"); return 1;
}
// into_bin: the name in the bin gets a number if there is one like it already.
void into_bin(u8 *t)
{
    // Everything that must not go into the bin.
    u8 a[400]; path_plain(a, t); if (!a[0]) { show_line((u8 *)"delete: which file or folder?"); return; }
    if (!exists(a)) { show_line((u8 *)"delete: there is no such file or folder"); return; }
    if (in_bin(a)) { show_line((u8 *)"it's in the bin already. For good: bin empty"); return; }
    if (disk_drop(a)) return;
    if (starts(a, (u8 *)"2:") || starts(a, (u8 *)"3:")) {
        show_line((u8 *)"delete: only things beside Golem go this way. On another pendrive or part, take it away in the file manager (files)");
        return;
    }
    if (!filing_yours(a)) { show_line((u8 *)"delete: that one belongs to Golem"); return; }
    // A free name in the bin: letter.txt, 2-letter.txt, 3-letter.txt ...
    make_folder((u8 *)"bin"); u8 b[460];
    for (u64 i = 1; i < 1000; i++) {
        b[0] = 0; add(b, (u8 *)"bin\\");
        if (i > 1) {
            add_number(b, i, 0); add(b, (u8 *)"-");
        }
        add(b, last_part(a));
        if (!exists(b)) break;
    }
    if (exists(b)) { show_line((u8 *)"delete: the bin is too full of the same name"); return; }
    // First a copy into the bin, and only if all of it is there, the old one goes.
    filing_many = 0; filing_no = 0; filing_full = 0; copy_all(a, b, 0);
    if (filing_no) {
        remove_all(b, 0);
        if (filing_full) show_line((u8 *)"delete: it doesn't fit into the bin, so nothing was deleted. First: bin empty");
        else show_line((u8 *)"delete: not all of it could be put into the bin, so nothing was deleted");
        return;
    }
    if (remove_all(a, 0)) {
        show((u8 *)"in the bin: "); show_line(b);
    } else show_line((u8 *)"delete: a copy is in the bin, but the old one couldn't be taken away");
}
// bin_command: bin shows what lies in the bin, bin empty takes it away for good, after a question. Never from inside a task.
void bin_command(u8 *t)
{
    if (same(t, (u8 *)"empty")) {
        if (record) {
            show_line((u8 *)"bin empty: not from inside a task");
            return;
        }
        if (!exists((u8 *)"bin")) {
            show_line((u8 *)"the bin is empty");
            return;
        }
        if (page_text) page_drop();
        show((u8 *)"Everything in the bin goes for good.");
        if (!yes()) {
            show_line((u8 *)"nothing was deleted");
            return;
        }
        if (remove_all((u8 *)"bin", 0)) show_line((u8 *)"the bin is empty");
        else show_line((u8 *)"not everything could be taken away");
        return;
    }
    if (exists((u8 *)"bin")) list((u8 *)"bin"); else show_line((u8 *)"the bin is empty");
    show_line((u8 *)"Bring one back: move bin\\NAME NAME      For good: bin empty");
}
