# sound-look.py: only for this branch: where does a room stand still that plays? Every two seconds Mantle writes down where the room is and how its chips stand.
p = "mantle/making/run.c"; s = open(p).read()
k = "u64 t = ticks(); speaker_look(t);"; assert s.count(k) == 1
s = s.replace(k, "u64 t = ticks(); look_now(t); speaker_look(t);")
k = "void rounds_go(u64 most, u64 from)\n"; assert s.count(k) == 1
s = s.replace(k, '''u64 look_last, look_from, look_no;
void lk(u8 *w, u64 v) { show(w); show_hex(v, 16); }
void look_now(u64 t)
{
    if (!with_screen) return;
    if (!look_from) { look_from = t; look_last = t; }
    if (t - look_last < ticks_ms * 2000) return;
    look_last = t; look_no++; show((u8 *)"\\nLOOK "); show_number((t - look_from) / ticks_ms); u64 now = room_ticks();
    lk((u8 *)" rip ", noted(R_RIP)); lk((u8 *)" fl ", noted(R_FLAGS)); lk((u8 *)" rests ", chip(C_RESTS)); lk((u8 *)" notnow ", noted(NOT_NOW)); lk((u8 *)" putin ", noted(PUT_IN));
    for (u64 c = 0; c < 2; c++) { lk((u8 *)" ask ", chip(C_LINES + c * L_SIZE)); lk((u8 *)" busy ", chip(C_LINES + c * L_SIZE + L_BUSY)); lk((u8 *)" deaf ", chip(C_LINES + c * L_SIZE + L_DEAF)); }
    lk((u8 *)" held ", chip(C_HELD)); lk((u8 *)" beat ", chip(C_BEATS + B_NEXT) - now); lk((u8 *)" apic ", apic_next() - now); lk((u8 *)" due ", clock_due); lk((u8 *)" now ", now);
    for (u64 i = 0; i < 8; i++) lk((u8 *)" v ", voice_(AC_OUT + i * 8));
    lk((u8 *)" glob ", voice_(AC_GLOBAL)); lk((u8 *)" time ", now - voice_(AC_TIME)); lk((u8 *)" waits ", tune_waits); lk((u8 *)" plays ", tune_plays);
    show((u8 *)" stops"); for (u64 i = 0; i < 70; i++) if (stops_for[i]) { show((u8 *)" "); show_number(i); show((u8 *)"x"); show_number(stops_for[i]); }
    show((u8 *)" END\\n");
}
''' + k); open(p, "w").write(s)
p = "test/rooms/sound-real.py"; s = open(p).read()
k = "    end(p); r, a = heard(wav2);"; assert s.count(k) == 1
s = s.replace(k, '''    import re as re_
    for l in re_.findall(r"LOOK.*?END", p.text().replace("\\n", ""))[:60]: print("   ", re_.sub(r"\\b0{1,15}(?=[0-9a-f])", "", l))
''' + k); open(p, "w").write(s)
