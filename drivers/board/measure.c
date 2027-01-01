// drivers/board/measure.c: how fast is this PC really, and where does the time go?
//
// Before anything is made faster, it's measured; and afterwards again. So we know, and don't guess. "measure" takes about three
// seconds and changes nothing.
//
//   processor   a long sum, on one core                   copying    how much memory can be copied in a second: by copy in golem/tools.c, and by the processor's own copy order
//   screen      how long one whole picture takes          pendrive   reading 4 MB of it, place by place (writing is measured by health)
//   start       how long the PC's maker needs before Golem is even asked (the firmware writes that down itself, in the table FPDT)

// copy r8 bytes from rdx to rcx (rep movsb)
u8 o_move[17] = { 0x57, 0x56, 0x48, 0x89, 0xcf, 0x48, 0x89, 0xd6, 0x4c, 0x89, 0xc1, 0xf3, 0xa4, 0x5e, 0x5f, 0xc3, 0 };
// measure_line: one line: what was measured, and how many MB a second.
void measure_line(u8 *name, u64 n, u8 *unit)
{
    u8 t[120]; t[0] = 0; add(t, (u8 *)"  "); add(t, name); while (length(t) < 44) add(t, (u8 *)" "); add_number(t, n, 0);
    add(t, (u8 *)" "); add(t, unit); show_line(t);
}
// a_second: so many of something in so many ticks: how many is that in a second?
u64 a_second(u64 many, u64 t) { u64 us = t * 1000 / ticks_each; if (!us) us = 1; return many * 1000000 / us; }

// measure_start: how long the firmware itself needed to start. It writes that into a table.
void measure_start()
{
    if (!tables_find()) return;
    for (u64 i = 0; i < tables_many; i++) {
        u64 t = table_at(i); if (!t || !same_bytes((u8 *)t, (u8 *)"FPDT", 4) || get32(t + 4) < 52 || get16(t + 36)) continue;
        u64 p = get64(t + 44); if (!p || !same_bytes((u8 *)p, (u8 *)"FBPT", 4) || get32(p + 4) < 56 || get16(p + 8) != 2) return;
        // (counted in thousand-millionths of a second)
        u64 ms = get64(p + 32) / 1000000; if (ms) measure_line((u8 *)"the maker's firmware, before Golem starts", ms, (u8 *)"ms");
    }
}
// measure: the command: how fast are processor, memory, screen, pendrive? Only reading, and one small file.
void measure()
{
    if (!orders_start()) { show_line((u8 *)"measure: not enough memory"); return; }
    u64 s = ticks(); pause(50); ticks_each = (ticks() - s) / 50 + 1;
    measure_line((u8 *)"the processor's usual speed", ticks_each / 1000, (u8 *)"MHz");
    // The processor: the sum that health gives to every core. Two million rounds.
    u64 at = 0; if (ask(boot, 64, 1, 256, (u64)&at, 0, 0, 0)) { show_line((u8 *)"measure: not enough memory"); return; }
    copy((u8 *)at, o_sum, 24); copy((u8 *)at + 128, o_move, 16); firmware_function sum = (firmware_function)at;
    firmware_function move = (firmware_function)(at + 128); u64 n = at + 64; put64(n, 7); put64(n + 8, 2000000);
    s = ticks(); sum(n, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    measure_line((u8 *)"processor: rounds of a sum", a_second(2, ticks() - s), (u8 *)"million a second");
    u64 size = 8388608; u8 *a = take(size); u8 *b = take(size); if (a && b) {
        s = ticks(); copy(b, a, size);
        measure_line((u8 *)"copying memory, the way Golem does it", a_second(8, ticks() - s), (u8 *)"MB a second");
        s = ticks(); move((u64)b, (u64)a, size, 0, 0, 0, 0, 0, 0, 0);
        measure_line((u8 *)"copying memory, the best this PC can", a_second(8, ticks() - s), (u8 *)"MB a second");
        s = ticks(); fill(b, 0, size); measure_line((u8 *)"filling memory", a_second(8, ticks() - s), (u8 *)"MB a second");
        // (the answer has to be used, or an ordinary compiler leaves the work out)
        s = ticks(); if (!same_bytes(a, b, size)) show_line((u8 *)"  THE TWO COPIES DIFFER");
        measure_line((u8 *)"comparing memory", a_second(8, ticks() - s), (u8 *)"MB a second");
    }
    give(a); give(b);
    // The screen: hand over ten whole pictures (the ones that are there already, so you see nothing), and once straight into its
    // memory.
    u8 *dots = screen_copy(); u64 p = 0; if (dots && !ask(boot, 320, (u64)name_screen, 0, (u64)&p, 0, 0, 0)) {
        firmware_function go = (firmware_function)get64(p + 16); s = ticks();
        for (u64 i = 0; i < 10; i++) go(p, (u64)dots, 2, 0, 0, 0, 0, copy_wide, copy_high, 0);
        measure_line((u8 *)"one whole picture, through the firmware", (ticks() - s) * 100 / ticks_each,
            (u8 *)"thousandths of a ms");
        u64 mode = get64(p + 24); u64 lies = get64(mode + 24); u64 about = get64(mode + 8);
        u64 line_ = get32(about + 32);
        if (lies && get32(about + 12) < 3 && line_ >= copy_wide) {
            s = ticks();
            for (u64 y = 0; y < copy_high; y++) move(lies + y * line_ * 4, (u64)dots + y * copy_wide * 4, copy_wide * 4, 0, 0, 0,
                0, 0, 0, 0);
            measure_line((u8 *)"one whole picture, straight into its memory", (ticks() - s) * 1000 / ticks_each,
                (u8 *)"thousandths of a ms");
        }
    }
    give(dots); give((u8 *)at);
    // The pendrive.
    u64 disk = 0; u64 room_ = 0;
    if (!ask(boot, 152, get64(me + 24), (u64)name_disk, (u64)&disk, 0, 0, 0) && !ask(boot, 40, 0, 4, 256, (u64)&room_, 0, 0)) {
        u64 m = get64(disk + 8); u64 each = get32(m + 12); s = ticks();
        if (each) for (u64 i = 0; i < 4; i++) ask(disk, 24, disk, get32(m), i * 1048576 / each, 1048576, room_, 0);
        measure_line((u8 *)"reading the pendrive", a_second(4096, ticks() - s), (u8 *)"KB a second");
        ask(boot, 48, room_, 256, 0, 0, 0, 0);
    }
    measure_start();
}
