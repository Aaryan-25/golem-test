# tells.py FOLDER: a copy of the code in FOLDER is changed so that its Mantle says through port e9 what a room asked for and didn't get: numbers of the processor, ports with nothing behind them, orders to the CD and the disk that we don't know, places outside its memory. Where it circles with interrupts off: its orders, boxes and stack. And how it ended, and every 10 seconds for what it was stopped most and where it is. Each thing once.
# For finding out what a strange system misses. QEMU writes it into a file: -debugcon file:x.txt (test/rooms/windows-real.py does it with TELLS=1). Never publish a Mantle from such a copy: on a real PC nobody listens at e9.
import sys, os
F = sys.argv[1]
def change(name, *pairs):
    p = os.path.join(F, "mantle", name); s = open(p).read()
    for a, b in pairs: assert s.count(a) == 1, (name, a, s.count(a)); s = s.replace(a, b)
    open(p, "w").write(s)
SAY = '''
void e9(u64 c) { __asm__ volatile("outb %%al, $0xe9" :: "a"(c)); }
void e9_hex(u64 v) { u64 on = 0; for (u64 i = 16; i; i--) { u64 d = v >> (i - 1) * 4 & 15; if (d || on || i == 1) { on = 1; e9("0123456789abcdef"[d]); } } }
u64 e9_had[1024];
// what: a word; n: which one; v: a number beside it; said once for each word and n
// the last 900 things around clocks and interrupts, one after the other: what, which, how much, when. They're said with the dump
enum { RING_ = 900 }; u64 ring_[RING_ * 4]; u64 ring_n;
void rings_(u64 a, u64 b, u64 c) { u64 *r = ring_ + ring_n % RING_ * 4; r[0] = a; r[1] = b; r[2] = c; r[3] = order(DO_TICKS, 0, 0, 0); ring_n++; }
void tells(u64 kind, u8 *what, u64 n, u64 v) {
    u64 k = (n << 8 | kind) + 1; u64 h = k * 0x9e3779b97f4a7c15 >> 54; u64 i = 0; while (i < 64 && e9_had[(h + i) & 1023] && e9_had[(h + i) & 1023] != k) i++;
    if (i == 64 || (kind < 200 && e9_had[(h + i) & 1023] == k)) return; e9_had[(h + i) & 1023] = k;
    while (*what) e9(*what++); e9(' '); e9_hex(n); e9(' '); e9_hex(v); e9(' '); e9('@'); e9_hex(noted(0x681e)); e9('\\n'); }
'''
# (noted stands in an older script than these, so the piece goes in front of the first that uses it)
change("chips/parts.c", ("u64 port_in(u64 port, u64 bytes)\n", SAY + "u64 port_in(u64 port, u64 bytes)\n"), ("    u64 v = 0; if (plugs_in(port, bytes, &v)) return v;", "    tells(10, \"port asked\", port, bytes); u64 v = 0; if (plugs_in(port, bytes, &v)) return v;"),
       ("ports_refused++; tried_door(port); if (bytes == 1)", 'ports_refused++; tells(1, "port read, nothing there", port, bytes); tried_door(port); if (bytes == 1)'),
       ("    ports_refused++; tried_door(port);\n}", '    ports_refused++; tells(2, "port written, nothing there", port, value); tried_door(port);\n}'))
change("chips/calendar.c", ("    n = n & 127; v = v & 255; u64 b = clk(K_B); clock_goes();", "    n = n & 127; v = v & 255; u64 b = clk(K_B); clock_goes(); rings_('K', n, v);"))
change("chips/calendar.c", ("    if (n == 12) return clock_happenings();", "    if (n == 12) { rings_('C', clk(K_C), clk(K_QUIET)); return clock_happenings(); }"))
change("chips/apic.c", ("    if (n == 0) n = 2;\n    u64 l = board(B_LINES + n * 8);", "    if (n == 0) n = 2;\n    u64 l = board(B_LINES + n * 8); rings_('P', n, l);"), ("    if (at == A_DONE) { apic_done(); return; }", "    if (at != A_TPR) rings_('A', at, v);\n    if (at == A_DONE) { apic_done(); return; }"),
       ("    board_put(where_, l); board_put(B_WAS, 0);", "    board_put(where_, l); board_put(B_WAS, 0); rings_('B', w, v);"), ("void apic_told(u64 n) { ", "void apic_told(u64 n) { rings_('T', n, 0); "))
change("making/room.c", ("        if (!number_says(get32(boxes + 8))) {\n            tried_numbers++;", '        if (!number_says(get32(boxes + 8))) {\n            tells(3, "number asked, refused", get32(boxes + 8), 0); tried_numbers++;'),
       ("get32(boxes) | get32(boxes + 16) << 32)) {\n            tried_numbers++;", 'get32(boxes) | get32(boxes + 16) << 32)) {\n            tells(4, "number changed, refused", get32(boxes + 8), get32(boxes) | get32(boxes + 16) << 32); tried_numbers++;'),
       ("    if (why == 48) {\n", '    if (why == 48) {\n        u64 at_ = noted(WHY_PLACE); u64 pic_ = pci_place(PCI_PICTURE, 0); if (at_ >= room_size && !(pic_ && at_ >= pic_ && at_ < pic_ + 0x2000000) && at_ >> 12 != 0xfee00 && at_ >> 12 != 0xfec00) tells(5, "outside its memory", at_ >> 12, more);\n'),
       ("        if (r == 2) fault(13); else step_over();", '        if (r == 2) { tells(6, "switch refused", more & 0xfff, get64(boxes + (more >> 8 & 15) * 8)); fault(13); } else step_over();'),
       ("    if ((why >= 18 && why <= 27) || why == 50", '    if ((why >= 18 && why <= 27) || why == 50 || why == 53 || why == 11 || why == 36 || why == 39 || why == 15) tells(7, "order refused", why, 0);\n    if ((why >= 18 && why <= 27) || why == 50'))
