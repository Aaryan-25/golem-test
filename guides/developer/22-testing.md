# 22. Testing

On the building computer (clang, lld, QEMU, OVMF, mtools, python3-cryptography):

| Command | What it tries | How long |
|---|---|---|
| `python3 builder/guides.py --look` | tidy, explained, guides true | seconds |
| `python3 test/eye.py` | the guard: does Eye say something false? | 1 min |
| `python3 test/compiler.py` | Golem's own compiler | 1 min |
| `ROOMS=1 python3 test/minus.py IMAGE` | does a sum go below zero where nobody wants it? | 8 min |
| `python3 test/maths.py` | the encryption, against two others | 1 min |
| `python3 test/every.py IMAGE` | every command, and slips | 2 min |
| `SLOW=2 python3 test/quick.py` | open, write, build, a broken Needle | 10 min |
| `python3 test/menu.py IMAGE` | Needle's menu, extensions, clashes, one that hangs | 6 min |
| `python3 test/guide.py IMAGE` | the guide on the laptop: links, searching, and updates that aren't in the guides | 5 min |
| `python3 test/look.py IMAGE steps` | real keys, and pictures as wide as the Dell | as long as you ask |
| `python3 test/carapace.py FOLDER` | tasks, updates, a frozen Golem, a false GitHub | 15 min |
| `STICK=1 WORK=/tmp/stick python3 test/carapace.py FOLDER` | the same pendrive with a false GitHub, after `test/stick.py` | 4 min |
| `python3 test/stick_parts.py` | which name belongs on the pendrive, and the lock with a password | 30 s |
| `NEWER=FOLDER2 python3 test/stick.py FOLDER` | a pendrive of Golem's own: made, started, locked, pulled out, updated (`NEWER`: a build with a newer Spider) | 10 min |
| `test/rooms/run.sh` | rooms and their walls (Bochs) | long |
| `test/disks/desk.sh` | disks that stay, saves and last moments, with the power cut at every write | 1 min |

A pretend PC says nothing about the Dell's chips, its speed or its screen. "Works on the Dell" is only true when a report or he says so.
If you only changed notes and spaces, compare the programs: they have to be the same to the last byte.

`python3 test/film.py IMAGE OUT.png SECONDS` films the start: only the pictures that differ, side by side, with their times. `FAST=1` with `test/look.py` runs real rooms, on a computer with an Intel processor (about half of GitHub's).
`test/look.py` is the quickest way to see a page: `python3 test/look.py OUT/golem6.img w:48 "t:settings" k:ret w:3 p:a` types, waits and takes a picture; `test/sheet.py` puts several beside each other.
Tests that ask for a script by the name it had before the tree get its pieces through `test/tree.py`.
**Failing already before 25 December, and not mended:** `test/mend.py` stops in Needle's menu (seen 26 December, also without the pendrive's changes); `test/drivers/blue_mock.py`, and the second half of `test/drivers/keys.py`. They need pretend pieces for newer functions.

**Below zero.** Golem's numbers are never negative: 40 - 56 becomes a huge one. Pictures and time use that on purpose, and ask with `>> 63`, `less` or `size_`. Everywhere else it's a mistake, and one that is hard to see. `test/minus.py` builds all six programs with a check after every minus, uses them, and tells each place. If yours is told: write the question the other way round (`a + b > c` instead of `a > c - b`), or, if it's meant, put it into the list `KNOWN` there with the reason. What goes to the Dell has no such checks, so nothing is slower there, and nothing can stop because of them.
