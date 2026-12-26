"""fateconf: reads fate.conf (and the files it includes) into tabs, pages and rows.

Nothing here draws or runs anything; fate.py does that. `fate check` uses this file alone.
The format is explained fully in docs/fate-conf.md. In short:

    look                      FATE's own look (the MIMIC tab writes here)
      face  shadow
    keys                      shortcuts for the whole system
      bind  Super+Return  needle
    include  ~/.config/shadow/fate.d/*.conf
    tab WEAVE                 a big word along the top
      page Sound              a page inside it
        about  One line about the page.
        slider Volume         a row: action toggle slider choice text show link
          read   pamixer --get-volume
          set    pamixer --set-volume {value}
          range  0 100 5
          help   How loud everything is.

Indentation is only for reading; the first word of each line says what it is.
A line starting with # is a note. A broken line never stops FATE: it becomes an error that FATE shows.
"""
import glob, os, re, shlex

ROW_KINDS = ("action", "toggle", "slider", "choice", "text", "show", "link")
ROW_KEYS = ("read", "set", "run", "help", "range", "choices", "marks", "style", "every", "admin", "secret", "to")

# FATE's own look: every key, its choices (the first is the start value) and what it means.
# The MIMIC tab is built from this list; `look` lines in fate.conf change the values.
LOOK = [
    ("face", ["shadow", "negative"], "Face", "SHADOW: pale light on black. NEGATIVE: ink on white paper."),
    ("animations", ["auto", "ultra-light", "light", "high"], "Animations",
     "AUTO: high on the charger, light on battery. ULTRA-LIGHT: no sand at all, the lightest. LIGHT: less sand. HIGH: everything."),
    ("drift", ["gentle", "off", "strong"], "Drift", "How much sand lets go of the words and blows away."),
    ("dust", ["normal", "off", "sparse", "dense"], "Dust in the air", "How many motes drift behind everything."),
    ("transitions", ["on", "off"], "Between pages", "The old page melts to sand and gathers into the new one."),
    ("transition_speed", ["normal", "slow", "fast"], "Transition speed", "How quickly the sand flies between pages."),
    ("lamp", ["on", "off"], "Lamp cursor", "A small light in the sand that follows your choice."),
    ("lamp_size", ["normal", "small", "big"], "Lamp size", "How big the light is."),
    ("lamp_glow", ["normal", "soft", "bright"], "Lamp glow", "How strongly the light shines."),
    ("lamp_speed", ["normal", "slow", "fast"], "Cursor speed", "How quickly the light follows your choice."),
    ("ring", ["on", "off"], "Ring when choosing", "A ring of light rolls out when you press Enter."),
    ("shine", ["on", "off"], "Letters shine near the lamp", "Letters close to the light glow brighter."),
    ("diamond", ["on", "off"], "Diamond mark", "The carved diamond beside the chosen word."),
    ("picture", ["moon"], "Picture on the right", "The moon, or the path of your own picture (any PNG or JPG)."),
    ("idle", ["5", "1", "2", "10", "15", "30", "never"], "Idle blow-away (minutes)",
     "After this long without a key, the words blow away. Any key brings them back."),
    ("waking", ["gather", "appear"], "Waking up", "GATHER: the words gather out of sand. APPEAR: they just show."),
    ("night_light", ["off", "warm", "warmer"], "Night light", "Warmer light for the evening."),
    ("sounds", ["off", "on"], "Menu sounds", "Soft sounds when moving and choosing."),
    ("sound_volume", ["50", "10", "25", "75", "100"], "Sound volume (%)", "How loud the menu sounds are."),
    ("red_alert", ["dark-red", "black-and-white"], "Red alert colour", "The one colour of the system, for warnings."),
    ("smoothness", ["60", "30"], "Smoothness (frames a second)", "30 saves battery; 60 is smoother."),
    ("font", ["Golem Runes"], "Font", "The letters: Golem Runes, or the name or path of any font."),
    ("font_size", ["normal", "small", "big", "huge"], "Text size", "How big the letters are."),
    ("void", ["#000000"], "Colour: background", "Shadow face: the ground everything stands on."),
    ("shade", ["#1c1c1c"], "Colour: chosen row", "The band behind the chosen row."),
    ("mist", ["#8c8c8c"], "Colour: dim", "Dim text and inactive things."),
    ("text", ["#dcdcdc"], "Colour: text", "Normal text."),
    ("pale", ["#ffffff"], "Colour: bright", "The chosen thing and bright text."),
]
LOOK_DEFAULT = {k: v[0] for k, v, *_ in LOOK}
FREE_LOOK = {"picture", "font", "void", "shade", "mist", "text", "pale"}   # any value allowed, not just the list
HEX = re.compile(r"^#[0-9a-fA-F]{6}$")


