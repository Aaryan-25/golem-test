// drivers/board/tables.c: the firmware's tables about this PC
//
// Before any system starts, the firmware writes down what it knows about the board: how to ask the battery, on which small line
// the touchpad hangs, how to switch the PC off. The standard is called ACPI. The tables lie in memory, each with a name of four
// letters:
//   DSDT and SSDT   the big ones, written in a little language of their own. The battery and the touchpad are in there
//   FACP            switching off, and sleep
//   the others      lists for special things
// One of them, MSDM, can hold the key of the Windows that was sold with the PC. Golem never shows what is in that one, so it
// can't end up in a report either.
//
// "tables" lists them, "tables DSDT" shows what is in the ones with that name, as hex. This only reads memory, it changes
// nothing.
//
// HOW THEY'RE FOUND: the firmware's own list (system_table) has a row for ACPI, known by a long number. It leads to a small card,
// that leads to a list of places, and at each place is a table. Every table begins the same: 4 letters name, 4 bytes length.

u8 name_tables[16] = { 0x71, 0xe8, 0x68, 0x88, 0xf1, 0xe4, 0xd3, 0x11, 0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81 };
u64 tables_list, tables_many;                              // the list of places, and how many are in it

// tables_find: find the list. 1 = it's there.
u64 tables_find()
{
    tables_list = 0; tables_many = 0; u64 n = get64(system_table + 104); u64 row = get64(system_table + 112); u64 card = 0;
    for (u64 i = 0; i < n; i++) if (same_bytes((u8 *)(row + i * 24), name_tables, 16)) card = get64(row + i * 24 + 16);
    if (!card || !same_bytes((u8 *)card, (u8 *)"RSD PTR ", 8)) return 0;
    u64 l = get64(card + 24); if (!l || !same_bytes((u8 *)l, (u8 *)"XSDT", 4)) return 0;
    tables_many = (get32(l + 4) - 36) / 8; tables_list = l + 36; return 1;
}
// table_at: number i. One is hidden: the DSDT isn't in the list, the table FACP says where it is. It gets the number behind the
// last one. 0 = there is none.
u64 table_at(u64 i)
{
    if (i < tables_many) return get64(tables_list + i * 8);
    for (u64 k = 0; k < tables_many; k++) {
        u64 t = get64(tables_list + k * 8); if (!t || !same_bytes((u8 *)t, (u8 *)"FACP", 4)) continue;
        // the long address, if this firmware is new enough to give one
        u64 d = 0; if (get32(t + 4) >= 148) d = get64(t + 140);
        if (!d) d = get32(t + 40);
        return d;
    }
    return 0;
}

// table_hex: a table as hex, 48 bytes in each line, so it can be put together again from a report.
void table_hex(u64 t)
{
    u8 *b = (u8 *)t; u64 n = get32(t + 4); u8 l[100]; u64 k = 0;
    for (u64 i = 0; i < n; i++) {
        u64 d = b[i] >> 4; l[k] = (u8)('0' + d); if (d > 9) l[k] = (u8)('a' + d - 10);
        d = b[i] & 15; l[k + 1] = (u8)('0' + d); if (d > 9) l[k + 1] = (u8)('a' + d - 10);
        k = k + 2; if (k == 96 || i + 1 == n) { l[k] = 0; show_line(l); k = 0; }
    }
}

void tables_ask(u8 *what);                                 // further down: drivers/tongue/tongue.c
// tables: what happens when you type it.
void tables(u8 *what)
{
    if (!tables_find()) { show_line((u8 *)"tables: this PC's firmware has none"); return; }
    if (starts(what, (u8 *)"ask ")) { tables_ask(what + 4); return; }
    u8 w[5]; u64 n = 0; while (what[n] && n < 4) { u64 c = what[n]; if (c >= 'a' && c <= 'z') c = c - 32; w[n] = (u8)c; n++; }
    w[n] = 0;
    u64 seen = 0;
    if (same(w, (u8 *)"MSDM")) {
        show_line((u8 *)"tables: that one can hold the key of a Windows, so Golem doesn't show it"); return;
    }
    for (u64 i = 0; i <= tables_many; i++) {
        u64 t = table_at(i); if (!t) continue;
        if (n && !same_bytes((u8 *)t, w, 4)) continue;
        seen++; show((u8 *)"  "); show_n((u8 *)t, 4); show((u8 *)"  "); show_number(get32(t + 4)); show_line((u8 *)" bytes");
        if (n) table_hex(t);
    }
    if (!seen) show_line((u8 *)"tables: there is none with that name");
    else if (!n) show_line((u8 *)"What is in one:  tables DSDT");
}
