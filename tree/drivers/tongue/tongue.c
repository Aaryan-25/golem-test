// drivers/tongue/tongue.c: beginning and end, and asking for one thing by its name
// (It belongs to drivers/tongue/things.c, which says what all of it is about.)

// ---- Beginning and end
// tongue_table: read one table into the tree. If something in it isn't understood, the rest of that table is left out, and we go
// on with the next.
u64 t_left_out;                                            // how many tables weren't read to the end
void tongue_table(u64 t)
{
    u64 box[16]; for (u64 i = 0; i < 16; i++) box[i] = 0;
    box[OWN_HERE] = t_root; t_at = t + 36; t_lines((u64)box, t + get32(t + 4)); if (t_wrong[0]) { t_left_out++; }
}
// t_name_is: is this its name?
u64 t_name_is(u64 n, u8 *l) { return name_below(n, letters_(l)); }
// tongue_end: give its memory back.
void tongue_end() { give((u8 *)t_room); t_room = 0; give((u8 *)doors); doors = 0; }
u8 t_table_wrong[120];
// tongue_start: read all tables, and build the tree of names out of them. 1 = the tree is there.
u64 tongue_start()                                         // 1 = the tree is there
{
    t_wrong[0] = 0; t_table_wrong[0] = 0; t_left_out = 0; t_dry = 0; t_steps = 0; t_deep = 0; t_used = 0; t_all = 0 - (u64)1;
    doors = 0; ec_data = 0x62; ec_order = 0x66;
    if (!orders_start() || !tables_find()) { add(t_wrong, (u8 *)"this PC's firmware has no tables"); return 0; }
    t_room = (u64)take(TONGUE_ROOM);
    if (!t_room || ask(boot, 64, 1, 160, (u64)&doors, 0, 0, 0)) {
        doors = 0; tongue_end(); add(t_wrong, (u8 *)"there isn't enough memory"); return 0;
    }
    copy((u8 *)doors, o_doors, 160); t_root = t_take(N_SIZE); put64(t_root, letters_((u8 *)"\\___"));
    // What every system must have ready before the tables are read.
    name_make(t_root, letters_((u8 *)"_SB_"), K_PLAIN); name_make(t_root, letters_((u8 *)"_GPE"), K_PLAIN);
    name_make(t_root, letters_((u8 *)"_PR_"), K_PLAIN); name_make(t_root, letters_((u8 *)"_SI_"), K_PLAIN);
    name_make(t_root, letters_((u8 *)"_TZ_"), K_PLAIN); name_make(t_root, letters_((u8 *)"_GL_"), K_PLAIN);
    u64 n = name_make(t_root, letters_((u8 *)"_REV"), K_NAME); put64(n + N_A, number_(2));
    n = name_make(t_root, letters_((u8 *)"_OS_"), K_NAME); put64(n + N_A, thing(T_TEXT, (u64)"Microsoft Windows NT", 20));
    n = name_make(t_root, letters_((u8 *)"_OSI"), K_WINDOWS); put64(n + N_C, 1);
    u64 d = table_at(tables_many); if (d) { if (*(u8 *)(d + 8) < 2) t_all = 0xffffffff; tongue_table(d); }
    if (t_wrong[0] && !t_table_wrong[0]) add(t_table_wrong, t_wrong);
    for (u64 i = 0; i < tables_many; i++) {
        u64 t = table_at(i); t_wrong[0] = 0; if (t && same_bytes((u8 *)t, (u8 *)"SSDT", 4)) tongue_table(t);
        if (t_wrong[0] && !t_table_wrong[0]) add(t_table_wrong, t_wrong);
    }
    t_wrong[0] = 0; t_steps = 0; return 1;
}

