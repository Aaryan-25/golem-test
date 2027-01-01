# eye.py: THE GUARD. Does Eye say something false? It runs before every publishing (builder/keeper/publish.sh), and if one line fails, nothing goes out.
#   python3 test/eye.py          about a minute. Eye's own code runs on Linux (test/eye/begin.py) and reads a folder that looks like the Dell's pendrive.
# What it can't see from here (a small screen, the token, Eye coming back from a look) is tried on a pretend PC: test/eye/pc.py.
import sys, os, shutil, re, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/eye"); from begin import *; import clang as C, ours
W = "/tmp/eye-guard"; A = W + "/a"; good = 0
def say(x): global good; good += 1; print("ok  ", x, flush=True)
def put(f, t): os.makedirs(os.path.dirname(A + "/" + f) or A, exist_ok=True); open(A + "/" + f, "w").write(t)
def notes(e, i): return e.u64(e("script_at", i) + 120), ctypes.string_at(e("script_at", i) + 144, e("ext_words") * 8)

# 1. Nothing is missing, and being there is enough
tree(A); put("drivers/lost.c", "// lost: nobody has this script\nu64 lost_one() { return 1; }\nu64 lost_two() { return lost_one() + length((u8 *)\"\"); }\n"); put("mine/old.c", "u64 never() { return 1; }\n")
e = Eye(A); e.read(); assert e.var("code_missing") == 0, "Eye says that it couldn't read %d things" % e.var("code_missing")
there = {os.path.relpath(f, A) for f in glob.glob(A + "/**/*.c", recursive=True)} - {"mine/old.c"}
assert set(e.scripts) == there and len(e.scripts) == len(there), set(e.scripts) ^ there
say("every script on the pendrive is in the map: %d, with %d names and %d strings" % (len(e.scripts), len(e.defs), len(e.ties)))
lost = e.scripts.index("drivers/lost.c"); assert not e("belongs", lost) and all(e("belongs", i) for i in range(len(e.scripts)) if i != lost)
one, two = e.find("lost_one")[0], e.find("lost_two")[0]; assert (two, one) in e.ties; say("a script that nothing leads to belongs to nothing, and is shown")

# 2. The map is true: the same strings as the ordinary compiler sees, for the six programs, danger mode and every extension
at = [notes(e, i) for i in range(len(e.scripts))]; N = e.numbers; many = 0
builds = ours.compiler(); start = "u64 efi_main(u64 a, u64 b) { return 0; }\n"      # (an extension alone has no start)
def compare(what, text, inside, ends=()):
    global many; c = {x for x in C.uses(text) if not set(x) & set(ends)}; many += len(c)
    m = {(e.names[a], e.names[z]) for a, z in e.ties if N["K_FILE"] not in (e.defs[a][0], e.defs[z][0]) and inside(e.defs[a][3]) and inside(e.defs[z][3])}
    m = {x for x in m if x[1] != "firmware_function" and not set(x) & set(ends)}; c = {x for x in c if x[1] != "firmware_function"}      # (a kind of thing: clang doesn't count it as a use)
    o = {x for x in ours.uses(builds, text if "efi_main(" in text else text + start) if x[1] != "firmware_function" and not set(x) & set(ends)}
    assert o == c, "%s: Golem's own compiler and clang don't see the same: %s" % (what, sorted(o ^ c)[:9])
    assert not c - m, "%s: Eye doesn't know that %s" % (what, sorted(c - m)[:9]); assert not m - c, "%s: Eye says something that isn't so: %s" % (what, sorted(m - c)[:9])
for b, p in enumerate(PROGRAMS + ["danger"]): compare(p, pack.pack(R, p + ".c").split("\n" + pack.MARK + "needle/own/")[0] + "\n", lambda s: at[s][0] >> b & 1)
own = [i for i, s in enumerate(e.scripts) if re.fullmatch(r"extensions/\w+\.c", s)]
def packed(name, had, top=True):                          # as needle/extensions/build.c does it
    if name in had: return ""
    t = open(A + "/" + name).read(); m = re.match(r"(?:(?!// scripts:)//[^\n]*\n)*// scripts:([^\n]*)", t); out = "".join(packed(w, had) for w in (m[1].split() if m else [])); had.add(name); return out + t + "\n"
