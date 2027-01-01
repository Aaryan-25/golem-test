# tidy.py: opens crowded lines. It moves only spaces, line ends and notes: the program that comes out of the code stays the same to the last byte.
#   python3 builder/tidy.py            tidy every script
#   python3 builder/tidy.py --look     only say which scripts aren't tidy (it answers with an error if there are any)
#
# What it does with a line that is wider than WIDE letters:
#   - a note behind the code goes above it (or into the block that the line opens),
#   - several steps in one line get lines of their own; short steps that belong together may share one,
#   - a block { ... } is opened out, each level 4 spaces further in,
#   - a single step that is still too wide is broken at "&&", "||" or a comma.
# Lines that are narrow enough stay as they were written.
import sys, re, glob, os
WIDE, SHARE = 130, 100
FOLDERS = "golem carapace drivers needle lantern eye spider mantle".split()

def scripts(root="."):
    found = [f for d in FOLDERS for f in glob.glob(root + "/" + d + "/**/*.c", recursive=True)]
    return sorted(found) + sorted(glob.glob(root + "/*.c"))

# cut: a line -> its code, and the note behind it. (Two slashes inside "..." are no note.)
def cut(line):
    quote = None; i = 0
    while i < len(line):
        c = line[i]
        if quote:
            if c == "\\": i += 1
            elif c == quote: quote = None
        elif c in "\"'": quote = c
        elif line.startswith("//", i): return line[:i].rstrip(), line[i:]
        i += 1
    return line.rstrip(), ""

# steps: code -> its steps. A step ends at ";", at "{" that opens a block, or is the "}" that closes one.
def steps(code):
    out = []; now = ""; quote = None; round_ = 0; inner = 0; i = 0
    while i < len(code):
        c = code[i]; now += c
        if quote:
            if c == "\\": i += 1; now += code[i]
            elif c == quote: quote = None
        elif c in "\"'": quote = c
        elif c in "([": round_ += 1
        elif c in ")]": round_ -= 1
        elif c == "{":
            before = now[:-1].rstrip()
            if inner or before.endswith("=") or re.match(r"\s*enum\b", before): inner += 1       # a list of values, not a block
            elif round_ == 0: out.append(now.strip()); now = ""
        elif c == "}":
            if inner: inner -= 1
            elif round_ == 0:
                if now[:-1].strip(): out.append(now[:-1].strip())
                out.append("}"); now = ""
        elif c == ";" and round_ == 0 and not inner: out.append(now.strip()); now = ""
        i += 1
    if now.strip(): out.append(now.strip())
    return out, (round_, inner, quote)

# broken: one step that is too wide -> several lines, broken where the fewest brackets are open.
def broken(step, indent):
    lines = []; room = WIDE - len(indent); rest = step; first = True
    while len(rest) > room - (0 if first else 4):
        most = room - (0 if first else 4); best = None; quote = None; depth = 0; i = 0
        while i < len(rest) and i < most:
            c = rest[i]
            if quote:
                if c == "\\": i += 1
                elif c == quote: quote = None
            elif c in "\"'": quote = c
            elif c in "([{": depth += 1
            elif c in ")]}": depth -= 1
            elif i > 30 and (rest.startswith(" && ", i) or rest.startswith(" || ", i) or rest.startswith(", ", i)):
                at = i + (1 if c == "," else 0)
                if best is None or depth <= best[0]: best = (depth, at)
            i += 1
        if best is None: break
        lines.append(rest[:best[1]].rstrip()); rest = rest[best[1]:].strip(); first = False
    lines.append(rest)
    return [indent + (l if n == 0 else "    " + l) for n, l in enumerate(lines)]

