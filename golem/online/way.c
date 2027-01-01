// golem/online/way.c: the small tools of the internet: big numbers, waiting, and the way out with a key
// (It goes on in golem/online/usb.c, golem/online/packets.c, golem/online/names.c, golem/online/tcp.c, golem/online/online.c.)
//
// The internet
//
// So far: a phone plugged in with "USB tethering" on, an address, names, and plain connections. encryption.c seals them.
//
// THE LAYERS, from the wire up. Each one wraps the one above it in its own small header:
//   USB        the firmware carries bytes to and from the phone
//   RNDIS      the language most phones speak over USB for tethering: "here is one packet, this long"
//   Ethernet   which card a packet is for (6-byte card numbers)
//   ARP        asks "which card has this address?"
//   IP         which computer it's for (4-byte addresses)
//   UDP        one loose message: used by DHCP (asks for our address) and DNS (turns a name into an address)
//   TCP        a connection: everything arrives, in order, or is sent again
// Numbers on the internet have their BIGGEST part first, the other way round from the PC: big16/big32 do the turning.

// big16, big32: read a number that has its biggest part first.   put_big16, put_big32: write one.
u64 big16(u8 *p) { return (u64)p[0] << 8 | p[1]; }
// big32: the internet writes numbers with the big end first, the PC with the small end. This reads four such bytes.
u64 big32(u8 *p) { return big16(p) << 16 | big16(p + 2); }
// put_big16: write two bytes, big end first.
void put_big16(u8 *p, u64 n) { p[0] = (u8)(n >> 8); p[1] = (u8)n; }
// put_big32: write four bytes, big end first.
void put_big32(u8 *p, u64 n) { put_big16(p, n >> 16); put_big16(p + 2, n); }

// An alarm clock: set it for some thousandths of a second, then ask if it rang.
u64 alarm;
// alarm_set: ring in so many thousandths of a second.   alarm_rang: did it?
void alarm_set(u64 thousandths)
{
    if (!alarm) ask(boot, 80, 0x80000000, 0, 0, 0, (u64)&alarm, 0); ask(boot, 88, alarm, 2, thousandths * 10000, 0, 0, 0);
}
// alarm_rang: is the time over that we set for waiting? It only looks.
u64 alarm_rang() { return ask(boot, 120, alarm, 0, 0, 0, 0, 0) == 0; }

// YOU COME FIRST. What Golem does by itself (looking on GitHub, joining Wi-Fi again) can take half a minute, and meanwhile nobody
// would answer your keys: the desktop hung. (His words, 24 Dec 2026, 18:01: "It hangs a lot".)
// So every wait in there asks way_out, and ends at once when you press a key. That job counts as "not done", and comes again
// later.
//   gives_way   0 = nothing gives way (a command you typed, a task, an update that is being put in)
//               1 = any key ends it. The key stays where it is, so Lantern or Needle gets it afterwards
//               2 = only Esc ends it (the page WI-FI: you asked for it, so other keys are thrown away meanwhile)
//   gave_way    1 = it did
u64 gives_way, gave_way;
u64 keys_waiting();  // further down: drivers/keys/keys.c: is there a key that nobody has read yet?
// way_begin: from here on it gives way. (If the firmware says "there's a key" although nobody pressed one, its word is worth
// nothing, and nothing gives way: else no update would ever come.)
void way_begin() { gave_way = 0; gives_way = !keys_waiting(); }
// way_end: from here on a key no longer ends the waiting: something is being done that has to be finished.
void way_end() { gives_way = 0; }
// way_out: should the waiting end, because you pressed a key? Every loop that waits for a phone, for the air or for GitHub asks
// this, so Golem never keeps you waiting for something you didn't ask for.
u64 way_out()
{
    if (!gives_way || play) return 0; if (gave_way) return 1;
    if (gives_way == 1) gave_way = keys_waiting(); else { u64 k = key_now(); if (k == ESC) gave_way = 1; }
    return gave_way;
}
// waited: is the waiting over? The alarm rang, or you want something.
u64 waited() { return alarm_rang() || way_out(); }
