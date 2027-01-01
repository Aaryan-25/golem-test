# guides.py: makes the map (guides/map/) out of the code, and checks that the third stage was redone.
#   python3 builder/guides.py            make the map
#   python3 builder/guides.py --pack OUT all guides and the map in one text, for the laptop (builder/guidepack.py)
#   python3 builder/guides.py --look     change nothing. Say what isn't as it should be, and answer with an error then
#
# THE MUST RULE (his words, 24 Dec 2026): no update goes out without redoing the third stage: clean code, explained logic, true guides.
# publish.sh asks here first. What a computer can check:
#   1. every line is tidy (builder/tidy.py)
#   2. every piece of code has an explanation, and every script stands in a list
#   3. long pieces have notes inside: at most RUN lines in a row without one (pure tables are named in TABLES)
#   4. both guides name the versions that go out now. That line is written by hand: whoever writes it has read them again
#   5. in the user's guide (guides/USER.md and its chapters in guides/user/) stands every command, every extension with all its keys and
#      settings, and every row of SETTINGS (lantern/sets/); and USER.md leads to every chapter
#   6. in the developer's guide (guides/DEVELOPER.md and its chapters in guides/developer/) every script has its place, and no chapter names one that isn't there
#   7. the map is made from this very code, and every note in it belongs to its piece
#   8. every line "// scripts:" (which other scripts this one uses, golem/code/scripts.c) names scripts that are there
#   9. every function's note names it (R6 of notes/EYE-REPORT.md), so none can show the words of another one
# Whether an explanation is true, it can't check.
import sys, re, os, glob
if "__file__" in globals() and __file__.endswith("guides.py"): os.chdir(os.path.dirname(os.path.abspath(__file__)) + "/..")
sys.path.insert(0, "builder"); import tidy, guidepack
PROGRAMS = ["golem", "lantern", "needle", "eye", "spider", "mantle"]; RUN = 70
TABLES = {"key_into", "pool_commands", "keys_name", "help"}
PIECE = re.compile(r"^(?:static )?(?:u64|u8|void)\s+\**([A-Za-z_0-9]+)\s*\(([^;]*)\)\s*(\{.*)?$")
wrong = []

# pieces: every function of a script: its name, what is told about it, and the longest row of lines without a note.
# Which note is its own? 1. the one that begins with its name ("draw: one picture further"), in the notes right above it, or in those above the
# pieces before it (some notes tell of several pieces: "page_last: ...   page_go: ..."). 2. Else the notes right above it, or the one behind it on
# its line. But never a headline (// ---- ...), never the first lines of a script, and never a note that begins with the name of another piece.
NAMES = set()
def told_parts(notes):                                     # notes -> {name: what is told about it}, and what has no name in front
    out = {}; loose = []; now = None
    for k in notes:
        k = re.sub(r"^//+ ?", "", k)
        if re.match(r"^-{3,}", k): now = None; continue     # a headline, or the line under it
        for j, part in enumerate(re.split(r"\s{3,}(?=[a-z_0-9]+(?:, [a-z_0-9]+)*: )", k)):
            m = re.match(r"^\s*([a-z_0-9]+(?:(?:, | and )[a-z_0-9]+)*): ?(.*)$", part)
            who = re.split(r", | and ", m[1]) if m else []
            if who and all(w in NAMES for w in who): now = who; [out.setdefault(w, []).append(m[2]) for w in who]
            elif now: [out[w].append(part.strip()) for w in now]
            else: loose.append(part.strip())
    return {w: " ".join(v) for w, v in out.items()}, " ".join(loose)