class Row:
    def __init__(self, kind, label, where):
        self.kind, self.label, self.where = kind, label, where
        self.read = self.set = self.run = self.help = self.to = None
        self.lo, self.hi, self.step = 0.0, 100.0, 1.0
        self.choices, self.marks, self.style = [], [], "words"
        self.every, self.admin, self.secret = 0.0, False, False

    def __repr__(self):
        return f"Row({self.kind} {self.label!r})"


class Page:
    def __init__(self, name, where):
        self.name, self.where, self.about, self.rows = name, where, "", []


class Tab:
    def __init__(self, name, where):
        self.name, self.where, self.pages = name, where, []


class Conf:
    def __init__(self):
        self.look = dict(LOOK_DEFAULT)
        self.keys = []          # (combo, command, where)
        self.tabs = []
        self.errors = []        # (where, message); where = "file:line"
        self.files = []         # every file read, for live reload

    def tab(self, name):
        for t in self.tabs:
            if t.name.lower() == name.lower():
                return t
        return None

    def page(self, tab, page):
        t = self.tab(tab)
        for p in (t.pages if t else []):
            if p.name.lower() == page.lower():
                return p
        return None


def split(line):
    """The words of a line, split at spaces (commands are kept exactly as written; see rest())."""
    return strip_note(line).split()


def quoted_words(text):
    """Words where quotes keep a word together: for choices and marks, like  choices "very low" low high."""
    try:
        return shlex.split(strip_note(text))
    except ValueError:
        raise ValueError("a quote is opened but never closed")


def rest(line, word):
    """Everything after the first word, as written (commands keep their own quoting)."""
    s = line.strip()
    return s[len(word):].strip() if s.lower().startswith(word.lower()) else s


def strip_note(text):
    """Drop a ' # note' at the end of a command or text. A note's # stands alone: a space (or the line's
    start) before it and a space (or the line's end) after it. So #1c1c1c, echo a#b, quoted '#' and \\# stay."""
    out, q, i = [], None, 0
    while i < len(text):
        c = text[i]
        if c == "\\" and i + 1 < len(text) and text[i + 1] == "#":
            out.append("#"); i += 2; continue
        if q:
            if c == q:
                q = None
        elif c in "'\"":
            q = c
        elif c == "#" and (i == 0 or text[i - 1] in " \t") and (i + 1 == len(text) or text[i + 1] in " \t"):
            break
        out.append(c); i += 1
    return "".join(out).strip()


def load(path=None):
    path = os.path.expanduser(path or default_path())
    conf = Conf()
    state = {"section": None, "tab": None, "page": None, "row": None}
    _read(path, conf, state, depth=0)
    for t in conf.tabs:
        for p in t.pages:
            for r in p.rows:
                check_row(r, conf)
    return conf


def default_path():
    return os.environ.get("FATE_CONF") or os.path.join(
        os.environ.get("XDG_CONFIG_HOME") or os.path.expanduser("~/.config"), "shadow", "fate.conf")


def _read(path, conf, st, depth):
    if depth > 8:
        conf.errors.append((path, "too many includes inside includes (more than 8): stopped here"))
        return
    try:
        lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    except OSError as e:
        conf.errors.append((path, f"can't read this file: {e.strerror}"))
        return
    conf.files.append(path)
    for n, raw in enumerate(lines, 1):
        where = f"{os.path.basename(path)}:{n}"
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        words = split(line)
        if not words:
            continue
        w = words[0].lower()
        try:
            _line(w, words, line, where, path, conf, st, depth)
        except ValueError as e:
            conf.errors.append((where, str(e)))


