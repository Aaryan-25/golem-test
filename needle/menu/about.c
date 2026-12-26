// needle/menu/about.c: Needle's menu: what a row means, at the right
// (It belongs to needle/menu/groups.c, which says what all of it is about.)

// ---- What a row means, at the right
// about_ext: what an extension is, with its settings, its keys, what it needs, and who is in its way.
void about_ext(u8 *b, u64 i)
{
    u8 t[300]; u8 w[60]; ext_says(t, i); add(b, t); add(b, (u8 *)".\n\n"); u64 any = 0;
    for (u8 *p = field(ext_heads[i], (u8 *)"setting"); p && length(b) < 2000; p = field(p, (u8 *)"setting")) if (set_read(p)) {
        if (!any) add(b, (u8 *)"SETTINGS\n"); any = 1; set_now(w, i, 0); add(b, set_name);
        for (u64 n = length(set_name); n < 12; n++) add(b, (u8 *)" ");
        add(b, w); add(b, (u8 *)"\n");
    }
    if (any) add(b, (u8 *)"\n");
    any = 0; u64 other = 999; for (u64 k = 1; k < 40 && length(b) < 2500; k++) {
        u64 its = key_of(i, k); if (!key_line_there) break;
        if (its && ext_is_on[i] && other == 999) { other = key_owner(its, i, k); key_of(i, k); }
        key_text(w, its); add(b, (u8 *)"KEY         "); add(b, w); add(b, (u8 *)"\n"); any = 1;
    }
    if (!any) add(b, (u8 *)"KEY         none\n");
    u8 *p = field(ext_heads[i], (u8 *)"needs"); add(b, (u8 *)"NEEDS       ");
    if (p) { line_into(t, p, 100); add(b, t); } else add(b, (u8 *)"nothing else");
    add(b, (u8 *)"\nCLASHES     ");
    if (other == 999) add(b, (u8 *)"with nobody"); else {
        add(b, (u8 *)"with "); add(b, ext_called(other));
    }
    u8 *failed = read_file(failed_file()); u8 *f = value_of(failed, ext_called(i));
    if (f) { line_into(t, f, 200); add(b, (u8 *)"\n\nWhat failed: "); add(b, t); }
    give(failed);
}
// row_about: the big word and the explanation for the row with this hidden word.
void row_about(u8 *head, u8 *b, u8 *h, u8 *shown_)
{
    head[0] = 0; b[0] = 0; u64 i = 0; u8 w[60]; if (h[0] == 'E' || h[0] == 'I' || h[0] == 'C') i = ext_find(h + 1);
    if (h[0] == 'O') i = ext_find(place_ext);
    if (i) { add(head, ext_called(i)); if (h[0] != 'O') { about_ext(b, i); return; } }
    if (h[0] == 'K' || h[0] == 'S' || h[0] == 'A') {
        i = (u64)h[1] - '0'; u64 which = (u64)h[2] - '0'; add(head, ext_called(i));
        if (h[0] == 'S') {
            u8 *p = field(ext_heads[i], (u8 *)"setting"); while (p && which > 1) { p = field(p, (u8 *)"setting"); which--; }
            if (!p || !set_read(p)) return;
            set_now(w, i, 0); add(b, set_means); add(b, (u8 *)".\n\nNow         "); add(b, w);
            add(b, (u8 *)"\nAs it came  "); add(b, set_first);
            add(b, (u8 *)"\n\nIt can be: "); u64 n = length(b);
            for (u64 k = 0; set_choices[k]; k++) {
                if (set_choices[k] == '|') { b[n] = ','; n++; b[n] = ' '; n++; }
                else if (starts(set_choices + k, (u8 *)"..")) { copy(b + n, (u8 *)" to ", 4); n = n + 4; k++; }
                else { b[n] = set_choices[k]; n++; }
            }
            b[n] = 0; return;
        }
        key_text(w, key_of(i, which)); add(b, set_means); add(b, (u8 *)".\n\nKEY         "); add(b, w);
        if (h[0] == 'K') {
            add(b, (u8 *)"\nAs it came  "); add(b, set_first);
            add(b, (u8 *)"\n\nEnter: press another key for it. Delete: as it came.");
        }
        else add(b, (u8 *)"\n\nEnter does it now, on the open text.");
        return;
    }
    // the others: their own words
    u64 from = 0; while (shown_[from] == ' ') from++;
    u64 n = 0;
    while (shown_[from + n] && !(shown_[from + n] == ' ' && shown_[from + n + 1] == ' ') && n < 30) {
        if (!i) head[n] = shown_[from + n];
        n++;
    }
    if (!i) head[n] = 0;
    while (shown_[from + n] == ' ') n++;
    add(b, shown_ + from + n);
}
