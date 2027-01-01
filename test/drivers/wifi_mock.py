# wifi_mock.py: drivers/wifi.c and drivers/networks.c against a pretend 7265, made from what Intel's open driver says about the chip. It loads the real maker's file, and says "alive", and calls out two networks.
# Then a pretend box: it lets us in, does the handshake, and answers packets (its locks are drivers/wpa.c too; wpa.py proves those).
# It proves that our side is consistent (places, lengths, rows, the memory that goes back), not that the real chip likes it.
import re, subprocess, os
R = os.path.dirname(os.path.abspath(__file__)) + "/../.."; import sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); import tree; r = tree.read
tools = r("golem/tools.c"); i = tools.index("u64 ask(u64 list"); j = tools.index("\n}", i) + 2; tools = tools[:i] + "u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) { return mock_ask(list, slot, a, b, c, d, e, f); }" + tools[j:]
enc = r("golem/encryption.c"); sha = enc[:enc.index("void sha512_block")]; sha += enc[enc.index("void sha256(u8 *to"):enc.index("void sha384(")]
net = r("golem/internet.c"); line = lambda n: next(l for l in net.split("\n") if n + "(" in l and l.startswith(("u64", "void")))
sha = line("u64 big16") + "\n" + line("put_big16") + "\n" + line("put_big32") + "\n" + line("u64 big32") + "\n" + sha
chip = r("drivers/chip.c").split("// ---- The command chip")[0]
src = '''#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
typedef unsigned long long u64; typedef unsigned char u8; typedef unsigned u32; typedef unsigned short u16_; 
#define LOCK "\\x30\\x14\\x01\\x00\\x00\\x0f\\xac\\x04\\x01\\x00\\x00\\x0f\\xac\\x04\\x01\\x00\\x00\\x0f\\xac\\x02\\x00\\x00"

u64 mock_ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f);
u64 name_chip; u64 token_shown; u64 record; u64 file_size; u8 *answer; u64 answer_size; 
''' + tools.replace("typedef unsigned", "//") + '''
void show(u8 *t) { printf("%s", (char *)t); } void show_line(u8 *t) { printf("%s\\n", (char *)t); } void show_number(u64 n) { printf("%llu", n); } void show_hex(u64 n, u64 d) { printf("%0*llx", (int)d, n); }
void pause(u64 t) { } void make_folder(u8 *n) { } u64 noted; u8 keptf[600]; u64 kept_n; int is_kept(u8 *n) { return strstr((char *)n, "token-wifi") != 0; } u64 exists(u8 *n) { return noted; } u64 delete(u8 *n) { if (is_kept(n)) kept_n = 0; else noted = 0; return 1; } u64 write_file(u8 *n, u8 *p, u64 m) { if (is_kept(n)) { memcpy(keptf, p, m); kept_n = m; } else noted = 1; return 1; }
u8 *read_file(u8 *n) { if (is_kept(n)) { if (!kept_n) return 0; u8 *q = calloc(1, 601); memcpy(q, keptf, kept_n); file_size = kept_n; return q; } FILE *f = fopen("FILE", "rb"); u8 *p = calloc(1, 2000000); file_size = fread(p, 1, 2000000, f); fclose(f); return p; }
u8 *golem_repo() { return 0; } u64 github(u8 *a, u8 *b, u8 *c, u8 *d, u8 *e, u64 f) { return 0; } u64 our_card_[2]; u8 our_card[8]; u8 *packet; u64 packet_size; u64 wifi_by_itself = 1; u64 my_entry() { return 0; } u64 told = 9; void net_tell(u64 n) { told = n; } u8 lost[200]; void write_log(u8 *a, u8 *b) { strcpy((char *)lost, (char *)a); strcat((char *)lost, (char *)b); } u64 online, air, only_look, play, quiet; u64 left32(u64 x, u64 n) { return ((x << n) | ((x & 0xffffffff) >> (32 - n))) & 0xffffffff; } u64 random_start() { return 1; } void secret_bytes(u8 *t) { for (int i = 0; i < 32; i++) t[i] = rand(); } enum { UP = 257, DOWN = 258, HOME = 261, END = 262, PAGE_UP = 265, PAGE_DOWN = 266, ESC = 279, NORMAL = 7, BRIGHT = 15, TURNED = 0x70 }; u64 gave_way, gives_way, rows = 36, columns = 100; void clear() { } void cursor(u64 x, u64 y) { } void color(u64 c) { } void way_begin() { gave_way = 0; } void way_end() { } u64 way_out() { return 0; } u64 key_now() { return 0; } u64 page_yes() { return 1; } void ear(u8 *a, u8 *b, u64 n) { } void show_n(u8 *t, u64 n) { printf("%.*s", (int)n, (char *)t); } char *typing = ""; u64 key() { return *typing ? *typing++ : 13; } void chip_line(u64 c) { printf("  (the chip)\\n"); }
'''.replace("FILE\", \"rb", R + "/drivers/iwlwifi-7265D-29.ucode\", \"rb") + sha + chip + r("drivers/wifi.c") + r("drivers/networks.c") + r("drivers/wpa.c") + r("drivers/join.c") + r("drivers/shelf.c") + r("drivers/wifi/stay.c") + r'''
// ---- the pretend chip
u32 reg[0x800], prph[0x100000 / 4]; u8 *sram; u8 *ram; u64 ramsize; int running, bad, freed, letters_seen, closed, master; u32 card1 = 0x00100000; int DIE;
#define BAD(...) do { printf("!! " __VA_ARGS__); printf("\n"); bad++; } while (0)
u8 *dma(u64 at, u64 n) { if (!(card1 & 4)) BAD("memory used while it isn't allowed"); if (at < (u64)wf_block || at + n > (u64)wf_block + WB_ALL) { BAD("outside our block: %llx", at); static u8 z[200000]; return z; } return (u8 *)at; }
void box(int kind, int group, int seq, u8 *d, int n) {
    u32 w = reg[0x1bc8 / 4]; if (!(reg[0x1c00 / 4] & 0x80000000)) { BAD("boxes are not open"); return; }
    if (((w - closed) & 255) == 0) { BAD("no free box"); return; }
    u32 *list = (u32 *)dma((u64)reg[0x1bc4 / 4] << 8, 1024); u8 *b = dma((u64)list[closed] << 8, 4096); memset(b, 0xee, 4096);
    static int k; int at = 0; if (k++ % 3 == 0) { put32((u64)b, 4 | 0); b[4] = 0xb1; b[5] = 0; put16((u64)b + 6, 0x8000); at = 64; }      // sometimes something nobody asked for is in front
    put32((u64)b + at, n + 4); b[at + 4] = kind; b[at + 5] = group; put16((u64)b + at + 6, seq); memcpy(b + at + 8, d, n); at += (n + 8 + 63) / 64 * 64; if (at < 4096) put32((u64)b + at, 0x55550000);
    closed = (closed + 1) & 255; put16((u64)dma((u64)reg[0x1bc0 / 4] << 4, 16), closed); reg[2] |= 0x80000000; }
int image;
void check_sram() { extern u64 wf_piece(u64, u64); for (int kind = 19; kind < 21; kind++) { int ok = 1; for (int i = 0; ; i++) { u64 p = wf_piece(kind, i); if (!p || get32(p) == 0xffffcccc) break; if (memcmp(sram + get32(p), (u8 *)p + 4, wf_piece_size - 4)) ok = 0; } if (ok) image = kind; } }
void beacon(int ch, int loud, char *name, int rsn, int id) {
    u8 ph[68] = {0}; ph[22] = ch; ph[28] = loud; ph[29] = loud + 5; box(0xc0, 0, 0x8000, ph, 68); u8 m[300] = {0}; u8 *f = m + 4; f[0] = 0x80; f[16 + 5] = id; f[34] = rsn ? 0x10 : 0; int k = 36; f[k] = 0; f[k + 1] = strlen(name); memcpy(f + k + 2, name, strlen(name)); k += 2 + strlen(name); f[k] = 3; f[k + 1] = 1; f[k + 2] = ch; k += 3; f[32] = 100; f[k] = 5; f[k + 1] = 4; f[k + 3] = 2; k += 6; if (rsn) { memcpy(f + k, LOCK, 22); k += 22; } put16((u64)m, k); put32((u64)f + k, 3); memcpy(f + 10, f + 16, 6); box(0xc1, 0, 0x8000, m, k + 8); }
u8 ap_it[6] = {0,0,0,0,0,1}, ap_us[6] = {0,17,34,51,68,85}; u8 ap_nonce[32], ap_master[32], ap_ptk[48], ap_tk[176], ap_gtk[16] = "everybodys key!", ap_g[176]; int ap_step, ap_in; u64 ap_pn, ap_count = 7, ap_gpn; int WRONG, nasty, byes;
void ap_send(u8 *h, u8 *p, int n) { u8 ph[68] = {0}; ph[22] = 1; ph[28] = 50; box(0xc0, 0, 0x8000, ph, 68); u8 m[2000] = {0}; memcpy(m + 4, h, 24); memcpy(m + 28, p, n); put16((u64)m, n + 24); put32((u64)m + 28 + n, 3); box(0xc1, 0, 0x8000, m, n + 32); }
void ap_top(u8 *h, int what, u8 *to) { memset(h, 0, 24); put16((u64)h, what); memcpy(h + 4, to, 6); memcpy(h + 10, ap_it, 6); memcpy(h + 16, ap_it, 6); }
void ap_data(u8 *to, int kind, u8 *p, int n, int locked) { u8 h[24], b[1900]; ap_top(h, 0x0208, to); int o = 0; int g = to[0] & 1; if (locked) { h[1] |= 0x40; u64 *c = g ? &ap_gpn : &ap_pn; ++*c; b[0] = *c; b[1] = *c >> 8; b[2] = 0; b[3] = 0x20 | (g ? 0x40 : 0); b[4] = *c >> 16; b[5] = b[6] = b[7] = 0; o = 8; } put32((u64)b + o, 0x0003aaaa); put16((u64)b + o + 4, 0); put_big16(b + o + 6, kind); memcpy(b + o + 8, p, n); n += 8; if (locked) { packet_lock(b + o + n, g ? ap_g : ap_tk, h, 24, g ? ap_gpn : ap_pn, b + o, n, 1); n += 16; } ap_send(h, b, n); }
void ap_key(int what, u8 *data, int n) { u8 m[400] = {0}; u8 *k = m + 4; m[0] = 2; m[1] = 3; put_big16(m + 2, 95 + n); k[0] = 2; put_big16(k + 1, what); put_big16(k + 3, 16); put_big32(k + 9, ++ap_count); memcpy(k + 13, ap_nonce, 32); put_big16(k + 93, n); if (n) memcpy(k + 95, data, n); if (what & 0x100) { u8 s[20]; hmac1_key(ap_ptk, 16); hmac1(s, m, 99 + n); memcpy(k + 77, s, 16); } ap_data(ap_us, 0x888e, m, 99 + n, ap_step >= 4); }
int wrap(u8 *to, u8 *p, int n, u8 *with) { u8 r[176], b[16]; aes_key(r, with); memset(b, 0xa6, 8); memcpy(to + 8, p, n); int many = n / 8; for (int j = 0; j < 6; j++) for (int i = 1; i <= many; i++) { memcpy(b + 8, to + i * 8, 8); aes(b, r); b[7] ^= j * many + i; memcpy(to + i * 8, b + 8, 8); } memcpy(to, b, 8); return n + 8; }
void ap_third(int what) { u8 d[200] = {0}; int n = 0; if (what & 8) { memcpy(d, LOCK, 22); n = 22; } memcpy(d + n, "\xdd\x16\x00\x0f\xac\x01\x01\x00", 8); memcpy(d + n + 8, ap_gtk, 16); n += 24; d[n] = 0xdd; n++; while (n % 8) n++; u8 w[220]; ap_key(what, w, wrap(w, d, n, ap_ptk + 16)); }
void ap_hears(u8 *f, int n) { int what = f[0]; if (memcmp(f + 4, ap_it, 6) || memcmp(f + 10, ap_us, 6)) BAD("wrong addresses"); u8 h[24], b[100] = {0};
  if (what == 0xc0) { ap_step = 0; byes++; return; } if (what == 0xb0 && nasty) { nasty--; u8 g[4] = {8, 0}; ap_top(h, 0xc0, ap_us); ap_send(h, g, 2); return; }  if (what == 0xb0) { ap_top(h, 0xb0, ap_us); b[2] = 2; ap_send(h, b, 6); beacon(1, 50, "House", 1, 1); return; }
  if (what == 0) { if (memmem(f, n, "\x00\x05House", 7) == 0) BAD("no name"); if (memmem(f, n, LOCK, 22) == 0) BAD("no locks"); ap_top(h, 0x10, ap_us); put16((u64)b + 4, 0xc005); ap_send(h, b, 6); beacon(1, 50, "House", 1, 1); ap_step = 1; for (int i = 0; i < 32; i++) ap_nonce[i] = i * 7; ap_key(0x8a, 0, 0); return; }
  if ((what & 0x0f) != 8) { BAD("what is %x", what); return; } u8 *p = f + 24; n -= 24; if (f[1] & 0x40) { if (ap_step < 4) BAD("locked too early"); u64 pn = p[0] | p[1] << 8; u8 s[8]; if (pn != ap_in + 1) BAD("number %llu", pn); ap_in = pn; n -= 16; packet_lock(s, ap_tk, f, 24, pn, p + 8, n, 0); p += 8; if (memcmp(s, p + n, 8)) { BAD("seal"); return; } }
  int kind = big16(p + 6); p += 8; n -= 8; if (kind == 0x888e) { u8 *k = p + 4; int w = big16(k + 1); u8 s[20], mic[16];
    if (w == 0x10a) { u8 x[100]; memcpy(x, "Pairwise key expansion", 23); memcpy(x + 23, ap_it, 6); memcpy(x + 29, ap_us, 6); int less = memcmp(ap_nonce, k + 13, 32) < 0; memcpy(x + 35, less ? ap_nonce : k + 13, 32); memcpy(x + 67, less ? k + 13 : ap_nonce, 32); hmac1_key(ap_master, 32); u8 all[60]; for (int i = 0; i < 3; i++) { x[99] = i; hmac1(all + i * 20, x, 100); } memcpy(ap_ptk, all, 48); }
    memcpy(mic, k + 77, 16); memset(k + 77, 0, 16); hmac1_key(ap_ptk, 16); hmac1(s, p, n); if (memcmp(s, mic, 16)) { if (!WRONG) BAD("handshake seal %x", w); return; }
    if (w == 0x10a) { aes_key(ap_tk, ap_ptk + 32); aes_key(ap_g, ap_gtk); ap_third(0x13ca); ap_step = 3; } else if (w == 0x30a) { ap_step = 4; ap_in = 0; ap_pn = 0; } else if (w == 0x302) ap_step = 5; else BAD("handshake %x", w); return; }
  if (!(f[1] & 0x40)) BAD("an open packet"); ap_data(ap_us, kind, p, n, 1); u8 all_[6] = {255,255,255,255,255,255}; ap_data(all_, 0x0806, (u8 *)"to everybody, with some more", 28, 1); }
void packet_out(int slot) { u8 *c = dma(((u64)reg[(0x19d0 + 20) / 4] << 8) + slot * 128, 128); u8 t[3000]; int n = 0; if (c[3] != 3) BAD("card"); for (int i = 0; i < c[3]; i++) { u64 at = get32((u64)c + 4 + i * 6); int l = get16((u64)c + 8 + i * 6) >> 4; memcpy(t + n, dma(at, l), l); n += l; } if (t[0] != 0x1c || t[2] != slot || t[3] != 5 || get16((u64)t + 4) != n - 60) BAD("packet"); u16_ bc = get16((u64)dma(((u64)prph[0x2c08 / 4] << 10) + 5 * 640 + slot * 2, 2)); if (bc != (n - 60 + 11) / 4) BAD("count"); u8 a[60] = {0}; a[0] = 1; box(0x1c, 0, 5 << 8 | slot, a, 48); ap_hears(t + 60, n - 60); }

void letter(int slot) {
    if (reg[0x2c10 / 4 * 0]) {} u8 *c = dma(((u64)reg[0x19d0 / 4] << 8) + slot * 128, 128); u8 t[5000]; int n = 0; if (prph[0x2c10 / 4] != 255 || prph[0x2d0c / 4] != 0x17f001f) BAD("the row isn't open");
    for (int i = 0; i < c[3]; i++) { u64 at = get32((u64)c + 4 + i * 6) | (u64)(get16((u64)c + 8 + i * 6) & 15) << 32; int l = get16((u64)c + 8 + i * 6) >> 4; memcpy(t + n, dma(at, l), l); n += l; }
    int kind = t[0], group = t[1], seq = get16((u64)t + 2), top = group ? 8 : 4; if ((seq & 255) != slot) BAD("wrong number"); if (group && get16((u64)t + 4) != n - 8) BAD("wrong length"); u8 *d = t + top; n -= top; letters_seen++;
    static u8 a[4000]; memset(a, 0, 4000); printf("     [letter %02x.%02x, %d bytes, to program %d]\n", group, kind, n, image);
    if (kind == 0x88) { if (get16((u64)d + 4) || get16((u64)d + 6) != 2048) BAD("reading"); put16((u64)a + 2, 2048); memcpy(a + 8 + 42, "\x11\x00\x33\x22\x55\x44", 6); box(kind, 0, seq, a, 2056); }
    else if (kind == 0x18) { if (n != 44) BAD("helper"); a[0] = 1; box(kind, 0, seq, a, 4); }
    else if (kind == 0x51) { int ch = d[4]; if (n != 764 + 40 * 12 + 528 || ch != 37 || d[748 + 2] != 1 || get16((u64)d + 764 + 4) != 1 || get16((u64)d + 764 + 36 * 12 + 4) != 165) BAD("listening letter"); box(kind, 0, seq, a, 4);
        for (int i = 0; i < 60; i++) { beacon(1, 60 - i % 7, "House", 1, 1); wf_rest(0); } a[2] = 1; box(0x6d, 0, 0x8000, a, 12); }
    else if (kind == 0x6a) { u32 *q = (u32 *)d; if (q[0] != 0x330018 || q[1] != 0x8c15fb || q[2] != (image == 19 ? 0x9133 : 0)) BAD("measuring letter %x %x %x", q[0], q[1], q[2]); box(kind, 0, seq, a, 4); if (image == 20) for (int i = 0; i < 12; i++) { put16((u64)a, i ? 4 : 1); put16((u64)a + 2, 500 + i); memset(a + 4, i, 600); box(0x6b, 0, 0x8000, a, 504 + i); } if (image == 20) box(4, 0, 0x8000, a, 4); }
    else if (kind == 0x6c) { static int g; if (get16((u64)d + 2) != 500 + g % 12 || d[4] != g % 12 || n != 504 + g % 12) BAD("measurements come back wrong"); g++; box(kind, 0, seq, a, 4); }
    else if (kind == 0x28) { if (n != 148) BAD("plan"); if (get32((u64)d + 4) == 2 && (!get32((u64)d + 100) || get32((u64)d + 136) != 5 || get32((u64)d + 124) != 200)) BAD("member plan"); box(kind, 0, seq, a, 4); }
    else if (kind == 0x2b) { if (n != 24) BAD("binding"); box(kind, 0, seq, a, 4); }
    else box(kind, group, seq, a, 4); }
int later, rowpk; u64 stalls;
void put_reg(u64 at, u32 v) {
    if (at >= 0x2000) { BAD("place %llx", at); return; }
    if (at == 8 || at == 0x10) { reg[at / 4] &= ~v; return; }
    if (at == 0x5c) return;
    if (at == 0) { v = (v & ~0x400000) | (v & 0x400000); reg[0] = v; return; }
    if (at == 0x24) { reg[9] = (v & ~1) | (v & 4 ? 1 : 0) | 0x8000000; return; }
    if (at == 0x20) { if (v & 0x80) { memset(reg, 0, sizeof reg); reg[10] = 0x210; reg[9] = 0x8000000; reg[8] = 0; running = 0; closed = 0; rowpk = 0; memset(sram, 0, 0x900000); memset(prph, 0, sizeof prph); return; } if (v & 0x200) v |= 0x100; if (v == 0 && !running) { if (reg[3] == 0) BAD("no news allowed"); running = 1; reg[8] = 0; check_sram(); later = 5; return; } reg[8] = v; return; }
    if (at >= 0x400 && !(reg[9] & 1)) BAD("inner place %llx while its clock is off", at);
    reg[at / 4] = v;
    if (at == 0x44c) { u32 p = reg[0x444 / 4]; if (p >> 24 != 3) BAD("inner"); prph[(p & 0xfffff) / 4] = v; if ((p & 0xfffff) == 0x2c00) BAD("x"); }
    if (at == 0x418) reg[0x410 / 4] += 4;
    if (at == 0x1e20 && v == 0x80100000) { u64 from = reg[0x1948 / 4] | (u64)(reg[0x194c / 4] >> 28) << 32; u32 n = reg[0x194c / 4] & 0xfffffff; u32 to = reg[0x19c8 / 4]; if ((to >= 0x40000 && to < 0x58000) != (prph[0x1ff8 / 4] & 1)) BAD("extra memory %x", to); memcpy(sram + reg[0x19c8 / 4], dma(from, n), n); reg[2] |= 0x8000000; reg[4] |= 2; }
    if (at == 0x460 && v >> 8 == 5) { if ((v & 255) != rowpk) packet_out((v - 1) & 255); rowpk = v & 255; return; }
    if (at == 0x460) { static int last; if (((v & 255)) != 0 || letters_seen) if (running && reg[0x1d00 / 4]) letter((v - 1) & 255); } }
u32 get_reg(u64 at) { if (at == 0x450) { u32 p = reg[0x448 / 4] & 0xfffff; return p == 0x2c00 ? 0xa000 : prph[p / 4]; } if (at == 0x1eb0) return 0xff0000; if (at == 0x1c44) return 0x1000000; if (at == 0x24 && 0) return 0; return reg[at / 4]; }
u64 mock_ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) {
    if (list == boot) {
        if (slot == 64) { u64 *p = (u64 *)c; *p = (u64)calloc(1, b); return 0; } if (slot == 72) { free((void *)a); return 0; }
        if (slot == 40) { void *p = mmap((void *)0x40000000, c * 4096, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0); *(u64 *)d = (u64)p; return 0; }
        if (slot == 48) { if (card1 & 4) BAD("memory given back while the chip may still use it"); if (reg[0x1c00 / 4]) BAD("boxes still open"); freed++; munmap((void *)a, b * 4096); return 0; }
        if (slot == 248) { stalls += a; if (later && !--later) { u8 al[200] = {0}; put16((u64)al, 0xcafe); put32((u64)al + 4, 29); put32((u64)al + 8, 0x9ef079ed); if (!DIE) box(1, 0, 0x8000, al, 160); else reg[2] |= 0x2000000; } return 0; }
        if (slot == 256) return 0; if (slot == 312) { static u64 one = 77; *(u64 *)d = 1; u64 *l = malloc(8); l[0] = 77; *(u64 *)e = (u64)l; return 0; } if (slot == 152) { *(u64 *)c = 99; return 0; } }
    if (list == 99) {
        if (slot == 48) { u32 v = 0; if (c == 0) v = 0x095a8086; if (c == 4) v = card1; if (c == 8) v = 0x02800059; put32(e, v); return 0; }
        if (slot == 56) { if (b != 1 || c != 4) BAD("card"); card1 = (card1 & 0xffff0000) | get16(e); return 0; }
        if (slot == 120) { if (b == 2) card1 |= c >> 8; if (b == 3) card1 &= ~(c >> 8); return 0; }
        if (slot == 16) { if (!(card1 & 2)) BAD("places are off"); put32(f, get_reg(d)); return 0; }
        if (slot == 24) { if (!(card1 & 2)) BAD("places are off"); if (b == 2) put_reg(d, get32(f)); else if (d != 4) BAD("size"); return 0; } }
    BAD("ask %llu %llu", list, slot); return 1; }
int main() { boot = 1000; sram = calloc(1, 0x900000); reg[10] = 0x210;
    for (int round = 0; round < 4; round++) { DIE = round == 2; if (round == 3) record = 1; printf("---- %s\n", round == 0 ? "wifi" : round == 1 ? "wifi start" : round == 2 ? "wifi list, but its program dies" : "wifi list, in a report"); wifi((u8 *)(round == 0 ? "" : round == 1 ? "start" : "list")); if (card1 != 0x00100000) BAD("the card isn't as before: %x", card1); if (noted) BAD("the note is still there"); }
    record = 0; wifi((u8 *)"list"); master_key(ap_master, (u8 *)"a good password", (u8 *)"House", 5);
    printf("---- wifi join, a wrong password\n"); WRONG = 1; typing = "House\ra wrong one\r"; wifi((u8 *)"join"); if (air_on || kept_n) BAD("joined with a wrong password"); WRONG = 0; ap_step = 0;
    printf("---- wifi join\n"); typing = "House\ra good password\r"; wifi((u8 *)"join"); if (!air_on || ap_step != 4 || kept_n != 70) BAD("not joined: %d", ap_step);
    air_stop(); if (byes != 1) BAD("no goodbye"); nasty = 2; ap_step = 0; ap_in = 0; typing = "House\r"; wifi((u8 *)"join"); if (!air_on || ap_step != 4) BAD("asked for a kept password");
    printf("---- packets\n"); for (int i = 0; i < 700; i++) { u8 e[1600]; int n = 14 + i * 13 % 1500; memcpy(e, ap_it, 6); memcpy(e + 6, ap_us, 6); e[12] = 8; e[13] = 0; for (int k = 14; k < n; k++) e[k] = k * i; if (!air_send(e, n)) { BAD("send"); break; } int back = 0, all = 0; for (int k = 0; k < 6; k++) if (air_next()) { if (packet[0] == 255) all++; else if (packet_size == n && !memcmp(packet + 12, e + 12, n - 12) && !memcmp(packet, ap_us, 6)) back++; else BAD("another packet"); } if (back != 1 || all != 1) { BAD("packet %d: %d back, %d to everybody", i, back, all); break; } if (i == 300) { memcpy(ap_gtk, "another key!!!!!", 16); ap_third(0x1382); air_next(); if (ap_step != 5) BAD("new key"); aes_key(ap_g, ap_gtk); } }
    printf("---- only a look, as for Mantle's door\n"); { while (air_next()); u64 was = stalls; for (int i = 0; i < 1000; i++) if (air_next()) BAD("from where?"); printf("  1000 empty looks that wait: %llu ms", (stalls - was) / 1000); only_look = 1; was = stalls; for (int i = 0; i < 1000; i++) if (air_next()) BAD("from where?"); printf(", that only look: %llu ms\n", (stalls - was) / 1000); if (stalls != was) BAD("it waited");
      u8 e[1600]; memset(e, 5, 1600); memcpy(e, ap_it, 6); memcpy(e + 6, ap_us, 6); e[12] = 8; e[13] = 0; int sent = 0, came = 0, all = 0, no = 0, next = 0; for (int turn = 0; turn < 20; turn++) { for (int i = 0; i < 200; i++) { if (air_full()) { no++; break; } put32((u64)e + 20, sent); if (!air_send(e, 900)) BAD("not sent"); sent++; } while (air_next()) { if (packet[0] == 255) all++; else { if (get32((u64)packet + 20) != next) BAD("one is missing: %d", next); next++; came++; } } }
      printf("  nobody reads until the store is full: sent %d, %d times \"not now\", came back %d and %d\n", sent, no, came, all); if (came != sent || all != sent || no != 20 || stalls != was) BAD("lost, or waited"); only_look = 0; }
    printf("---- a new key for everybody, while another program is open\n"); { int s0 = ap_step; memcpy(ap_gtk, "another key 1234", 16); aes_key(ap_g, ap_gtk); ap_third(0x1382); stay_free = 0; stay_tick(); if (ap_step != s0) BAD("it touched the chip while Golem works");
      stay_free = 1; u64 was = stalls; stay_tick(); if (ap_step != 5) BAD("no answer about the new key: %d", ap_step); if (stalls - was > 3000) BAD("the timer took %llu", stalls - was); if (told != 9) BAD("told something"); u8 e[60]; memset(e, 5, 60); memcpy(e, ap_it, 6); memcpy(e + 6, ap_us, 6); e[12] = 8; e[13] = 0; air_send(e, 60); int c = 0; while (air_next()) c++; if (c != 2) BAD("after the new key %d packets", c); printf("  answered, and messages to everybody are read with the new key\n"); }
    if (!air_ready()) BAD("not ready"); wifi((u8 *)""); { u8 h[24], b[4] = {7, 0}; ap_top(h, 0xc0, ap_us); ap_send(h, b, 2); if (air_ready()) BAD("still there after go away"); if (card1 != 0x00100000 || wf_block) BAD("not tidy"); }
    printf("---- thrown out while another program is open\n"); { kept_read(); ap_step = 0; ap_in = 0; if (!wifi_on()) BAD("on"); online = 1; again_wait = 5; u8 h[24], b[4] = {16, 0}; ap_top(h, 0xc0, ap_us); ap_send(h, b, 2); stay_free = 1; stay_tick(); stay_say(); printf("  the log: %s\n", lost); if (told || online || again_wait || !strstr((char *)lost, "reason 16")) BAD("nobody was told"); if (air_ready()) BAD("still there"); ap_step = 0; ap_in = 0; if (!wifi_again() || !air_ready()) BAD("not joined again at once"); air_stop(); }
    printf("---- wifi on, in a task\n"); kept_read(); record = 1; ap_step = 0; ap_in = 0; if (!wifi_on() || ap_step != 4) BAD("wifi on"); record = 0; wifi((u8 *)"off"); if (wifi_again()) BAD("joined after wifi off"); wifi_left = 0; ap_step = 0; ap_in = 0; if (!wifi_again() || !air_on) BAD("not by itself"); air_stop();
    { u8 m[32], nm[8]; for (int i = 0; i < 9; i++) { sprintf((char *)nm, "net%d", i); memset(m, i, 32); kept_first(nm, 4, m); } if (kept_there != 8 || kept_find((u8 *)"House", 5) != 8 || kept_find((u8 *)"net8", 4) != 0) BAD("eight"); kept_first((u8 *)"net3", 4, m); if (kept_there != 8 || kept_find((u8 *)"net3", 4) != 0 || kept_find((u8 *)"net8", 4) != 1) BAD("to the front"); kept_write(); kept_read(); if (kept_there != 8 || kept_find((u8 *)"net8", 4) != 1) BAD("read back"); wifi((u8 *)"forget net8"); if (kept_there != 7 || kept_find((u8 *)"net8", 4) != 8) BAD("forget one"); memset(keptf, 7, 32); memcpy(keptf + 32, "Old", 3); kept_n = 35; kept_read(); if (kept_there != 1 || kept_find((u8 *)"Old", 3) != 0 || kept[33] != 7) BAD("the old file"); }
    wifi((u8 *)"kept"); wifi((u8 *)"forget"); if (kept_n) BAD("kept");
    printf("---- the shelf, for Lantern's page WI-FI\n"); {
      #define HOW get64((u64)shelf + SHELF_HOW)
      #define AP ap_step = 0; ap_in = 0
      wifi((u8 *)"state"); if (!shelf || get64((u64)shelf)) BAD("something on an empty shelf"); AP; wifi((u8 *)"look"); u64 n = get64((u64)shelf); if (HOW != 1 || !n || air_on || wf_block) BAD("look: %llu, %llu", HOW, n);
      int at = -1; for (int i = 0; i < n; i++) { u8 *e = shelf_row(i); printf("  %d: %-34s loud %d\n", e[0], e + 2, e[1]); if (!strcmp(e + 2, "House")) at = i; for (int k = 0; k < i; k++) if (!strcmp(shelf_row(k) + 2, e + 2)) BAD("the same name twice"); if (i && shelf_rank(shelf_row(i - 1)) > shelf_rank(e)) BAD("the order"); }
      if (at < 0 || shelf_row(at)[0]) BAD("House: %d", at);
      strcpy(shelf + SHELF_NAME, "House"); strcpy(shelf + SHELF_PASS, "a wrong one"); WRONG = 1; AP; wifi((u8 *)"go"); if (HOW != 2 || air_on || kept_n || shelf[SHELF_PASS]) BAD("a wrong password: %llu", HOW); WRONG = 0;
      strcpy(shelf + SHELF_PASS, "short"); wifi((u8 *)"go"); if (HOW != 2 || shelf[SHELF_PASS]) BAD("short"); wifi((u8 *)"go"); if (HOW != 2) BAD("none");
      strcpy(shelf + SHELF_PASS, "a good password"); AP; wifi((u8 *)"go"); for (int i = 0; i < 70; i++) if (shelf[SHELF_PASS + i]) BAD("the password is still there"); if (HOW != 1 || !air_ready() || !kept_n || shelf_row(0)[0] != 3 || strcmp(shelf_row(0) + 2, "House")) BAD("not joined: %llu %s", HOW, shelf + SHELF_WHY);
      AP; wifi((u8 *)"look"); if (HOW != 1 || !air_ready() || shelf_row(0)[0] != 3 || get64((u64)shelf) != n) BAD("not back after a look");
      wifi((u8 *)"off"); wifi((u8 *)"state"); if (get64((u64)shelf) != 1 || shelf_row(0)[0] != 9) BAD("off"); AP; wifi((u8 *)"go"); if (HOW != 1 || !air_ready()) BAD("the remembered one");
      strcpy(shelf + SHELF_NAME, "Nobody"); strcpy(shelf + SHELF_PASS, "a good password"); AP; wifi((u8 *)"go"); if (HOW != 3 || shelf[SHELF_PASS]) BAD("nobody");
      strcpy(shelf + SHELF_NAME, "House"); wifi((u8 *)"drop"); if (kept_n || kept_there || air_on) BAD("not forgotten"); if (wf_block || card1 != 0x00100000) BAD("not tidy"); }
    printf("%s  (block given back %d times, %llu ms waited)\n", bad ? "FAILED" : "OK: Wi-Fi with the pretend chip", freed, stalls / 1000); return bad > 0; }
'''
src = src.replace("#include <stdlib.h>", "#include <stdlib.h>\n#include <string.h>")
os.makedirs("/tmp/wm", exist_ok=True); open("/tmp/wm/w.c", "w").write(re.sub(r'\bdelete\(', 'delete_(', src))
subprocess.check_call("gcc -g -O1 -w -fno-strict-aliasing -fsanitize=address -o /tmp/wm/w /tmp/wm/w.c", shell=True); raise SystemExit(subprocess.call("ASAN_OPTIONS=detect_leaks=0 /tmp/wm/w", shell=True))
