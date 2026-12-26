# Four chats: who does what

**Since 26 December three chats work by `plan-26dec/START-HERE.md`: that counts, not the table below.**

His idea, 23 Dec 2026, 20:00: "only four chats, one doing the mantle work, one doing the work we discussed here (including preparing it for install?), one looking at the looks, and one debugging the
entire time, clean code, code logic file organisation of its, and pushing for updates, all getting to test the system in slots." This replaces the bigger splits in `MANTLE-CHATS.md` and
`HARDWARE-CHATS.md`: from those, only the order of the jobs and the technical notes still count. `DECISIONS.md` says how he works: read it first.

| Chat | Branch | Its work | Its folders |
|---|---|---|---|
| **MANTLE** | `mantle` | rooms and saves: `MANTLE.md`, and all jobs of `MANTLE-CHATS.md`, one after another | `mantle/` |
| **HARDWARE** | `hardware` | drivers (`HARDWARE-CHATS.md`: POWER, SOUND, TOUCH, AIR, one after another), health checks, the faster processor mode. Install last of all, only when he says so | `drivers/`, `carapace/health.c`, `eye/health.c`, `golem/speed.c` |
| **LOOKS** | `looks` | how everything looks: Lantern, the sand, Spider, Eye, Needle | `lantern/`, `spider/`, `eye/`, `needle/` |
| **KEEPER** | `main` | finds and mends bugs, cleans and explains the code, sorts the files, joins the branches, publishes, gives out the slots on the Dell | everything else, and joining |

## Rules

- **First list exactly what you'll build, in plain words, and wait for his yes.** Then go on without stopping.
- **Work on your own branch, never on `main`.** Fetch `main` often. Need something in another chat's folder? Write it in your own file, under "Asked of the others".
- **No chat publishes except KEEPER** (his words, 20:06). KEEPER needs no yes from him (his words, 20:24: "U dont need my yes"). Only KEEPER joins code into `main` and publishes (`builder/keeper/publish.sh`; GitHub's minutes are used up), whatever older notes say. Whatever is on `main` goes to his Dell by itself with the next publish. KEEPER raises the version numbers when joining.
- **A slot** = your work is joined and published, and your test runs on the Dell. How it goes now: see below.
- **KEEPER cleans only what's finished**, one folder at a time, and writes below which one, so nobody works in it meanwhile. Cleaning = explaining in plain words and sorting, never removing his code. Small
  bugs it mends itself, big ones go to the chat whose folder it is.
- The branch `speed` is joined since Golem 29: he said yes (23 Dec, 21:49).
- When you stop, write two lines in your own file: what's done, what's next. (Notes may go straight to `main`.)

**THE MUST RULE (his words, 24 Dec, 18:48): no update without redoing the third stage: clean the code, explain its logic, make both guides true again. `guides/DEVELOPER.md`, chapter 1, says how; `publish.sh` refuses otherwise.**

**Before every change, and before every publish: `MUST-STAY.md`. What stands there is only changed with his yes, also by chats that otherwise need none.**

## Whose slot is it

**The Dell is free since 24 Dec, 09:00.** The night chat (KEEPER and MANTLE, the other account) is done.

**How slots work now** (his words, 21:16: "give the other chats their slots quickly", 21:22: go on until morning without him). So that nobody waits for anybody:
1. When your branch is finished: merge `main` into it, push it, and write ONE line in your own file (`notes/chats/`), beginning with `READY: branch, commit`. Without that line KEEPER doesn't join it.
2. Put your test for the Dell in golem-reports, `golem6/waiting/NAME.txt`. KEEPER moves it to `tasks/` as soon as the Dell has your version, whoever's slot it is. Read the answer in golem-reports yourself.
3. Don't wait for the answer: go on with your next piece on your branch.
4. KEEPER looks about every ten minutes, and joins everything that has a line. Several chats can go out together.
5. At night no task may make noise, change the brightness, need his hands or his eyes, or install anything. Those go to `golem6/later/`.

In a `play`, begin with `<back><back><back>`: the first key only wakes Lantern.

## Being cleaned now

`needle/` is done (lines opened up). Of `golem/`, these wait until your branches don't change them: `open.c`, `play.c`, `commands.c`, `screen.c`, `start.c`; and `carapace/auto.c`, `health.c`. Done: `golem/internet.c`, `encryption.c`, the rest of `carapace/`, and (crowded lines opened up, logic beside it; the machine code is the same to the last byte): `diary.c`, `programs.c`, `ears.c`, `scripts.c`, `files.c`.

## What each chat writes, and where

Each chat has a file of its own in `notes/chats/`: `MANTLE.md`, `HARDWARE.md`, `LOOKS.md`, `KEEPER.md`. There stand its READY line, where it stands, and what it asks of the others. **Write only in your own file, and read the other three
when you begin a new piece.** This file (`CHATS.md`) is KEEPER's. (Since 23 Dec, 21:35: before, everybody wrote here, and the writings clashed all the time.)
