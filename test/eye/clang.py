# clang.py: what uses what, as the ordinary compiler (clang) sees it. test/eye.py compares it with what Eye says.
import re, subprocess, tempfile, sys
from begin import pack, R
TOP = re.compile(r"^[|`]-(\w+)Decl (0x[0-9a-f]+) (?:prev 0x[0-9a-f]+ )?.*?(?:line|col|<stdin>|[\w./-]+\.c):[\d:]+(?: (?:used|referenced|implicit))* (\w+) '")
ENUM = re.compile(r"^[| ] [|`]-EnumConstantDecl (0x[0-9a-f]+) .*? (?:referenced )?(\w+) '")
USE = re.compile(r"DeclRefExpr 0x[0-9a-f]+ .*? (Function|Var|EnumConstant) (0x[0-9a-f]+) '(\w+)'")
def uses(text):                                           # one program in one text -> {(who, what)}, only names outside of functions
    f = tempfile.NamedTemporaryFile("w", suffix=".c"); f.write(text); f.flush()
    p = subprocess.Popen(["clang", "-target", "x86_64-unknown-windows", "-std=gnu11", "-ffreestanding", "-w", "-fsyntax-only", "-Xclang", "-ast-dump", "-fno-color-diagnostics", f.name], stdout=subprocess.PIPE, text=True)
    now = None; top = {}; out = set()
    for l in p.stdout:
        if l[:2] in ("|-", "`-"):
            m = TOP.match(l); now = m[3] if m else None
            if m: top[m[2]] = m[3]
            continue
        if "EnumConstantDecl" in l:
            m = ENUM.match(l)
            if m: now = m[2]; top[m[1]] = m[2]
            continue
        if now and "DeclRefExpr" in l:
            m = USE.search(l)
            if m and m[2] in top and top[m[2]] != now: out.add((now, top[m[2]]))
    assert p.wait() == 0, "clang refuses it"; return out