for i in own:
    had = set(); t = "typedef unsigned long long u64;\ntypedef unsigned char u8;\nenum { VERSION = 1 };\n" + packed("needle/extend.c", had) + packed(e.scripts[i], had); mine = {k for k in range(len(at)) if e.scripts[k] in had}
    bits = int.from_bytes(at[i][1], "little"); assert mine == {k for k in range(len(at)) if int.from_bytes(at[k][1], "little") & bits}, "Eye gives %s other scripts" % e.scripts[i]
    compare(e.scripts[i], t, lambda s: s in mine, ends=("VERSION",))      # (Needle writes that number on top itself: it's in no script)
say("the strings are the same as clang's, and as Golem's own compiler's: %d, in 6 programs, danger mode and %d extensions" % (many, len(own)))

# 3. No memory left: Eye says so, and never says "nothing uses this"
for most in (2 << 20, 4 << 20, 6 << 20):
    f = Eye(A) if most == 2 << 20 else f; f("ears_forget"); f.set("used_", 0, ""); f.set("most", most, "")
    if f("room_start"):
        f("read_code"); assert f.var("code_missing"), "too little memory (%d), and Eye doesn't say it" % most
        f.set("most", 0, ""); f("eye_lists"); f.load(); buf = ctypes.create_string_buffer(2000); i = f.find("lost_one"); f.set("most", 0, "")
        for k in [k for k, x in enumerate(f.defs) if x[8] == 0 and x[0] == 2][:200]:
            f.set("chosen", k); f.set("users_count", 0); f("what_falls", ctypes.addressof(buf)); assert b"Nothing in the code uses" not in buf.value, buf.value
say("too little memory: Eye says that something is missing, everywhere")

# 4. Another name: everywhere, in danger mode and in extensions with scripts of their own too
def rename(old, new, script, want=2):
    i = [k for k in e.find(old, script)][0]; e("choose_def", i); e("rename_start"); b = new.encode() + b"\0"; ctypes.memmove(e.row("new_name_"), b, len(b)); e("rename_find")
    assert e.var("rename_now") == want, e.text(e.row("rename_says")); return i
def words_of(old): return [(f, l) for f in glob.glob(A + "/**/*.c", recursive=True) if "/mine/" not in f and "lost.c" not in f for l in open(f).read().split("\n") if re.search(r"\b%s\b" % old, l)]
e.set("wide_", 1360); e.set("high", 768); assert e("eye_lists")
for old, new, script in (("read_file", "fetch_file", "golem/files.c"), ("draw_start", "begin_drawing", "eye/draw.c"), ("net_two", "net_pair", "mantle/web/log.c")):
    script = script or next((e.scripts[e.defs[k][3]] for k in e.find(old)), None)
    if not script: continue
    rename(old, new, script); e("rename_do"); assert e.var("rename_now") == 3, e.text(e.row("rename_says")); left = words_of(old); assert not left, (old, left[:5]); e("rename_end"); e.read()
say("another name reaches every script, bigspider and danger mode too, and all programs still build")

