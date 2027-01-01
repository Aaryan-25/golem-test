# tree.py: a script by the name it had before 25 Dec 2026, when long ones were cut into pieces: all its pieces, one behind the other (notes/TREE.md).
import re, os
R = os.path.dirname(os.path.abspath(__file__)) + "/.."
MOVED = {m[1]: re.findall(r"`([^`]+)`", m[2]) for m in re.finditer(r"^\| `([^`]+)` \| (.+) \|$", open(R + "/notes/TREE.md").read(), re.M)}
def read(name): return "\n".join(open(R + "/" + n).read() for n in MOVED.get(name, [name]))
if __name__ == "__main__":
    import sys; print(read(sys.argv[1]))
