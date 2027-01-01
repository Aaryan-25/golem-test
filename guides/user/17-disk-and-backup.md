# 17. The disk, and backups

Since 24 December 2026 Golem lives on the Dell's own disk. The pendrive still starts too, and is the way back. Keep it.

## Backup

Nothing else has a copy of your files. Do this now and then.

1. Put a second pendrive in (FAT32). Take all other pendrives out.
2. `backup`
3. It asks: everything, with Golem itself? y: all. n: only your texts, extensions and settings.
4. It asks: your token and Wi-Fi keys too? Better n: whoever finds that pendrive can read them.
5. It copies, and compares each file. They lie in a new folder, `golem-backup` with the date.

**To get a file back:** `list 3:\golem-backup`, go on to the folder, then `copy 3:\golem-backup\DATE\notes.txt notes.txt`.

| It says | What to do |
|---|---|
| plug in a second pendrive | none is there, or it isn't FAT32. Windows can make it FAT32; that empties it |
| there are several other pendrives | leave only one in |
| nothing can be written there | it's full, or locked |
| ... could not be copied | those files are missing in the backup. Try another pendrive |

## Look at the disk

`disk` shows its parts, and how much is free. `install`, started from a pendrive, says what putting Golem on this disk would do. Both only look.

## Put Golem on a disk

**`install start` erases the whole disk.** Windows and everything else on it is gone, and that can't be undone. It's done on the Dell already: you need this only for another laptop.

1. Start that laptop from the pendrive. Copy away what you want to keep.
2. Put the charger in.
3. `install`: which disk would it be?
4. `install start`. It asks you to type a whole sentence. Anything else stops it, and nothing is written.
5. When it's done: `off`, pull the pendrive out, switch on.

**It stopped in the middle:** start from the pendrive again. `install copy` brings the missing files.
It's never done by a task, only by your own hand.

## Golem on a pendrive of its own

Then the pendrive holds only Golem, and can be locked by its switch. Everything of yours, and everything Golem writes, stays on the PC. If a virus breaks out of a room, it finds nothing of Golem on the PC that it could change.

**Make one:**
1. Put a pendrive in, 512 MB at least. **Everything on it goes.**
2. `install pendrive`. It shows each pendrive with its name, its size, and what lies on it. Press its number.
3. It asks: your GitHub token too? y, then choose a password (chapter 16).
4. It asks: the Wi-Fi networks too? y: the PC joins by itself, but whoever has the pendrive can read them. n: you type the Wi-Fi password once when you start from it.
   Headphones you paired: y, and you needn't pair them again there.
5. Type the whole sentence that it shows. Anything else stops it, and nothing is written.
6. When it's done, you can lock the pendrive.

**Start from it:** `off`, leave it in, switch on, press F12, choose the pendrive.
Golem on the disk stays as it is, and both use the same files.
**Is it the right one?** Type `token`. On the pendrive it says "Locked"; on the disk it says that the token is in `token.txt`.
**The Dell starts its own Golem all the same?** Then the pendrive needs a line of its own in the Dell's BIOS (seen on 27 December 2026; a pendrive that was made new needs a new line):
1. Switch on, press F2 again and again. Boot Sequence, Add Boot Option.
2. A name, for example `golem baby`. Then the file: choose the file system that has no `token.txt` in it, there EFI, BOOT, BOOTX64.EFI.
3. OK, OK, Apply, Exit. From now on that name stands in the F12 menu. Leave the line called Golem: that's the disk's.

| With this pendrive | How it is |
|---|---|
| your texts, settings, rooms, saves | the same as always, from the PC's disk |
| Golem's programs and scripts, your extensions, the token, the Wi-Fi networks | from the pendrive |
| `list`, `files` | show both together, as one tree |
| the pendrive is locked | everything works, but an update, `build`, and a new or changed extension or Wi-Fi network can't be kept: it says LOCKED, or that it couldn't be written |
| you pull it out | the PC switches off, after half a minute at the latest. A text that is open is saved, if you haven't changed autosave's 10 seconds to more |
| a room is open or waits when you pull it out | its last moment is saved on the PC first, then the PC switches off. A big room may need ten seconds or more: so don't switch it off by hand. GO ON brings it back. A room to use once is gone |
| the PC has no place for Golem (a friend's) | your files are only in its memory, and gone when it's switched off. Copy what you want to keep to a second pendrive: `copy NAME 3:\NAME` |

**To unlock it:** `off`, pull it out, move the switch, put it in, switch on.
**Make two.** If the only one gets lost, Golem is gone too. `install pendrive` works from such a pendrive as well.

| It says | What to do |
|---|---|
| put a second pendrive in | none is there that it may use |
| it's LOCKED | move its switch, put it in again |
| SOMETHING IS MISSING, so this pendrive doesn't start | once more, or another pendrive |
| it would erase them | your files are on that disk. Golem doesn't erase it from here |

## A second part, for the rooms

Big disks and saves of the rooms need a lot of room. On the Dell's disk that place is there already: `list 2:\`.
On an older pendrive, with everything on it: `part look` says whether one can be made, and `part make` makes it, after the word yes. Golem's own part stays as it is.
