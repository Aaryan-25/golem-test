// drivers/power/sleep.c: what the tables say about true sleep, and the command sleep
// (It belongs to drivers/power/nap.c, which says what all of it is about.)

// ---- What the tables say about true sleep
// nap_yes: one line of the look: what it is, and yes or no.
void nap_yes(u8 *what, u64 yes_)
{
    show((u8 *)"  "); show(what); if (yes_) show_line((u8 *)": yes"); else show_line((u8 *)": no");
}
// nap_look: the table FACP has the switches and the places, and \_S3 in the big tables says which number means "sleep". Nothing
// is written, and no program in the tables is asked for except _S0 to _S5.
void nap_look()
{
    // Everything about sleep stands in the firmware's tables. This only reads them.
    if (!tables_find()) { show_line((u8 *)"sleep: this PC's firmware has no tables"); return; }
    u64 t = 0;
    for (u64 i = 0; i < tables_many; i++) { u64 k = table_at(i); if (k && same_bytes((u8 *)k, (u8 *)"FACP", 4)) t = k; }
    if (!t || get32(t + 4) < 116) { show_line((u8 *)"sleep: there is no table FACP, so nothing is known"); return; }
    u64 n = get32(t + 4); u64 f = get32(t + 112); u8 *b = (u8 *)t;
    // What kind of sleep was this PC made for?
    show((u8 *)"FACP: version "); show_number(b[8]); show((u8 *)", "); show_number(n); show((u8 *)" bytes, flags ");
    show_hex(f, 8); show((u8 *)"\n");
    nap_yes((u8 *)"\"low power S0 idle\": made to sleep the new way, with everything on but at rest", f >> 21 & 1);
    nap_yes((u8 *)"\"reduced hardware\": the old places for sleep don't exist", f >> 20 & 1);
    nap_yes((u8 *)"the power button is an ordinary one", !(f >> 4 & 1));
    nap_yes((u8 *)"the clock can wake it from the deepest sleep too", f >> 7 & 1);
    show((u8 *)"  the places for sleep (PM1): events "); show_hex(get32(t + 56), 4); show((u8 *)", control ");
    show_hex(get32(t + 64), 4); show((u8 *)" and "); show_hex(get32(t + 68), 4); show((u8 *)"; the door to the firmware ");
    show_hex(get32(t + 48), 4); show((u8 *)"\n");
    // The place where one would write down who is to be called on waking.
    u64 a = 0; if (n >= 140) a = get64(t + 132); if (!a) a = get32(t + 36);
    if (!a || !same_bytes((u8 *)a, (u8 *)"FACS",
        4)) show_line((u8 *)"  FACS (where one writes down who is called on waking): not there");
    else {
        u8 *p = (u8 *)a; show((u8 *)"  FACS (where one writes down who is called on waking): at "); show_hex(a, 9);
        show((u8 *)", version "); show_number(p[32]); show((u8 *)", flags "); show_hex(get32(a + 20), 8);
        show((u8 *)", waking place now "); show_hex(get32(a + 12), 8); show((u8 *)" and "); show_hex(get64(a + 24), 9);
        show((u8 *)"\n");
    }
    if (!tongue_start()) { show((u8 *)"sleep: the big tables can't be read: "); show_line(t_wrong); return; }
    if (t_table_wrong[0]) {
        show((u8 *)"  "); show_number(t_left_out); show((u8 *)" of the tables could only be read in part: ");
        show_line(t_table_wrong);
    }
    // The names \_S0 to \_S5: which kinds of sleep exist here, and which numbers they need.
    u8 l[5]; l[0] = '_'; l[1] = 'S'; l[3] = '_'; l[4] = 0;
    for (u64 i = 0; i < 6; i++) {
        l[2] = (u8)('0' + i); show((u8 *)"  \\"); show_n(l, 3); show((u8 *)": "); t_wrong[0] = 0;
        if (!t_name_is(t_root, l)) { show_line((u8 *)"doesn't exist"); continue; }
        t_dry = 1; u64 x = t_ask(t_root, l, 0, 0); t_dry = 0; if (t_wrong[0]) show(t_wrong); else show_thing(x, 0);
        show((u8 *)"\n");
    }
    // How deep can the processor itself rest?
    t_wrong[0] = 0; tongue_end(); nap_choose(); show((u8 *)"The processor can rest with: ");
    if (nap_how == NAP_HLT) show((u8 *)"hlt only"); else { show((u8 *)"mwait "); show_hex(nap_how << 4, 2); }
    u8 c[16]; fill(c, 0, 16); do_order(48, 0, (u64)c);
    if (get32((u64)c) >= 5) {
        do_order(48, 5, (u64)c); show((u8 *)" (its depths: "); show_hex(get32((u64)c + 12), 8); show((u8 *)")");
    }
    show((u8 *)"\n");
}

// sleep: what happens when you type it.
void sleep(u8 *what)
{
    if (same(what, (u8 *)"look")) nap_look();
    else if (same(what, (u8 *)"again")) { delete(nap_note()); show_line((u8 *)"sleep: it may sleep fully again"); }
    else if (same(what, (u8 *)"test")) nap(1);
    else if (*what) show_line((u8 *)"sleep: alone, or sleep test, sleep look, sleep again");
    else if (record || play) show_line((u8 *)"sleep: not from inside a task, nobody could wake it. But: sleep test");
    else nap(0);
}
