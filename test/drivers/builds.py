import os; import sys; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)) + "/.."); import own
h=own.load(own.scripts("needle"),True); r=own.compile_(h.first,own.scripts("golem").encode()); print("own compiler:", len(r) if isinstance(r,bytes) else r)
