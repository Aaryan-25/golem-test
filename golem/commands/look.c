// golem/commands/look.c: list, info, restart and off
// (It belongs to golem/commands/help.c, which says what all of it is about.)

// own_text: is this file one of yours (your notes), and not a script, or something in the folders of Golem's programs, tasks and
// reports?
u64 own_text(u8 *name)
{
    u8 t[100]; u64 n = 0; while (*name == '\\' || *name == '/') name++;
    while (name[n] && n < 99) { t[n] = lower(name[n]); if (t[n] == '/') t[n] = '\\'; n++; } t[n] = 0;
    if (n > 2 && same(t + n - 2, (u8 *)".c")) return 0;
    if (starts(t, (u8 *)"tasks\\") || starts(t, (u8 *)"reports\\") || starts(t, (u8 *)"readme")) return 0;
    for (u64 i = 0; i < PROGRAMS; i++) { u64 k = length(program(i)); if (starts(t, program(i)) && t[k] == '\\') return 0; }
    return 1;
}

// list: go through a folder, and show each name with its size in front.
void list(u8 *name)
{
    if (!*name) name = (u8 *)"\\";
    u64 folder = open(name, 1, 0, 0);
    if (!folder) { show_line((u8 *)"list: no such folder"); return; }
    if (!get_info(folder) || !(get64((u64)info + 72) & 16)) {
        show_line((u8 *)"list: that's a file (show FILE)"); close(folder); return;
    }
    while (next_in(folder)) {
        u8 t[400]; t[0] = 0;
        if (get64((u64)info + 72) & 16) add(t, (u8 *)"      folder  ");
        else {
            u8 s[24]; s[0] = 0; add_number(s, get64((u64)info + 8), 0); u64 k = length(s);
            while (k < 12) { add(t, (u8 *)" "); k++; } add(t, s); add(t, (u8 *)"  ");
        }
        add(t, found); show_line(t);
    }
    close(folder);
}

// info_pc: the command info: which Golem this is and what it runs on.
void info_pc()
{
    show((u8 *)"Golem 6, version "); show_number(VERSION); show((u8 *)", started as "); show_line(who_started());
    u8 t[256]; u64 maker = get64(system_table + 24); u64 i = 0;
    while (i < 255 && get16(maker + i * 2)) { t[i] = (u8)get16(maker + i * 2); i++; }
    t[i] = 0;
    for (u64 i = 1; i < PROGRAMS; i++) {
        u8 *n = installed(program(i)); u8 v[24]; version_of(v, n, file_size); show(program(i)); show((u8 *)", version ");
        show_line(v); give(n);
    }
    show((u8 *)"firmware by "); show(t); show((u8 *)", UEFI "); show_number(get16(system_table + 10)); show((u8 *)".");
    show_number(get16(system_table + 8) / 10); show((u8 *)"\n");
    show((u8 *)"memory "); show_number(memory_mb()); show_line((u8 *)" MB");
    show((u8 *)"screen "); show_number(columns); show((u8 *)" by "); show_number(all_rows); show((u8 *)" letters (the lowest ");
    show_number(all_rows - rows); show_line((u8 *)" lines stay empty)");
    t[0] = 0; add_date(t); show((u8 *)"clock "); show_line(t); home_info();
}

// Everything is on the pendrive or disk already (each write is finished at once), so stopping is simple. 0 = restart, 2 = off.
// stop: restart the PC, or switch it off.
void stop(u64 how)
{
    if (record) {
        stop_after = how + 1; show_line((u8 *)"(when the report is sent)");
        return;
    }
    diary_save(); glass_well(1); keys_well();
    if (air_on) air_stop(); ask(runtime, 104, how, 0, 0, 0, 0, 0); show_line((u8 *)"the PC didn't do it: hold the power button");
}

u64 open_lantern, open_eye, open_spider;       // you typed lantern, eye or spider: open it next (golem/open/program.c)
u64 open_settings;                                         // 1 = and Lantern shows its SETTINGS first
