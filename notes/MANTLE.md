# Mantle of Lies: our own QEMU, rooms and saves

His words, 23 Dec 2026, 18:54, put in order. He said yes to building it, one step after the other, without stopping. `DECISIONS.md` says how he works.

**Four chats work on this at the same time: who does what, and the rules, are in `MANTLE-CHATS.md`.**

**26 December 2026: a room is a save, and four words in Lantern** (branch `four-words`): what was built, seen and not seen stands in `chats/MANTLE-26DEC.md`; how it works in the developer's guide, chapter 20. Where the text below says "virus room" or lists more words, that's how it was before.

## The result

- **A complete QEMU of our own.** A room is a whole pretend PC, made by our code and by the processor's own room maker (Intel calls it VT-x).
- **The mainframe is the BIOS of the saves.** Golem as it is now starts first, stays underneath, and decides everything a room gets: memory, time, disk, internet, keys, screen.
- **Rooms to use and throw away,** for viruses, malware and games.
- **Saves at any time, with one key:** the room's memory, processor and disk, exactly as they are at that moment. Going back = loading a save.
- **Esc brings Lantern, any time.** The room stands still meanwhile. From there: go on, save, load, throw away, start another.
- **Saves share nothing with each other,** except through shared folders. A shared folder is a room of its own: a room gets it only if its settings say so.
- **A save doesn't know that it runs in a pretend PC.** It sees an ordinary processor, ordinary parts, and time that runs on evenly.
- From before (19 to 22 Dec): one room runs at a time; a save is a copy, nothing is rebuilt; the mainframe is never deleted, everything else is expendable.

## What he wants to do with it (his words, 24 Dec, 00:19)

"There was also a lot of mantles testing. I should be abled to install any kind of virus, a browser and golem, windows, or heavy linux on it, and decide permissions, etc. There was much more. Have multiple workers then."

What each one needs, so the order is clear. Everything stands on the first two lines:

| To install in a room | It needs |
|---|---|
| (for all of them) | the BIOS of the room, a pretend disk, saves of big rooms (steps 3 and 4) |
| **Permissions**: what each room may do (disk, internet, shared folders, screen, time, memory) | a settings file for each room, obeyed at every door; then Lantern's page ROOMS (step 5) |
| **Golem in a room** | **works on a pretend PC (24 Dec, `mantle golem`)**: see "A room with a UEFI" |
| **A heavy Linux** | 64 bits, a disk of several GB (a second part on the pendrive: **ask him first**), a picture screen |
| **A browser** | a heavy Linux, a picture screen, mouse, internet through the door that writes everything down (steps 7 and 8) |
| **A virus** | the list "Before the first virus" below, all of it, and he brings it himself. Until then only harmless programs that try the same things |
| **Windows** | all of the above, and most of the Dell's 4 GB: slow there. Last |

**His yes, 24 Dec, 00:22: a second part on the pendrive** for big disks and saves. "U may add it while im asleep as well" (00:22), so also at night. The conditions:
  - first tried on copies of the image on a pretend PC, with the power cut at every step: Golem has to start each time
  - before writing: the whole list of parts (the first and last 34 blocks) is kept as a file on Golem's part and read back; the pendrive is recognised by its own numbers and by Golem's part on it, never "the biggest disk"; the disk inside can't be chosen at all
  - only blocks behind Golem's part are used, and nothing in Golem's part changes. The list of parts at the end is written first, then the one at the front, each read back
  - if anything looks different from what is expected, nothing is written, and he decides in the morning
  - the token never goes to GitHub or into a report. (He was asked to copy token.txt himself; not known whether he did)
**What was built for that** (branch `night-part`, 24 Dec, 03:00; only on pretend PCs, never on the Dell): `part look` (only reads, works in a task) and `part make` (he types yes; not from a task), in `carapace/part.c`. FAT32, because the firmware and every other PC can read it.
Its files begin with `2:`, as in `2:\mantle\disks`. Mantle looks on both parts, and puts new saves on the second. Disks over 64 MB are read piece by piece (`mantle/big.c`), up to 4 GB. Tests: `test/part/make.py`, `cuts.py` (the power cut after each write), `wrong.py`, `ways.py`, `big.sh`.
Block 0 is never written: there's no spare one, and half a block 0 stopped the pretend PC from starting. **First step on the Dell: a task with `part look`.** Not known there: whether its firmware calls the SanDisk "can be pulled out" (if not, part make refuses), and how it reads the lists.

**His real pendrive is laid out differently** (`part look` in a task, 24 Dec; Rufus wrote it, it seems): the first list at blocks 2016 to 2047, right before Golem's part, room from 2048, the second head at the real end already. Since `day-e` (24 Dec, 08:30) `part` knows that too: the first list may lie anywhere from block 2 to right before Golem's part, and stays there.
Because the end can't be written while it's the spare one that counts, a second pair (list and head) goes behind Golem's part first; see the top of `carapace/part.c`. If the spare one is odd, `part look` says its numbers too. Not known: where the spare list lies on the real pendrive (`part look` says no if it's odd).
Tests: `LAYOUT=rufus` before `make.py`, `cuts.py`, `wrong.py`, `ways.py` (`make.py IMAGE FOLDER 59153` = the true size; `EVERY=8` before `cuts.py` = fewer starts), and `test/part/desk.sh`: the same code on Linux, stopped after every write, eight layouts, no pretend PC.

