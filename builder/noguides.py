# noguides.py: in this repo there are no guides. So guides.txt gets only what Golem looks for (which scripts and versions), and no text.
f = "builder/build.sh"; s = open(f).read(); a = 'python3 "$here/guidepack.py" "$O/guides.txt" "$code"'; assert a in s
open(f, "w").write(s.replace(a, 'python3 -c \'import sys; sys.path.insert(0, sys.argv[1]); import guidepack as g; open(sys.argv[2], "wb").write(g.finish("", sys.argv[3]))\' "$here" "$O/guides.txt" "$code"'))
