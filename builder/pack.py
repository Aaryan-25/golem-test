# pack.py FOLDER LIST OUT: a list (golem.c or needle.c) and every script it names, in one text, the same way as pack_scripts in golem/code/scripts.c does it.
import sys, re, os
MARK = "//#script "
def pack(folder, list_="golem.c"):
    main = open(folder + "/" + list_, newline="").read()
    if main.startswith(MARK): return main                  # packed already
    out = ""
    for name in [list_] + re.findall(r'^#include "([^"\n]+)"', main, re.M):
        t = open(folder + "/" + name, newline="").read(); assert "\n" + MARK not in "\n" + t, name
        out += MARK + name + "\n" + re.sub(r'^#include "', '//#include "', t, flags=re.M) + ("" if not t or t.endswith("\n") else "\n")
    return out
def unpack(text, folder):                                  # the other way round
    parts = ("\n" + text).split("\n" + MARK)[1:]
    for i, part in enumerate(parts):
        name, t = part.split("\n", 1); t = re.sub(r'^//#include "', '#include "', t, flags=re.M) + ("\n" if i + 1 < len(parts) else "")     # (the split took one away)
        os.makedirs(os.path.dirname(folder + "/" + name), exist_ok=True); open(folder + "/" + name, "w", newline="").write(t)
if __name__ == "__main__":
    t = pack(sys.argv[1], sys.argv[2]); open(sys.argv[3], "w", newline="").write(t); unpack(t, sys.argv[4])      # and the tree, for the pendrive