def pieces(f):
    L = open(f).read().split("\n"); out = []; known = {}; top = 0
    while top < len(L) and L[top].startswith("//"): top += 1     # the first notes are about the whole script
    if top < len(L) and L[top].strip():                        # (no empty line behind them: they count for the first piece only where they name it)
        known = told_parts([L[0]] + L[1:top])[0]
    for i, line in enumerate(L):
        code, note = tidy.cut(line); m = PIECE.match(code)
        if not m: continue
        j = i - 1; above = []                              # the notes above it, also with a value or two in between
        while j >= top and L[j].strip() and not L[j].startswith("}") and not PIECE.match(tidy.cut(L[j])[0]):
            c, k = tidy.cut(L[j])
            if k and not c.strip(): above.insert(0, k)
            j -= 1
        named, loose = told_parts(above); known.update(named); name = m[1]
        behind = note.lstrip("/ ").strip(); told = named.get(name) or known.get(name) or ("" if named else loose) or behind
        e = i
        if not code.endswith("}"):
            e = i + 1
            while e < len(L) and L[e] != "}": e += 1
        now = most = 0
        for x in L[i + 1:e]: now = 0 if tidy.cut(x)[1] else now + 1; most = max(most, now)
        out.append((name, m[2], told, i + 1, most))
    return out
for f_ in tidy.scripts():
    for x in open(f_).read().split("\n"):
        m_ = PIECE.match(tidy.cut(x)[0])
        if m_: NAMES.add(m_[1])

def read(which): return "\n".join(open(f).read() for f in sorted(glob.glob(which)))     # some scripts, one behind the other

def short(t, most=260):                                    # whole sentences, as many as fit
    t = re.sub(r"\s+", " ", t).replace("|", "/").replace("<", "&lt;")
    if len(t) <= most: return t
    cut_ = t[:most]; k = max(cut_.rfind(". "), cut_.rfind(": "))
    return cut_[:k + 1] if k > 60 else cut_.rsplit(" ", 1)[0] + " ..."

def head(f):                                               # what the first notes of a script say it is
    L = open(f).read().split("\n"); t = L[0].lstrip("/ "); t = re.sub(r"^[\w/]+\.c:\s*", "", t); t = re.sub(r"^\w+:\s*", "", t) if "/own/" in f else t
    return short(t)

# how: all that the first notes of a script say, behind its first line: how it works. Lines with columns stay as they are (in a box of their own).
def how(f):
    L = open(f).read().split("\n"); i = 1; row = []
    while i < len(L) and L[i].startswith("//") and not re.match(r"^// -{3,}", L[i]): row.append(L[i][2:]); i += 1
    if "/own/" in f or (i < len(L) and L[i].strip()): row = [x for x in row if not re.match(r"^ (?:key|setting|touches|needs|info|group|scripts): ", x)] if "/own/" in f else row
    named = next((k for k, x in enumerate(row) if (m := re.match(r"^ ([a-z_0-9]+)(?:, [a-z_0-9]+)*: ", x)) and m[1] in NAMES), len(row)); row = row[:named]
    out = []; box = False; para = []
    def end():
        if para: out.append(" ".join(para).replace("<", "&lt;")); para.clear()
    for x in row:
        x = x[1:] if x.startswith(" ") else x
        if x.startswith("(It goes on in ") or x.startswith("(It belongs to "): end(); out.append("*" + x.strip("()") + "*"); continue
        column = bool(x.strip()) and (x.startswith("  ") or re.search(r"\S {4,}\S", x))
        if column and not box: end(); out.append("```"); box = True
        if not column and box: out[-1] += "\n```"; box = False
        if column: out[-1] += "\n" + x
        elif x.strip(): para.append(x.strip())
        else: end()
    end()
    if box: out[-1] += "\n```"
    return "\n\n".join(out)

all_ = {f.lstrip("./"): pieces(f) for f in tidy.scripts()}
versions = {p: re.search(r"VERSION = (\d+)", open(p + ".c").read())[1] for p in PROGRAMS}
line = "True for: " + ", ".join(p.capitalize() + " " + versions[p] for p in PROGRAMS)
line = "True for: " + ", ".join(p.capitalize() + " " + versions[p] for p in ["golem", "lantern", "needle", "eye", "spider", "mantle"])

