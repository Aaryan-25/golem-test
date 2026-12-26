# 6. The programs

`program(i)` in `golem/code/programs.c` gives their names: 0 golem, 1 needle, 2 lantern, 3 eye, 4 spider, 5 mantle. The same order is in `fingerprint.txt` on GitHub, in `publish.sh` and in `install`. A seventh one needs all of these places.
`danger.c` is not one of them. It's Mantle's scripts with `DANGER = 1`, for a pendrive of its own, without internet, token or texts.
## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `golem/code/scripts.c` | Taking a program's scripts apart and putting them together. If it differs from `builder/pack.py` by one byte, every update looks as if he had changed something | `build` on a pretend PC, and `test/compiler.py` |
| `golem/code/programs.c` | Updates, fallbacks, and keeping what he changed | `test/mend.py`, `test/carapace.py` |
