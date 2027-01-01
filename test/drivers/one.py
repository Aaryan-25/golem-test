# one.py NAME: does Golem's own compiler build this program (golem, needle, mantle, danger ...)? Its size, or what's wrong.
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + "/.."); import own
r = own.compile_(own.load(own.scripts("needle"), False), own.scripts(sys.argv[1]).encode()); print(sys.argv[1] + ":", len(r) if isinstance(r, bytes) else r)
