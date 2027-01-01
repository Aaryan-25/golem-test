# blue_mock.py: drivers/blue.c against a pretend 8087:0a2a, made from what Linux's open driver (btusb.c, btintel.c) expects of the chip. It holds the maker's real files and compares every order with them.
# The chip's news come in pieces of 64 bytes, with news in between that nobody asked for; it also stays silent, refuses, answers wrongly, or disappears.
# It proves that our side is consistent (orders, lengths, the way out of the maker's mode, nothing private in a report), not that the real chip likes it.
import subprocess, os
R = os.path.dirname(os.path.abspath(__file__)) + "/../.."; import sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); import tree; r = tree.read; O = "/tmp/blu/mock"; os.makedirs(O, exist_ok=True)
tools = r("golem/tools.c"); i = tools.index("u64 ask(u64 list"); j = tools.index("\n}", i) + 2; tools = tools[:i] + "u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) { return mock_ask(list, slot, a, b, c, d, e, f); }" + tools[j:]
k = tools.index("u8 *take(u64 size)"); tools = tools[:k] + "u8 *take(u64 n) { return calloc(1, n + 8); }\nvoid give(u8 *p) { free(p); }" + tools[tools.index("\n", tools.index("void give(u8 *p)")):]
k = tools.index("void alarm_clock("); tools = tools[:k] + "u64 dog; void alarm_clock(u64 s) { dog = s; }\n"
enc = r("golem/encryption.c"); net = r("golem/internet.c"); line = lambda n: next(l for l in net.split("\n") if n + "(" in l and l.startswith(("u64", "void")))
sha = "\n".join(line(n) for n in ("u64 big16", "put_big16", "put_big32", "u64 big32")) + "\n" + enc[:enc.index("void sha512_block")] + enc[enc.index("void sha256(u8 *to"):enc.index("void sha384(")]
src = r'''#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64; typedef unsigned char u8;
u64 mock_ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f);
u64 record, quiet, token_shown, file_size, answer_size, now; u8 *answer; u8 name_usb[16] = "the usb face";
u64 left32(u64 x, u64 n) { return ((x << n) | ((x & 0xffffffff) >> (32 - n))) & 0xffffffff; }
''' + tools.replace("typedef unsigned", "//") + r'''
char said[20000]; void show(u8 *t) { strcat(said, (char *)t); printf("%s", (char *)t); } void show_line(u8 *t) { show(t); show((u8 *)"\n"); } void show_number(u64 n) { char t[30]; sprintf(t, "%llu", n); show((u8 *)t); } void show_hex(u64 n, u64 d) { char t[30]; sprintf(t, "%0*llx", (int)d, n); show((u8 *)t); }
void pause(u64 t) { now += t; } u64 rings; void alarm_set(u64 t) { rings = now + t; } u64 alarm_rang() { return now >= rings; }
int bad; 
#define BAD(...) do { printf("!! " __VA_ARGS__); printf("\n"); bad++; } while (0)
int noted, on_drive, fetched, net_ok = 1, net_wrong; char DRV[] = "REPO/drivers/";
u8 *slurp(char *n) { char t[500]; sprintf(t, "%s%s", DRV, n); FILE *f = fopen(t, "rb"); if (!f) return 0; u8 *p = calloc(1, 100000); file_size = fread(p, 1, 99000, f); fclose(f); return p; }
void make_folder(u8 *n) { } u64 exists(u8 *n) { return noted; } u64 delete_(u8 *n) { noted = 0; return 1; }
u64 write_file(u8 *n, u8 *p, u64 m) { if (strstr((char *)n, "trying")) noted = 1; else { if (strncmp((char *)n, "drivers\\ibt", 11)) BAD("writes %s", n); on_drive = 1; } return 1; }
u8 *read_file(u8 *n) { file_size = 0; return on_drive ? slurp((char *)n + 8) : 0; }
u8 *golem_repo() { return 0; }
u64 github(u8 *w, u8 *repo, u8 *path, u8 *kind, u8 *s, u64 n) { char t[300]; if (strcmp((char *)kind, ".raw") || strncmp((char *)path, "drivers/", 8) || !strstr((char *)path, "?ref=main")) BAD("fetches %s", path); fetched++; if (!net_ok) return 0; strcpy(t, (char *)path + 8); *strchr(t, '?') = 0; answer = slurp(t); answer_size = file_size; if (!answer) BAD("no file %s", t); if (net_wrong) answer[50] ^= 1; return 1; }
''' + sha + r("drivers/blue.c") + r'''
// ---- the pretend chip
u8 q[400][64]; int qn[400], q_in, q_out; int mode, patched, sent, orders, last_out, in_file, SILENT, REFUSE, WRONG, GONE, LOSE_ENTER; u8 ver[10]; u8 *file; u64 file_n, file_at; int inquiry, low, low_said, stray; u64 when; char *names[200];
void piece(u8 *p, int n) { if (q_in - q_out >= 399) { BAD("queue"); return; } memcpy(q[q_in % 400], p, n); qn[q_in++ % 400] = n; }
void news(int kind, void *d, int n) { u8 t[300]; t[0] = kind; t[1] = n; memcpy(t + 2, d, n); for (int at = 0; at < n + 2; at += 64) piece(t + at, n + 2 - at > 64 ? 64 : n + 2 - at); if ((n + 2) % 64 == 0) piece(t, 0); }
void done(int op, void *d, int n) { u8 t[300]; if (stray) { news(0x13, "\x01\x01\x00\x01\x00", 5); news(0x0e, "\x01\x00\x00", 3); news(0xff, "\x77", 1); } t[0] = 1; t[1] = op; t[2] = op >> 8; memcpy(t + 3, d, n); news(14, t, n + 3); }
void begun(int op) { u8 t[4] = {0, 1, op, op >> 8}; news(15, t, 4); }
u8 HEAD[6] = {1, 2, 3, 0x44, 0x55, 0x66}, PHONE[6] = {9, 8, 7, 0xaa, 0xbb, 0xcc}, OLD[6] = {5, 5, 5, 5, 5, 5}, TAG[6] = {7, 7, 7, 7, 7, 7}, BAND[6] = {8, 8, 8, 8, 8, 8};
u64 control(u64 face, u64 req, u64 way, u64 most, u64 data, u64 n, u64 st, u64 x, u64 y, u64 z) {
    u8 *r = (u8 *)req, *p = (u8 *)data; if (GONE) BAD("used after it went"); if (r[0] != 0x20 || r[1] || get32(req + 2) || get16(req + 6) != n || way != 1 || !most || most > 2000 || n != p[2] + 3) BAD("wrong request");
    int op = get16(data), k = p[2]; p += 3; sent++;
    if (op == SILENT) return 0;
    if (op == 0xfc11 && !(mode && file_at && file_at < file_n && file[file_at] == 1 && get16((u64)file + file_at + 1) == 0xfc11)) {
        if (k != 2) BAD("mode"); if (p[0]) { if (p[1]) BAD("in"); mode = 1; file_at = 0; if (LOSE_ENTER) return 0; }
        else { last_out = p[1]; mode = 0; if (p[1] == 2) { if (file_at != file_n) BAD("activated, but not the whole file came"); ver[9] = patched = 0x43; } }
        done(op, "", 1); return 0; }
    if (mode || op >= 0xfc00 && op != 0xfc05 && op != 0xfc52) {      // now the maker's file, order by order
        if (!mode) BAD("maker's order %x outside its mode", op); u8 *f = file + file_at; orders++;
        if (f[0] != 1 || memcmp(f + 1, p - 3, k + 3)) { BAD("order %d isn't the file's", orders); return 0; }
        file_at += 4 + k; int hit = orders == 20;
        while (file_at < file_n && file[file_at] == 2) { f = file + file_at + 1; file_at += 3 + f[1]; u8 t[300]; memcpy(t, f + 2, f[1]);
            if (hit && REFUSE) t[3] = 0x12; if (hit && WRONG) t[0] = 9; if (hit && GONE == 0 && WRONG == 2) { GONE = 1; return 0; }
            if (stray) news(0x13, "\x01\x01\x00\x01\x00", 5); news(f[0], t, f[1]); }
        return 0; }
    if (op == 0x0c03) { if (k) BAD("reset"); inquiry = low = 0; done(op, "", 1); }
    else if (op == 0xfc05) { if (k) BAD("version"); done(op, ver, 10); }
    else if (op == 0xfc52) { if (k != 8 || memcmp(p, "\x87\x0c\0\0\0\0\0\0", 8)) BAD("mask"); done(op, "", 1); }
    else if (op == 0x1001) done(op, "\0\x08\x10\x00\x08\x02\x00\x10\x00", 9);
    else if (op == 0x1009) done(op, "\0\x31\x32\x33\xc3\xb2\xa1", 7);
    else if (op == 0x0c01) { if (k != 8 || memcmp(p, "\xff\xff\xfb\xff\x07\xf8\xbf\x3d", 8)) BAD("event mask"); done(op, "", 1); }
    else if (op == 0x0c45) { if (k != 1 || *p != 2) BAD("inquiry mode"); done(op, "", 1); }
    else if (op == 0x0c6d) { if (k != 2) BAD("le host"); done(op, "", 1); }
    else if (op == 0x0401) { if (k != 5 || memcmp(p, "\x33\x8b\x9e\x08\0", 5)) BAD("inquiry"); begun(op); inquiry = 1; when = now + 10240;
        u8 t[260] = {1}; memcpy(t + 1, HEAD, 6); t[7] = 1; memcpy(t + 9, "\x04\x04\x24", 3); t[14] = 256 - 48; memcpy(t + 15, "\x03\x03\x0b\x11\x0b\x09My Headset\x00", 17); news(0x2f, t, 255); news(0x2f, t, 255);
        u8 b[30] = {1}; memcpy(b + 1, PHONE, 6); b[7] = 1; memcpy(b + 9, "\x0c\x02\x5a", 3); b[12] = 0x34; b[13] = 0x12; b[14] = 256 - 70; news(0x22, b, 15);
        u8 c[30] = {1}; memcpy(c + 1, OLD, 6); c[7] = 2; memcpy(c + 10, "\x0c\x01\x00", 3); c[13] = 0x78; c[14] = 0x56; news(2, c, 15); }
    else if (op == 0x0419) { if (k != 10) BAD("name"); begun(op); u8 t[255] = {0}; memcpy(t + 1, p, 6);
        if (!memcmp(p, PHONE, 6)) { if (memcmp(p + 6, "\x01\0\x34\x92", 4)) BAD("how to call"); strcpy((char *)t + 7, "Private Phone"); news(7, t, 255); }
        else if (memcmp(p, OLD, 6) || memcmp(p + 6, "\x02\0\x78\xd6", 4)) BAD("asks the wrong one"); }      // the old one has gone: silence
    else if (op == 0x041a) { if (k != 6 || memcmp(p, OLD, 6)) BAD("cancel"); done(op, "\0\5\5\5\5\5\5", 7); }
    else if (op == 0x0402) { inquiry = 0; done(op, "", 1); }
    else if (op == 0x200b) { if (k != 7) BAD("low"); done(op, "", 1); }
    else if (op == 0x200c) { if (k != 2) BAD("low"); done(op, "", 1); low = p[0]; if (low) { u8 t[60] = {2, 2, 0, 1}; memcpy(t + 4, TAG, 6); t[10] = 3; memcpy(t + 11, "\x02\x01\x06", 3); t[14] = 256 - 90; t[15] = 4; t[16] = 1; memcpy(t + 17, BAND, 6); t[23] = 6; memcpy(t + 24, "\x05\x09" "Band", 6); t[30] = 256 - 60; news(0x3e, t, 31); u8 broken[12] = {2, 1, 0, 0, 1, 2, 3, 4, 5, 6, 200, 1}; news(0x3e, broken, 12); } }
    else BAD("unknown order %x", op);
    return 0; }
u64 face0[20], face1[20], phone[20]; u64 FACES;
u64 mock_ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) {
    if (list == boot) {
        if (slot == 312) { if (!FACES) return 14; u64 *h = calloc(4, 8); h[0] = 101; h[1] = 102; h[2] = 103; *(u64 *)d = 3; *(u64 *)e = (u64)h; return 0; }
        if (slot == 152) { if (GONE && a != 101) return 14; *(u64 *)c = (u64)(a == 101 ? phone : a == 102 ? face1 : face0); return 0; }
        BAD("firmware %llu", slot); return 1; }
    if (a != list) BAD("face"); int who = list == (u64)face0 ? 0 : list == (u64)face1 ? 1 : 2;
    if (slot == 48) { memset((u8 *)b, 0, 18); put32(b + 8, who == 2 ? 0x12345678 : 0x0a2a8087); return 0; }
    if (slot == 64) { u8 t[9] = {9, 4, who == 1, 0, who ? 2 : 3, 0xe0, 1, who == 2 ? 3 : 1}; memcpy((u8 *)b, t, 9); return 0; }
    if (who) BAD("talks to another face");
    if (slot == 72) { u8 t[3][7] = {{7, 5, 0x02, 2, 64, 0, 0}, {7, 5, 0x81, 3, 64, 0, 1}, {7, 5, 0x82, 2, 64, 0, 0}}; memcpy((u8 *)c, t[b], 7); return 0; }
    if (slot == 24) { if (GONE) BAD("used after it went"); if (b != 0x81 || *(u64 *)d != 64 || !e || e > 1000) BAD("the pipe for news: %llx %llu %llu", b, *(u64 *)d, e);
        if (inquiry && now >= when) { inquiry = 0; news(1, "", 1); }
        if (q_in == q_out) { now += e; return 0x8000000000000012; } now += 1; int n = qn[q_out % 400]; memcpy((u8 *)c, q[q_out++ % 400], n); *(u64 *)d = n; return 0; }
    BAD("slot %llu", slot); return 1; }
void set(char *name, char *v) { memcpy(ver, v, 10); free(file); file = slurp(name); file_n = file_size; file_at = q_in = q_out = mode = patched = sent = orders = in_file = SILENT = REFUSE = WRONG = GONE = LOSE_ENTER = inquiry = low = 0; last_out = -1; on_drive = fetched = net_wrong = 0; net_ok = 1; stray = 1; bl_have = 0; record = 0; noted = 0; FACES = 1; dog = 99; }
void go(char *what, char *words, int out, char *has) { printf("---- %s: blue %s\n", what, words); said[0] = 0; u64 t = now; blue((u8 *)words); if (mode && !GONE) BAD("left in the maker's mode"); if (last_out != out) BAD("way out %d, not %d", last_out, out); if (noted) BAD("the note stays"); if (dog && !(record && dog == 1800)) BAD("the alarm clock runs on"); if (!strstr(said, has)) BAD("it doesn't say: %s", has); if (low) BAD("still listening"); if (now - t > 120000) BAD("too long"); printf("  (%llu ms, %d orders)\n", now - t, sent); }
#define A "ibt-hw-37.8.10-fw-22.50.19.14.f.bseq"
#define VA "\0\x37\x08\x10\x22\x50\x19\x14\x0f\0"
int main() { setvbuf(stdout, 0, _IONBF, 0); boot = 77; face0[0] = (u64)control;
    set(A, VA); go("only looking", "", -1, "a1:b2:c3:33:32:31"); if (orders || fetched) BAD("it did more than look");
    set(A, VA); record = 1; go("in a report", "", -1, "a1:b2:c3:--:--:--");
    set(A, VA); go("the Dell's likely version", "start", 2, "repairs 43"); if (orders != 189 || fetched != 1 || !on_drive) BAD("%d orders", orders); go("again", "start", 2, "already"); if (orders != 189) BAD("twice");
    set("ibt-hw-37.8.10-fw-1.10.3.11.e.bseq", "\0\x37\x08\x10\x01\x10\x03\x11\x0e\0"); on_drive = 1; go("an older version, file on the pendrive", "start", 2, "repairs 43"); if (orders != 159 || fetched) BAD("%d orders", orders);
    set("ibt-hw-37.8.10-fw-1.10.2.27.d.bseq", "\0\x37\x08\x10\x01\x10\x02\x27\x0d\0"); go("the oldest", "start", 2, "repairs 43"); if (orders != 128) BAD("%d orders", orders);
    set("ibt-hw-37.8.bseq", "\0\x37\x08\x10\x33\x10\x02\x27\x0d\0"); go("an unknown version", "start", 0, "only a setting"); if (orders != 1) BAD("%d orders", orders);
    set(A, "\0\x37\x07\x10\x33\x10\x02\x27\x0d\0"); go("other hardware", "start", -1, "without repairs");
    set(A, "\0\x36\x07\x10\x33\x10\x02\x27\x0d\0"); go("another family", "start", -1, "isn't the kind");
    set(A, VA); net_ok = 0; go("no internet", "start", -1, "couldn't be fetched");
    set(A, VA); net_wrong = 1; go("a wrong file", "start", -1, "isn't Intel's file"); if (on_drive) BAD("kept");
    set(A, VA); REFUSE = 1; go("it refuses a repair", "start", 1, "the chip said 12");
    set(A, VA); WRONG = 1; go("a wrong answer", "start", 1, "isn't the one in the file");
    set(A, VA); LOSE_ENTER = 1; go("the answer to going in is lost", "start", 1, "not taken");
    set(A, VA); SILENT = 0xfc8b; go("it falls silent in the middle", "start", 1, "no answer came");
    set(A, VA); SILENT = 0x0c03; go("it says nothing at all", "", -1, "no answer came");
    set(A, VA); WRONG = 2; go("it disappears in the middle", "start", -1, "gone from the USB");
    set(A, VA); FACES = 0; dog = 0; go("no USB", "", -1, "no USB devices");
    set(A, VA); noted = 1; said[0] = 0; blue((u8 *)"start"); if (sent || !strstr(said, "blue again")) BAD("the note is ignored"); blue((u8 *)"again"); if (noted) BAD("again");
    set(A, VA); go("who is around", "list", 2, "My Headset"); if (bl_many != 5 || !strstr(said, "headphones with microphone") || !strstr(said, "Private Phone") || !strstr(said, "laptop") || !strstr(said, "Band") || !strstr(said, "1 low-energy")) BAD("somebody is missing (%llu)", bl_many);
    set(A, VA); record = 1; go("who is around, in a report", "list", 2, "name left out"); if (strstr(said, "Headset") || strstr(said, "Private") || strstr(said, "Band") || strstr(said, "03:02:01") || strstr(said, "05:05:05:05") || strstr(said, "33:32:31")) BAD("something private in the report");
    set(A, VA); SILENT = 0x0401; go("nobody hears the call", "list", 2, "no answer came");
    printf("%s\n", bad ? "FAILED" : "OK: Bluetooth with the pretend chip"); return bad > 0; }
'''
src = src.replace("REPO", R).replace("delete(bl_note())", "delete_(bl_note())")
open(O + "/b.c", "w").write(src); subprocess.check_call(["gcc", "-g", "-O1", "-w", "-fno-strict-aliasing", "-fsanitize=address,undefined", "-fno-sanitize=alignment", "-o", O + "/b", O + "/b.c"])
raise SystemExit(subprocess.call([O + "/b"], env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0")))
