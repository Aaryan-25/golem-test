// drivers/wifi/stay.c: staying joined: Golem answers the network's box also while another program is open
//
// The box (the router) speaks to everybody who is joined, whenever it likes: every few minutes it hands out a new key, and
// whoever doesn't say "got it" within a second or a few is thrown out. Golem used to listen only while it looked on GitHub: every
// 30 seconds, later every two minutes. So the Dell was thrown out again and again, and nobody noticed before the next look.
// (His words, 25 Dec 2026: "it is just leaving wifi or not remembering it".)
// Now the firmware's timer rings four times a second. While Golem itself works it does nothing, because then Golem listens. Else
// it reads what came, and answers. If the network is gone, Lantern hears it at once, and the next look joins again.
u64 stay_timer;
u64 stay_free;                                             // 1 = another program is open, and Golem itself isn't using the chip
enum { STAY_EACH = 2500000 };                              // a quarter of a second, in the firmware's units
// stay_begin: set the timer, once. Without it everything goes as before.
void stay_begin()
{
    if (stay_timer) return;
    if (ask(boot, 80, 0x80000200, 8, my_entry(), 0, (u64)&stay_timer, 0)) { stay_timer = 0; return; }
    ask(boot, 88, stay_timer, 1, STAY_EACH, 0, 0, 0);
}
// stay_say: why the network was lost, into the log: the box's own reason (a number; 16 = our answer about the new key didn't
// come), or that the chip stopped. Never the network's name. Called at the next look, because a timer may not write files.
u64 stay_why; enum { STAY_BROKE = 100000 };
void stay_say()
{
    if (!stay_why) return;
    u8 t[24]; t[0] = 0; if (stay_why < STAY_BROKE) add_number(t, stay_why, 0);
    if (t[0]) write_log((u8 *)"Wi-Fi lost: its box said goodbye, reason ", t);
    else write_log((u8 *)"Wi-Fi lost: the chip stopped", t);
    stay_why = 0;
}
// stay_tick: the timer rang.
void stay_tick()
{
    if (!stay_free || !air_on || !wf_block) return;
    for (u64 i = 0; i < 64; i++) { u64 p = wf_message(0); if (!p) break; wf_other(p); }
    if (!air_said && !(wf_get(WF_NEWS) & WF_BROKE) && !chip_no) return;
    // Thrown out, or the chip stopped. The chip is put in order by air_ready, at the next look; nothing here may take long.
    stay_why = STAY_BROKE; if (air_said) stay_why = air_said;
    if (air_said) ear_part((u8 *)"wifi", (u8 *)"was thrown out", (u8 *)"Wi-Fi", 0);
    else ear_part((u8 *)"wifi", (u8 *)"had it stop", (u8 *)"Wi-Fi", 0);
    online = 0; again_wait = 0; again_long = 0; net_tell(0); stay_free = 0;
}