# ---- What a script has to do with the others, read out of the code
# bare: a script without its notes and without what stands in "..." (then only names are left).
def bare(f):
    c = "\n".join(tidy.cut(x)[0] for x in open(f).read().split("\n")); return re.sub(r'"(?:\\.|[^"\\])*"', '""', c)
lists = {p: re.findall(r'^#include "([^"]+)"', open(p + ".c").read(), re.M) for p in PROGRAMS + ["danger"]}
home = {p: {} for p in lists}                              # in this program, which script has the function of this name?
for p in lists:
    for f in lists[p]:
        for n, *_ in all_.get(f, []): home[p].setdefault(n, f)
uses = {f: {} for f in all_}; used = {f: {} for f in all_}; per = {}
for p in lists:
    for f in lists[p]:
        if f not in all_ or "/own/" in f: continue
        own = {n for n, *_ in all_[f]}
        if f not in per: per[f] = set(re.findall(r"\b([a-z_0-9]+)\(", bare(f)))
        for n in per[f] - own:
            g = home[p].get(n)
            if g and g != f: uses[f].setdefault(g, set()).add(n); used[g].setdefault(f, set()).add(n)
# values: what a script keeps in memory for everybody: the variables outside of its functions, with the note behind them.
def values(f):
    out = []; L = open(f).read().split("\n"); deep = 0
    for i, line in enumerate(L):
        c, k = tidy.cut(line); s = re.sub(r'"(?:\\.|[^"\\])*"' + r"|'(?:\\.|[^'\\])'", '""', c)
        if not deep and not PIECE.match(c) and re.match(r"^(?:u64|u8) [^()]*;?", s) and "(" not in s.split("=")[0]:
            names = [n for n in re.findall(r"(?:^|[,;]|u64|u8)\s*\**\s*([a-z_][a-z_0-9]*)\s*(?=[,;=\[])", re.sub(r"=[^,;]*", "=", s)) if n not in ("u64", "u8")]
            if names: out.append((names, k.lstrip("/ ").strip()))
        deep += s.count("{") - s.count("}")
    return out
# on_disk: the names of files and folders on the pendrive that stand in it.
def on_disk(f):
    c = "\n".join(tidy.cut(x)[0] for x in open(f).read().split("\n"))
    names = re.findall(r'"((?:2:\\\\)?(?:golem|mantle|lantern|needle|eye|spider|extensions|update|tasks|reports|bin|mine|EFI|drivers)\\\\[^"\s|]*|token[a-z-]*\.txt)"', c)
    return sorted({n.replace("\\\\", "\\") for n in names if len(n) > 4})
def those(d, most=9):                                      # {script: names} in words, the ones with the most names first
    row = sorted(d.items(), key=lambda x: (-len(x[1]), x[0])); t = []
    for f, n in row[:most]: n = sorted(n); t.append("`%s` (%s%s)" % (f, ", ".join("`%s`" % x for x in n[:4]), " and %d more" % (len(n) - 4) if len(n) > 4 else ""))
    return "; ".join(t) + ("; and %d other scripts" % (len(row) - most) if len(row) > most else "")

# ---- The map: one page for each folder and subfolder
made = {}; groups = {}
for f in all_:
    if "/" in f: groups.setdefault(os.path.dirname(f), []).append(f)
