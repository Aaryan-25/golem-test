# Windows XP in a room: where it stands

This repo is golem6 `main` at d22f3f2 (25 Dec 2026, 18:09; Mantle 24), copied unchanged. Goal, his words: "try to run xp there".

**26 Dec, 00:40: WINDOWS XP (SP3) WORKS IN A ROOM, on the pretend PC (Bochs), with two settings that are in Mantle and Lantern now.** Not on the Dell yet. What was changed, and how to take it over: `XP-ADOPT.md`.

**Seen:**
- installed from the CD onto an empty disk of 2 GB (the two settings were still tricks of the bench then), started from it, its desktop, the Start menu, Notepad typed in, mouse and clicks. 640 by 480; 800 by 600 came too
- with the settings in Mantle itself: started three times from that disk, no blue screen
- the network by itself: XP has a driver for the older card (RTL8029), gets an address from the door, and Internet Explorer opens a page (the bench's pretend internet, http)
- Minesweeper, Solitaire and Pinball open. Nobody played them
- `disk stays yes`: XP switched itself off, its disk was written (169 MB), a file made in XP was there afterwards, and XP started from it again
- a save: 133 MB, loaded again, its memory as before, and XP goes on
- when nothing happens, the room rests 97% of the time

**The two settings:**
1. **`hide the power saving yes` (PLAIN CPU): without it, a blue screen** near the end of setup: STOP 0xCE, `intelppm.sys`, XP's driver for Intel's power saving. The tables name a processor, so XP loads it. Why exactly the driver falls over wasn't looked into.
2. **`hide the newer interrupt chip yes` (OLD CHIP): much faster.** XP touches memory that isn't there about 2000 times a second while copying, and each touch stops the room; most likely that's this chip (fee00000), because without its table those stops are 0. Copying came to 30% in about 6 minutes instead of about 30. XP decides it once, while it's installed.

**The licence and the key:** he said yes to Microsoft's licence (25 Dec, 18:58). The key page was left empty ("optional", then "No"). XP then wants to be activated within 30 days; the key he types himself. If the date jumps by years (another bench clock, HIDE DATE switched), it asks at once and nobody can log on: so leave the date alone.

**NOT seen:** the Dell; a whole install with the settings in Mantle; real pages of the internet; https (its own browser is too old for today's); sound (there's only the old loudspeaker, no sound card); a shared folder; a newer browser; bigger games.
On the pretend PC the whole install takes about 3 hours; around 46% of the copying it stands still for a quarter of an hour, that's normal.
**No real viruses:** no chat brings or runs one (`MUST-STAY.md`, J5). `mantle attack` and `mantle attack tries` are harmless and try the same.

## Next

1. Rooms at real speed on GitHub's computers (`.github/workflows/rooms-fast.yml`; about half have Intel's processor).
2. The Dell, after the two settings are published: chapter 14 of the user's guide says how.

## The bench

`apt-get install bochs bochsbios bochs-term vgabios seabios nasm xorriso clang lld`, and Python's pillow. The CD into a folder under /tmp, never into the repo; the keys neither.
The room's settings in a file (`/tmp/xp/room.txt`): `disk xp.iso`, `memory 256`, `internet yes`, `disk stays yes`, and the two above.
Install: `WHO=1 BIGPEN=1 SETTINGS=/tmp/xp/room.txt LIVE=/tmp/xp/ser.txt DISK=xp.iso NEWDISK=2 MEGA=256 PIC=/tmp/xp/pic/a HEAVY="wait 15|text|live" bash test/rooms/run.sh 28000 /tmp/xp/xp.iso`
Start again: `HASDISK=/tmp/xp/winxp.img DAY=3 NET=1 KEEPDISK=/tmp/xp/after.img` instead of `NEWDISK=2`.
Tell it what to press: `python3 test/rooms/say.py $(cut -d' ' -f1 /tmp/xp/ser.txt.where) "keys ~|wait 12|text"`
Pretend time runs away while XP rests, so menus and questions close by themselves: put what belongs together into one line. A jumping logo is the screensaver.
