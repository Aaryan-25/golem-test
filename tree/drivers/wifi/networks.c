// drivers/wifi/networks.c: the Wi-Fi networks around (it stands on drivers/wifi/chip.c)
//
// Every Wi-Fi box calls out its name about ten times a second: a BEACON. We only listen: the radio goes from channel to channel,
// stays a tenth of a second on each, and writes down who calls.
// Nothing is sent. ("Passive" listening is allowed on every channel in every country; calling out first isn't.)
//
// A beacon is: what kind it is (2 bytes), 22 bytes of addresses, 12 bytes about the network, and then a row of small facts, each
// with its kind and length: 0 = the name, 3 = the channel, 48 = how it's locked.

// for each network: its address (6), channel (1), how loud (1), locked (1), the length of its name (1), its name (32); at 46 what
// it can (2), at 48 how it says it's locked (66)
enum { N_MOST = 64, N_EACH = 128 };
u8 *networks; u64 networks_many, beacons; u64 networks_order[64];      // the order: which number of the list is which network
// the message before each beacon says on which channel it came, and how loud
u64 n_channel, n_loud;

// network_heard: one beacon. Is it a new network? Then write it down. If it's known, keep the loudest.
void network_heard(u64 p, u64 n)
{
    u8 *b = (u8 *)p; if (n < 36 || (b[0] != 0x80 && b[0] != 0x50)) return;
    beacons++; u64 i = 0; while (i < networks_many && !same_bytes(networks + i * N_EACH, b + 16, 6)) i++;
    u8 *e = networks + i * N_EACH; if (i < networks_many) { if (n_loud < e[7]) e[7] = (u8)n_loud; return; }
    // The list is full: the new one takes the place of the faintest, if it's louder than that one. (Else a network of yours that
    // calls on a late channel would never be seen in a big house.)
    u64 full = i == N_MOST;
    if (full) {
        i = 0;
        for (u64 q = 1; q < N_MOST; q++) if (networks[q * N_EACH + 7] > networks[i * N_EACH + 7]) i = q;
        e = networks + i * N_EACH;
        if (n_loud >= e[7]) return;
    }
    fill(e, 0, N_EACH); copy(e, b + 16, 6); put16((u64)e + 46, get16((u64)b + 34)); e[6] = (u8)n_channel; e[7] = (u8)n_loud;
    e[8] = b[34] >> 4 & 1; e[9] = 0; if (e[8]) e[8] = 1;
    u64 k = 36;
    while (k + 2 <= n) {
        u64 kind = b[k]; u64 m = b[k + 1]; if (k + 2 + m > n) break;
        if (kind == 0 && m <= 32) { e[9] = (u8)m; copy(e + 10, b + k + 2, m); }
        if (kind == 3 && m == 1) e[6] = b[k + 2];
        // locked the modern way (WPA2 or later)
        if (kind == 48) { e[8] = 2; if (m <= 64) copy(e + 48, b + k, m + 2); }
        k = k + 2 + m;
    }
    if (!full) networks_many++;
}

