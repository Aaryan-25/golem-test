# tells.py FOLDER: a copy of the code in FOLDER is changed so that its Mantle says through port e9 what a room asked for and didn't get: numbers of the processor, ports with nothing behind them, orders to the CD and the disk that we don't know, places outside its memory. And how it ended, and every 10 seconds for what it was stopped most and where it is. Each thing once.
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
void tells(u64 kind, u8 *what, u64 n, u64 v) {
    u64 k = (n << 8 | kind) + 1; u64 h = k * 0x9e3779b97f4a7c15 >> 54; u64 i = 0; while (i < 64 && e9_had[(h + i) & 1023] && e9_had[(h + i) & 1023] != k) i++;
    if (i == 64 || (kind < 200 && e9_had[(h + i) & 1023] == k)) return; e9_had[(h + i) & 1023] = k;
    while (*what) e9(*what++); e9(' '); e9_hex(n); e9(' '); e9_hex(v); e9(' '); e9('@'); e9_hex(noted(0x681e)); e9('\\n'); }
'''
# (noted stands in an older script than these, so the piece goes in front of the first that uses it)
change("chips/parts.c", ("u64 port_in(u64 port, u64 bytes)\n", SAY + "u64 port_in(u64 port, u64 bytes)\n"),
       ("ports_refused++; tried_door(port); if (bytes == 1)", 'ports_refused++; tells(1, "port read, nothing there", port, bytes); tried_door(port); if (bytes == 1)'),
       ("    ports_refused++; tried_door(port);\n}", '    ports_refused++; tells(2, "port written, nothing there", port, value); tried_door(port);\n}'))
change("making/room.c", ("        if (!number_says(get32(boxes + 8))) {\n            tried_numbers++;", '        if (!number_says(get32(boxes + 8))) {\n            tells(3, "number asked, refused", get32(boxes + 8), 0); tried_numbers++;'),
       ("get32(boxes) | get32(boxes + 16) << 32)) {\n            tried_numbers++;", 'get32(boxes) | get32(boxes + 16) << 32)) {\n            tells(4, "number changed, refused", get32(boxes + 8), get32(boxes) | get32(boxes + 16) << 32); tried_numbers++;'),
       ("    if (why == 48) {\n", '    if (why == 48) {\n        u64 at_ = noted(WHY_PLACE); if (at_ >= room_size && at_ >> 12 != 0xfee00 && at_ >> 12 != 0xfec00) tells(5, "outside its memory", at_ >> 12, more);\n'),
       ("        if (r == 2) fault(13); else step_over();", '        if (r == 2) { tells(6, "switch refused", more & 0xfff, get64(boxes + (more >> 8 & 15) * 8)); fault(13); } else step_over();'),
       ("    if ((why >= 18 && why <= 27) || why == 50", '    if ((why >= 18 && why <= 27) || why == 50 || why == 53 || why == 11 || why == 36 || why == 39 || why == 15) tells(7, "order refused", why, 0);\n    if ((why >= 18 && why <= 27) || why == 50'))
change("making/run.c", ("void rounds_go(u64 most, u64 from)\n{\n", '''u64 e9_next; u64 e9_was[70];
void rounds_go(u64 most, u64 from)
{
'''), ("            if (!on || ended == E_AGAIN || ended == E_CRASHED) break;", '''            if (!on || ended) { tells(200, "THE ROOM STOPPED, kind", ended, noted(WHY)); tells(200, "   more", noted(WHY_MORE), noted(WHY_PLACE)); }
            if (ticks() > e9_next) { e9_next = ticks() + ticks_ms * 10000; tells(200, "-- 10 seconds: cr3", noted(R_CR3), noted(R_FLAGS)); for (u64 i = 0; i < 70; i++) { if (stops_for[i] - e9_was[i] > 2000) tells(200, "   stops", i, stops_for[i] - e9_was[i]); e9_was[i] = stops_for[i]; } }
            if (!on || ended == E_AGAIN || ended == E_CRASHED) break;'''))
change("drives/cd.c", ('    cd_wrong(c, 5, 0x20);                                  // "I don\'t know that order"', '    tells(8, "CD: unknown order", what, get64((u64)p)); cd_wrong(c, 5, 0x20);'), ("    if (needs && ide(1, I_CHANGED))", '    tells(9, "CD: order", what, get64((u64)p));\n    if (needs && ide(1, I_CHANGED))'))
print("ok: this Mantle tells")
