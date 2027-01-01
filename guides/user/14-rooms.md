# 14. Rooms

A room is a whole pretend PC. What runs in it can't reach Golem, your files or the disk. A room only may what its settings say, and what isn't said is a no.

## The four words

MANTLE OF LIES on the first screen opens it. Where this chapter says ROOMS, go there.

| Word | What it does | When it's there |
|---|---|---|
| GO ON | back into the room that waits. After the PC was off: into the one you were in last, exactly where it was | when there is one |
| SAVES | all your rooms, at most eight | when you have one |
| SHARED ROOM | a file of yours for the room that waits | always |
| NEW ROOM | choose a system, decide what it may do, start it | always |

**A room is a save.** Its disk, what it may do and its last moment belong together. Nothing needs to be saved by hand.

## A room of yours

SAVES, and its name:

| Word | What it does |
|---|---|
| GO ON | exactly where it was |
| START | it's switched off: it starts from its disk |
| SAVE | only there if its last moment isn't on the disk yet |
| THROW AWAY | its last moment goes, as if you pulled its plug. The next time it starts from its disk |
| PERMISSIONS | what it may do, below |
| DELETE | the room is gone: what it may do, and its last moment. The file of its disk stays, and what you saved with F5 |

**Only one room can wait.** Go into another one, and Lantern asks first: SAVE IT, or THROW IT AWAY.

## In a room

| Key | What it does |
|---|---|
| F12, or Esc held for half a second | Lantern comes, and the room waits |
| Esc, short | belongs to the room |
| F5 | save it as it is now, beside its last moment, to come back to later |
| F9 | back to the newest of those |
| F10 | throw it away |
| F1 | Esc for the room |
| F2, F3, F4, F6, F7, F8, F11 | belong to the room |

**When Lantern comes, the room's last moment is saved by itself.** At the bottom stands how far it is. The first time all of it is written, later only what changed, and that is quick. **Any key: Lantern at once.** Then the word SAVE is in the room's menu, and the next time it goes on from there.
The old moment only goes when the new one is whole. If the power goes, one of the two is there.
Switch a system off from inside, and its last moment goes too: the next time it starts from its disk.

**Example, a first room:**
1. ROOMS, NEW ROOM, LINUX, and Enter on START. The first time, 3 MB are fetched.
2. After a moment a prompt stands there. Type `ls`, Enter.
3. F12. You're in Lantern, and the room stands still.
4. ROOMS, GO ON. It goes on where it was. That works tomorrow too, after the PC was off.

## A new room

NEW ROOM shows what works here:

| Word | What you get |
|---|---|
| BROWSER | the internet with pictures and a mouse. The first time its disk is fetched, 47 MB; Esc stops that, and the next time it goes on from there |
| LINUX | a small Linux |
| GOLEM | Golem itself. Try everything there, the real one stays as it is |
| your disks (`.img`) | the room starts from it. (Not there if one of your rooms has it already) |
| your CDs (`.iso`) | the room starts from the CD, and gets an empty disk of its own to install on |

Then its permissions open, with START on top: Enter starts it as it is.

## Permissions

Enter on a word turns it round. A room that waits already doesn't notice most changes: they count from its next start.

| Word | Off | On |
|---|---|---|
| MEMORY | 64, 128, 256, 512 or 1024 MB | |
| DISK | how big its new disk gets: 2, 4, 8, 16, 32 or 64 GB. Only there until it's made. It takes room only as it's written | |
| INTERNET | it can't go out | it may, through a door that writes everything down |
| SHARING | it shares nothing | it gets files from you, and sees the folder that all sharing rooms see |
| DISK STAYS | what it writes on its disk is gone when it's switched off | it goes into the disk itself, for good. An installed system needs that |
| USE ONCE | it can be saved, and waits | no saves, and it's wiped when you leave it |

Under MORE:

| Word | Off | On |
|---|---|---|
| TRUE SHAPE | its picture, or its letters, fill the whole screen | they keep the shape of an old screen, with black at the sides |
| SOUND | silent | you hear its old loudspeaker, quietly |
| HIDE DATE | it sees the real date | its clock says 1 January 2020 |
| READ ONLY | it writes into its own copy of the disk | it can't write at all |
| LETTERS ONLY | it may draw pictures | only letters |
| OLD CHIP | it knows the newer interrupt chip | it isn't told of it, and takes the old one. For Windows XP |
| PLAIN CPU | it knows how the processor saves power | it isn't told. For Windows XP |

A new room has everything off. Two have more, or they'd be useless: BROWSER has INTERNET on, and a room from a disk or CD of yours has DISK STAYS on.
A save keeps OLD CHIP and PLAIN CPU as they were when it was made: the system in it has looked already.

**The same as a text:** `edit mantle/rooms/NAME.txt`. There two more lines are possible: `shared NAME` (a shared folder of its own instead of the one for all), and `minutes 30` (so long it may run each time). A line that Golem doesn't understand means no.

## A file for a room

