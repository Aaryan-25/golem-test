// drivers/wifi/pick.c: choosing a network from a list, and the command wifi
// (It belongs to drivers/wifi/air.c, which says what all of it is about.)

// wifi_pick: the networks on a page of their own: up and down go through the list, typing letters shows only the names that have
// them, Enter takes one. (Before, the whole list ran over the screen, and the loudest ones at its top were gone. His words, 24
// Dec: "the list of wifi got too big, and I wasnt able to scroll till my name".)
// The ones you joined before come first, then the loudest. A name that several boxes call out (a big house has many) stands there
// once, with its loudest box.
// The answer: which network, or N_MOST = none.
// pick_name: the name of network number i, so that it can be read. 0 = it hides its name.
u64 pick_name(u8 *t, u64 i)                                // its name, readable. 0 = it hides it
{
    u8 *e = networks + i * N_EACH; fill(t, 0, 40); u64 n = e[9];
    if (n > 32) n = 32;
    for (u64 k = 0; k < n; k++) {
        t[k] = e[10 + k];
        if (t[k] < 32 || t[k] > 126) t[k] = '?';
    }
    return n && e[10] != 0;
}
// pick_has: is this in the name? Big and small letters are the same
u64 pick_has(u8 *t, u8 *what)
{
    u64 n = length(what); if (!n) return 1;
    for (u64 i = 0; t[i]; i++) {
        u64 k = 0;
        while (k < n && t[i + k] && lower(t[i + k]) == lower(what[k])) k++;
        if (k == n) return 1;
    }
    return 0;
}
// wifi_pick: the list of networks to go through and search, on the plain screen.
u64 wifi_pick()
{
    u8 find[34]; fill(find, 0, 34); u64 many = 0; u64 all = 0; u64 here = 0; u64 top_ = 0;
    u64 fresh = 1; u8 t[200]; u8 a[40]; u64 lines = rows - 7; clear(); token_shown = 1;
    while (1) {
        if (fresh) {                                       // the list anew: first who may be in it, then the order
            // The list is made again after each letter: networks with the same name count once, and what doesn't fit the letters
            // is left out.
            many = 0; all = 0; here = 0; top_ = 0; fresh = 0; u8 done[64]; fill(done, 0, 64);
            for (u64 i = 0; i < networks_many; i++) {
                u8 *e = networks + i * N_EACH; if (!pick_name(a, i)) { done[i] = 1; continue; }
                for (u64 k = 0; k < networks_many; k++) {
                    u8 *o = networks + k * N_EACH;
                    if (k != i && o[9] == e[9] && same_bytes(o + 10, e + 10, e[9])
                        && (o[7] < e[7] || (o[7] == e[7] && k < i))) done[i] = 1;
                }
                if (!done[i]) { all++; if (!pick_has(a, find)) done[i] = 1; }
            }
            // Sort them: remembered ones first, then the loudest.
            while (1) {
                u64 best = N_MOST; u64 best_is = 0;
                for (u64 i = 0; i < networks_many; i++) if (!done[i]) {
                    u8 *e = networks + i * N_EACH; u64 loud = e[7];
                    if (kept_find(e + 10, e[9]) == KEPT_MOST) loud = loud + 256;
                    if (best == N_MOST || loud < best_is) {
                        best = i; best_is = loud;
                    }
                }
                if (best == N_MOST) break;
                done[best] = 1; networks_order[many] = best; many++;
            }
        }
        // Move the list so that the chosen line is on the screen, and draw it.
        if (here < top_) top_ = here; if (here >= top_ + lines) top_ = here - lines + 1;
        cursor(0, 1); color(BRIGHT); t[0] = 0; add(t, (u8 *)"  Wi-Fi: which network?   ");
        add_number(t, many, 0);
        if (many != all) {
            add(t, (u8 *)" of "); add_number(t, all, 0);
        }
        add(t, (u8 *)" names");
        if (find[0]) {
            add(t, (u8 *)", with: "); add(t, find);
        }
        while (length(t) < 100) add(t, (u8 *)" ");
        show(t);
        // A line: name, how loud, how locked, and whether we know it.
        for (u64 y = 0; y < lines; y++) {
            cursor(0, 3 + y); color(NORMAL); t[0] = 0; u64 i = top_ + y;
            if (i < many) {
                u64 net_ = networks_order[i]; u8 *e = networks + net_ * N_EACH; pick_name(a, net_);
                if (i == here) {
                    color(TURNED); add(t, (u8 *)" > ");
                } else add(t, (u8 *)"   ");
                add(t, a); while (length(t) < 38) add(t, (u8 *)" ");
                // how loud, in words: -50 is beside the box, -90 hardly there
                if (e[7] < 60) add(t, (u8 *)"strong   ");
                else if (e[7] < 75) add(t, (u8 *)"good     "); else add(t, (u8 *)"weak     ");
                if (!e[8]) add(t, (u8 *)"open"); else if (e[8] == 2) add(t, (u8 *)"locked");
                else add(t, (u8 *)"locked the old way");
                while (length(t) < 68) add(t, (u8 *)" ");
                if (kept_find(e + 10, e[9]) < KEPT_MOST) add(t, (u8 *)"remembered");
            }
            else if (!y) add(t, (u8 *)"   No name has these letters. Backspace takes one away.");
            while (length(t) < 82) add(t, (u8 *)" "); show(t);
        }
        color(NORMAL); cursor(0, rows - 3); t[0] = 0;
        if (many > lines) {
            add(t, (u8 *)"  "); add_number(t, here + 1, 0); add(t, (u8 *)" of ");
            add_number(t, many, 0);
        }
        while (length(t) < 40) add(t, (u8 *)" ");
        show(t);
        cursor(0, rows - 2); show((u8 *)"  up, down: choose   Enter: join   type letters: find a name   Esc: none");
        // A key: move, choose, or a letter for the search.
        u64 k = key(); u64 n = length(find);
        if (k == ESC) { clear(); return N_MOST; }
        if (k == 13 || k == 10) { if (!many) continue; clear(); return networks_order[here]; }
        if (k == UP && here) here--;
        if (k == DOWN && here + 1 < many) here++;
        if (k == PAGE_UP) { if (here > lines) here = here - lines; else here = 0; }
        if (k == PAGE_DOWN && many) { here = here + lines; if (here >= many) here = many - 1; }
        if (k == HOME) here = 0; if (k == END && many) here = many - 1;
        if (k == 8 && n) { find[n - 1] = 0; fresh = 1; }
        if (k > 31 && k < 127 && n < 32) { find[n] = (u8)k; fresh = 1; }
    }
}
// wifi_join: the list, a number, the password. Only stars are shown, and it isn't kept anywhere.
void wifi_join()
{
    if (record || play) { show_line((u8 *)"wifi join: not from inside a task"); return; }
    show_line((u8 *)"Listening for networks. About ten seconds ..."); if (!air_listen()) return;
    alarm_clock(0);                                        // you may think as long as you like
    u64 which = wifi_pick(); alarm_clock(120);
    if (which >= networks_many) { wf_end(); show_line((u8 *)"wifi: nothing chosen"); return; }
    air_choose(which); u8 p[70]; fill(p, 0, 70); u64 m = 0;
    if (!length(air_name) || !locks_fit()) {
        if (!length(air_name)) wf_why = (u8 *)"this network hides its name"; show((u8 *)"wifi: "); show_line(wf_why); wf_end();
        return;
    }
    u64 known = kept_find(air_name, length(air_name)); u8 was[32];
    if (known < KEPT_MOST) {                               // it's kept already: no need to type anything
        // We know this network: no password has to be typed.
        show_line((u8 *)"This one is remembered. Joining ..."); copy(air_master, kept + known * KEPT_EACH + 33, 32);
        if (air_join()) {
            wifi_left = 0; copy(was, air_master, 32); kept_first(air_name, length(air_name), was); kept_write(); air_welcome();
            return;
        }
        u64 wrong = hand_step == 1; wf_failed(); if (!wrong) { air_stop(); return; }
        air_stop();
        show_line((u8 *)"The remembered password wasn't accepted. If it was changed: wifi forget NAME, and then wifi join.");
        return;
    }
    // Ask for the password. The screen shows stars, and no photo is taken now.
    alarm_clock(0); token_shown = 1; show((u8 *)"The password of \""); show(air_name); show((u8 *)"\": ");
    while (1) {
        u64 k = key(); if (k == 13 || k == 10 || k == ESC) break; if (k == 8 && m) { m--; p[m] = 0; show((u8 *)"\b \b"); }
        if (k > 31 && k < 127 && m < 63) { p[m] = (u8)k; m++; show((u8 *)"*"); }
    }
    alarm_clock(120); show((u8 *)"\n");
    if (m < 8) {
        show_line((u8 *)"wifi: a WPA2 password has at least 8 letters, so nothing was tried"); fill(p, 0, 70); wf_end(); return;
    }
    // From the password and the name the key is worked out. Only that is kept, and the password is wiped at once.
    show_line((u8 *)"Joining ..."); master_key(air_master, p, air_name, length(air_name)); fill(p, 0, 70);
    if (air_join()) {
        wifi_left = 0; kept_first(air_name, length(air_name), air_master);
        if (kept_write()) show_line((u8 *)"It's remembered: next time Golem joins it by itself."); air_welcome();
        show_line((u8 *)"To try it: net");
    }
    else { wf_failed(); air_stop(); }
}

