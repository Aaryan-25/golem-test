# Brief for all Mantle workers (Golem 6)

Golem is the user's own operating system for his Dell Latitude 3180 (UEFI, Intel N3350). MANTLE is its room maker: our own QEMU, in his small C, using VT-x. State on the branch `mantle`: rooms with memory walls (EPT),
screen, keys, saves; PIC, PIT, UART, RTC, keyboard controller, MSRs; a small Linux; and Golem itself as the BIOS of a room that starts from a disk image (GRUB, SYSLINUX, Memtest86+ all start). You own one part.

READ FIRST: golem.c (which kind of C is allowed), mantle.c, notes/MANTLE.md, then mantle/plugs.c, extra.c, keep.c, parts.c, chips.c, room.c, bios.c, disk.c, and test/rooms/run.sh.

RULES
- Work only in your own worktree (a copy of your own), on its branch. Commit there often, in small steps that build. Don't push, don't touch `main`, no GitHub Actions, no publishing, no tasks in golem-reports, no deleting of others' things.
- Change only the scripts you own. In shared scripts (parts.c, room.c, bios.c, keep.c, chips.c, start.c, typing.c, golem/open.c) make only the few small lines you really need, so that joining stays easy; say in your report which.
- The C: only u64 and u8 (and pointers to them), plain functions, enums, arrays, strings; no structs, no ternary, no macros, no static, no ~ operator, no libraries. Compare how the other scripts do it. Everything in one namespace: give your functions
  names with your part's name in front, and grep for a clash. It MUST build with clang (sh builder/build.sh /tmp/NAME-out: warnings are errors) AND with Golem's own compiler (cd test; see /tmp/both.py: change the path in a copy to your worktree).
- Comments in plain simple words that explain the logic to him, a beginner, as the other scripts do: a header that explains what the part is in a real PC and how it's done here, then a line for each function. English, no jargon without an explanation.
- What a part must remember lies in the room's extra memory (mantle/extra.c gives you 64 KB at your X_ number), or it's lost in a save. Globals only for things that can be worked out again in NAME_wake().
- SAFETY FIRST: the room is the enemy. Every number, place, length and index that comes from the room is checked before Golem uses it (against room_size, array sizes, disk size, overflow). A room must never read or write anything of Golem's, never
  hang the loop (bound every loop that a room controls), and never make Golem divide by zero. Don't tell a room that it's in a room.
- No code copied from QEMU, Bochs, SeaBIOS or others: write it yourself from how the hardware works. Third-party systems for testing are only "unopened packages" and stay out of the repo unless the brief says so.
- TESTS: test/rooms/run.sh runs Mantle under Bochs (has VT-x). DISK=x.img LONG=40 bash test/rooms/run.sh 200 /path/x.img </dev/null starts any disk image and prints its text screen; test/rooms/disks.sh makes images (ready ones: /tmp/disks). Always add
  </dev/null and a timeout. This computer has only 2 cores and FIVE workers: keep runs short, one at a time, never loops of many runs. You may add your own test mode to fake.c (behind an #ifdef or a variable) and a script test/rooms/NAME.sh.
  Files up to about 16 MB can be handed in as image. apt-get and pip and GitHub downloads work; other sites are usually refused.
- Before you finish: run.sh (OK: rooms), the grub image, ATTACK=5 ROOMS=60, and your own tests must all be good; both compilers must build.
- Report HONESTLY at the end, short: what works (and how it was proven), what doesn't, what wasn't tried, the commands added, changes in shared scripts, and the last commit. Never call something done that wasn't seen to work.
- Stop after your list is done, or when a piece has resisted three real tries: then write down what you know about it, leave it out in a clean way, and go on.
