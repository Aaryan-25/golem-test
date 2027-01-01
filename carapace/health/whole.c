// carapace/health/whole.c: all the processor's cores, and every place on the pendrive
// (It belongs to carapace/health/found.c, which says what all of it is about.)

// ---- All the processor's cores
// A processor has several cores, each can work by itself. Golem only uses the first one; the others sleep. Here each of them gets
// the same long sum, and must find the same answer as the first. The firmware can wake a core and let it run something, but only
// orders written the way the processor reads them. So this is the sum: take a number, 31 times, add the count, and again, as
// often as the second number says.
u8 name_cores[16] = { 0x05, 0xa6, 0xdd, 0x3f, 0x6e, 0xa7, 0x46, 0x4f, 0xad, 0x29, 0x12, 0xf4, 0x53, 0x1b, 0x3d, 0x08 };
u8 o_sum[24] = { 0x48, 0x8b, 0x01, 0x48, 0x8b, 0x51, 0x08, 0x48, 0x6b, 0xc0, 0x1f, 0x48, 0x01, 0xd0, 0x48, 0xff, 0xca, 0x75, 0xf4,
    0x48, 0x89, 0x41, 0x10, 0xc3 };
enum { SUM_ROUNDS = 20000000 };
// health_cores: wake each core, let it do a sum, and look whether the answer is right.
void health_cores()
{
    u8 *part_ = (u8 *)"Its other cores"; u64 way = 0; u64 all = 0; u64 awake = 0; u64 at = 0;
    // Is there somebody who can wake the other cores, and is there more than one?
    if (ask(boot, 320, (u64)name_cores, 0, (u64)&way, 0, 0, 0) || ask(way, 0, way, (u64)&all, (u64)&awake, 0, 0, 0)) {
        say_((u8 *)"The firmware has no way to wake them, so they couldn't be tried."); health_says((u8 *)"unknown", part_);
        return;
    }
    if (all < 2) { say_((u8 *)"This processor has only one core."); health_says((u8 *)"fine", part_); return; }
    if (ask(boot, 64, 1, 256, (u64)&at, 0, 0, 0)) {
        say_((u8 *)"There wasn't enough memory."); health_says((u8 *)"unknown", part_); return;
    }
    // A small sum. First this core does it, so we know what is right and how long it takes.
    copy((u8 *)at, o_sum, 24); u64 n = at + 64; put64(n, 7); put64(n + 8, SUM_ROUNDS);
    firmware_function sum = (firmware_function)at; u64 s = ticks(); sum(n, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    u64 first_ms = since(s) + 1; u64 right = get64(n + 16);
    u64 first = 0; ask(way, 48, way, (u64)&first, 0, 0, 0, 0); u64 good = 0; u64 bad = 0; u64 slowest = 0;
    firmware_function wake = (firmware_function)get64(way + 24);
    // Then every other core does the same sum, one after the other. It gets three seconds.
    for (u64 i = 0; i < all; i++) {
        if (i == first) continue;
        put64(n, 7); put64(n + 8, SUM_ROUNDS); put64(n + 16, 0); s = ticks();
        u64 no = wake(way, at, i, 0, 3000000, n, 0, 0, 0, 0); u64 ms = since(s) + 1; if (ms > slowest) slowest = ms;
        if (!no && get64(n + 16) == right) good++;
        else {
            bad++; say_((u8 *)"Core "); say_number(i + 1);
            if (no) say_((u8 *)" didn't do its sum. "); else say_((u8 *)" found a wrong answer! ");
        }
    }
    if (!bad) give((u8 *)at);                              // (a core that hangs may still be reading it)
    say_number(all); say_((u8 *)" cores. The others did a long sum: "); say_number(good); say_((u8 *)" of "); say_number(all - 1);
    say_((u8 *)" right. The first needed "); say_number(first_ms); say_((u8 *)" ms, the slowest of the others ");
    say_number(slowest); say_((u8 *)" ms.");
    if (bad) health_says((u8 *)"look", part_); else health_says((u8 *)"fine", part_);
}

// ---- Every place on Golem's part of the pendrive
// Read all of it once, 1 MB at a time. A pendrive that wears out first gets places that can't be read, or only very slowly. What
// was read isn't looked at.
// health_places: read each place once, and say how many can't be read or are very slow.
void health_places()
{
    u8 *part_ = (u8 *)"Whole pendrive"; if (on_disk()) part_ = (u8 *)"All of Golem's disk"; u64 disk = 0;
    if (ask(boot, 152, get64(me + 24), (u64)name_disk, (u64)&disk, 0, 0, 0)) {
        say_((u8 *)"The firmware doesn't let us read it place by place."); health_says((u8 *)"unknown", part_); return;
    }
    u64 m = get64(disk + 8); u64 each = get32(m + 12); u64 last_ = get64(m + 24); u64 room = 0;
    if (!each || ask(boot, 40, 0, 4, 257, (u64)&room, 0, 0)) {
        say_((u8 *)"There wasn't enough memory."); health_says((u8 *)"unknown", part_); return;
    }
    u64 many = 1048576 / each; u64 bad = 0; u64 where_ = 0; u64 slowest = 0; u64 all = 0; u64 begin = ticks(); u64 stopped = 0;
    for (u64 at = 0; at <= last_ && !stopped; at = at + many) {
        u64 n = many; if (at + n > last_ + 1) n = last_ + 1 - at;
        u64 s = ticks(); u64 no = ask(disk, 24, disk, get32(m), at, n * each, (u64)room, 0); u64 ms = since(s);
        if (ms > slowest) slowest = ms;
        if (no) { if (!bad) where_ = all; bad++; }
        all++; if (!play && !record && key_now() == ESC) stopped = 1;
        if (tests_on && all % 32 == 0) {
            u8 t[80]; t[0] = 0; add_number(t, all, 0); add(t, (u8 *)" of "); add_number(t, (last_ + 1) / many, 0);
            add(t, (u8 *)" MB read     Esc: enough"); test_row(4, (u8 *)"testing ...", t);
        }
        if (since(begin) > 60000) stopped = 2;             // a big part would take very long
    }
    ask(boot, 48, room, 257, 0, 0, 0, 0); say_number(all); say_((u8 *)" MB of Golem's part read, in ");
    say_number(since(begin) / 1000); say_((u8 *)" seconds; the slowest MB took "); say_number(slowest); say_((u8 *)" ms. ");
    if (stopped == 1) say_((u8 *)"(You stopped it.) ");
    if (stopped == 2) say_((u8 *)"(Enough after a minute.) ");
    if (bad) {
        say_number(bad); say_((u8 *)" of them couldn't be read! The first one is at "); say_number(where_);
        say_((u8 *)" MB. Make a copy of what is on it."); health_says((u8 *)"look", part_);
    }
    else if (slowest > 2000) {
        say_((u8 *)"Nothing is lost, but one place was very slow: that can be the beginning of wear.");
        health_says((u8 *)"look", part_);
    }
    else { say_((u8 *)"Every place could be read."); health_says((u8 *)"fine", part_); }
}