// wifi_fits: is there a chip that this driver knows? (For the page DRIVERS.)
u64 wifi_fits()
{
    u64 c = chip_of_kind(0x0280); if (!c) return 0; u64 n = chip_card(c, CARD_NUMBERS); return n == 0x095a8086 || n == 0x095b8086;
}
// wifi_fits_kept: could Golem get online over Wi-Fi? (For the check.)
u64 wifi_fits_kept() { return kept_there && !wifi_left && wifi_fits(); }
// wifi: what happens when you type it.
u64 shelf_does(u8 *what);                                   // further down: drivers/wifi/shelf.c, for the page WI-FI in Lantern
void wifi(u8 *what)
{
    if (shelf_does(what)) return;
    if (same(what, (u8 *)"join")) { wifi_join(); return; }
    // (listening and joining take a while: any key ends them, and that key still counts. Not in a task: nobody waits there)
    if (same(what, (u8 *)"on")) { if (!record) way_begin(); wifi_on(); way_end(); gave_way = 0; return; }
    if (same(what, (u8 *)"kept")) { kept_show(); return; }
    if (same(what, (u8 *)"forget")) {
        // (all of them, and their keys, for good: so it asks. A task has no hands to answer with, and gets a no.)
        if (kept_there) {
            if (record || quiet) { show_line((u8 *)"wifi: forgetting all networks: only by your own hand"); return; }
            show((u8 *)"All kept networks go, and you'd have to type their passwords again.");
            if (!page_yes()) {
                show_line((u8 *)"wifi: nothing was forgotten");
                return;
            }
        }
        if (air_on) air_stop(); kept_there = 0; fill(kept, 0, 520); kept_write();
        show_line((u8 *)"wifi: all networks are forgotten"); return;
    }
    if (starts(what, (u8 *)"forget ")) {
        u64 k = kept_find(what + 7, length(what + 7));
        if (k == KEPT_MOST) show_line((u8 *)"wifi: no kept network has this name (wifi kept shows them)");
        else {
            if (air_on && same(air_name, what + 7)) air_stop(); kept_drop(k); kept_write(); show_line((u8 *)"wifi: forgotten");
        }
        return;
    }
    if (!*what && air_ready()) {
        show((u8 *)"wifi: joined"); if (!record) { token_shown = 1; show((u8 *)" \""); show(air_name); show((u8 *)"\""); }
        show((u8 *)", channel "); show_number(air_channel); show((u8 *)". Packets out "); show_number(air_sent);
        show_line((u8 *)". (wifi off: leave)"); return;
    }
    // What comes now needs the chip for itself, so a joined network is left first. But only for words that are known: a slip of
    // the finger must not throw you off the internet.
    if (*what && !same(what, (u8 *)"off") && !same(what, (u8 *)"again") && !same(what, (u8 *)"file")
        && !same(what, (u8 *)"start") && !same(what, (u8 *)"list")) {
        show_line((u8 *)"wifi: wifi (how it is), wifi list, wifi join, wifi kept, wifi on, wifi off, wifi forget [NAME], wifi file, wifi start, wifi again");
        return;
    }
    u64 was = air_on; if (air_on) air_stop();
    if (same(what, (u8 *)"off")) {
        wifi_left = 1; if (was) show_line((u8 *)"wifi: left"); else show_line((u8 *)"wifi: it wasn't joined"); return;
    }
    if (!*what) wifi_look();
    else if (same(what, (u8 *)"again")) { delete(wf_note()); show_line((u8 *)"wifi: it may be tried again"); }
    else if (same(what, (u8 *)"file")) {
        if (wf_need_file()) show_line((u8 *)"wifi: Intel's file for the chip is here, and it's the right one");
        else { show((u8 *)"wifi: "); show_line(wf_why); }
    }
    else if (same(what, (u8 *)"start")) wifi_start();
    else { if (!record) way_begin(); wifi_list(); way_end(); gave_way = 0; }
}
