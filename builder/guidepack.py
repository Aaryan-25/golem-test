# guidepack.py: all guides and the map in one text, guides.txt, as the laptop reads them (golem/code/guides.c says how it looks).
#   python3 builder/guidepack.py OUT [CODE]     make it. CODE: a folder with scripts of its own (some tests): then only what Golem looks for stands in it
# It also makes the links. In the repo a guide says `golem/tools.c` or `health`; here that becomes [`golem/tools.c`](code:golem/tools.c) and
# [`health`](open:health). Kinds of links: needle/guide/guide.c. Every target is looked up here, so none leads nowhere: what can't be found is no link,
# and a written link that leads nowhere is a mistake (guides.py --look).
import sys, re, os, glob
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); import pack
PROGRAMS = ["golem", "needle", "lantern", "eye", "spider", "mantle"]
# These commands only open or show something, so a click does them at once. All others are written on a line first, and Enter does them.
OPEN = set("health eye files settings menu extensions wifi log info help spider lantern guide battery check bin date list usb disk cam where clock keys speed touch blue light sound".split())
ENDS = OPEN - {"health", "files", "menu", "extensions", "info"}     # ... but these only if nothing stands behind them
def fingerprint(b):
    h = 0xcbf29ce484222325
    for x in b: h = (h ^ x) * 0x100000001b3 & 0xffffffffffffffff
    return h
def finish(t, code):                                       # the lines that Golem looks for, and the fingerprint
    out = "//#guides\n"; known = set()
    for p in PROGRAMS:
        c = open("%s/%s.c" % (code, p)).read(); out += "//#for %s %s\n" % (p, re.search(r"VERSION = (\d+)", c)[1]); known.add(p + ".c")
        known |= set(re.findall(r"^//#script (\S+)", c, re.M) or re.findall(r'^#include "([^"]+)"', c, re.M))
    out += "".join("//#known %s\n" % k for k in sorted(known)) + t
    b = "".join(c if ord(c) < 127 else {"\u2013": "-", "\u2192": "->", "\u2019": "'"}.get(c, "?") for c in out).encode()
    return b + b"//#end %016x\n" % fingerprint(b)

wrong = []
def make(pages, homes, commands, extensions):              # pages: {name: text}; homes: {piece: [scripts]}
    heads = {p: [re.sub(r"[`*]", "", h).split("(")[0].split("[")[0].strip() for h in re.findall(r"^##+ (.*)$", t, re.M)] for p, t in pages.items()}
    numbers = {}
    for p in pages:
        m = re.match(r"(user|developer)/(\d+)-", p)
        if m: numbers[m[1], int(m[2])] = p
    scripts = {s for v in homes.values() for s in v} | {p + ".c" for p in PROGRAMS}
    def code_link(word, page, script):
        w = word.strip(); whole = "`%s`" % word
        if re.fullmatch(r"[\w/]+\.c", w): return "[%s](code:%s)" % (whole, w) if os.path.exists(w) and not w.startswith("old/") else whole
        if page.startswith("user/"):
            first = w.split(" ")[0] if w else ""
            if first not in commands or not re.fullmatch(r"[\w .,:/\\*+\[\]()=-]+", w): return whole
            line = re.split(r" (?=\[|[A-Z]{2,})", w)[0]; more = line != w and "[" not in w[len(line):len(line) + 2]
            opens = first in OPEN and not more and (first not in ENDS or line == first)
            return "[%s](%s:%s%s)" % (whole, "open" if opens else "do", line, " ?" if more else "")
        n = w[:-2] if w.endswith("()") else w
        if n in homes and re.fullmatch(r"[a-z_0-9]+", n):
            at = [s for s in homes[n] if s == script] or homes[n]
            if len(at) == 1: return "[%s](code:%s#%s)" % (whole, at[0], n)
        return whole
    def text_link(m, page):                                # "chapter 9", also "chapter 9 of the user's guide"
        which = page.split("/")[0]; which = "user" if m[2] and "user" in m[2] else which
        to = numbers.get((which, int(m[1])))
        return "[%s](page:%s)" % (m[0], to) if to and to != page else m[0]
    def written(m, page):                                  # a link that stands in the guide already
        words, to = m[1], m[2]
        if re.match(r"(page|code|open|do|last):", to): return m[0]
        if to.startswith("http"): return words
        path, _, sharp = to.partition("#"); path = os.path.normpath(os.path.join(os.path.dirname(page), path)) if path else page
        path = {"USER.md": "start", "DEVELOPER.md": "start"}.get(path, path)
        if path not in pages and path != "start": wrong.append("a link in %s leads nowhere: %s" % (page, to)); return words
        return "[%s](page:%s%s)" % (words, path, "#" + sharp if sharp else "")
    def line_links(l, page, script):
        # first what stands there already, then `code`, then "chapter N". A mark keeps each away from the next step.
        kept = []
        def keep(x): kept.append(x); return "\x01%d\x02" % (len(kept) - 1)
        l = re.sub(r"\[((?:[^\[\]]|\[[^\]]*\])+)\]\(([^)]+)\)", lambda m: keep(written(m, page)), l)
        l = re.sub(r"`([^`]+)`", lambda m: keep(code_link(m[1], page, script)), l)
        if not page.startswith("map/"): l = re.sub(r"\b[Cc]hapter (\d+)\b( of the user's guide)?", lambda m: keep(text_link(m, page)), l)
        while "\x01" in l: l = re.sub(r"\x01(\d+)\x02", lambda m: kept[int(m[1])], l)
        return l
    out = ""
    for page, t in pages.items():
        L = t.replace("\r", "").split("\n"); title = re.sub(r"[`*]", "", L[0].lstrip("# ")); box = False; script = None; made = []
        for l in L:
            if l.startswith("```"): box = not box
            m = re.match(r"^## `([^`]+\.c)`", l); script = m[1] if m else script
            if m: made += [l, "", "[open the script](code:%s)" % m[1]]; continue
            if box or l.startswith("#"):
                made.append(l); e = l[4:].strip()
                if page.startswith("user/08") and l.startswith("### ") and e in extensions: made.append("[its settings and keys](open:extensions %s)" % e)
                continue
            made.append(line_links(l, page, script))
        out += "//#page %s | %s\n%s\n" % (page, title, "\n".join(made).strip("\n"))
    # every link: does it lead somewhere?
    for kind, to in re.findall(r"\]\((page|code|open|do):([^)]*)\)", out):
        a, _, b = to.partition("#")
        if kind == "page":
            if a != "start" and a not in pages: wrong.append("a link leads to a page that isn't there: " + to)
            elif b and not any(h.lower().startswith(b.lower()) for h in heads.get(a, [])): wrong.append("a link leads to a headline that isn't there: " + to)
        if kind == "code" and (not os.path.exists(a) or (b and a not in homes.get(b, []))): wrong.append("a link leads to code that isn't there: " + to)
        if kind in ("open", "do") and a.split(" ")[0] not in commands: wrong.append("a link leads to a command that isn't there: " + to)
    return out
def small(code): return finish("//#page start | The guide\n# The guide\n\nA test.\n", code)
if __name__ == "__main__":
    out = sys.argv[1]; code = os.path.abspath(sys.argv[2]) if len(sys.argv) > 2 else os.path.abspath(here + "/..")
    if os.path.isdir(code + "/guides") and os.path.samefile(code, here + "/.."):
        out = os.path.abspath(out); sys.argv = ["guides.py", "--pack", out]; os.chdir(code); exec(open("builder/guides.py").read())
    else: open(out, "wb").write(small(code))