// t_ask: run or read what is called "l" below n, given up to two numbers. 0 = there's nothing with that name, or it went wrong
// (then t_wrong says why).
u64 t_ask(u64 n, u8 *l, u64 a, u64 b)
{
    u64 k = name_real(t_name_is(n, l)); if (!k) return 0;
    t_steps = 0; if (get64(k + N_KIND) != K_PROGRAM) return t_ask_name(k);
    u64 given[8]; for (u64 i = 0; i < 8; i++) given[i] = number_(0);
    given[0] = number_(a); given[1] = number_(b); return t_run(k, (u64)given);
}
// t_is_kind: does this one say it is of that kind? Kinds are written as a number, or as a text like PNP0C0A.
u64 t_is_kind(u64 n, u64 as_number, u8 *as_text)
{
    u8 *l = (u8 *)"_HID"; for (u64 i = 0; i < 2; i++) {
        if (i) l = (u8 *)"_CID";
        if (!t_name_is(n, l)) continue;
        u64 x = plain_(t_ask(n, l, 0, 0)); u64 many = 1; u64 list_ = 0;
        if (sort_(x) == T_LIST) { many = get64(x + 16); list_ = get64(x + 8); }
        for (u64 k = 0; k < many; k++) {
            if (list_) x = plain_(get64(list_ + k * 8)); if (sort_(x) == T_NUMBER && get64(x + 8) == as_number) return 1;
            if (sort_(x) == T_TEXT && same((u8 *)get64(x + 8), as_text)) return 1;
        }
        t_wrong[0] = 0;
    }
    return 0;
}
// t_next: the next name in the whole tree after n: first down, then beside, then up and beside. 0 = that was all.
u64 t_next(u64 n)
{
    if (get64(n + N_FIRST)) return get64(n + N_FIRST); while (n && !get64(n + N_NEXT)) n = get64(n + N_ABOVE); if (!n) return 0;
    return get64(n + N_NEXT);
}
// t_find_kind: the next device that says it's of this kind, such as a battery.
u64 t_find_kind(u64 after, u64 as_number, u8 *as_text)
{
    u64 n = t_next(after);
    while (n) { if (get64(n + N_KIND) == K_PLAIN && t_is_kind(n, as_number, as_text)) return n; n = t_next(n); } return 0;
}
// t_path: the whole name, from the top.
void t_path(u8 *to, u64 n)
{
    u64 up = get64(n + N_ABOVE); if (!up) { add(to, (u8 *)"\\"); return; } t_path(to, up);
    if (get64(up + N_ABOVE)) add(to, (u8 *)"."); u8 w[5]; put32((u64)w, get64(n)); w[4] = 0; add(to, w);
}

// t_there: does this one say it's really there? Tables are often made for several laptops, and the parts of the others say no.
// (_STA, bit 0. If it says nothing, it's there.)
u64 t_there(u64 n)
{
    if (!t_name_is(n, (u8 *)"_STA")) return 1; u64 was = t_dry; t_dry = 1; u64 x = t_ask(n, (u8 *)"_STA", 0, 0); t_dry = was;
    u64 a = 0; if (x && !t_wrong[0]) a = number_of(x) & 1; t_wrong[0] = 0; return a;
}

// ec_start: find the helper chip, its two ports, and let the tables know that it can be asked now (that's the program _REG, given
// 3 = the helper chip, 1 = yes). Without that most laptops pretend there is no battery. But that program often also tells the
// helper chip that a big system is running, and then the chip stops doing things by itself, like the brightness keys. So it runs
// dry.
void ec_start()
{
    u64 n = t_find_kind(t_root, 0x090cd041, (u8 *)"PNP0C09");
    while (n && !t_there(n)) n = t_find_kind(n, 0x090cd041, (u8 *)"PNP0C09");
    if (!n) return;
    u64 x = bytes_of(t_ask(n, (u8 *)"_CRS", 0, 0)); u64 found_ = 0;
    // a list of what it uses. Entries that begin with 47 are ports, the port stands 2 bytes behind
    if (!t_wrong[0]) {
        u8 *b = (u8 *)get64(x + 8); u64 l = get64(x + 16); u64 i = 0;
        while (i + 8 <= l && b[i] != 0x79) {
            if (b[i] == 0x47) {
                u64 p = get16((u64)b + i + 2); if (!found_) ec_data = p; if (found_ == 1) ec_order = p; found_++;
            }
            if (b[i] & 128) i = i + 3 + get16((u64)b + i + 1); else i = i + 1 + (b[i] & 7);
        }
    }
    t_wrong[0] = 0; t_dry = 1; t_ask(n, (u8 *)"_REG", 3, 1); t_dry = 0; t_wrong[0] = 0;
}

