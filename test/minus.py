# minus.py: does a sum anywhere go below zero without anybody wanting it? (R5 of notes/EYE-REPORT.md)
#   python3 test/minus.py IMAGE          about 6 minutes: all commands, and a walk through the pages, on a pretend PC. ROOMS=1 with it: Mantle's rooms too (Bochs, 2 more).
# Golem's numbers are never negative: 40 - 56 becomes a huge number. That crashed Eye's page FILES on a small screen, and only that one time it was seen.
# So here all six programs are built by clang with its own check after every minus, and each place that goes below zero is told, once.
# On purpose it happens in pictures (a way to the left is a number below zero; tools like size_, less and below know that): those scripts are in FREE. Everywhere else a place has to be
# in KNOWN, with the reason. What isn't there is a mistake, or a reason nobody has written down yet.
# Only for tests: what goes to the Dell has no such checks, so it costs nothing there, and nothing can stop because of them.
import os, re, shutil, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); R = HERE + "/.."; sys.path.insert(0, R + "/builder"); sys.path.insert(0, HERE); import pack
P = "golem needle lantern eye spider mantle".split()
FREE = ("lantern/look/", "lantern/avatar/", "lantern/eye/", "eye/look/", "eye/draw.c", "spider/", "needle/compiler/")
KNOWN = {"lantern/menu/place.c": ("u64 da = 7 - a;", "u64 db = 7 - b;"),              # the line after it turns it round if a is bigger
    "needle/menu/board.c": ("size_(a - 15) + size_(b - 15)",)}                       # size_ knows numbers below zero
# Mantle's time may stand still, be moved, or come from a save that somebody made wrong on purpose: there "below zero" is a question, and >> 63 answers it.
KNOWN.update({"mantle/chips/chips.c": ("chip(C_TICKS) - ticks()", "(now - until) >> 63"), "mantle/chips/calendar.c": ("u64 gone = room_ticks() - clk(K_AT);", "u64 far = clk(K_NEXT) - room_ticks();"),
    "mantle/chips/clock.c": ("u64 gone = room_ticks() - clk(K_AT);", "((now - next) / one + 1)", "u64 by = t - clk(K_SECONDS);"), "mantle/chips/numbers.c": ("+ v - is)",),      # the room sets its own count of ticks
    "mantle/web/log.c": ("return (a - b) & 0xffffffff;",),                       # TCP's numbers go round
    "mantle/walls/attack.c": ("p = p - 1 - roll(4096);",), "mantle/trials/nasty.c": ("- roll(3) * roll(100)",)})      # nasty on purpose
KNOWN["mantle/walls/second.c"] = ("put32(at + 1, second_at + BRIDGE_CARRY - at - 5);",)      # how far a call jumps: backwards here, and then the distance is below zero (Golem 79 has it since half A)
# What clang calls after such a minus. It tells program, line, column and the two numbers, through a door that only a pretend PC has.
SAYS = """
typedef struct { const char *file; unsigned line, col; void *type; } minus_at; static unsigned char minus_seen[1000000];
static void minus_put(char c) { unsigned char x = 32; do { if (%s == 0x3f8) __asm__ volatile("inb %%%%dx, %%%%al" : "=a"(x) : "d"(0x3fd)); } while (!(x & 32)); __asm__ volatile("outb %%%%al, %%%%dx" :: "a"(c), "d"(%s)); }
static void minus_number(unsigned long long n) { char t[24]; int i = 0; do { t[i++] = '0' + n %% 10; n /= 10; } while (n); while (i) minus_put(t[--i]); minus_put(' '); }
__attribute__((no_sanitize("unsigned-integer-overflow"))) void __ubsan_handle_sub_overflow(minus_at *w, unsigned long long a, unsigned long long b)
{ unsigned k = w->line * 160 + w->col; const char *f = w->file; while (*f) f++; if (f[-3] != '%s' || w->line >= 50000 || minus_seen[k / 8] >> (k %% 8) & 1) return; minus_seen[k / 8] |= 1 << k %% 8; for (const char *t = "\\nMINUS %s "; *t; t++) minus_put(*t);
  minus_number(w->line); minus_number(w->col); minus_number(a); minus_number(b); minus_put('\\n'); }
void __ubsan_handle_add_overflow(void *d, void *a, void *b) {} void __ubsan_handle_mul_overflow(void *d, void *a, void *b) {} void __ubsan_handle_negate_overflow(void *d, void *a) {}
"""
FLAGS = "-target x86_64-unknown-windows -std=gnu11 -O1 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -mno-sse -w -fsanitize=unsigned-integer-overflow".split()
def says(port, letter, who): return SAYS % (port, port, letter, who)      # letter: the third from the end of the file's name, so a test's own code isn't told
def whole(who): return pack.pack(R, who + ".c")
def image(img, to):                                       # the same pendrive, with programs that check
    shutil.copy(img, to); W = tempfile.mkdtemp(); env = dict(os.environ, MTOOLS_SKIP_CHECK="1")
    for w in P:
        t = whole(w); open(W + "/p.c", "w").write(t.split("\n" + pack.MARK + "needle/own/")[0] + "\n#line 1000000\n" + says("0xe9", "p", w))
        subprocess.check_call(["clang", *FLAGS, "-c", W + "/p.c", "-o", W + "/p.obj"])
        subprocess.check_call(["lld-link", "-subsystem:efi_application", "-entry:efi_main", "-nodefaultlib", "-timestamp:0", "-out:" + W + "/p", W + "/p.obj"])
        p = open(W + "/p", "rb").read(); c = t.encode(); b = p + c + b"GOLEMEND" + struct.pack("<QQ", len(p), len(c)); h = 0xcbf29ce484222325
        for x in b: h = (h ^ x) * 0x100000001b3 & (1 << 64) - 1
        open(W + "/p.efi", "wb").write(b + struct.pack("<Q", h))
        subprocess.check_call(["mcopy", "-o", "-i", to + "@@1M", W + "/p.efi", "::/EFI/BOOT/BOOTX64.EFI" if w == "golem" else "::/%s/newest.efi" % w], env=env)
    shutil.rmtree(W)