for d, fs in groups.items():
    if d.endswith("/own"): name = "needle-own"
    else: name = d.replace("/", "-")
    t = "# The map: `%s/`\n\n%s\n\nMade by `builder/guides.py` out of the code. Don't change it here.\n" % (d, line)
    t += "%d scripts, %d pieces.\n" % (len(fs), sum(len(all_[f]) for f in fs))
    for f in fs:
        t += "\n## `%s`\n\n%s\n" % (f, head(f)) + ("\n" + how(f) + "\n" if how(f) else ""); own = [p for p in lists if f in lists[p]]
        if "/own/" not in f:
            t += "\n- **In:** " + (", ".join(p.capitalize() for p in own) or "no program") + "\n"
            if uses[f]: t += "- **It uses:** " + those(uses[f]) + "\n"
            if used[f]: t += "- **Used by:** " + those(used[f]) + "\n"
        if on_disk(f): t += "- **On the pendrive:** " + ", ".join("`%s`" % x for x in on_disk(f)) + "\n"
        v = values(f)
        if v: t += "- **It keeps:** " + "; ".join(", ".join("`%s`" % n for n in ns) + (" (" + short(k, 110).rstrip(".") + ")" if k else "") for ns, k in v[:14]) + ("; and more" if len(v) > 14 else "") + "\n"
        if all_[f]: t += "\n| Piece | Line | What it does |\n|---|---|---|\n" + "".join("| `%s` | %d | %s |\n" % (n, at, short(told)) for n, _, told, at, _ in all_[f])
    made["guides/map/%s.md" % name] = t
names = sum(len(v) for v in all_.values())
made["guides/map/README.md"] = "# The map: every script and every piece\n\n%s\n\nMade by `builder/guides.py` out of the code: %d scripts, %d pieces.\n" % (line, len(all_), names) \
    + "For each script: which programs have it, what it uses, who uses it, which files it touches, what it keeps in memory, and every piece with one line.\n" \
    + "".join("\n**`%s/`**\n\n" % top + "".join("- [`%s/`](%s.md): %d scripts, %d pieces\n" % (d, "needle-own" if d.endswith("/own") else d.replace("/", "-"), len(fs), sum(len(all_[f]) for f in fs))
        for d, fs in sorted(groups.items()) if d.split("/")[0] == top) for top in tidy.FOLDERS)

# ---- All of it in one text, for the laptop
# commands: every word that Golem, Needle or an extension understands.
words = set(re.findall(r'same\(word, \(u8 \*\)"([a-z]+)"\)', read("golem/commands/*.c") + read("golem/filing/*.c") + open("needle/commands.c").read()))
extensions = {os.path.basename(f)[:-2] for f in glob.glob("needle/own/*.c")}
# (an extension is a command too, if it has "void extension(")
words_all = words | {n for n in extensions if "void extension(" in open("needle/own/%s.c" % n).read()} | {"lantern", "needle", "settings", "sums"}
def packed():
    pages = {}
    def chapters(folder, of):                              # the table or list of the chapters of a guide -> links in the packed text
        t = open(of).read(); return "\n".join(re.sub(r"\]\((\w+/[^)]+)\)", r"](page:\1)", x) for x in t.split("\n") if re.match(r"^(\| \[|\d+\. \[)", x))
    start = "# The guide\n\n" + line + "\n\n## Using it\n\n| Chapter | What stands in it |\n|---|---|\n" + chapters("user", "guides/USER.md")
    start += "\n\n## Changing it\n\n" + chapters("developer", "guides/DEVELOPER.md") + "\n\n## The map\n\nEvery script and every piece, with one line for each: [the map](page:map/README.md)\n"
    pages["start"] = start
    for d in ("user", "developer", "map"):
        for f in sorted(glob.glob("guides/%s/*.md" % d)): pages["%s/%s" % (d, os.path.basename(f))] = made.get(f) or open(f).read()
    homes = {}
    for f in all_:
        if "/" in f:
            for n, *_ in all_[f]: homes.setdefault(n, []).append(f)
    guidepack.wrong.clear(); return guidepack.finish(guidepack.make(pages, homes, words_all, extensions), ".")
if "--pack" in sys.argv:
    b = packed(); open(sys.argv[sys.argv.index("--pack") + 1], "wb").write(b)
    for w in guidepack.wrong: print("NO:", w)
    print("the guides in one text: %d bytes, %d links" % (len(b), b.count(b"]("))); sys.exit(1 if guidepack.wrong else 0)