def _line(w, words, line, where, path, conf, st, depth):
    if w == "include":
        if len(words) < 2:
            raise ValueError("include needs a file, like: include ~/.config/shadow/fate.d/*.conf")
        pat = os.path.expanduser(rest(line, "include").strip("'\""))
        if not os.path.isabs(pat):
            pat = os.path.join(os.path.dirname(path), pat)
        found = sorted(glob.glob(pat))
        if not found and not glob.has_magic(pat):
            raise ValueError(f"include: no such file {pat}")
        for f in found:
            _read(f, conf, st, depth + 1)
        return
    if w in ("look", "keys") and len(words) == 1:
        st.update(section=w, tab=None, page=None, row=None)
        return
    if w == "tab":
        name = rest(line, "tab")
        if not name:
            raise ValueError("tab needs a name, like: tab WEAVE")
        t = conf.tab(name)
        if t is None:                       # the same tab in two files: their pages join
            t = Tab(name, where)
            conf.tabs.append(t)
        st.update(section="tab", tab=t, page=None, row=None)
        return
    if w == "page":
        if st["tab"] is None:
            raise ValueError("a page must be inside a tab: write `tab NAME` above it")
        name = rest(line, "page")
        if not name:
            raise ValueError("page needs a name, like: page Sound")
        p = Page(name, where)
        st["tab"].pages.append(p)
        st.update(page=p, row=None)
        return
    if st["section"] == "look":
        if len(words) < 2:
            raise ValueError(f"look: `{words[0]}` needs a value")
        set_look_value(conf, words[0].lower(), strip_note(rest(line, words[0])), where)
        return
    if st["section"] == "keys":
        if w != "bind" or len(words) < 3:
            raise ValueError("under keys, each line is: bind KEYS COMMAND   (like: bind Super+Return needle)")
        combo = words[1]
        conf.keys.append((combo, strip_note(rest(rest(line, "bind"), combo)), where))
        return
    if w == "about":
        if st["page"] is None:
            raise ValueError("about belongs to a page: write it under `page NAME`")
        st["page"].about = strip_note(rest(line, "about"))
        return
    if w in ROW_KINDS:
        if st["page"] is None:
            raise ValueError(f"a {w} row must be inside a page: write `page NAME` above it")
        label = strip_note(rest(line, w))
        if not label:
            raise ValueError(f"{w} needs a name, like: {w} Volume")
        r = Row(w, label, where)
        st["page"].rows.append(r)
        st["row"] = r
        return
    if w in ROW_KEYS:
        r = st["row"]
        if r is None:
            raise ValueError(f"`{w}` belongs to a row: write a row (like `slider Volume`) above it")
        _row_key(r, w, words, line)
        return
    raise ValueError(f"FATE doesn't know `{words[0]}`. Rows are: {', '.join(ROW_KINDS)}; "
                     f"row lines are: {', '.join(ROW_KEYS)}")


def _row_key(r, w, words, line):
    if w in ("read", "set", "run", "help", "to"):
        v = strip_note(rest(line, w))
        if not v:
            raise ValueError(f"`{w}` needs something after it")
        setattr(r, w, v)
    elif w == "range":
        try:
            nums = [float(x) for x in words[1:4]]
        except ValueError:
            raise ValueError("range is: range LOWEST HIGHEST [STEP], like: range 0 100 5")
        if len(nums) < 2 or nums[1] <= nums[0]:
            raise ValueError("range is: range LOWEST HIGHEST [STEP], and HIGHEST must be bigger")
        r.lo, r.hi = nums[0], nums[1]
        r.step = nums[2] if len(nums) > 2 and nums[2] > 0 else 1.0
    elif w == "choices":
        if len(words) < 2:
            raise ValueError("choices needs at least one choice, like: choices off warm warmer")
        r.choices = quoted_words(rest(line, w))
    elif w == "marks":
        if len(words) < 2:
            raise ValueError("marks needs at least one mark, like: marks _ ___ _____")
        r.marks = quoted_words(rest(line, w))
    elif w == "style":
        if len(words) != 2 or words[1] not in ("words", "bars"):
            raise ValueError("style is: style words   or   style bars")
        r.style = words[1]
    elif w == "every":
        try:
            r.every = max(0.5, float(words[1]))
        except (IndexError, ValueError):
            raise ValueError("every is: every SECONDS, like: every 5")
    elif w == "admin":
        r.admin = True
    elif w == "secret":
        r.secret = True


