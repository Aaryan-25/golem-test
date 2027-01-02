// clock-seniors.c: the beat of a room's clock chip, as Windows, Linux and a program without interrupts read it, on a PC that is slow: each look takes longer than a beat. Mantle on the building computer itself (native.c). clock-seniors.sh builds it.
// Each way must come to an end, and no beat may be lost or come twice. MODE 1: the old interrupt chips, 2: the newer one (APIC).
#define main native_main
#include "native.c"
#undef main
static u64 step_;                                           // how long one step at a port takes
static void writes_(u64 p, u64 v) { clock_ += step_; tell_room(); port_out(p, v, 1); }
static u64 reads_(u64 p) { clock_ += step_; tell_room(); return port_in(p, 1); }
static u64 looks_(void) { writes_(0x70, 12); return reads_(0x71); }
static void chip_is(u64 n, u64 v) { writes_(0x70, n); writes_(0x71, v); }
static int apic;
static u64 taken;                                        // did the room get the clock's call?
// gets: the room can hear interrupts now, for one step. Was it the clock's?
static u64 gets(u64 wait)
{
    clock_ += wait; nb[PUT_IN] = 0; nb[R_FLAGS] = 0x202; nb[NOT_NOW] = 0; tell_room();
    u64 got = nb[PUT_IN]; nb[PUT_IN] = 0; nb[R_FLAGS] = 2; if (!(got >> 31 & 1)) return 0;
    if ((got & 255) == 0x58) { taken++; return 1; }
    if (apic) apic_writes(0xb0, 0); else { port_out(0xa0, 0x20, 1); port_out(0x20, 0x20, 1); }
    return 0;
}
static void done(void) { if (apic) apic_writes(0xb0, 0); else { port_out(0xa0, 0x20, 1); port_out(0x20, 0x20, 1); } }
// fresh: the clock beats `rate`, line 8 calls with the number 58, everything else is covered
static void fresh(u64 rate, u64 told)
{
    step_ = 0; taken = 0; fill((u8 *)chips + C_LINES, 0, C_FAST - C_LINES); fill((u8 *)parts, 0, P_SIZE); plugs_start(); clock_start(); nb[R_FLAGS] = 2; nb[PUT_IN] = 0; nb[NOT_NOW] = 0;
    port_out(0x20, 0x11, 1); port_out(0x21, 0x50, 1); port_out(0x21, 4, 1); port_out(0x21, 1, 1); port_out(0xa0, 0x11, 1); port_out(0xa1, 0x58, 1); port_out(0xa1, 2, 1); port_out(0xa1, 1, 1);
    port_out(0x21, apic ? 0xff : 0xfb, 1); port_out(0xa1, apic ? 0xff : 0xfe, 1);
    if (apic) { apic_writes(0xf0, 0x1ff); apic_writes(0x80, 0); apic_writes(0x350, 0x10000); board_told(0, 16 + 17); board_told(16, 0); board_told(0, 16 + 16); board_told(16, 0x58); }
    chip_is(10, 0x20 | rate); chip_is(11, told ? 0x42 : 2); looks_(); looks_();
}
static int wrong_, asked;
static void says(char *name, int good, u64 a, u64 b) { printf("%s %s  (%llu, %llu)\n", good ? "ok " : "NO ", name, a, b); asked++; wrong_ |= !good; }
// windows: at each call it reads "what happened" until no beat stands there, and only then says "done". most: the most looks it needed in one call
static u64 windows(u64 calls, u64 *most)
{
    u64 beats_ = 0; for (u64 i = 0; i < calls; i++) {
        if (!gets(step_)) continue;
        u64 n = 0; u64 first = 1; nb[R_FLAGS] = 0x202; while (n < 1000) { u64 c = looks_(); n++; if (!(c & 64)) break; beats_ += first; first = 0; } nb[R_FLAGS] = 2;
        if (n > *most) *most = n; done();
    }
    return beats_;
}
int main(void)
{
    begin_(); may_default(); if (!attack_make(0)) { puts("not made"); return 2; } put64(room_note + NOTE_KIND, KIND_PC); setvbuf(stdout, 0, _IONBF, 0);
    for (apic = 0; apic < 2; apic++) {
        printf("== %s\n", apic ? "the newer interrupt chip" : "the old interrupt chips");
        u64 most = 0; fresh(5, 1); u64 one = clock_one(); step_ = one * 6 / 5; u64 b = windows(40, &most);
        says("Windows, each look longer than a beat: it gets out after 2 or 3 looks", b > 30 && most && most < 4, b, most);
        // a few slow looks, then the PC is quick again: now every beat that was missed must still come, and none twice
        for (int way = 0; way < 2; way++) {
            fresh(5, 1); u64 from = clk(K_NEXT) - one; u64 got = 0; most = 0; step_ = one * 6 / 5; got += way ? 0 : windows(4, &most);
            if (way) for (int i = 0; i < 4; i++) if (gets(step_)) { got += looks_() >> 6 & 1; done(); }
            step_ = 0; u64 due = 0; for (int i = 0; i < 400; i++) { if (gets(one / 50)) { u64 c = looks_(); got += c >> 6 & 1; if (!way) { u64 k = 0; while (looks_() & 64) if (++k > 9) { wrong_ = 1; break; } } done(); } }
            due = (room_ticks() - from) / one; says(way ? "Linux, one look at each call: no beat is lost, none comes twice" : "Windows: no beat is lost, none comes twice", got >= due - 1 && got <= due + 1 && due > 10, got, due);
        }
        // the call came while the line was covered; then one look "so that nothing old stands there", and the line is opened: the clock must still call
        fresh(5, 1); step_ = one * 6 / 5; looks_(); if (apic) { board_told(0, 32); board_told(16, 0x10058); } else port_out(0xa1, 0xff, 1); clock_ += one * 3; tell_room(); looks_(); if (apic) { board_told(0, 32); board_told(16, 0x58); } else port_out(0xa1, 0xfe, 1);
        step_ = 0; taken = 0; for (int i = 0; i < 20; i++) if (gets(one)) { looks_(); done(); } says("a line that was covered: the clock still calls", taken > 10, taken, 0);
        // nobody is told (11 without 64): a program looks by itself, until there's none, and then until there's one
        fresh(5, 0); step_ = one * 6 / 5; u64 n = 0; while (looks_() & 64 && n < 1000) n++; u64 m = 0; while (!(looks_() & 64) && m < 1000) m++; says("without interrupts: none stands there soon, and one soon", n < 4 && m < 4, n, m);
        // the alarm each second isn't hidden by that
        fresh(5, 1); chip_is(11, 0x52); step_ = one * 6 / 5; n = 0; u64 s = 0; for (int i = 0; i < 9000; i++) { if (gets(step_)) { s += looks_() >> 4 & 1; s += looks_() >> 4 & 1; done(); } } says("the call of each second comes beside the beat", s > 8, s, 0);
    }
    printf("%d asked\n", asked); fflush(stdout); _exit(wrong_ || asked != 12);
}
