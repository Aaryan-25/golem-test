// golem/seal/dice.c: numbers nobody can guess
// (It belongs to golem/seal/prints.c, which says what all of it is about.)

// ---- Numbers nobody can guess
// The secret half-key must be impossible to guess. Mixed together: the processor's own random numbers, the firmware's, and
// tiny differences in how long things take. These need a few processor orders that C has no words for, so here they are as
// the processor reads them.
// cpuid: what can you do? (bit 30: random)
u8 order_can_random[12] = { 0x53, 0xb8, 1, 0, 0, 0, 0x0f, 0xa2, 0x89, 0xc8, 0x5b, 0xc3 };
u8 order_random[5] = { 0x48, 0x0f, 0xc7, 0xf0, 0xc3 };                                       // rdrand
u8 order_ticks[10] = { 0x0f, 0x31, 0x48, 0xc1, 0xe2, 0x20, 0x48, 0x09, 0xd0, 0xc3 };         // rdtsc: ticks since the start
// cpuid, with a question
u8 order_tell[28] = { 0x53, 0x49, 0x89, 0xd0, 0x89, 0xc8, 0x31, 0xc9, 0x0f, 0xa2, 0x41, 0x89, 0x00, 0x41, 0x89, 0x58, 0x04, 0x41,
    0x89, 0x48, 0x08, 0x41, 0x89, 0x50, 0x0c, 0x5b, 0xc3, 0x90 };
// rdmsr: a number from inside the processor (its heat)
u8 order_inside[10] = { 0x0f, 0x32, 0x48, 0xc1, 0xe2, 0x20, 0x48, 0x09, 0xd0, 0xc3 };
u8 name_random[16] = { 0xa5, 0xbc, 0x52, 0x31, 0xde, 0xea, 0x3d, 0x43, 0x86, 0x2e, 0xc0, 0x1c, 0xdc, 0x29, 0x1f, 0x44 };
u64 orders;                                                // where they are put: memory the processor may run
// do_order: run one of the little pieces above.   orders_start: put them into memory that may be run, once.
u64 do_order(u64 which, u64 a, u64 b)
{
    firmware_function go = (firmware_function)(orders + which); return go(a, b, 0, 0, 0, 0, 0, 0, 0, 0);
}
// orders_start: put the few processor orders that our C can't say (random numbers, counting ticks, asking the processor about
// itself) into memory that may be run.
u64 orders_start()
{
    if (orders) return 1;
    if (ask(boot, 64, 1, 128, (u64)&orders, 0, 0, 0)) { orders = 0; return 0; }
    copy((u8 *)orders, order_can_random, 12); copy((u8 *)orders + 16, order_random, 5); copy((u8 *)orders + 32, order_ticks, 10);
    copy((u8 *)orders + 48, order_tell, 28); copy((u8 *)orders + 80, order_inside, 10); return 1;
}
u8 secret_pool[32];
u64 strong;                                                // did a real source of random numbers answer?
// random_start: collect everything that is hard to guess into one heap, and make a fingerprint of the heap: that is the pool.
// Even if one of the sources were bad, the others still make it unguessable. "strong" says if there was a real source at all;
// without one, no sealed connection is started.
u64 random_start()
{
    if (!orders_start()) return 0;
    u8 *mix = take(8192); if (!mix) return 0;
    copy(mix, secret_pool, 32); u64 n = 32; strong = 0;
    u64 source = 0;
    if (ask(boot, 320, (u64)name_random, 0, (u64)&source, 0, 0, 0) == 0
        && source) if (ask(source, 8, source, 0, 32, (u64)mix + n, 0, 0) == 0) {
        n = n + 32; strong = 1;
    }
    if (do_order(0, 0, 0) >> 30 & 1) {
        u64 before = 0; u64 different = 0;
        for (u64 i = 0; i < 32; i++) {
            u64 r = do_order(16, 0, 0); if (r != before && r + 1 > 1) different++; before = r; put64((u64)mix + n, r); n = n + 8;
        }
        if (different > 24) strong = 1;                    // a broken one gives the same number every time
    }
    for (u64 i = 0; i < 256; i++) {
        // How long does a tenth of a thousandth of a second take, in ticks? Never twice the same. (Not with the firmware's timer:
        // on the Dell it only rings 18 times a second. Waiting for it 17 times took nearly a second, for every single
        // connection.)
        for (u64 k = 0; k < 8; k++) {
            ask(boot, 248, 13, 0, 0, 0, 0, 0);
            put64((u64)mix + n, get64((u64)mix + n) * 31 + do_order(32, 0, 0));
        }
        n = n + 8;
        if (strong && i > 16) break;
    }
    ask(runtime, 24, (u64)mix + n, 0, 0, 0, 0, 0); n = n + 16;
    sha256(secret_pool, mix, n); fill(mix, 0, 8192); give(mix);
    return 1;
}

// secret_bytes: 32 new ones. The pool moves on each time, so knowing one answer doesn't help with the others.
void secret_bytes(u8 *to)
{
    hmac(to, secret_pool, (u8 *)"out", 3);
    u8 t[32]; hmac(t, secret_pool, (u8 *)"next", 4); copy(secret_pool, t, 32);
}