// show_thing: what is in a thing, for looking.
void show_thing(u64 x, u64 deep)
{
    u64 k = sort_(x);
    if (k == T_PLACE && get64(x + 8) == P_NAME && get64(get64(x + 16) + N_KIND) != K_NAME
        && get64(get64(x + 16) + N_KIND) != K_FIELD) {
        u8 t[300]; t[0] = 0; t_path(t, get64(x + 16)); show(t); return;
    }
    x = plain_(x); k = sort_(x);
    if (k == T_NUMBER) { show((u8 *)"0x"); u64 v = get64(x + 8); u64 d = 1; while (d < 16 && v >> (d * 4)) d++; show_hex(v, d); }
    else if (record && (k == T_TEXT || k == T_BYTES)) show((u8 *)"(left out)");
    else if (k == T_TEXT) { show((u8 *)"\""); show_n((u8 *)get64(x + 8), get64(x + 16)); show((u8 *)"\""); }
    else if (k == T_BYTES) {
        u8 *b = (u8 *)get64(x + 8); show((u8 *)"bytes");
        for (u64 i = 0; i < get64(x + 16) && i < 256; i++) { show((u8 *)" "); show_hex(b[i], 2); }
    }
    else if (k == T_LIST) {
        show((u8 *)"{ ");
        for (u64 i = 0; i < get64(x + 16) && deep < 5; i++) {
            show_thing(get64(get64(x + 8) + i * 8), deep + 1); show((u8 *)", ");
        }
        show((u8 *)"}");
    }
    else show((u8 *)"nothing");
}
// tables_ask: tables ask \_SB_.PCI0.BAT0._BST      runs that one program, or shows what the name stands for.   tables find BAT
// where names with these letters are
// t_from_path: the thing with this whole name, such as \_SB_.PCI0.BAT0. 0 = there's none.
u64 t_from_path(u8 *p)
{
    u64 n = t_root; if (*p == 92) p++;
    while (*p && n) {
        u8 w[5];
        for (u64 i = 0; i < 4; i++) {
            w[i] = '_'; if (*p && *p != '.') { w[i] = *p; if (*p >= 'a' && *p <= 'z') w[i] = (u8)(*p - 32); p++; }
        }
        w[4] = 0; if (*p == '.') p++; else if (*p) return 0; n = name_real(name_below(n, get32((u64)w)));
    }
    return n;
}
// tables_ask: tables NAME: run what this name stands for, and show the answer.
void tables_ask(u8 *what)
{
    if (!tongue_start()) { show((u8 *)"tables: "); show_line(t_wrong); return; }
    if (t_table_wrong[0]) {
        show_number(t_left_out); show((u8 *)" of the tables could only be read in part: "); show_line(t_table_wrong);
    }
    ec_start(); u64 n = t_from_path(what); if (!n || n == t_root) show_line((u8 *)"tables: there is no such name");
    else {
        u8 l[5]; put32((u64)l, get64(n)); l[4] = 0; u64 x = t_ask(get64(n + N_ABOVE), l, 0, 0);
        if (t_wrong[0]) { show((u8 *)"tables: it stopped: "); show_line(t_wrong); } else { show_thing(x, 0); show((u8 *)"\n"); }
    }
    tongue_end();
}