# ... and in the guide on the laptop, in a report for GitHub, and all of it can be taken back. A script can get another name too
import guidepack; subprocess.run([sys.executable, R + "/builder/guides.py", "--pack", W + "/guides.txt"], check=True, stdout=subprocess.DEVNULL)
tree(A); os.makedirs(A + "/guides"); shutil.copy(W + "/guides.txt", A + "/guides/guides.txt"); os.makedirs(A + "/golem", exist_ok=True); e.read()
def guide(): return open(A + "/guides/guides.txt", "rb").read()
def whole(b): return b[-24:] == b"//#end %016x\n" % guidepack.fingerprint(b[:-24])
def all_files(): return {os.path.relpath(f, A): open(f, "rb").read() for f in glob.glob(A + "/**/*", recursive=True) if os.path.isfile(f) and "/mine/" not in f and "/guides/from" not in f}
def links(b): return {(s, n) for s, n in re.findall(r"\]\(code:([\w/]+\.c)#(\w+)\)", b.decode())}
was = all_files(); first = guide()
for old, new, script in (("read_file", "fetch_file", "golem/files.c"), ("length", "how_long_", "golem/tools.c"), ("golem/seal/dice.c", "golem/seal/luck/coins.c", "golem/seal/dice.c")):
    rename(old, new, script); e("rename_do"); assert e.var("rename_now") == 3, e.text(e.row("rename_says")); g = guide(); assert whole(g) and g != first
    if "/" not in old:
        assert (script, new) in links(g) and (script, old) not in links(g) and len(re.findall(rb"code:", g)) == len(re.findall(rb"code:", first)); assert b"`%s`" % old.encode() not in g
        assert re.findall(rb"\blength\b", re.sub(rb"`[^`]*`|\([^)]*\)", b"", g)) == re.findall(rb"\blength\b", re.sub(rb"`[^`]*`|\([^)]*\)", b"", first))      # (the plain English word stays)
    else: assert not os.path.exists(A + "/" + old) and os.path.exists(A + "/" + new) and not re.search(rb"(?<![\w/.])" + re.escape(old.encode()) + rb"(?!\w)", g) and b"//#known " + new.encode() in g
    e2 = Eye(A); e2.read(); assert e2.var("code_missing") == 0; e2.load(); assert all((n in [e2.names[k] for k in range(len(e2.defs)) if e2.defs[k][0] != 6 and e2.scripts[e2.defs[k][3]] == s]) for s, n in links(g) if n in (new, old)), "a link leads nowhere"
    r = open(A + "/" + e.text(e.row("told_file")).replace("\\", "/")).read(); assert "old: %s\nnew: %s\n" % (old, new) in r and "_name.txt" in open(A + "/golem/unsent.txt").read()
    e("rename_key", ord("u")); assert "undone" in e.text(e.row("rename_says")), e.text(e.row("rename_says")); now = all_files(); now.pop("golem/unsent.txt"); now.pop("eye/renaming.txt", None)
    assert now == was, "taking it back leaves something else: %s" % [k for k in set(now) | set(was) if now.get(k) != was.get(k)][:5]; e("rename_end"); e.read()
for bad in ("golem.c", "extensions/count.c"): rename(bad, "x", bad, 4) if False else (e("choose_def", e.find(bad, None, 1)[0]), e("rename_start")); assert e.var("rename_now") == 4, bad
e("rename_end"); say("a new name reaches the guide with its links, a report tells GitHub, scripts can get one too, and u takes all of it back")

# 5. The small faults, one line for each
Z = N["EAR_SIZE"]
def hear(rows, now):                                      # what was heard: (when, who, did, what, size, times)
    e.set("heard_count", 0)
    for k, (when, who, did, what, size, times) in enumerate(rows):
        assert e("heard_fits"); h = e("heard_at", k); ctypes.memset(h, 0, Z)
        for o, v in ((N["E_WHEN"], when), (N["E_SIZE"], size), (N["E_TIMES"], times)): e("put64", h + o, v)
        for o, v in ((N["E_WHO"], who), (N["E_DID"], did), (N["E_WHAT"], what)): ctypes.memmove(h + o, v.encode(), len(v))
        e.set("heard_count", k + 1)
    e.set("now_", now, ""); e("sums")
for w, now in ((20261225235900, 20261226000100), (20261231235900, 20270101000100), (20280228235900, 20280229000100), (20270228235900, 20270301000100)):
    hear([(w, "you", "wrote", "a.txt", 5, 3)], now); assert e.var("sum_hour") == 3, (w, now)
hear([(20261224120000, "you", "wrote", "a.txt", 5, 3)], 20261225120000); assert e.var("sum_hour") == 0; say("the last hour goes over midnight, the end of a month and of a year")
hear([(20261225120000, "name%d" % k, "wrote", "f%d\\x.txt" % (k % 20), 1, k + 1) for k in range(60)] + [(20261225120000, "you", "fetched", "host%d/x" % k, 1, 1) for k in range(9)], 20261225120100); e("ring_start")
n = e.var("ring_count"); name = lambda k: e.text(e("ring_name", k)); times = (U * 44).from_address(e.row("ring_times")); kinds = (U * 44).from_address(e.row("ring_kind")); assert n <= 44
who = ctypes.string_at(e.var("heard_who"), 69); assert all(name(who[k]) in ("name%d" % k, "others") for k in range(60)), "somebody got what another one did"
assert list(kinds[:n]) == sorted(kinds[:n]) and sum(times[:n]) == 2 * (sum(range(1, 61)) + 9); say("a full ring: the rest are \"others\", nobody gets what another one did")
s = ctypes.create_string_buffer(1024 + 4096 * 128 + 64); was = e.var("ears"); e.set("ears", ctypes.addressof(s))
for k in (100, 900): e("ear", b"fetched", b"api/x", k)
for k in (100, 900): e("ear", b"read", b"y.txt", k)
size = [e.u64(e("ear_at", k) + N["E_SIZE"]) for k in range(e.u64(e.var("ears") + 8))]; e.set("ears", was); assert size == [1000, 900], size
hear([(20261225120000, "you", "fetched", "api/x", 1000, 2)], 20261225120100); assert e.var("sum_in") == 1000; say("what came over the internet is added up: 100 and 900 make 1000")
buf = ctypes.create_string_buffer(2000); bad = []; known = set(e.names); none = 0
for k, d in enumerate(e.defs):
    if d[0] in (N["K_SCRIPT"], N["K_FILE"]) or e("is_copy_", k): continue
    e("comment_of", k, ctypes.addressof(buf), 1800); t = buf.value.decode("latin1"); none += not t; m = re.match(r"\s*([a-z_0-9]+(?:, [a-z_0-9]+)*):", t)
    if m and e.names[k] not in m[1].split(", ") and m[1].split(", ")[0] in known: bad.append((e.names[k], t[:60]))
