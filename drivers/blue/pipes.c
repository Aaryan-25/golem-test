// drivers/blue/pipes.c: headphones: the secrets, the pipes, and opening channels
// (It goes on in drivers/blue/agree.c, drivers/blue/pair.c, drivers/blue/squeeze.c, drivers/blue/headset.c.)
//
// Bluetooth headphones: pairing, and sound
//
// drivers/blue/talk.c wakes the chip and hears who is around. This script goes on from there. NOT TRIED YET, on no PC: written on
// 24 Dec 2026.
//
// THE WAY TO THE EAR, from the bottom up:
//   1. CALLING     the chip makes a connection to one address. It gets a number (the handle).
//   2. PAIRING     both chips work out a secret together. We say "I have no screen and no keys", because headphones have none either, so nobody has to type a number. The secret (16 bytes) is kept in
//                  golem\token-blue.txt. Its name begins with "token" on purpose: tasks and reports can't read such a file. With it, the next connection needs no pairing. Then everything is sealed.
//   3. PARCELS     (L2CAP) over one connection go several CHANNELS. Each has a number on our side (from 64 up) and one on theirs. Channel 1 is for opening and closing the others.
//   4. AGREEING    (AVDTP) on a channel of kind 25: "which ears do you have? what can they do? then this way. Open. Start." A second channel of the same kind carries the sound itself.
//   5. SQUEEZING   (SBC) raw sound is 1.5 million bits a second, too much for Bluetooth. SBC cuts it into 8 bands, from low to high, and spends the bits where the sound is loud. All headphones know it.
//   6. PACE        the headphones play what they get. We send as much as the clock says, and 150 thousandths of a second ahead, so a small delay is never heard.
//
// Numbers below zero: our C has none, so they are written as "0 - n", and the highest bit says that they are below zero. Dividing
// such a number needs care: see hd_half.
//
// Typing it:  blue pair [NAME]      headphones in pairing mode: find them, pair, keep them       blue tone         one second of
// a tone
//             blue play FILE.wav    play a file. Esc: stop                                      blue forget       forget all that were paired

enum { HD_KEPT = 4, HD_EACH = 64, HD_FIRST = 64, HD_WAYS = 6, HD_AHEAD = 150 };
// what is kept of each: 0 the address, 6 the secret, 22 and 23 how to call it quickly, 24 "in use", 25 its name
u8 hd_kept[256];
u8 hd_who[6];                                              // whom we talk to
u64 hd_handle, hd_on, hd_sealed;                           // the connection's number; is it there; is it sealed
u64 hd_proved, hd_told, hd_paired;  // did the secret fit (1 yes, 2 no); what the chip said about it; was a new secret made
u64 hd_big, hd_many, hd_flying;  // how big a parcel the chip takes, how many at once, and how many are on the way
u64 hd_pipe_in, hd_pipe_out;
u8 hd_raw[2400]; u64 hd_raw_n;                             // what came over the pipe, not looked at yet
u8 hd_whole[2400]; u64 hd_whole_n;                         // one parcel, put together again
u8 hd_out[1200];
u64 hd_name_next;                                          // every question has a number
// the channels: their number on the other side, their kind, how far they are (1 open, 2 they agreed, 4 we agreed), the biggest
// parcel they take
u64 hd_far[6]; u64 hd_kind[6]; u64 hd_state[6]; u64 hd_most[6];
u64 hd_refused;
u64 hd_talk, hd_sound;  // which channel is for agreeing, which one for the sound (number + 1; 0 = none)
u8 hd_answer[256]; u64 hd_answer_n, hd_answer_kind;  // the last answer on the channel for agreeing. kind: 0 none, 2 yes, 3 no
u64 hd_ear, hd_pool;                                       // which of its ears, and how many bits for each piece

