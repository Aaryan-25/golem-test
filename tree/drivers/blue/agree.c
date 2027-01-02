// drivers/blue/agree.c: headphones: agreeing on the sound, and what the chip says meanwhile
// (It belongs to drivers/blue/pipes.c, which says what all of it is about.)

// ---- "What can you do?"
// Some headphones ask that before they trust us. There is one card: "I send sound", with its number, and how to reach it.
u8 hd_card[52] = {
    0x35, 0x32, 0x09, 0x00, 0x00, 0x0a, 0x00, 0x01, 0x00, 0x01, 0x09, 0x00, 0x01, 0x35, 0x03, 0x19, 0x11, 0x0a, 0x09, 0x00, 0x04,
        0x35, 0x10, 0x35, 0x06, 0x19,
    0x01, 0x00, 0x09, 0x00, 0x19, 0x35, 0x06, 0x19, 0x00, 0x19, 0x09, 0x01, 0x03, 0x09, 0x00, 0x09, 0x35, 0x08, 0x35, 0x06, 0x19,
        0x11, 0x0d, 0x09, 0x01, 0x03
};
// hd_card_ask: the headset asks about our side's card (what can you do?). Write the answer: headset sound, or that we don't have
// it.
void hd_card_ask(u64 i, u8 *p, u64 n)                      // (here numbers have their biggest part first)
{
    if (n < 5) return; u64 fits_ = p[0] == 4; u8 *o = hd_out + 8; u64 size = 0;
    for (u64 k = 5; k + 1 < n; k++) if (p[k] == 0x11 && p[k + 1] == 0x0a) fits_ = 1;
    o[1] = p[1]; o[2] = p[2]; o[0] = (u8)(p[0] + 1);
    if (p[0] == 2) {
        put_big16(o + 5, fits_); put_big16(o + 7, fits_); size = 4;
        if (fits_) {
            put_big32(o + 9, 0x10001); size = 8;
        }
    }
    else if (p[0] == 4) { put_big16(o + 5, 52); copy(o + 7, hd_card, 52); size = 54; }
    else if (p[0] == 6) {
        u64 l = 2; o[7] = 0x35; o[8] = 0; if (fits_) { o[8] = 52; copy(o + 9, hd_card, 52); l = 54; }
        put_big16(o + 5, l); size = 2 + l;
    }
    else { o[0] = 1; put_big16(o + 3, 2); put_big16(o + 5, 3); hd_carry(hd_far[i], 7); return; }      // "I don't understand that"
    o[5 + size] = 0; put_big16(o + 3, size + 1); hd_carry(hd_far[i], 6 + size);
}

// ---- Agreeing on the sound
// hd_agreeing: something came on the channel for agreeing. The first byte: its number (4 bits), in pieces or not (2), question or
// answer (2). The second byte: about what.
void hd_agreeing(u8 *p, u64 n)
{
    if (n < 2) return; u64 sort = p[0] & 3;
    if (sort) {
        hd_answer_kind = sort;
        if (sort == 1) hd_answer_kind = 3;
        if (n > 256) n = 256;
        copy(hd_answer, p, n); hd_answer_n = n;
        return;
    }
    // A question from them. We have one mouth (1), for sound, and it isn't used by anybody else.
    u8 *o = hd_out + 8; u64 what = p[1] & 63; u64 size = 2; o[0] = (u8)((p[0] & 0xf0) | 2); o[1] = (u8)what;
    if (what == 1) { o[2] = 4; o[3] = 0; size = 4; }
    else if (what == 2 || what == 12) {
        o[2] = 1; o[3] = 0; o[4] = 7; o[5] = 6; o[6] = 0; o[7] = 0; o[8] = 0x12; o[9] = 0x15;
        o[10] = 2; o[11] = 51; size = 12;
    }
    else if (what == 3) { o[0] = (u8)(o[0] | 3); o[2] = 0; o[3] = 0x13; size = 4; }      // "choose for me": no, we choose
    else if (what < 6 || what > 13 || what == 11) o[0] = (u8)((p[0] & 0xf0) | 1);
    if (hd_talk) hd_carry(hd_far[hd_talk - 1], size);
}