The room needs SHARING, from its start on.
1. Copy the file into `mantle\shared` (on the Dell `2:\mantle\shared`), with FILES.
2. Go into the room, then F12.
3. SHARED ROOM, and Enter on the file. Or type `mantle room give NAME`, with any file of yours.
4. GO ON. The room finds the file on its CD. In Windows: My Computer, the CD drive.

Choose another file, and the CD is changed. The CD is only in memory: after the PC was off, the drive is empty. Golem's own folder and your token never go into a room.

**From one room to another:** rooms with SHARING on see one folder together, as a second disk. What one of them writes there is kept when Lantern comes, and the next room sees it from its start on. `mantle shared new NAME 16` makes a folder of its own for only some rooms: put `shared NAME` into the texts of those.

## Disks

| Command | What it does |
|---|---|
| `mantle disk` | which are there |
| `mantle disk NAME` | a room from this disk |
| `mantle disk NAME memory 256` | the same, with more memory |
| `mantle disk new NAME 20` | an empty one of 20 GB. It takes room only as it's written |
| `mantle uefi NAME` | for new systems that want a UEFI |
| `mantle net NAME` | a room from this disk, with internet |
| `mantle get` | which disks lie on GitHub |
| `mantle get ubuntu` | fetches that one. If it stops, the same command goes on from there |

Your own: copy an `.img` or an `.iso` (a CD) into `mantle\disks`, or, if it's big, into `2:\mantle\disks`.
The disk's file is never changed, unless the room's settings say DISK STAYS.
`delete mantle\disks\NAME.img` deletes one for good. It asks first.

**Install a system:** copy its CD (`.iso`) into `2:\mantle\disks`. NEW ROOM, and the CD's name. Choose MEMORY and DISK, then START. It gets an empty disk of its own, and DISK STAYS is on already.

ReactOS was installed that way on a pretend PC, and Windows XP on the Dell (26 December 2026).

**Install Windows XP:** you need its CD as a file (`xp.iso`), and a key of your own.
1. Copy the CD to `2:\mantle\disks\xp.iso`.
2. NEW ROOM, XP.ISO. DISK 4 or 8 GB.
3. MORE: switch OLD CHIP and PLAIN CPU on **before the first start**. Leave HIDE DATE as it is from then on: if the date jumps by years, XP thinks its 30 days without a key are over.
4. Esc, back to START.
5. START. Enter, F8 for Microsoft's licence, Enter for the empty disk, and "NTFS file system (Quick)".
6. It restarts by itself, and goes on with pictures. When it says "press any key to boot from CD", press nothing.
7. The page with the key may stay empty: Next, then No. XP asks for it later.
8. INTERNET may be on: XP finds the card by itself. Its own browser only opens old, plain pages (http).
9. A box "Display Settings" comes at the first start. It hears no key: click on it first, then Enter.
10. At the end switch it off with Start, Turn Off Computer. Then all of it goes into its disk. That takes some minutes the first time.

On the Dell all of this takes about 20 minutes. Afterwards XP starts in less than one.

Without PLAIN CPU it stops with a blue screen (`intelppm.sys`). Without OLD CHIP it works, but much slower, and switching that on later doesn't help: XP decides it while it's installed.

## Saves

| Command | What it does |
|---|---|
| `mantle saves` | the last moment of each room: when, how big, how long it took. And everything you saved with F5 |
| `mantle save load NAME` | go on from a save you made with F5 |
| `mantle save copy NAME NEW`, `mantle save rename NAME NEW` | |
| `mantle save throw NAME` | delete it |

With DISK STAYS the disk changes over time. An older save still works: what stood on the disk before is kept for it, as long as the save is there. Go on from it, and the room's disk is as it was then.
A save of a room with more memory than its settings allow now can't be loaded.

## What can go wrong

| It says | What it means |
|---|---|
| Mantle only knows Intel's room maker so far | this PC can't make rooms. The Dell can |
| No internet, so there's no Linux yet | the first time it has to be fetched |
| there are no saves yet | F5 in a room makes one |
| Another room waits | save it or throw it away first. Lantern asks by itself |
| ITS LAST MOMENT COULDN'T BE SAVED, NOT SAVED | no room on the disk. `mantle save throw` an old save. The room still waits, as long as the PC is on |
| Its last moment can't be brought back | its disk was changed from outside, or the file is damaged. THROW AWAY, and it starts from its disk |
| This room may not share | switch SHARING on, and start it anew |
| Mantle can't be opened now | it stopped the PC once. `update` brings a new one |
| a room hangs | F12, then SAVES, its name, THROW AWAY |

`mantle check` says whether this PC can make rooms. `mantle room test` makes one, saves it, and throws it away. `mantle attack` lets nasty programs run against the walls.

## Never

**Never put a real virus into a room yet.** There's no special room for that: all rooms have the same walls, and a virus would get one with everything off. But first the list of tests must be done, and you say so. `mantle virus` says what is on it.

Until then dangerous things belong into danger mode: a pendrive of its own, without token, passwords or texts of yours. It starts instead of Golem. There `help` shows its commands: `rooms`, `new NAME DISK`, `go`, `save`, `throw`, `walls`, `off`. **(not tried)** on the Dell.
