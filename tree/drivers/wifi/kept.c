// drivers/wifi/kept.c: the networks it remembers, and joining by itself
// (It belongs to drivers/wifi/air.c, which says what all of it is about.)

// ---- Choosing, keeping, and typing

// THE KEPT NETWORKS: up to eight. The file: "WIFI2", then 65 bytes for each: how long its name is (1), the name (32), the master
// key (32). The newest is the first.
enum { KEPT_MOST = 8, KEPT_EACH = 65 };
// kept_file: where the remembered networks are kept.
u8 *kept_file() { return (u8 *)"golem\\token-wifi.txt"; }
u8 kept[520]; u64 kept_there;                              // kept_there: how many
// kept_find: which one has this name? KEPT_MOST = none.
u64 kept_find(u8 *name, u64 n)
{
    for (u64 i = 0; i < kept_there; i++) if (kept[i * KEPT_EACH] == n && same_bytes(kept + i * KEPT_EACH + 1, name, n)) return i;
    return KEPT_MOST;
}
// kept_drop: forget network number i.
void kept_drop(u64 i)
{
    if (i >= kept_there) return; copy(kept + i * KEPT_EACH, kept + (i + 1) * KEPT_EACH, (kept_there - i - 1) * KEPT_EACH);
    kept_there--; fill(kept + kept_there * KEPT_EACH, 0, KEPT_EACH);
}
// kept_first: this one comes to the front; if there are eight already, the oldest goes
void kept_first(u8 *name, u64 n, u8 *master)
{
    kept_drop(kept_find(name, n)); if (kept_there == KEPT_MOST) kept_drop(KEPT_MOST - 1);
    copy(kept + KEPT_EACH, kept, kept_there * KEPT_EACH); fill(kept, 0, KEPT_EACH); kept[0] = (u8)n; copy(kept + 1, name, n);
    copy(kept + 33, master, 32); kept_there++;
}
// kept_read: once, at the start: a task may not read that file. (Golem 32 to 34 kept only one: the master key, then the name.)
void kept_read()
{
    kept_there = 0; fill(kept, 0, 520); u8 *t = read_file(kept_file()); if (!t) return;
    u64 n = file_size;
    if (n >= 5 && same_bytes(t, (u8 *)"WIFI2", 5)) {
        kept_there = (n - 5) / KEPT_EACH; if (kept_there > KEPT_MOST) kept_there = KEPT_MOST;
        copy(kept, t + 5, kept_there * KEPT_EACH);
        for (u64 i = 0; i < kept_there; i++) if (kept[i * KEPT_EACH] > 32) kept_there = i;
    }
    else if (n > 32 && n < 65) kept_first(t + 32, n - 32, t);
    fill(t, 0, n); give(t);
}
// kept_write: write the networks we know. They stay on this pendrive or disk, and never go into a report.
u64 kept_write()
{
    if (!kept_there) { delete(kept_file()); return 1; }
    u8 t[530]; copy(t, (u8 *)"WIFI2", 5); copy(t + 5, kept, kept_there * KEPT_EACH); make_folder((u8 *)"golem");
    u64 went = write_file(kept_file(), t, 5 + kept_there * KEPT_EACH); fill(t, 0, 530);
    if (!went) show_line((u8 *)"(it couldn't be kept on the pendrive)");
    return went;
}
// kept_show: which networks are kept.
void kept_show()
{
    if (!kept_there) { show_line((u8 *)"wifi: no network is kept yet. Type: wifi join"); return; }
    show_number(kept_there);
    show_line((u8 *)" networks are kept. Golem joins the loudest of them by itself when no phone is plugged in:");
    for (u64 i = 0; i < kept_there; i++) {
        u8 t[40]; fill(t, 0, 40); copy(t, kept + i * KEPT_EACH + 1, kept[i * KEPT_EACH]); show((u8 *)"  ");
        if (record) show_line((u8 *)"(name left out)"); else { token_shown = 1; show_line(t); }
    }
}
// air_choose: network number i of the list becomes "it".
void air_choose(u64 i)
{
    u8 *e = networks + i * N_EACH; copy(air_it, e, 6); air_channel = e[6]; air_can = get16((u64)e + 46); fill(air_locks, 0, 70);
    copy(air_locks, e + 48, 66); fill(air_name, 0, 40); copy(air_name, e + 10, e[9]);
}
// air_listen: wake the chip, let it measure, listen on all channels. 1 = the list is there and the chip is waiting. Afterwards
// air_join, or wf_end.
u64 air_listen()
{
    if (air_on) air_stop();
    if (!networks) networks = take(N_MOST * N_EACH);
    if (!networks) { show_line((u8 *)"wifi: there isn't enough memory"); return 0; }
    networks_many = 0; beacons = 0; n_loud = 254; n_channel = 0;
    if (!wf_begin()) {
        if (!wf_why[0]) wf_why = (u8 *)"this PC has no Wi-Fi chip that Golem knows, or it doesn't wake up";
        return 0;
    }
    if (wf_measure(1) && (wf_stop() || 1) && networks_prepare() && networks_listen()) return 1;
    wf_failed(); wf_end(); return 0;
}
// air_welcome: it worked: say so.
void air_welcome()
{
    wf_safe(); ear_part((u8 *)"wifi", (u8 *)"joined with", (u8 *)"Wi-Fi", 0); show((u8 *)"wifi: joined \"");
    if (record || quiet) show((u8 *)"(name left out)"); else { token_shown = 1; show(air_name); } show((u8 *)"\", channel ");
    show_number(air_channel); show((u8 *)". ");
    show_line((u8 *)"From now on Golem's internet goes over it when no phone is plugged in.");
}
// 1 = you typed "wifi off": then it isn't joined by itself until you say so
u64 wifi_left;
// wifi_on: join the loudest kept network. If its box doesn't let us in, the next one is tried.
u64 wifi_on()
{
    if (!kept_there) { show_line((u8 *)"wifi: no network is kept yet. Type: wifi join"); return 0; }
    u8 tried[64]; fill(tried, 0, 64); u64 any = 0;
    for (u64 round = 0; round < 3; round++) {
        if (!air_listen()) return 0;
        u64 best = networks_many;
        for (u64 i = 0; i < networks_many; i++) {
            u8 *e = networks + i * N_EACH; u64 k = kept_find(e + 10, e[9]);
            if (k < KEPT_MOST && !tried[k] && e[48] == 0x30
                && (best == networks_many || e[7] < networks[best * N_EACH + 7])) best = i;
        }
        if (best == networks_many) { wf_end(); if (!any) show_line((u8 *)"wifi: none of the kept networks is around"); return 0; }
        air_choose(best); u64 k = kept_find(air_name, length(air_name)); if (k == KEPT_MOST) { wf_end(); return 0; }
        copy(air_master, kept + k * KEPT_EACH + 33, 32); tried[k] = 1; any = 1;
        if (air_join()) { wifi_left = 0; air_welcome(); return 1; }
        wf_failed(); air_stop(); if (way_out()) return 0;
    }
    return 0;
}
// wifi_again: for golem/online/way.c, when there is no phone: join the kept network, but not all the time: after a try that
// failed it waits three calls, and from then on six. (Once it went up to twenty-four, and that could be three quarters of an
// hour: the laptop was on, its network was back, and it still wasn't joined.)
enum { AGAIN_MOST = 6, STUCK_WAIT = 8 };
u64 again_wait, again_long;
u64 wifi_again()
{
    if (!wifi_by_itself || !kept_there || wifi_left) return 0;
    // The PC stopped in the middle of it again and again: then the first tries of this start are left out.
    if (wf_stuck() >= STUCK_MOST && !again_long) { again_long = 1; again_wait = STUCK_WAIT; }
    if (again_wait) {
        again_wait--;
        if (wf_stuck() >= STUCK_MOST) show_line((u8 *)"wifi: the PC stopped in the middle of joining three times, so I wait a few minutes. Now: wifi on");
        return 0;
    }
    if (wifi_on() && air_ready()) { again_wait = 0; again_long = 0; return 1; }
    if (way_out()) { again_wait = 1; return 0; }           // (it was your key, not the network)
    if (!again_long) again_long = 3; else if (again_long < AGAIN_MOST) again_long = again_long * 2;
    again_wait = again_long;
    return 0;
}
