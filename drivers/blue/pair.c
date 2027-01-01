// drivers/blue/pair.c: headphones: calling, pairing, opening
// (It belongs to drivers/blue/pipes.c, which says what all of it is about.)

// ---- Calling, pairing, opening
// hd_connect: call the one in hd_who. "b" is its line in the list of blue.c (it says how to call it quickly), or 0.
u64 hd_connect(u8 *b)
{
    u8 q[16]; for (u64 i = 0; i < HD_WAYS; i++) { hd_kind[i] = 0; hd_state[i] = 0; }
    hd_on = 0; hd_sealed = 0; hd_proved = 0; hd_told = 0; hd_flying = 0; hd_raw_n = 0;
    hd_whole_n = 0; hd_talk = 0; hd_sound = 0; hd_paired = 0;
    copy(q, hd_who, 6); put16((u64)q + 6, 0xcc18); q[8] = 1; q[9] = 0; q[10] = 0; q[11] = 0; q[12] = 1;
    if (b) { q[8] = b[11]; q[10] = b[12]; q[11] = (u8)(b[13] | 128); }
    if (!bl_ask(0x0405, q, 13, BL_BEGUN, 0, 2000)) return 0;
    u64 s = ticks(); while (since(s) < 12000 && !hd_on && !hd_told) hd_turn();
    if (hd_on) { ear_part((u8 *)"blue", (u8 *)"called by", (u8 *)"Bluetooth", 0); return 1; }
    bl_do(0x0408, hd_who, 6);
    bl_why = (u8 *)"they don't answer the call (switched off, too far, or joined to a phone?)";
    bl_said = hd_told;
    return 0;
}
// hd_leave: say goodbye, and wait at most two seconds for the answer.
void hd_leave()
{
    u8 q[4]; if (!hd_on) return; put16((u64)q, hd_handle); q[2] = 0x13; bl_send(0x0406, q, 3); u64 s = ticks();
    while (hd_on && since(s) < 2000) hd_turn();
}
// hd_trust: prove that we have the secret (or make one), then seal the connection.
u64 hd_trust()
{
    u8 q[4]; put16((u64)q, hd_handle); hd_proved = 0;
    bl_why = (u8 *)"the chip can't begin the pairing";
    if (!bl_send(0x0411, q, 2)) return 0;
    if (!hd_until(&hd_proved, 30000) || hd_proved != 1) { bl_why = (u8 *)"the pairing didn't work"; bl_said = hd_told; return 0; }
    q[2] = 1; bl_why = (u8 *)"the connection can't be sealed"; if (!bl_send(0x0413, q, 3)) return 0;
    if (!hd_until(&hd_sealed, 5000)) { bl_said = hd_told; return 0; } return 1;
}
// hd_channel: open one of this kind. The answer is its number + 1, 0 = no.
u64 hd_channel(u64 kind)
{
    u64 i = hd_free();
    if (i == HD_WAYS) return 0;
    hd_kind[i] = kind; hd_state[i] = 0; hd_far[i] = 0; hd_most[i] = 672; hd_refused = 0;
    put16((u64)hd_out + 12, kind); put16((u64)hd_out + 14, i + HD_FIRST); hd_say(2, hd_number(), 4); u64 s = ticks();
    while (since(s) < 6000 && !hd_ready(i) && !hd_refused && hd_on) hd_turn();
    if (hd_ready(i)) return i + 1;
    hd_kind[i] = 0; bl_why = (u8 *)"they don't open the channel for sound"; bl_said = hd_refused; return 0;
}
// hd_question: on the channel for agreeing. Its content (n bytes) lies in hd_out from 10 on already. 1 = they said yes, and the
// answer is in hd_answer.
u64 hd_question(u64 what, u64 n)
{
    u64 number = hd_number() & 15; hd_answer_kind = 0; hd_out[8] = (u8)(number << 4);
    hd_out[9] = (u8)what;
    if (!hd_talk || !hd_carry(hd_far[hd_talk - 1], n + 2)) return 0;
    u64 s = ticks();
    while (since(s) < 5000 && hd_on) { hd_turn(); if (hd_answer_kind && hd_answer[0] >> 4 == number) return hd_answer_kind == 2; }
    return 0;
}
// hd_choose: which of its ears takes SBC with 48000 a second and two sides? 1 = agreed and open.
u64 hd_choose()
{
    bl_why = (u8 *)"they don't say which ears they have"; if (!hd_question(1, 0)) return 0;
    u8 list_[32]; u64 n = hd_answer_n;
    if (n > 32) n = 32;
    copy(list_, hd_answer, n); bl_why = (u8 *)"none of their ears takes the sound that Golem makes";
    for (u64 i = 2; i + 1 < n; i = i + 2) {
        if ((list_[i] & 2) || list_[i + 1] >> 4 || !(list_[i + 1] & 8)) continue;      // (in use, or not for sound, or no ear)
        hd_ear = list_[i] >> 2; hd_out[10] = (u8)(hd_ear << 2); if (!hd_question(2, 1)) continue;
        u64 at = 2; u64 good = 0;
        while (at + 2 <= hd_answer_n) {
            u8 *c = hd_answer + at; u64 l = c[1]; if (at + 2 + l > hd_answer_n) break;
            // 7 = how it's packed; then sound (0), SBC (0), and four bytes: speeds and sides, blocks and bands, fewest and most
            // bits
            if (c[0] == 7 && l >= 6 && !(c[2] >> 4) && !c[3] && (c[4] & 0x12) == 0x12 && (c[5] & 0x15) == 0x15) {
                good = 1; hd_pool = c[7];
                if (hd_pool > 51) hd_pool = 51;
                if (hd_pool < c[6]) good = 0;
            }
            at = at + 2 + l;
        }
        if (!good || hd_pool < 16) continue;
        u8 *o = hd_out + 10; o[0] = (u8)(hd_ear << 2); o[1] = 4; o[2] = 1; o[3] = 0; o[4] = 7;
        o[5] = 6; o[6] = 0; o[7] = 0; o[8] = 0x12; o[9] = 0x15; o[10] = 2; o[11] = (u8)hd_pool;
        if (!hd_question(3, 12)) continue;
        hd_out[10] = (u8)(hd_ear << 2); bl_why = (u8 *)"they don't open their ear"; if (!hd_question(6, 1)) return 0;
        hd_sound = hd_channel(25); return hd_sound != 0;
    }
    return 0;
}