// ---- What the chip says
// hd_event: the chip tells of something: a connection is there, a key is wanted, sending is allowed again. Do what belongs to
// it.
void hd_event()
{
    u64 k = bl_e[0]; u8 q[32]; u8 *who = bl_e + 2;
    if (k == 3 && same_bytes(bl_e + 5, hd_who, 6)) {
        hd_told = bl_e[2]; hd_on = !bl_e[2]; hd_handle = get16((u64)bl_e + 3) & 0xfff;
        if (!hd_on && !hd_told) hd_told = 255;
    }
    else if (k == 5 && (get16((u64)bl_e + 3) & 0xfff) == hd_handle) { hd_on = 0; hd_told = bl_e[5]; }
    else if (k == 4) {                                     // somebody else calls: not now
        copy(q, who, 6); q[6] = 0x0d; bl_send(0x040a, q, 7);
    }
    else if (k == 6) { hd_proved = 1; if (bl_e[2]) { hd_proved = 2; hd_told = bl_e[2]; } }
    else if (k == 8) { hd_sealed = !bl_e[2] && bl_e[5]; if (!hd_sealed) hd_told = bl_e[2]; }
    else if (k == 0x13) for (u64 i = 0; i < bl_e[2] && 7 + i * 4 <= 2 + (u64)bl_e[1]; i++) {      // so many parcels have left
        u64 n = get16((u64)bl_e + 5 + i * 4); if (n > hd_flying) n = hd_flying; hd_flying = hd_flying - n;
    }
    else if (k == 0x17) {                                  // "do you have a secret with this one?"
        u8 *s = hd_find(who); copy(q, who, 6);
        if (s) {
            copy(q + 6, s + 6, 16); bl_send(0x040b, q, 22);
        } else bl_send(0x040c, q, 6);
        fill(q, 0, 32);
    }
    // old headphones: their number is nearly always 0000
    else if (k == 0x16) { fill(q, 0, 32); copy(q, who, 6); q[6] = 4; copy(q + 7, (u8 *)"0000", 4); bl_send(0x040d, q, 23); }
    // "what do you have?" No screen, no keys (3); keep the secret (2)
    else if (k == 0x31) { copy(q, who, 6); q[6] = 3; q[7] = 0; q[8] = 2; bl_send(0x042b, q, 9); }
    else if (k == 0x33) {                                  // "is this the right one?" Only for whom you chose
        copy(q, who, 6); if (same_bytes(who, hd_who, 6)) bl_send(0x042c, q, 6); else bl_send(0x042d, q, 6);
    }
    else if (k == 0x18 && same_bytes(who, hd_who, 6)) { hd_keep(who, bl_e + 8); hd_paired = 1; fill(bl_e, 0, 300); }
}

// hd_parcel: a whole parcel: which channel is it for?
void hd_parcel()
{
    u64 n = get16((u64)hd_whole); u64 to = get16((u64)hd_whole + 2); u8 *p = hd_whole + 4; if (n + 4 > hd_whole_n) return;
    if (to == 1) { hd_order(p, n); return; }
    u64 i = to - HD_FIRST; if (i >= HD_WAYS || !hd_kind[i]) return;
    if (i + 1 == hd_talk) hd_agreeing(p, n); else if (hd_kind[i] == 1) hd_card_ask(i, p, n);
}
// hd_turn: one round: what does the chip say, and what do the headphones say? Everything that waits goes through here.
void hd_turn()
{
    if (hd_news()) hd_event();
    if (!hd_on || !bl_there()) return;
    u8 n[8]; u8 s[8]; put64((u64)n, 1088); if (hd_raw_n > 1200) hd_raw_n = 0;
    if (!ask(bl_face, 8, bl_face, hd_pipe_in, (u64)hd_raw + hd_raw_n, (u64)n, 1, (u64)s)
        && get64((u64)n) <= 1088) hd_raw_n = hd_raw_n + get64((u64)n);
    while (hd_raw_n >= 4) {
        u64 h = get16((u64)hd_raw); u64 size = get16((u64)hd_raw + 2); if (size > 1100) { hd_raw_n = 0; return; }
        if (hd_raw_n < 4 + size) return;
        // the mark says: a new parcel (2, or 0), or the rest of the one before (1)
        if ((h & 0xfff) == hd_handle) {
            if ((h >> 12 & 3) != 1) hd_whole_n = 0;
            if (hd_whole_n + size <= 2400) { copy(hd_whole + hd_whole_n, hd_raw + 4, size); hd_whole_n = hd_whole_n + size; }
        }
        hd_raw_n = hd_raw_n - 4 - size; copy(hd_raw, hd_raw + 4 + size, hd_raw_n);
        if (hd_whole_n >= 4 && hd_whole_n >= 4 + get16((u64)hd_whole)) { hd_parcel(); hd_whole_n = 0; }
    }
}
// hd_until: go round until this isn't 0 any more. 0 = it took too long, or the connection has gone.
u64 hd_until(u64 *what, u64 most)
{
    u64 s = ticks(); while (since(s) < most) { if (*what) return 1; hd_turn(); if (!bl_there()) return 0; } return *what != 0;
}