// ---- The secrets on the pendrive
// hd_file: where the headphones' address and key are kept. Its name begins with "token", so it's never shown or sent.
u8 *hd_file() { return (u8 *)"golem\\token-blue.txt"; }
// hd_read: read the headsets that Golem knows, with their keys. The copy in memory is wiped at once.
void hd_read()
{
    fill(hd_kept, 0, 256); u8 *t = read_file(hd_file());
    if (t && file_size == 256) copy(hd_kept, t, 256);
    if (t) fill(t, 0, file_size);
    give(t);
}
// hd_find: do we know this one?
u8 *hd_find(u8 *who)
{
    for (u64 i = 0; i < HD_KEPT; i++) {
        u8 *k = hd_kept + i * HD_EACH;
        if (k[24] == 1 && same_bytes(k, who, 6)) return k;
    }
    return 0;
}
// hd_keep: a new secret goes to the front, the oldest falls out.
void hd_keep(u8 *who, u8 *secret)
{
    u8 b[64]; fill(b, 0, 64); u8 *old = hd_find(who); u64 at = HD_KEPT - 1;
    if (old) { copy(b, old, 64); at = ((u64)old - (u64)hd_kept) / HD_EACH; }
    copy(b, who, 6); copy(b + 6, secret, 16); b[24] = 1; copy(hd_kept + HD_EACH, hd_kept, at * HD_EACH); copy(hd_kept, b, 64);
    fill(b, 0, 64);
}
// hd_write: keep them.
u64 hd_write() { make_folder((u8 *)"golem"); return write_file(hd_file(), hd_kept, 256); }

// ---- The pipes
// hd_pipes: the face has two more pipes, for parcels, one each way.
u64 hd_pipes()
{
    u8 d[16]; u8 e[8]; hd_pipe_in = 0; hd_pipe_out = 0; if (ask(bl_face, 64, bl_face, (u64)d, 0, 0, 0, 0)) return 0;
    for (u64 j = 0; j < d[4]; j++) {
        if (ask(bl_face, 72, bl_face, j, (u64)e, 0, 0, 0) || (e[3] & 3) != 2) continue;
        if (e[2] & 128) hd_pipe_in = e[2]; else hd_pipe_out = e[2];
    }
    return hd_pipe_in && hd_pipe_out;
}
// hd_news: like bl_news, but it only looks for a thousandth of a second. 1 = a whole piece of news is in bl_e.
u64 hd_news()
{
    if (bl_have < 2 || bl_have < 2 + (u64)bl_in[1]) {
        if (!bl_there()) return 0;
        u8 n[8]; u8 s[8]; put64((u64)n, bl_piece);
        if (!ask(bl_face, 24, bl_face, bl_pipe, (u64)bl_in + bl_have, (u64)n, 1, (u64)s)
            && get64((u64)n) <= bl_piece) bl_have = bl_have + get64((u64)n);
    }
    if (bl_have < 2 || bl_have < 2 + (u64)bl_in[1]) return 0;
    u64 size = 2 + (u64)bl_in[1]; fill(bl_e, 0, 300); copy(bl_e, bl_in, size);
    bl_have = bl_have - size; copy(bl_in, bl_in + size, bl_have);
    return 1;
}

// hd_carry: a parcel for their channel "far", its content (n bytes) lies in hd_out from 8 on. In front come: the connection's
// number with a mark "a parcel begins here" (2), the length, and once more length and channel.
u64 hd_carry(u64 far_, u64 n)
{
    if (!hd_on || !bl_there() || n + 4 > hd_big || n > 1100) return 0;
    put16((u64)hd_out, hd_handle | 0x2000); put16((u64)hd_out + 2, n + 4);
    put16((u64)hd_out + 4, n); put16((u64)hd_out + 6, far_);
    u8 size[8]; u8 s[8]; put64((u64)size, n + 8);
    if (ask(bl_face, 8, bl_face, hd_pipe_out, (u64)hd_out, (u64)size, 500, (u64)s)) return 0;
    hd_flying++; return 1;
}