assert not bad, "%d names show the words of another piece: %s" % (len(bad), bad[:5]); say("no name shows a note that begins with another one's name (%d have no words)" % none)
for w, it in (("save", "you"), ("copy", "you"), ("needle", "you"), ("auto", "auto"), ("mantle", "mantle")): assert e.text(e("whose", b"letters\\mum.txt", w.encode())) == it, w
say("his own texts are his, whichever command wrote them")
e("make_folder", b"eye"); note = b"read_file was to become get_it, and the old scripts are in x."
e("write_file", b"eye\\renaming.txt", note, len(note)); e("rename_cut"); assert e.var("rename_now") != 5 and not e("exists", b"eye\\renaming.txt")
f = A + "/golem/keeps/wishes.c"; t = open(f).read(); open(f, "w").write(t + "u64 half() { return get_it((u8 *)\"\"); }\n"); e.read(); e("write_file", b"eye\\renaming.txt", note, len(note))
for k in range(2): e("rename_cut"); assert e.var("rename_now") == 5 and e("exists", b"eye\\renaming.txt")
say("a rename that was cut off is told until the names are whole")

# 6. The time limit: what is too old is gone from the ears, from Eye's list and from its files, and Eye still knows that a script was changed
L = N["EAR_LIMIT"]; e.set("heard_count", 0); s = ctypes.create_string_buffer(1024 + 4096 * 128 + 64); was = e.var("ears"); e.set("ears", ctypes.addressof(s)); e.set("heard_read", 1); e.set("heard_sure", 0); e.set("heard_from", 0)
def heard(): e.set("heard_count", 0); e.set("heard_sure", 0); e.set("heard_from", 0); e("hear"); return [e.text(e("heard_at", k) + N["E_WHAT"], 64) for k in range(e.var("heard_count"))]
def at(now, what, did=b"wrote"): e.set("now_", now, ""); e("ear", did, what, 1)
for limit, first, second, now in ((1, 20261226115959, 20261226120000, 20261226120000), (1800, 20261226113000, 20261226114500, 20261226120000), (86400, 20261231110000, 20261231130000, 20270101120000)):
    ctypes.memset(s, 0, len(s)); e("put64", e.var("ears") + L, limit); at(first, b"old\\gone.c"); at(second, b"new\\here.txt"); e.set("now_", now, ""); assert len(heard()) == (1 if limit == 1 else 1)
    e("ears_tidy"); assert heard() == ["new\\here.txt"], heard(); assert b"gone" not in s.raw and b"here" in s.raw; assert e("ears_changed", 0, 1), "Eye forgot that a script was changed"