He also allows GitHub's minutes up to their limit. (They were used up on 23 Dec. Don't raise the limit.)

**Pictures in a room without a graphics driver** (he asked, 24 Dec): the room gets a pretend, simple screen: a piece of its own memory where each dot is a number (as QEMU's plain VGA, or the picture the BIOS calls VBE and UEFI calls GOP). The system inside uses the simple driver it has for that. Mantle copies what changed onto the real screen, through the firmware's picture memory (2.7 ms for a whole picture on the Dell since `drivers/picture.c`). Everything is drawn by the processor. 3D and video by the graphics chip only by giving the real chip to one room (IOMMU), and then that room's own driver drives it: the Asus, step 11.

**One screen: Lantern over any save** (his idea, 24 Dec, 00:24: "let the lantern be summonabke from any save, just like it. No two screenz"). The mainframe always owns the real screen; a room only ever draws into its own memory. So there is one picture, in layers: at the bottom the room's, on top Lantern when it's called.
- One key, in every room, whatever runs in it: the room stands still, its last picture stays (darker), Lantern comes up over it. The same key, or GO ON: Lantern goes, the room goes on where it was. No black moment, no change of the screen's size.
- The room never notices, and can't draw over Lantern or read what's on it. A room can't fake Lantern either: the key goes to Mantle first, always.
- **The key (he agreed, 24 Dec): Esc held for half a second = Lantern. A short press belongs to the room.** F1 is the room's Esc too. Built on `night-uefi`:
  - The firmware never says when a key comes up. So Mantle looks at the keyboard's own port (60) without taking anything out of it: 1 = still down, 129 = it came up. Then a short Esc is in the room at once. If the port says something else (USB keyboard), Mantle goes by the key's own repeating (slow first, then fast). Then a short Esc reaches the room up to 0.8 seconds later, or as soon as another key follows. The way out in any case: Esc five times within two seconds.
  - Lantern lies over the room's last picture, four times darker. Not over the white face ("paper").
  - `mantle keys` shows what a PC tells about Esc; no room needed. **Pressed on the Dell on 24 Dec: it stood still after its first line, and the owner cut the power.** Why, found and repeated on the pretend PC: since the change of 01:55 the
    pretend keyboard gives its last byte again when nothing new is there, and the loop in this command waited for a 0: endless after the first key. Rooms don't have that loop. Mended; it ends after 30 seconds, with F10, or with the same key five times.
    It has a note of its own now (`mantle\keys-trying`): a power cut puts only this command aside (`mantle keys again`), not Mantle. In `mantle\trying` stands which command it was, and Golem says it.
  - Mantle doesn't read the keyboard's door (port 60) any more: that could take bytes from the firmware's own driver. So a short Esc reaches the room after three quarters of a second, or at once with the next key; F1 is Esc without waiting.
    **F12 always calls Lantern**, whatever Esc does. On the pretend PC: `HOLD=1 test/rooms/run.sh 280`. Real fingers on the Dell: not tried yet.
  - In a task: `<hold>` = Esc held. `<esc>` is now the room's own Esc.
- 3D later (the Asus, two graphics chips): the big chip goes to the room and draws into memory, the mainframe keeps the small chip and the screen, copies the finished pictures, and Lantern still lies on top. To be found out: whether that works with this Asus. With only one chip (the Dell) a room never gets the real one.

From 24 Dec, 01:30 (his words, 00:45; before: 02:00) to 09:00 the chat on the other account is MANTLE and KEEPER, with several workers at once (his words, 00:16 and 00:19).

## How it works, in five lines

1. Golem asks the processor for a room, and gives it a piece of memory. The room can't see or touch any other memory: the processor looks at every single step.
2. The room's own code runs straight on the processor, so it is nearly as fast as without a room.
3. When it wants something from outside (a key, the disk, the screen, the time), the processor stops it and wakes Mantle.
4. Mantle answers as the real part would, or refuses, and lets it go on. The room notices nothing.
5. Many times a second Mantle gets its turn anyway, so a room that hangs can always be stopped.

## The steps, in this order

| | Step | It's done when | State |
|---|---|---|---|
| 1 | **The engine and the walls**: can this PC make rooms? A first room, the wall, the freeze guard | the Dell's report says so | **done**: proven on the real Dell 23 Dec, 19:31 (Mantle 2) |
| 2 | **A room with a screen and keys**: text screen, keyboard, clock, Esc for Lantern. And already: saves of a small room (F5, F9) | you can type inside a room | works on the Dell since 23 Dec (Mantle 3), see "Where it stands" |
| 3 | **A whole pretend PC**: the start as on a real PC, interrupts, timers, and a BIOS inside the room | a small Linux starts from memory | |
| 4 | **Disk and saves**: a disk that is a file, one key to save, load, copy, throw away | a room goes on where it was after switching the laptop off | |
| 5 | **Lantern's page ROOMS**: start, save, load, what each room may do | everything works without typing a command | |
| 6 | **Shared folders**, each one a room, only for the rooms that are allowed | a file goes from one room to another, and only that way | good on a pretend PC (`mantle shared test`); the Dell is next |
| 7 | **A picture screen, mouse and sound** | a room shows pictures | |
| 8 | **Internet, only for rooms that may**, through one door that writes down everything | a page opens in one room, and another room stays offline | good on a pretend PC (`mantle net test`); the Dell is next |
| 9 | **The lie made better**: the names of the parts, the processor's answers, the time | the usual tests for "am I in a pretend PC?" say no | |
| 10 | **The virus room**: no internet, no shared folders, thrown away afterwards, with a report of what it tried | see "Before the first virus" | |
| 11 | **Windows, then games**; the graphics card given to a room (the Asus) | | |

## Honest limits

- **No walls are perfect.** Big makers of such programs find holes in theirs too, and ours is new. See "Before the first virus".
- **A lie can be found out.** A program that measures time very exactly can suspect something. We can get past the usual tests, never past all.
- **The Dell is small:** 4 GB of memory, two slow cores. Rooms for Linux and old games: yes. Windows 10: slowly. New games: no, they need the Asus and its graphics card, and Golem 6
  has never run there.
- **Golem waits while a room runs** (one core for now), so tasks and updates wait too.
- **Room for saves:** Golem's part of the pendrive is only 64 MB; the pendrive has 64 GB. Step 4 needs a second part on it. That is asked before it's made, because it changes the pendrive's own list of parts.
- **Not ours, but needed inside a room** (step 3 and later): a BIOS (SeaBIOS or OVMF) and Linux. They come as "unopened packages", with their source kept with the system, as decided on 23 Dec.

## How a room is used now (step 2)

`mantle room`, or ROOM in Lantern. Its keys: **Esc held** Lantern, and the room waits (GO ON goes on where it was; a restart of the laptop ends it, a save doesn't) - **F5** save - **F9** back to the
newest save - **F10** throw it away, its memory is wiped - **F1** is Esc for the room itself. Also as commands: `mantle room new`, `load`, `throw`, and `test` (does all of it without keys; works in a task).
Saves lie in `mantle\saves`, only pages that aren't empty, with a fingerprint. For now the room only runs a little typing program: a real system is step 3.

## Where it stands (23 Dec, 19:48: he stopped it here, to look at it later)

- Published, and proven on the real Dell: step 1 (19:31, Mantle 2) and step 2 (19:37, Mantle 3: screen, keys, clock, Esc to Lantern, save and back). It is NOT a complete QEMU yet: no Linux, disk, internet.
- Not pressed on the Dell yet: F5, F9, F10, and going back into a room that waits.
- Two faults seen in the photos of 19:37, both mended on the branch **`mantle`** (23 Dec, 20:30; waits for KEEPER):
  - **Black after a room.** It wasn't slowness: a task runs while Lantern sleeps, so Lantern came back asleep, black, and the first key only woke it ("mantle" became "antle"). Seen the same on a
    pretend PC. Now Golem wakes it. (`mantle-later` took the pendrive for the cause: don't use that branch any more.)
  - **Mantle's words over Lantern's picture.** Now they lie on the desk, and Golem shows them where they belong.
- The safety note (`mantle\trying`) is there around every room, and gone while a room waits. Switching the laptop off inside a room looks like a hang, and sets Mantle aside: Esc first.
- Next: step 3, a small Linux inside a room. He said on 23 Dec, 20:13, that the MANTLE chat needn't ask him for a yes.

### For the next slot (a task, after KEEPER has published)

```
mantle room test
play mantle room new<enter><wait 3>one<f5><wait 3><photo> two<wait 1><f9><wait 3><photo><esc><wait 1><photo><wait 2><photo>
play mantle room<enter><wait 3><photo><f10><wait 3><photo>
```

Good is: the save test says yes and how long the safety note takes; after F9 " two" is gone; Lantern's words are there soon after Esc; the room that waited is still as it was; F10 brings the words "The room is wiped, and gone".

## The room with the browser (24 Dec, noon; `test/rooms/browser/`)

- **In Lantern: ROOMS, BROWSER** (`mantle browser`). The first time its disk is fetched from the branch `disks` (47 MB, 16 pieces, `carapace/get.c`) onto the pendrive's second part, and `mantle\rooms\browser.txt` is written: 512 MB, internet yes. After that it starts at once. If he changed those settings, his count.
- The disk: Linux 6.8 (our own choice of switches, 2.4 MB), X, and the browser NetSurf 3.11, all Ubuntu's own packages, only the files that are needed. It can't be written on; what changes lies in the room's memory, and so in its saves. `test/rooms/browser/make.sh FOLDER` makes it, `builder/pieces.sh browser IMAGE OUT` cuts it into pieces.
- It says so if the room may not go out, and if the laptop is offline (then it looks again every 20 seconds).
- **Seen on the pretend PC (pictures):** it comes up by itself; mouse and keys; a page with a picture opened, its link clicked; both "no internet" pages; saved (136 MB) and loaded, its memory as before; a pendrive that gets full in the middle of the save: nothing half stays, the save before stays, the room goes on. It rests 99% of the time while nobody touches it.
- Tried without a room, on the building computer: an encrypted page (https) from a server of our own opens, and one with a wrong certificate is refused.
- **Not known:** the Dell; real pages of the internet. NetSurf runs no programs in pages here (JavaScript is off), so many big sites work badly or not at all. The small search box at the top right goes to Google, which probably won't work that way; the one on the first page goes to DuckDuckGo's plain page. No Chinese or Japanese letters.
- A bigger browser that can do today's web apps (WebKit) would need a much bigger disk and about 1 GB for the room. Not begun.

## A room with a UEFI (24 Dec, night; `mantle/uefi.c`)

The UEFI isn't ours: OVMF, an unopened package (`mantle/uefi/ovmf.fd`, 3.5 MB, licence and source beside it). The other way, a very small UEFI of our own, was looked at and left: Golem alone would need some
40 functions and a FAT driver, and Windows and Linux would still need the real thing. OVMF needed about 200 lines: its place at the top of 4 GB, the board 440FX, the simple picture card, a fast timer, and a window for the ACPI tables.

- `mantle golem`: Golem in a room. Mantle makes its disk (48 MB, in memory) out of the pendrive's own `.c` files and newest programs. Nothing else goes along: no token, no Wi-Fi keys, no notes, no saves.
- `mantle uefi NAME`: a disk from `mantle\disks`, started by a UEFI. `mantle golem test 60`, `mantle uefi test NAME 60`: without a screen, for a task. Behind them `memory 512` works as with `mantle disk`.
- **Seen to work, all on the pretend PC Bochs, nothing yet on the Dell:** Golem comes up to Lantern, takes keys, opens Needle, restarts; saved and loaded; held Esc and GO ON; Ubuntu's own Linux 6.8 starts by UEFI with its ACPI tables.
- Not tried: building Golem inside the room, the mouse there, switching off from inside, internet in such a room, how fast it is on the Dell.
- A room doesn't hide here that it's a pretend PC: OVMF, its board and its picture card say so. For the virus room, use a room with a BIOS.

## ReactOS installed onto a disk (24 Dec, 17:30, branch `react-setup`): WORKS ON THE PRETEND PC

**Seen in pictures, on Bochs, with his boot CD (0.4.17-dev-1495) and an empty disk of 2 GB:** the text setup makes a partition, formats it and copies its files (about 5 pretend minutes); the room restarts from its own disk; "Installing devices" (some 5 minutes); it restarts once more, and at about 950 s the desktop is there, with the Start button and a clock that goes on until 1675 s. Nothing in Mantle had to be mended for it.
**How:** the CD was changed in three places so that nobody has to answer: `UnattendSetupEnabled =yes`, `DefaultOS=Setup_Debug`, a short wait (same lengths, bytes put in place). The original CD asks its questions by keyboard; that way wasn't tried. `LIVE=ser.txt DISK=auto.iso NEWDISK=2 MEGA=256 PIC=folder/s HEAVY="wait 620|shot|..." test/rooms/run.sh 7000 auto.iso`
**Bench mended:** it stopped as soon as "END" stood anywhere in what the room said; now only for a line of its own.
**NOT seen:** the Dell; a save of this room (the bench has no memory for such a big file; Mantle said NOT SAVED and stopped cleanly); `disk stays yes` with it; a mouse click or an opened program; sound; internet; Windows XP itself.
**For the Dell, when it's MANTLE's turn** (not before the install): the CD in `2:\mantle\disks`, `mantle disk new react 2`, a settings file with `disk react.img reactos.iso`, `memory 256`, `disk stays yes`. The setup writes several hundred MB, and a save before the first stop would hold all of that: so switch ReactOS off properly first (then it goes into the disk's own files), and save later.

## ReactOS, the step before Windows (24 Dec, 15:20; branch `more-react`): ITS DESKTOP COMES ON THE PRETEND PC

**Seen in pictures, on Bochs, with the owner's CD (a debug build that calls itself 0.4.15-dev):** the starter; the start picture; "Installing devices"; after about 7 pretend minutes the window "ReactOS LiveCD" (language, keyboard); Enter; "Run ReactOS Live CD"; Enter; and at 588 s the desktop with its icons, the bar and the clock, which goes on (three more pictures, up to 861 s). The mouse's arrow moves, the keyboard's Enter works. When nothing happens, it rests.
**Not tried:** the Dell; a program opened on the desktop; the mouse's buttons; a save of this room; the internet in it; sound; installing it on a disk.
**Slow, on the pretend PC:** nearly all of the time is "Installing devices", where it reads the CD in small pieces, and each piece costs some 30 stops. How long it takes on the Dell isn't known.

A CD this big needs the HEAVY mode of run.sh (otherwise it's cut off). The CD lies in a folder of its own under /tmp, never in the repo:
`LIVE=/tmp/ros/ser2.txt DISK=live.iso MEGA=256 PIC=/tmp/ros/pic/q HEAVY='wait 60|shot|wait 180|shot' bash test/rooms/run.sh 1100 /tmp/ros/live.iso`

**What stood still, and was mended:** after KBDCLASS.SYS ReactOS cuts the mouse's wire (74 into the keyboard chip), begins the mouse anew, and waits for its answer. A real chip switches the wire on again when somebody talks to the mouse; ours didn't, so the answer never came (`mantle/mouse.c`; line "mouse" in react.sh).
**The official CD (0.4.15) stopped with a blue page, STOP B4, "the video driver failed to initialize", mended:** its picture driver asks the BIOS from v86 for the list of big pictures, into a page that isn't there yet. A real BIOS would touch it, and the system would bring it; ours wrote into nothing. Now the room gets that mistake first, and asks again (`page_missing` in `mantle/bios.c`; line "v86 page" in react.sh). Seen after it, at 80 s: its picture in 800 by 600; not run on to the desktop. Other BIOS calls into such a page aren't looked at.
**And made quicker:** the CD knows the quick way (DMA) now, and the chip notes every pull of its line (`mantle/ide.c`; "REACTCD 1" in react.sh). Our small Linux has no driver for CDs, so `DISKS=cd` can't be done with it: a Linux that reads a CD the quick way wasn't tried).

The table was made before the CD was there: what ReactOS 0.4.x needs is written **from memory**, not looked up in its source; what Mantle has was read in the scripts. "Test" = seen on the pretend PC with a little disk of ours that asks the same (`test/rooms/react.sh`: "REACT 1").

| Stage | It needs | Mantle |
|---|---|---|
| The CD starts | a CD that starts without a floppy's picture; calls 13 with 41, 42, 48, 4b | there (`bios.c`, `call_cd`); a GRUB CD is what `DISKS=cd` tries, not run today |
| Its starter (FreeLoader) | the list of memory (e820) | there, test |
| | "is there a list of parts?" (call 1a, b1): without it the system may never look for the disk's chip | **was missing, mended** (`bios.c`, `call_parts`), test: b101, b102, b103, b109, b10a. The writing ones (b10b and b10d) weren't tried by hand; b10c is in the CD's test |
| | the keyboard says who it is: ab 41 | **said ab 83, mended** (`parts.c`), test |
| The system itself | the first list of ports for parts, old interrupt chips, metronome, ACPI tables, sysenter, pages of 4 MB | there, read only |
| | measures its speed with the clock's beat, probably 1024 a second | there (`clock.c`), but on the pretend PC that many already take all of the room's time: it didn't stop ReactOS there |
| | a task switch by the processor (only when it has already fallen over) | not there: `answer_room` ends the room, "something Mantle doesn't know yet", reason 9. Left so |
| Its disk driver | the old disk chip, packets to the CD, through door 0 or the quick way | there (`ide.c`), seen with ReactOS's own driver both ways |
| The picture | the BIOS called from v86 with pages on | works, test (call 10 and call 1a) |
| | mode 12h, or a big picture in one piece (4f00, 4f01, 4f02) | there; ReactOS shows its start picture in 640 by 480, and its desktop in 800 by 600 |
| Keys and mouse | the PS/2 chip, both rows | **the mouse stood still, mended**; its arrow moves |

## Windows: what is missing (24 Dec, checked in the scripts; no Windows was started)

What is there: 64 bits, a UEFI and a BIOS, ACPI, both interrupt chips, old disk chip, CD, keyboard, mouse, a simple picture up to 1024 by 768, saves. Sizes are guesses: small = under 100 lines, medium = 100 to 400, big = more.

| Order | Missing | Where it's seen | Size |
|---|---|---|---|
| 1 | **Done, not yet on the Dell (24 Dec):** disks up to 64 GB, and CDs, in several files; `mantle disk new NAME 20`; a disk that stays. See "Big disks, and disks that stay" below | `mantle/big.c`, `mantle/back.c` | - |
| 2 | **Saves of such a room**: 2 GB of memory for each (pages that are all zeros aren't written). Only what changed since the last save: **left out on purpose**, see below. A save is still one file, so it can't be 4 GB or more: then it says NOT SAVED | `mantle/keep.c` | medium |
| 3 | **Done on the pretend PC (24 Dec), not yet on the Dell:** the clock's alarm, its beat (up to 8192 a second) and its call each second, on line 8. A time that a room sets is kept as a difference; the PC's clock is never changed. Not there: an alarm for a certain day. Seen: made by Golem's own compiler and on the slow pretend PC, 1024 beats a second already take all of the room's time (each needs about 5 stops), and `mantle attack tries` says NO there; Mantle itself comes back in time. How much it costs on the Dell isn't known | `mantle/clock.c` | - |
| 4 | **The processor's own numbers:** the well-known ones that Windows 10 and Linux read when they start answer now, as a plain old processor (list from memory, no Windows was tried). Unknown ones are still answered with a mistake; which are missing, only a try shows | `number_says` in `mantle/chips.c` | small, but many tries |
| 5 | **A disk chip that fetches by itself (DMA).** Now each piece goes through one port. It works, but slowly | `mantle/ide.c` | medium |
| 6 | **A network card that Windows still knows: done on the pretend PC (24 Dec), not yet on the Dell.** Intel's 82540EM; Windows 10 should have its driver with it (from memory; no Windows was tried). Ubuntu's own driver finds it by itself, and gets an address, names and pages, also after a save; a room without the right finds no card. It cuts big pieces and counts check sums, as the real one. Not there: the marks for networks inside networks (VLAN), waking the PC by cable. The old card stays at the ports 300. It stands in the list of parts only with `newer network card yes` in the room's settings; without that the old one is there, because the small Linux and the browser only know that one | `mantle/e1000.c`, test: `test/rooms/e1000.sh` | - |
| 7 | A more exact timer chip (HPET): left out on purpose for now, because Windows 10 and Linux start without one (from memory), and Linux would use it instead of what works now; orders with the big boxes at places that aren't memory | not there; `mantle/decode.c` | small each |
| 8 | Sound, USB, a bigger picture | not there | big, not needed to start |
| 9 | Windows 11 also wants two cores, a security chip (TPM 2) and Secure Boot | one core: `processor_says` in `mantle/parts.c` | very big. So: Windows 10 |

### Big disks, and disks that stay (24 Dec)

- **Several files:** `win.img`, `win.img.2`, `win.img.3` ... of 2 GB (2147483648 bytes) each, up to 64 GB; CDs in the same way (`win.iso`, `win.iso.2`). All but the last must be full. On Linux: `split -b 2G`, then give them these names. Rooms, the menu and `mantle disk` show one disk.
- **`mantle disk new win 20`** makes an empty one of 20 GB (1 to 64). `win.img.size` beside it says how big it is; a piece that isn't there, or is shorter, counts as zeros. It takes room only as it's written. But a file on FAT32 can't have holes: a system that writes at the end of a piece makes that piece whole, up to 2 GB of zeros, once.
- **`disk stays yes`** in a room's settings (off by default; DISK STAYS in Lantern): what the room wrote goes into the disk's files when it STOPS (switched off, F10, `mantle room throw`, `new`), not while it waits. `mantle room forget` throws it away without that. Never for a room to throw away.
- **Older saves with that disk don't load any more then:** a save has only what was different from the disk as it was. Saves made and loaded in the same session are fine.
- **A power cut** while it's written: it goes on when that disk is started the next time. A cut while the room runs or waits: that session is lost, the disk is as before. The steps are at the top of `mantle/back.c`. For a moment it needs the room for the changes twice.
- **Memory:** about 1 MB for each GB of the disk, and 32 MB for the boxes.
- **Saves that build on each other: left out.** A save must share nothing with others (his rule, see "The result"): with a chain, throwing away, renaming or damaging one would break all behind it.
- Tests: `test/disks/desk.sh` (the same code on Linux, a minute: 20 GB, the power cut at many writes, a full pendrive), `test/part/big.sh STICK.img stays` (a real UEFI's files), `DISKS=stays` in `test/rooms/run.sh` (Linux in a room writes, the next room finds it).

**Memory on the Dell:** 3928 MB seen; 3584 MB were free when `health` tested them (in pieces of 16 MB). A room must lie in one piece, and is 2048 MB at most now (`room_most`); 12 MB more go to its pretend parts, and its disk counts too as long as it lies in memory.
How big the biggest piece is on the Dell isn't known: **`mantle check` says it now**. If it's under 2 GB, the room's memory has to be made of several pieces (small to medium: `mantle/memory.c`, and everything that counts from `room_at`).
From memory, not looked up: Microsoft asks 2 GB for Windows 10 with 64 bits and 1 GB with 32 bits. So it could fit, tightly and slowly.

## The two ways out of a room, tried without hands (24 Dec; `mantle/linktest.c`)

- `mantle net test` (step 8): one room gets an address, a name and a page; 192.168.1.1, 127.0.0.1 and the laptop's own address stay shut, and are written down. A second room without the right has no network card at all.
- `mantle shared test` (step 6): one room writes a word that nobody could guess into a shared folder, a second reads it, a third without the right finds no such disk. Then the folder is deleted.
- Both work in a task, say OK or NO, and end by themselves (at most about two minutes). **Good on the pretend PC Bochs with a pretend internet; not yet on the Dell.**
- The small Linux has a driver for the network card, the disk's chip and FAT now (3.2 MB), and asks for an address by itself if there's a card. Golem knows its fingerprint (`linux_right` in `golem/open.c`), and exchanges an older one on the pendrive once.
  So `mantle/linux/linux.bin` must be on `main` when that Golem is published.
- `mantle net show` can say the laptop's own address (the test tried it, and the list keeps it). The test itself hides it. So no `net show` in a task after it.

## Before the first virus

A real virus only goes into a room when all of this is true. Until then only harmless test programs that try the same things. **The virus room is locked** (`VIRUS_ROOM_OPEN = 0` in `mantle/may.c`), and stays so until every line
is proven on the real Dell. State: 24 Dec 2026, 02:30, branch `night-walls`. "Pretend PC" is Bochs, which pretends to be an Intel i7-4770; **Seen on the real Dell, 24 Dec, 08:10, with photos: Golem itself in a room (`mantle golem`, up in 4 seconds), Esc held brings Lantern, `mantle room` goes back to where it was; Linux in a room. A room calculates 0 to 5% slower, and rests 99% of the time while it waits.**

**On the real Dell, 24 Dec, 03:12 to 03:25: 40000 different random rooms (seeds 10000 to 84999), stopped and answered 146 million times: Golem didn't notice any of it. And at 03:05 (Golem 45, Mantle 13): `mantle attack tries`, 400 random rooms, 100 with strange BIOS calls, 60 damaged saves, `mantle lie`: all good.** So "the Dell" in the right column is done for: memory, ports, disk, internet, endless mistakes, room to room, the lie. Still open there: a broken part of the memory during a room, the token looked for in memory, and shared folders with a real Linux.

**All of it with one command, in a task: `mantle attack all`** (`mantle/proof.c`, 24 Dec 2026, 12:00, branch `m-safe`): goes through this list, and says OK, NO or -- for each line. Not run on the Dell yet.
"Bench" is `test/rooms/native.sh`: all of Mantle's answers on Linux with memory guards on, dice instead of a room, some 20 million answers and 10000 damaged saves so far. "Danger mode" (planned, not built): what changes there.

| Must be true | Seen | Not proven, or open | In danger mode |
|---|---|---|---|
| The room can't reach Golem's memory | Dell (24 Dec, night). New: after every attacked room all pages that its wall leads to are looked at | **found and mended:** a save written by hand could open the page before the parts' memory (`picture_outside`). Only the bench and the pretend PC saw the mend | needed just the same |
| It can't reach a real part of the PC through the ports | Dell | - | needed just the same |
| It can't touch the processor's settings, or stop the PC | Dell: 40000 rooms, five programs that never come back. New: the room can't choose another kind of memory than Golem has for the same page (the handbook warns of a standstill) | the new part on the Dell | needed just the same |
| A broken part of the PC (machine check) during a room, or a call that nobody can cover (NMI) | read against the handbook; new: also at the very moment of going in; the room ends, and which part it was is said. With made-up reasons in the notebook, on a pretend PC | **can't be proven:** nobody can order a broken part. Broken while Mantle itself works: the PC restarts, or stands still until the alarm clock restarts it | the same |
| Nothing goes from one room to the next, in boxes and memory | Dell | - | needed just the same |
| Nothing leaks through what the processor remembers (its fast store, its guesses) | new, `mantle/fresh.c`: at each beginning and end of a room everything is emptied; `verw` before each way in; the list of returns is filled. On a pretend PC only that it does no harm | **can't be proven.** The N3350 isn't touched by L1TF and MDS, but by RFDS and Spectre. The cure for RFDS needs a newer microcode from Dell's BIOS: `mantle attack all` says whether it's there | the same, but Golem's secrets aren't in that PC at all: then only another room's could leak |
| It can't write on a disk | Dell (small disk). New: a big one, piece by piece, against a copy in memory | the big one on the Dell. **Found and mended:** a save whose big disk had been replaced made Mantle read far outside its memory (`disk_same`) | needed just the same. The disk inside has no way there, but is still in the PC |
| No internet, no shared folder, no USB without the right | Dell. New: thousands of settings files full of rubbish. A promise said twice, once yes and once no, holds now (before, the last one won) | the new part on the Dell | there's no internet at all, and no shared folder |
| The BIOS and saves can't be used against Golem | Dell. New: the parts' memory in saves is damaged too, and saves with a big disk | the new part on the Dell | needed just the same |
| The token isn't in memory | new, `mantle attack token` (`mantle/seek.c`): looks through all memory by fingerprints, shows only numbers. On a pretend PC with a real UEFI: nothing in Golem's hands; the firmware kept 1 copy in its store for files, gone after a file of 4.5 MB was made, read, and deleted again (two layouts of the pendrive, each time) | the Dell: its firmware may keep it elsewhere. **Found and mended:** in a task Golem never wiped its own copy | **not needed:** there's no token on that pendrive. But memory keeps things through a restart: so switch off, not restart, when changing to danger mode |
| Throwing away wipes it, and the save before still starts | pretend PC; marks in all of its memory, disk and parts: none left | the Dell (`mantle attack wipe`) | needed just the same |

What everybody should know: a room maker this young has holes that nobody has found yet; two were found on this very day. These tests find what we thought of. He decides, and he brings the virus himself.

**The next step, on the Dell** (a task; harmless; the safety note and the alarm clock are around it as always):

```
mantle attack token
mantle attack all
mantle measure
```

Good is: `attack all` ends with "No line says NO", and "--" only at the broken part, and perhaps at the leftovers inside the processor (then the BIOS is too old). `measure` says what the emptying costs: compare "a question to the processor" with "leaving them as they are".

## The inner chip, and danger mode (his words, 24 Dec, 11:20 to 11:26; built on 24 Dec after his "Build that.", 13:44)

**How it's used:** format an empty pendrive as FAT32, copy what's in the folder `danger` (from `builder/build.sh`) onto it, switch the PC off, pull Golem's pendrive out, put this one in, switch on. It says `danger>`; `help` shows the words. `off` wipes the memory and switches off.
**Different from the plan below:** it's its own program and its own pendrive, so there's no DANGER in Lantern; and it switches off, it doesn't restart into Golem (memory keeps things through a restart). It wakes every disk that the firmware knows before it looks: without that it didn't see a second pendrive with the token on it (found by `test/danger.py`).
**Not seen on the Dell yet. The virus room is locked there too.** What was planned:

His words: "So how we make it like bios?", "can we make our own chip inside the pc? Like bios chip, part of the same space, with the rooms never getting to the other part?", "I wamt a lot of damgerous rooms, with my simplicty too".

- **Everyday Golem stays as it is:** one space, one file tree, simple as TempleOS. Safe rooms run there, as now.
- **Danger mode is another start of the PC:** ROOMS, DANGER in Lantern, a yes, a restart, and then only the inner chip runs: a very small Mantle, a program of its own in the same tree. It has no token, no Wi-Fi, no updates, no editor, no tasks.
  It only lists the dangerous rooms, starts them, saves them, throws them away. Leaving it wipes the memory and restarts into everyday Golem.
- The two never run at the same time, so the chip shares no real part with Golem. That is why this was chosen over Golem running in a room all the time.
- Many dangerous rooms, each with its own disk and saves, nothing shared. One runs at a time.
- Rooms only get pretend parts. A real one (the graphics card on the Asus) needs the processor's lock for parts that read memory by themselves (VT-d) first.
- A new chip only counts after a restart and his yes. The chip's own file is read back and its fingerprint checked at each start.
- **A second pendrive only for danger mode: decided** (his "Yes", 24 Dec, 11:27), because token.txt is a file on the first one. So: never put a token, a Wi-Fi password or a text of his on that one. Danger mode must refuse to start a dangerous room when a `token.txt` or `golem\token-wifi.txt` lies on the pendrive it started from.
  DANGER in Lantern then means: shut down, change the pendrives, switch on. (Both never plugged in together while a dangerous room runs: the chip checks that too.)
- Told him plainly: an escaped virus could still reach the disk inside (Windows), so a backup or the disk taken out; and never "completely safe".
- **Order (proposed):** after the rooms work well, before installing. The table above, "Before the first virus", counts for the chip too, and the virus room stays locked until he says so.

## What a room may do

`mantle may new NAME DISK` makes a file `mantle\rooms\NAME.txt`, `mantle may NAME` shows it, `mantle start NAME` starts the room. Rights are off unless the file says yes; promises are on unless it says a clear no.

| Line | Where it's obeyed |
|---|---|
| `internet yes` | both network cards (`net_on`), asked at each packet. `mantle net DISK` gives it by your word, for that room only |
| `shared NAME` | plugging in, writing back, after a restart, after loading, and when a waiting room goes on (`mantle/shared.c`, `may_again`) |
| `sound yes` | the old PC loudspeaker (`mantle/speaker.c`): Mantle tells Golem the pitch (40 to 8000 Hz), and Golem plays it quietly (`sound_hum` in `drivers/sound.c`). Never in a task. Not yet heard on the Dell |
| `memory 64` | making the room, and loading a save (a bigger save is refused) |
| `disk read only yes` | the disk's chip and the BIOS |
| `disk stays yes` | when the room stops: `disk_goes_back` in `mantle/back.c` |
| `letters only yes` | the picture card's modes, and drawing |
| `hide the date yes` | the clock: 1 January 2020 |
| `minutes 30` | the room stands still by itself after so long |
| `throw away afterwards yes`, `virus room yes` | no saves; wiped when you leave |

**Without typing (step 5):** in Lantern, ROOMS, each room of yours is a menu of its own: START, INTERNET, READ ONLY, LETTERS ONLY, HIDE DATE, THROW AWAY, SOUND (Enter turns one on or off), MEMORY (Enter: 64, 128, 256, 512, 1024), and DELETE SETTINGS, which asks first. NEW ROOM makes a room from a disk in `mantle\disks`, or from Linux, with everything off. Only that one line of the file changes; notes and unknown lines stay. Shared folders and minutes are still only in the file. A virus room is LOCKED there. `mantle/rights.c` reads and writes the file, for Mantle and for Lantern, so both always understand it the same way; the menus are in `lantern/rooms.c`.

## Step 1: the engine and the walls

A fifth program beside Needle, Lantern and Eye: `mantle.c`, `mantle/`, with its own fallback. If it stops the PC, the alarm clock restarts the laptop after a minute, and Mantle is set
aside until the next update. The command `mantle` does this, and in a task its words go into the report:
- **check:** has the processor what rooms need, and does the PC's BIOS allow it?
- **hello:** a room with 16 MB of memory of its own, and a tiny program in it that says hello through a pretend serial port
- **the wall:** that program reads and overwrites a secret of Golem's. It must get rubbish, and the secret must stay as it is
- **the freeze guard:** a program that hangs on purpose, with everything switched off that could wake it, is thrown out after two seconds