// ---- Opening channels
// hd_say: an order on channel 1: which one, its number, and n bytes that lie in hd_out from 12 on already.
u64 hd_say(u64 order, u64 number, u64 n)
{
    hd_out[8] = (u8)order; hd_out[9] = (u8)number; put16((u64)hd_out + 10, n);
    return hd_carry(1, n + 4);
}
// hd_number: a number for the next question, 1 to 250 and round again. The answer carries the same.
u64 hd_number() { hd_name_next = hd_name_next % 250 + 1; return hd_name_next; }
// hd_free: a free way for another connection inside the connection.
u64 hd_free() { for (u64 i = 0; i < HD_WAYS; i++) if (!hd_kind[i]) return i; return HD_WAYS; }
// hd_ready: is this way open, with both sides agreed on how big pieces may be?
u64 hd_ready(u64 i) { return hd_state[i] == 7; }
// hd_agree: "on my side: parcels of at most 1000 bytes".
void hd_agree(u64 i)
{
    put16((u64)hd_out + 12, hd_far[i]); put16((u64)hd_out + 14, 0); hd_out[16] = 1; hd_out[17] = 2; put16((u64)hd_out + 18, 1000);
    hd_say(4, hd_number(), 8);
}

// hd_order: something came on channel 1. Every question gets an answer, also "no".
void hd_order(u8 *p, u64 n)
{
    while (n >= 4) {
        u64 order = p[0]; u64 number = p[1]; u64 size = get16((u64)p + 2); u64 q = (u64)p + 4; if (size + 4 > n) return;
        u64 i = HD_WAYS; if (size >= 2) i = get16(q) - HD_FIRST;      // (mostly our own channel's number stands first)
        if (order == 2 && size >= 4) {  // they want to open a channel. Only the kind "what can you do" (1) is let in
            u64 kind = get16(q); u64 far_ = get16(q + 2); u64 k = hd_free(); u64 no = 0;
            if (kind != 1) no = 2; else if (k == HD_WAYS) no = 4;
            u64 ours = 0;
            if (!no) {
                ours = k + HD_FIRST; hd_kind[k] = kind; hd_far[k] = far_; hd_state[k] = 1;
                hd_most[k] = 672;
            }
            put16((u64)hd_out + 12, ours); put16((u64)hd_out + 14, far_); put16((u64)hd_out + 16, no); put16((u64)hd_out + 18, 0);
            hd_say(3, number, 8); if (!no) hd_agree(k);
        }
        else if (order == 3 && size >= 8) {                // the answer to ours: 0 = open, 1 = wait, anything else = no
            i = get16(q + 2) - HD_FIRST; u64 how = get16(q + 4);
            if (i < HD_WAYS && hd_kind[i]) {
                if (!how) { hd_far[i] = get16(q); hd_state[i] = hd_state[i] | 1; hd_agree(i); }
                else if (how > 1) { hd_kind[i] = 0; hd_refused = how; }
            }
        }
        else if (order == 4 && size >= 4 && i < HD_WAYS && hd_kind[i]) {      // how they want it. (1, 2 = the biggest parcel)
            u64 at = 4;
            while (at + 2 <= size) {
                u8 *o = (u8 *)q + at;
                if ((o[0] & 127) == 1 && o[1] == 2 && at + 4 <= size) hd_most[i] = get16((u64)o + 2);
                at = at + 2 + o[1];
            }
            put16((u64)hd_out + 12, hd_far[i]); put16((u64)hd_out + 14, 0); put16((u64)hd_out + 16, 0); hd_say(5, number, 6);
            if (!(get16(q + 2) & 1)) hd_state[i] = hd_state[i] | 4;      // (1 = "more follows")
        }
        else if (order == 5 && size >= 6 && i < HD_WAYS && hd_kind[i]) {
            if (!get16(q + 4)) hd_state[i] = hd_state[i] | 2; else hd_refused = 100 + get16(q + 4);
        }
        else if (order == 6 && size >= 4) {                // they close one
            copy(hd_out + 12, (u8 *)q, 4); hd_say(7, number, 4); if (i < HD_WAYS) { hd_kind[i] = 0; hd_state[i] = 0; }
        }
        else if (order == 8) hd_say(9, number, 0);         // "are you there?"
        // "do you know this?" No
        else if (order == 10 && size >= 2) {
            put16((u64)hd_out + 12, get16(q)); put16((u64)hd_out + 14, 1); hd_say(11, number, 4);
        }
        p = p + size + 4; n = n - size - 4;
    }
}