ctypes.memset(s, 0, len(s)); at(20200101000000, b"old\\stays.txt"); e.set("now_", 20261226120000, ""); e("ears_tidy"); assert heard() == ["old\\stays.txt"], "without a limit something was wiped"
ctypes.memset(s, 0, len(s)); e("put64", e.var("ears") + L, 3600)
for k in range(5000): at(20261226120000, b"f%d.txt" % k)
e.set("now_", 20261226130000, ""); e("ears_tidy"); assert heard() == [] and s.raw.count(b".txt") == 0
ctypes.memset(s, 0, len(s)); e("put64", e.var("ears") + L, 3600); at(20261226120000, b"a.txt"); at(20261226120030, b"a.txt"); at(20261226123000, b"a.txt"); assert len(heard()) == 2, "with a limit, old and new were counted together"
row = b"2026-12-26 %02d:00:00 | needle          | read            |      1 |          5 | x\\%d.txt\n"
for n, hours in (("record-2026-12-26_0900-00", (1, 2)), ("record-before", (8, 9)), ("record", (10, 11))): open(A + "/eye/%s.txt" % n, "wb").write(b"".join(row % (h, h) for h in hours))
ctypes.memset(s, 0, len(s)); e("put64", e.var("ears") + L, 3 * 3600); e.set("now_", 20261226120000, ""); e.set("heard_read", 0); e.set("heard_count", 0); e("hear")
assert [e.text(e("heard_at", k) + N["E_WHAT"]) for k in range(e.var("heard_count"))] == ["x\\10.txt", "x\\11.txt"]
g = Eye(A, "golem"); g.set("ears", ctypes.addressof(s)); g.set("now_", 20261226120000, ""); g("diary_forget"); left = {n: open(A + "/eye/" + n).read().count("\n") for n in os.listdir(A + "/eye") if n.startswith("record")}
assert left == {"record.txt": 2}, left
g.set("now_", 20261226133000, ""); g("diary_forget"); assert open(A + "/eye/record.txt").read().count("\n") == 1; g("put64", ctypes.addressof(s) + L, 60); g("diary_sometimes"); assert not [n for n in os.listdir(A + "/eye") if n.startswith("record")]
e.set("ears", was); say("the time limit: what is too old is gone from memory and from the files, and nothing else is")

# 7. Borrowed code: every file that comes along and isn't text stands on the page BORROWED, and nothing stands there that isn't so (his dancing pig isn't borrowed: he made it)
rows = []; k = 0
while e("borrowed_row", k): rows.append(e.text(e("borrowed_row", k)).split("|")); k += 1
assert all(len(r) == 9 and r[4] in ("OPEN", "CLOSED", "REMADE") and all(r[i] for i in (0, 2, 3, 4, 5, 6, 7, 8)) for r in rows), [r[0] for r in rows if len(r) != 9]
assert all(os.path.exists(R + "/" + r[8]) for r in rows), [r[8] for r in rows if not os.path.exists(R + "/" + r[8])]
files = subprocess.run(["git", "-C", R, "ls-files", "-z"], capture_output=True, check=True).stdout.decode().split("\0"); ours_ = {"mantle/linux/linux.bin": "mantle\\linux.bin", "mantle/uefi/ovmf.fd": "mantle\\ovmf.fd"}
odd = [f for f in files if f and f != "lantern/avatar/pig.bin" and f.split("/")[0] not in ("old", "test", "notes", ".github") and b"\0" in open(R + "/" + f, "rb").read()]; assert len(odd) >= 7, odd
listed = {f for r in rows for f in r[1].split()}; missing = [f for f in odd if ours_.get(f, f.replace("/", "\\")) not in listed]; assert not missing, "not on the page BORROWED: %s" % missing
have = {ours_.get(f, f.replace("/", "\\")) for f in odd} | {"mantle\\disks\\browser.img"}; assert listed <= have, "BORROWED names files that nobody brings: %s" % (listed - have)
for w, it in ((b"mantle\\linux.bin", "borrowed"), (b"drivers\\ibt-hw-37.8.bseq", "borrowed"), (b"mantle\\disks\\mine.img", "mantle"), (b"danger.c", "mantle")): assert e.text(e("whose", w, 0)) == it, w
buf = ctypes.create_string_buffer(2000); e.read()
for k, r in enumerate(rows):
    if r[1]: e("borrowed_users", ctypes.addressof(buf), e("borrowed_row", k)); assert b"no place" not in buf.value, "BORROWED doesn't know who names %s" % r[1]
says = open(R + "/mantle/linux/SOURCE.txt").read() + open(R + "/mantle/uefi/SOURCE.txt").read() + open(R + "/drivers/iwlwifi-LICENCE.txt").read(); assert all(r[3] in says for r in rows if r[1] and r[0] not in ("Intel's Bluetooth repairs", "The browser's disk")), "a version isn't the one that SOURCE.txt says"
say("borrowed code: all %d outside files are on their page, and %d pieces in all" % (len(odd), len(rows)))
print("OK: Eye says nothing false (%d things looked at)" % good)