// network_loud: the note that comes before every packet: the channel, and how loud on the better aerial.
void network_loud(u64 p)
{
    n_channel = get16(p + 8 + 22) & 255; u64 e = get32(p + 8 + 28); n_loud = e & 255; u64 other = e >> 8 & 255;
    if (!n_loud || (other && other < n_loud)) n_loud = other;
}
// network_channel: which channels to listen on: 1 to 13, and the ones of the faster band.
u64 network_channel(u64 i)
{
    if (i < 13) return i + 1;
    if (i < 21) return 36 + (i - 13) * 4;
    if (i < 32) return 100 + (i - 21) * 4;
    if (i < 37) return 149 + (i - 32) * 4;
    return 0;
}
// networks_prepare: the second program, and the letters it wants before it listens.
u64 networks_prepare()
{
    if (!wf_load(WF_KIND_WORKS) || !wf_alive() || !wf_radio_letters(0) || !wf_send_numbers(0x9b, 2, 1, 16, 0)
        || !wf_send_numbers(0x500, 1, 0, 0, 0)) return 0;
    // a helper of its own for listening: number 1, belonging to nobody (4)
    u8 q[64]; fill(q, 0, 64); put16((u64)q + 2, 0xffff); put32((u64)q + 4, 4); q[16] = 1;
    u64 p = wf_send(0x18, q, 44); if (!p) return 0;
    if (wf_size < 4 || (get32(p + 8) & 255) != 1) { wf_why = (u8 *)"it doesn't take a helper for listening"; return 0; }
    for (u64 i = 0; i < 3; i++) {                          // its three radio plans. Which channel is in them doesn't matter yet
        fill(q, 0, 64); put32((u64)q, i); put32((u64)q + 4, 1); q[16] = 1; q[17] = 1; put32((u64)q + 20, 3);
        put32((u64)q + 24, 3 << 1 | 1 << 10 | 1 << 12);
        if (!wf_send(8, q, 36)) return 0;
    }
    if (!wf_send_numbers(0x77, 1, 0, 0, 0)) return 0;      // it needn't save power now
    // "ZZ": we don't say which country, so it keeps to what is allowed everywhere
    fill(q, 0, 64); put16((u64)q, 0x5a5a); q[2] = 16; return wf_send(0xc8, q, 28) != 0;
}
// networks_listen: the letter that starts the listening (its form is Intel's "scan request" for this kind of chip), and then
// collecting. 1 = it went through all channels.
u64 networks_listen()
{
    u8 *q = take(2048); if (!q) { wf_why = (u8 *)"there isn't enough memory"; return 0; }
    u64 a = (u64)q; u64 many = 0; u64 list = a + 764;
    while (network_channel(many)) {
        u64 e = list + many * 12; put32(e, 0x10000000); put16(e + 4, network_channel(many)); put16(e + 6, 1); many++;
    }
    // so many channels; stay 110 thousandths of a second on each
    q[4] = (u8)many; q[5] = 10; q[6] = 110; q[7] = 44; q[8] = 90;
    put16(a + 10, 0x1b7); put32(a + 12, 3);                // with both aerials; tell us everything, and only listen
    // begin in the 2.4 GHz band; we want beacons; for our helper number 1
    put32(a + 24, 1); put32(a + 28, 0x44); q[40] = 1; q[52] = 1;
    put32(a + 736, 6); put32(a + 740, 1); q[750] = 1; q[751] = 1;      // important, one round
    u64 p = wf_send(0x51, q, 764 + 40 * 12 + 528); give(q); if (!p) return 0;
    for (u64 i = 0; i < 20000; i++) {
        p = wf_message(10000); if (!p) return 0;
        u64 kind = wf_kind(p);
        if (kind == 0x6d) {
            u8 *b = (u8 *)p; if (b[10] == 1) return 1; wf_why = (u8 *)"it stopped listening too early"; return 0;
        }
        if (kind == 0xc0 && wf_size >= 36) network_loud(p);
        if (kind == 0xc1 && wf_size > 4) { u64 n = get16(p + 8); if (n <= wf_size - 4) network_heard(p + 12, n); }
    }
    wf_why = (u8 *)"it doesn't stop listening"; return 0;
}
// networks_show: the loudest first. In a report the names stay out: with the names around, one can find out where this laptop is.
void networks_show(u64 numbers)
{
    u8 told[64]; fill(told, 0, 64);
    show_number(networks_many); show((u8 *)" networks ("); show_number(beacons); show_line((u8 *)" calls heard)");
    for (u64 k = 0; k < networks_many; k++) {
        u64 best = networks_many;
        for (u64 i = 0; i < networks_many; i++) {
            u8 *e = networks + i * N_EACH;
            if (!told[i] && (best == networks_many || e[7] < networks[best * N_EACH + 7])) best = i;
        }
        if (best == networks_many) break;
        u8 *e = networks + best * N_EACH; u8 t[120]; t[0] = 0; add(t, (u8 *)"  "); u8 name[40]; fill(name, 0, 40);
        for (u64 i = 0; i < e[9]; i++) { name[i] = e[10 + i]; if (name[i] < 32 || name[i] > 126) name[i] = '?'; }
        if (record) add(t, (u8 *)"(name left out)");
        else if (!name[0] || name[0] == '?') add(t, (u8 *)"(has no readable name)");
        else { token_shown = 1; add(t, name); }
        while (length(t) < 37) add(t, (u8 *)" ");
        add(t, (u8 *)"channel "); add_number(t, e[6], 0); while (length(t) < 50) add(t, (u8 *)" ");
        add(t, (u8 *)"-"); add_number(t, e[7], 0); add(t, (u8 *)" dB   ");
        if (!e[8]) add(t, (u8 *)"open"); else if (e[8] == 2) add(t, (u8 *)"locked"); else add(t, (u8 *)"locked the old way");
        if (numbers) { u8 w[8]; w[0] = 0; if (k < 9) add(w, (u8 *)" "); add_number(w, k + 1, 0); show(w); }
        show_line(t); told[best] = 1; networks_order[k] = best;
    }
}
// wifi_list: wifi list: listen on every channel, and show who calls. We say nothing.
void wifi_list()
{
    if (!networks) networks = take(N_MOST * N_EACH);
    if (!networks) { show_line((u8 *)"wifi: there isn't enough memory"); return; }
    networks_many = 0; beacons = 0; n_loud = 254; n_channel = 0; if (!wf_begin()) return;
    show_line((u8 *)"The radio measures itself, then listens on 37 channels. About ten seconds ...");
    if (wf_measure(1)) {
        show((u8 *)"  it's alive, and has measured itself ("); show_number(wf_calib_size); show_line((u8 *)" bytes)");
        if (wf_stop() && networks_prepare()) {
            show_line((u8 *)"  its second program works too. Listening ...");
            if (networks_listen()) networks_show(0); else { wf_failed(); if (networks_many) networks_show(0); }
        }
        else wf_failed();
    } else wf_failed();
    wf_end();
}