def check_row(r, conf):
    def bad(msg):
        conf.errors.append((r.where, f"{r.kind} {r.label}: {msg}"))
    if r.kind == "action" and not r.run:
        bad("an action needs `run COMMAND`")
    if r.kind in ("toggle", "slider", "choice", "text") and not r.set:
        bad(f"a {r.kind} needs `set COMMAND` (use {{value}} where the new value goes)")
    if r.kind == "show" and not r.read:
        bad("a show row needs `read COMMAND`")
    if r.kind == "choice" and not r.choices:
        bad("a choice needs `choices A B C`")
    if r.kind == "link" and not r.to:
        bad("a link needs `to TAB / PAGE`")
    if r.marks and r.kind == "choice" and len(r.marks) != len(r.choices):
        bad(f"marks has {len(r.marks)} marks but choices has {len(r.choices)}: they go one to one")
    if r.kind == "toggle" and not r.choices:
        r.choices = ["on", "off"]


def set_look_value(conf, key, value, where=""):
    known = dict((k, v) for k, v, *_ in LOOK)
    if key not in known:
        raise ValueError(f"look has no `{key}`. Look settings are: {', '.join(known)}")
    if key in ("void", "shade", "mist", "text", "pale") and not HEX.match(value):
        raise ValueError(f"look {key}: a colour is written like #1c1c1c")
    if key not in FREE_LOOK and value not in known[key]:
        raise ValueError(f"look {key}: choose one of {', '.join(known[key])}")
    conf.look[key] = value


def look_choices(key):
    for k, v, *_ in LOOK:
        if k == key:
            return v
    return []


def write_look(path, key, value):
    """Change one look line in the file itself, keeping every other line and note as it was."""
    path = os.path.expanduser(path)
    try:
        lines = open(path, encoding="utf-8").read().splitlines()
    except OSError:
        lines = []
    start = next((i for i, l in enumerate(lines) if l.strip().lower() == "look"), None)
    if start is None:
        lines = ["look", f"  {key}  {value}", ""] + lines
    else:
        end = start + 1
        while end < len(lines):
            s = lines[end].strip()
            first = s.split()[0].lower() if s and not s.startswith("#") else ""
            if first in ("look", "keys", "tab", "include", "page"):
                break
            end += 1
        for i in range(start + 1, end):
            parts = lines[i].split()
            if parts and parts[0].lower() == key:
                indent = lines[i][:len(lines[i]) - len(lines[i].lstrip())]
                lines[i] = f"{indent}{key}  {value}"
                break
        else:
            lines.insert(start + 1, f"  {key}  {value}")
    tmp = path + ".new"
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(tmp, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    os.replace(tmp, path)


def is_on(text):
    return (text or "").strip().lower().split("\n")[0] in ("on", "yes", "true", "1", "enabled", "y")


def number(text):
    m = re.search(r"-?\d+(?:\.\d+)?", text or "")
    return float(m.group()) if m else None


def fill(cmd, value, secret=False):
    """Put the chosen value into a command. {value} is quoted so spaces and odd characters are safe.
    A secret row's value is never written into the command: it reaches it as $FATE_VALUE only."""
    if secret:
        return cmd.replace("{value}", '"$FATE_VALUE"')
    return cmd.replace("{value}", shlex.quote(str(value)))


def report(conf):
    """What `fate check` prints."""
    out = []
    rows = sum(len(p.rows) for t in conf.tabs for p in t.pages)
    pages = sum(len(t.pages) for t in conf.tabs)
    out.append(f"{len(conf.tabs)} tabs, {pages} pages, {rows} rows, {len(conf.keys)} keys, from {len(conf.files)} file(s)")
    for where, msg in conf.errors:
        out.append(f"  ✗ {where}: {msg}")
    if not conf.errors:
        out.append("  ✓ no mistakes")
    return "\n".join(out)
