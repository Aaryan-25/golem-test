// golem/online/online.c: going online, and the command net
// (It belongs to golem/online/way.c, which says what all of it is about.)

// ---- Putting it together ----------------------------------------------------------------------------------------------------
// show_ip: an address the way people write it: four numbers with dots.
void show_ip(u64 ip) { for (u64 i = 0; i < 4; i++) { show_number((ip >> (24 - i * 8)) & 255); if (i < 3) show((u8 *)"."); } }

u64 online;
// net_tell: is there internet, yes or no? Lantern's desktop is white as long as there is, so it has to hear of it at that very
// moment, and not when the whole look on GitHub is over (that can take a minute). net_place: where on the desk it reads that.
u64 net_there, net_place;
void net_tell(u64 there) { net_there = there != 0; if (net_place) put64(net_place, net_there); }
// net_try: all of the above, in order: find the phone, talk to it, ask it for an address, ask it for its card number.
// After that, "online" is 1. With "tell" it also shows every USB device.
u64 net_try(u64 tell)
{
    online = 0; our_ip = 0; gateway = 0; name_server = 0; gateway_known = 0; pile_size = 0; pile_at = 0;
    // the phone if it's there, else Wi-Fi
    usb_look(tell); air = 0; if (way_out()) return 0; if (!control && (air_ready() || wifi_again())) air = 1;
    if (way_out()) return 0;
    if (!control && !air) {
        show_line((u8 *)"net: no phone found, and Wi-Fi isn't joined. Plug the phone in and switch on USB tethering, or type: wifi join");
        return 0;
    }
    u64 talks = 0; if (!air && data) talks = rndis_start();
    if (!air && !talks && (air_ready() || wifi_again())) air = 1;      // a phone that is there, but doesn't work
    if (!air && !data) { show_line((u8 *)"net: the phone's data part can't be opened"); return 0; }
    if (!air && !talks) { show_line((u8 *)"net: the phone doesn't answer (switch USB tethering off and on again)"); return 0; }
    // Wi-Fi can be gone without a word: after a long task, in which nobody answered its box, it has forgotten us. Then we join
    // anew, and ask once more.
    // (you pressed a key: we stay joined, and ask for the address next time)
    u64 got = dhcp_step(1) && dhcp_step(3); if (!got && way_out()) return 0;
    if (!got && air) { air_stop(); if (wifi_again()) got = dhcp_step(1) && dhcp_step(3); }
    if (!got) { show_line((u8 *)"net: nobody gave us an address"); if (air) air_stop(); return 0; }
    our_ip = offered; if (!gateway) gateway = giver; if (!name_server) name_server = gateway;
    for (u64 i = 0; i < 5 && !gateway_known; i++) {
        arp_send(1, 0, gateway); alarm_set(1000); while (!gateway_known && !waited()) next_ip(0);
    }
    if (!gateway_known && way_out()) return 0;
    if (!gateway_known) { show_line((u8 *)"net: the way out doesn't say who it is"); if (air) air_stop(); return 0; }
    online = 1; if (air) ear((u8 *)"online by", (u8 *)"Wi-Fi", 0); else ear((u8 *)"online by", (u8 *)"the phone", 0);
    return 1;
}

// go_online: the same, and Lantern hears how it went. (Stopped by a key: then nobody knows, and it stays as it was.)
u64 go_online(u64 tell) { u64 went = net_try(tell); if (went) net_tell(1); else if (!gave_way) net_tell(0); return went; }

// net: go online and show every step. net NAME: also fetch the first lines of that website, unencrypted.
void net(u8 *name)
{
    if (!go_online(1)) return;
    if (record) show_line((u8 *)"address (left out of the report)");
    else {
        token_shown = 1; show((u8 *)"address "); show_ip(our_ip); show((u8 *)"   through "); show_ip(gateway);
        show((u8 *)"   names from "); show_ip(name_server); show((u8 *)"\n");
    }
    if (!*name) name = (u8 *)"example.com";
    u64 ip = find(name); if (!ip) { show(name); show_line((u8 *)": this name wasn't found"); return; }
    show(name); show((u8 *)" is "); show_ip(ip); show((u8 *)"\n");
    if (!connect(ip, 80)) { show_line((u8 *)"no connection"); return; }
    u8 q[400]; q[0] = 0; add(q, (u8 *)"GET / HTTP/1.1\r\nHost: "); if (length(name) < 200) add(q, name);
    add(q, (u8 *)"\r\nConnection: close\r\n\r\n");
    if (!tcp_write(q, length(q))) { show_line((u8 *)"it doesn't answer"); return; }
    u8 t[513]; u64 all = 0; u64 n = tcp_read(t, 512);
    if (n) { u64 i = 0; while (i < n && t[i] != '\n') i++; show((u8 *)"it says: "); show_n(t, i); show((u8 *)"\n"); }
    while (n) { all = all + n; n = tcp_read(t, 512); }
    tcp_close(); show_number(all); show_line((u8 *)" bytes came in");
    if (all) show_line((u8 *)"The internet works.");
}