change("making/run.c", ("void rounds_go(u64 most, u64 from)\n{\n", '''u64 e9_next; u64 e9_was[70]; u64 e9_same; u64 e9_rip; u64 e9_dumps;
u64 e9_8(u64 x) { u64 p = room_place(x); if (p == nowhere() || p + 8 > room_size) return 0xbadbadbad; return get64(ram(p)); }
// it circles at one place with interrupts off: its orders around there, its boxes, and its stack. (Then the bytes can be looked for in the system's own file)
void e9_dump() {
    u64 ip = noted(R_RIP); u64 sp = noted(R_RSP); tells(200, "== DUMP at", ip, sp);
    for (u64 i = 0; i < RING_ && i < ring_n; i++) { u64 *r = ring_ + (ring_n - 1 - i) % RING_ * 4; e9('\\n'); e9('r'); e9(' '); e9(r[0]); e9(' '); e9_hex(r[1]); e9(' '); e9_hex(r[2]); e9(' '); e9_hex((ticks() - r[3]) * 1000 / ticks_ms); } e9('\\n');
    for (u64 i = 0; i < 16; i++) tells(200, "box", i, get64(boxes + i * 8)); tells(200, "box cr4", noted(R_CR4), noted(R_CR0)); tells(200, "box cr8", apic_is(A_TPR), room_ticks());
    // (the Windows of windows-cd.sh, 19041.1288, circles in HaliHaltSystem, 4b94b0 from its beginning. Why it stopped itself stands in KiBugCheckData, c2b2e0 from there, and its timers hang in a row at c4bf00. Names and places: Microsoft's own symbols)
    if ((ip & 0xfff) >= 0x4b0 && (ip & 0xfff) < 0x550) { u64 b_ = (ip & 0xfffffffffffff000) - 0x4b9000; for (u64 i = 0; i < 6; i++) tells(200, "why Windows stopped", i, e9_8(b_ + 0xc2b2e0 + i * 8));
        tells(200, "HalpTimerLastProblem", e9_8(b_ + 0xc4c254) & 0xffffffff, 0); u64 t_ = e9_8(b_ + 0xc4bf00); for (u64 n = 0; n < 12 && t_ >> 47; n++) { tells(200, "timer: kind, flags", e9_8(t_ + 0xe0) >> 32, e9_8(t_ + 0xb8)); tells(200, "timer: can, speed", e9_8(t_ + 0xe0) & 0xffffffff, e9_8(t_ + 0xc0)); t_ = e9_8(t_); } }
    for (u64 i = 0; i < 512; i++) { u64 x = ip - 256 + i; u64 p = room_place(x); u64 v = 0; if (p < room_size) v = get32(ram(p)) & 255; if (i % 32 == 0) { e9('\\n'); e9('c'); e9(' '); e9_hex(x); e9(' '); } e9("0123456789abcdef"[v >> 4]); e9("0123456789abcdef"[v & 15]); }
    for (u64 i = 0; i < 1400; i++) { if (i % 4 == 0) { e9('\\n'); e9('s'); } e9(' '); e9_hex(e9_8(sp + i * 8)); } e9('\\n'); }
void rounds_go(u64 most, u64 from)
{
'''), ("            if (!on || ended == E_AGAIN || ended == E_CRASHED) break;", '''            if (!on || ended) { tells(200, "THE ROOM STOPPED, kind", ended, noted(WHY)); tells(200, "   more", noted(WHY_MORE), noted(WHY_PLACE)); }
            if (ticks() > e9_next) { e9_next = ticks() + ticks_ms * 10000; tells(200, "-- 10 seconds: cr3", noted(R_CR3), noted(R_FLAGS)); for (u64 i = 0; i < 70; i++) { if (stops_for[i] - e9_was[i] > 2000) tells(200, "   stops", i, stops_for[i] - e9_was[i]); e9_was[i] = stops_for[i]; } u64 ip_ = noted(R_RIP) >> 8; if (ip_ == e9_rip && !(noted(R_FLAGS) >> 9 & 1)) e9_same++; else e9_same = 0; e9_rip = ip_; if (e9_same == 2 && e9_dumps < 4) { e9_dumps++; e9_dump(); } }
            if (!on || ended == E_AGAIN || ended == E_CRASHED) break;'''))
change("drives/cd.c", ('    cd_wrong(c, 5, 0x20);                                  // "I don\'t know that order"', '    tells(8, "CD: unknown order", what, get64((u64)p)); cd_wrong(c, 5, 0x20);'), ("    if (needs && ide(1, I_CHANGED))", '    tells(9, "CD: order", what, get64((u64)p));\n    if (needs && ide(1, I_CHANGED))'))
print("ok: this Mantle tells")