def places(said):                                         # what was told -> {(script, the line's words): (line, numbers)}, without  0 - x,  which only turns a number round
    out = {}; lines = {}
    for w, line, col, a, b in re.findall(r"MINUS (\w+) (\d+) (\d+) (\d+) (\d+) ", said):
        t = lines.setdefault(w, whole(w).split("\n")); at = int(line) - 1; s = at
        while not t[s].startswith(pack.MARK): s -= 1
        if re.search(r"(?<![\w.\])])0$", t[at][:int(col) - 1].rstrip()): continue
        out.setdefault((t[s][len(pack.MARK):], t[at].strip()), (at - s, a, b))
    return out
WALK = """w:55 t:needle k:ret w:4 t:info k:ret w:3 k:esc w:2 k:esc w:3 t:eye k:ret w:9 k:down k:down w:2 k:tab w:3 t:read w:3 k:down k:right w:2 k:ctrl-r w:2 t:abc w:1 k:esc w:2 k:tab w:4 k:down w:2 k:right k:down k:down w:2 k:esc k:esc w:3
 t:files k:ret w:4 k:down k:right k:down k:pgdn w:2 k:pgup w:1 k:esc w:3 t:settings k:ret w:3 k:e k:down k:right k:left w:2 k:e k:down k:right k:left w:1 k:e k:e k:e k:e w:1 k:esc w:2 t:spider k:ret w:14 k:esc w:3 t:guide k:ret w:5 k:tab k:tab k:ret w:2 k:pgdn k:pgdn
 k:end w:1 k:home t:wifi w:2 k:esc w:1 k:esc w:2 t:health k:ret w:12 k:down k:tab w:2 k:esc w:3 k:down k:down k:down k:ret w:3 k:esc w:2 t:log k:ret w:3 k:esc w:2 k:esc w:2
 t:needle k:ret w:3 t:edit k:spc t:one.txt k:ret w:3 t:hello k:ret t:world k:up k:up k:home k:backspace k:left k:left k:pgup k:delete k:ctrl-f w:1 t:wor k:ret w:1 k:esc k:ctrl-z k:ctrl-z k:ctrl-z k:ctrl-z w:1 k:ctrl-y k:ctrl-a w:1 k:ctrl-x k:ctrl-v k:ctrl-v k:ctrl-s w:2 k:ctrl-e w:3 k:down k:right k:down w:1
 k:esc w:1 k:esc w:3 t:crt k:ret w:3 t:date k:ret w:2 k:esc w:4""".split()
def main(img):
    W = tempfile.mkdtemp(); image(img, W + "/i.img"); said = ""
    for how in (["every.py", W + "/i.img"], ["look.py", W + "/i.img"] + WALK):
        # (every.py's own answers don't count here: a checked PC is slow)
        subprocess.run([sys.executable, HERE + "/" + how[0]] + how[1:], env=dict(os.environ, EXTRA="-debugcon file:" + W + "/said"), stdout=subprocess.DEVNULL); said += open(W + "/said", errors="replace").read()
    if os.environ.get("ROOMS"):
        for more in ({}, {"ATTACK": "5", "ROOMS": "60"}, {"ATTACK": "5", "WHAT": "1", "ROOMS": "60"}, {"ATTACK": "5", "WHAT": "2", "ROOMS": "60"}, {"ATTACK": "5", "WHAT": "3"}, {"ATTACK": "1", "WHAT": "11"}, {"NET": "2", "ROOMS": "3000"}):
            env = {k: v for k, v in os.environ.items() if k != "ROOMS"}
            t = subprocess.run(["bash", HERE + "/rooms/run.sh", "400"], env=dict(env, MINUS="1", LC_ALL="C", LC_CTYPE="C", **more), capture_output=True, text=True, errors="replace").stdout; assert re.search("^OK: ", t, re.M), t[-500:]; said += t
    if os.environ.get("SAID"): shutil.copy(W + "/said", os.environ["SAID"])
    shutil.rmtree(W); all_ = places(said); bad = 0; assert len(all_) > 40, "nothing was told: did the pretend PC start?"
    for (f, t), (line, a, b) in sorted(all_.items()):
        if f.startswith(FREE) or any(k in t for k in KNOWN.get(f, ())): continue
        bad += 1; print("BELOW ZERO: %s, line %d: %s - %s\n    %s" % (f, line, a, b, t))
    print("OK: below zero only where it's meant (%d places)" % len(all_) if not bad else "%d places to look at" % bad); return bad
if __name__ == "__main__":
    if sys.argv[1] == "--says": print(says("0x3f8", "l", "mantle"))      # (for test/rooms/run.sh)
    else: raise SystemExit(main(sys.argv[1]) != 0)