SIMPLE = re.compile(r"(?!(if|for|while|else|do|return)\b)")
def opened(code, indent):
    parts, open_ = steps(code)
    if open_ != (0, 0, None): return None                    # the line ends in the middle of something: leave it alone
    out = []; level = 0; share = False; just_closed = False
    for p in parts:
        if p == "}":
            level -= 1; out.append(indent + "    " * max(level, 0) + "}") if level >= 0 else out.append(indent + "}"); level = max(level, 0) if level >= 0 else 0
            share = False; just_closed = True; continue
        if p == ";" and out: out[-1] += ";"; continue
        lead = indent + "    " * level
        if p.startswith("else") and out and just_closed and len(out[-1]) + len(p) < WIDE: out[-1] += " " + p; share = False
        elif p.startswith("else") and out and not just_closed and len(out[-1]) + len(p) < SHARE: out[-1] += " " + p
        elif re.match(r"(u64|u8|void)\s[^=;]*\)\s*\{$", p) and not lead: out += broken(p[:-1].strip(), lead) + ["{"]
        elif SIMPLE.match(p) and not p.endswith("{") and share and len(out[-1]) + 1 + len(p) <= SHARE: out[-1] += " " + p
        else: out += broken(p, lead)
        share = bool(SIMPLE.match(p)) and p.endswith(";"); just_closed = False
        if p.endswith("{"): level += 1
    return out

# folded: a note that is too wide -> several lines. Lists, licences and drawings (three spaces in front, or a bar inside) stay as they are.
def folded(note, indent):
    if len(indent + note) <= WIDE: return [indent + note]
    m = re.match(r"(//\s*(?:[-*]\s+|\d+\.\s+)?)", note); lead = m[1]; words = note[len(lead):].split(" ")
    if "|" in note or re.match(r"//   +", note): return [indent + note]
    out = []; now = lead; follow = "//" + " " * (len(lead) - 2)
    for w in words:
        if len(indent + now) + len(w) > WIDE and now.strip() not in ("//", lead.strip()): out.append(indent + now.rstrip()); now = follow
        now += w + " "
    return out + [indent + now.rstrip()]

# joined: a sentence that ran on over several notes: when one of them is too wide, what is left over goes in front of the next one.
def joined(lines, following, indent):
    last = lines[-1].strip(); follow = following.strip() if following is not None else ""
    if len(lines) < 2 or not following.startswith(indent + "// ") or last[-1:] in ".:;" or not re.match(r"// [^ -]", follow) or re.match(r"// ?[A-Z ]{8}|// \d+\.|// [a-z_0-9]+: ", follow): return lines, following
    return lines[:-1], indent + last + " " + follow[3:]

# tidy: a whole script. The first notes of an extension are read by Needle (needle/extensions/keys.c), one line each: those are never folded.
def tidy(text, extension=False):
    L = text.split("\n"); out = []; head = extension
    for n in range(len(L)):
        line = L[n]; code, note = cut(line)
        if head and line.startswith("//"): out.append(line); continue
        head = False
        if len(line) <= WIDE or line.startswith("#") or n < 2: out.append(line); continue
        indent = re.match(r"\s*", line)[0]
        if not code.strip():
            lines = folded(note.strip(), indent)
            if n + 1 < len(L): lines, L[n + 1] = joined(lines, L[n + 1], indent)
            out += lines; continue
        body = [code] if len(code) <= WIDE else opened(code.strip(), indent)
        if body is None: out.append(line); continue
        if note:
            if len(code) <= WIDE and len(code) + 2 + len(note) <= WIDE: body = [code + "  " + note]
            elif code.strip().endswith("{") and len(body) == 1: body += folded(note, indent + "    ")
            else: body = folded(note, indent) + body
        out += body
    return "\n".join(out)

if __name__ == "__main__":
    os.chdir(os.path.dirname(os.path.abspath(__file__)) + "/.."); bad = 0
    for f in scripts():
        was = open(f, newline="").read(); now = tidy(was, "/own/" in f)
        if now != was:
            bad += 1
            if "--look" in sys.argv: print("not tidy:", f)
            else: open(f, "w", newline="").write(now)
    print(bad, "scripts " + ("aren't tidy" if "--look" in sys.argv else "tidied")); sys.exit(1 if bad and "--look" in sys.argv else 0)