if "--look" in sys.argv:
    packed(); wrong += guidepack.wrong
    for f in tidy.scripts():
        t = open(f, newline="").read()
        if tidy.tidy(t, "/own/" in f) != t: wrong.append("not tidy (python3 builder/tidy.py): " + f)
    listed = {n for p in PROGRAMS + ["danger"] for n in re.findall(r'^#include "([^"]+)"', open(p + ".c").read(), re.M)}
    for f, v in all_.items():
        if "/" in f and f not in listed: wrong.append("in no list: " + f)
        for name, _, told, at, most in v:
            if len(told) < 6: wrong.append("no explanation: %s, line %d: %s" % (f, at, name))
            if most > RUN and name not in TABLES: wrong.append("%d lines in a row without a note: %s, line %d: %s" % (most, f, at, name))
    for f in all_:
        t = open(f).read(); m = re.match(r"(?:(?!// scripts:)//[^\n]*\n)*// scripts:([^\n]*)", t)
        for n in (m[1].split() if m else []):
            if n not in all_: wrong.append("%s says that it uses a script that isn't there: %s" % (f, n))
        top = [l[2:] for l in t.split("\n") if l.startswith("//")]
        for name, _, _, at, _ in all_[f]:
            if not any(re.match(r"\s*(?:[a-z_0-9]+(?:, | and ))*%s(?:(?:, | and )[a-z_0-9]+)*:" % name, l) or re.search(r"\s{3,}%s: " % name, l) for l in top): wrong.append("its note doesn't name it: %s, line %d: %s" % (f, at, name))
    # A program's update leaves the scripts of another program's folder alone (not_its_own, golem/code/programs.c): that one brings them. If it doesn't
    # have them itself, nobody does, and "build" on the laptop can't find them (golem/pointer.c was missing there until Golem 72).
    lists = {p: re.findall(r'^#include "([^"]+)"', open(p + ".c").read(), re.M) for p in PROGRAMS}
    for p in PROGRAMS:
        for n in lists[p]:
            whose = n.split("/")[0]
            if whose in PROGRAMS and n not in lists[whose]: wrong.append("no update brings this script: %s is in %s.c, but not in %s.c" % (n, p, whose))
    first = open("guides/USER.md").read(); chapters = {f: open(f).read() for f in sorted(glob.glob("guides/user/*.md"))}
    user = "\n".join([first] + list(chapters.values()))
    for f in chapters:
        if "(user/%s)" % os.path.basename(f) not in first: wrong.append("guides/USER.md doesn't lead to this chapter: " + f)
    for f in re.findall(r"\(user/([^)]+)\)", first):
        if "guides/user/" + f not in chapters: wrong.append("guides/USER.md leads to a chapter that isn't there: " + f)
    # the guide for changing it: every script has its place in a chapter ("a/b.c, c.c" counts for both)
    dev = {f: open(f).read() for f in sorted(glob.glob("guides/developer/*.md"))}; begin = open("guides/DEVELOPER.md").read(); told_ = set()
    for f, t in dev.items():
        if "(developer/%s)" % os.path.basename(f) not in begin: wrong.append("guides/DEVELOPER.md doesn't lead to this chapter: " + f)
        for cell in re.findall(r"^\| `([^`]+\.c)` \|", t, re.M):
            d = ""
            for n in cell.split(", "):
                if "/" in n: d = os.path.dirname(n)
                elif d: n = d + "/" + n
                if n.endswith("*.c"): wrong.append("%s: name each script, or one that comes later would count too: %s" % (f, n))
                elif not os.path.exists(n): wrong.append("%s tells of a script that isn't there: %s" % (f, n))
                told_.add(n)
        for n in re.findall(r"`((?:golem|carapace|drivers|needle|lantern|eye|spider|mantle)/[a-z0-9_/]+\.c)`", t):
            if not os.path.exists(n) and n != "golem/pointer.c": wrong.append("%s names a script that isn't there: %s" % (f, n))
    for f in re.findall(r"\(developer/([^)]+)\)", begin):
        if "guides/developer/" + f not in dev: wrong.append("guides/DEVELOPER.md leads to a chapter that isn't there: " + f)
    for f in all_:
        if "/" in f and f not in told_: wrong.append("no chapter of guides/developer/ tells what breaks if this one is changed: " + f)
    # every file that isn't a script: what Golem writes on the pendrive (the names in the code), and what lies in the repo
    files = open("guides/developer/26-every-file.md").read(); told = set(re.findall(r"`([^`]+)`", files))
    for f in all_:
        c = "\n".join(tidy.cut(x)[0] for x in open(f).read().split("\n"))
        for n in re.findall(r'"((?:[23]:\\\\)?(?:golem|needle|lantern|eye|spider|mantle|extensions|guides|bin|mine|update|EFI|drivers)(?:\\\\[A-Za-z0-9_.-]+)+|[a-z][a-z0-9-]*\.txt)(?=[" \\])', c):
            n = n.replace("\\\\", "\\")
            if n not in told and not n.endswith(".c"): wrong.append("this file isn't in guides/developer/26-every-file.md: %s (%s)" % (n, f))
    import subprocess
    for f in subprocess.run(["git", "ls-files", "-co", "--exclude-standard"], capture_output=True, text=True).stdout.split("\n"):
        if not f or not os.path.exists(f) or f.endswith((".c", ".md")) or f.split("/")[0] in ("old", "notes", "test", "guides"): continue
        d = os.path.dirname(f) + "/"
        if f not in told and not (d in told and os.path.basename(f) in told) and not (d.startswith("builder/keeper") and os.path.basename(f) in told): wrong.append("this file isn't in guides/developer/26-every-file.md: " + f)
    for r in re.findall(r'\brow\(\(u8 \*\)"([^|"]+?) \|', read("lantern/sets/*.c")):
        if "| %s |" % r not in user: wrong.append("this row of SETTINGS isn't in guides/user/: " + r)
    for g in ("guides/USER.md", "guides/DEVELOPER.md"):
        if line not in open(g).read().split("\n"): wrong.append("%s isn't for these versions. Read it again, mend it, and then write under its title: %s" % (g, line))
    for w in sorted(words):
        if not re.search(r"`(?:[^`]*, )?" + w + r"\b", user): wrong.append("this command isn't in guides/USER.md: " + w)
    for f in glob.glob("needle/own/*.c"):
        n = os.path.basename(f)[:-2]
        if not re.search(r"^\| (?:\w+, )?" + n + r"(?:, \w+)? \|", user, re.M): wrong.append("this extension isn't in guides/USER.md: " + n)
        part = user.split("\n### " + n + "\n")[-1].split("\n### ")[0] if "\n### " + n + "\n" in user else ""
        if not part: wrong.append("this extension has no part of its own in guides/user/: " + n)
        for kind, name in re.findall(r"^// (key|setting): (\w+) =", open(f).read(), re.M):
            if part and "%s `%s`" % (kind, name) not in part: wrong.append("the %s %s of the extension %s isn't in guides/user/" % (kind, name, n))
    for p, t in made.items():
        if not os.path.exists(p) or open(p).read() != t: wrong.append("the map isn't from this code (python3 builder/guides.py): " + p)
    for p in glob.glob("guides/map/*.md"):
        if p not in made: wrong.append("the map has a page too many: " + p)
    for w in wrong: print("NO:", w)
    print("OK: the third stage" if not wrong else "%d things to do before anything may be published (guides/DEVELOPER.md, chapter 1)" % len(wrong)); sys.exit(1 if wrong else 0)
os.makedirs("guides/map", exist_ok=True)
for p in glob.glob("guides/map/*.md"): os.remove(p)
for p, t in made.items(): open(p, "w").write(t)
print("the map:", len(all_), "scripts,", names, "pieces")
