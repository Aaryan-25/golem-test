# Windows XP: everything that was added or changed, for taking it over into golem6

Made against golem6 `main` at `809e31f` (Golem 74). What XP does and what was seen: `XP.md`.

## How to take it over

1. Done: the branch `xp` of golem6 has everything below.
2. `python3 builder/guides.py` makes the map anew, then `python3 builder/guides.py --look` must say OK.
3. **New numbers for Lantern and Mantle** (both have `mantle/walls/rights.c`), in `lantern.c`, `mantle.c`, and the line "True for" in both guides. Danger mode has the scripts too. The numbers here were left as they were, so they can't clash.
4. `python3 test/compiler.py`, `test/rooms/run.sh` alone and with `mantle/linux/linux.bin`, and `ATTACK=5 WHAT=2` and `WHAT=3`.
5. Publishing is KEEPER's, with the owner's yes. Then on the Dell: `mantle room test`, `mantle attack all`, and XP.

Old rooms need nothing: a settings file without the two new lines means "no" to both, and then a room's tables are the same as before, to the last byte. Old saves load as before.

## Golem itself: 4 scripts

| Script | What | Why |
|---|---|---|
| `mantle/walls/rights.c` | two new places, `MA_OLD_CHIPS` (304) and `MA_NO_POWER` (312), read in `may_line`, written in `may_text` | the lines `hide the newer interrupt chip yes/no` and `hide the power saving yes/no` in a room's file |
| `mantle/walls/may.c` | `may_old_chips`, `may_no_power`; in `may_both` a save keeps the two it was made with; the head explains both lines | the other scripts ask here |
| `mantle/chips/power.c` | new: `tables_quiet`, called at the end of `tables_write`; `T_CPU`, `T_CPU_LONG` | the table "APIC" gets a name nobody knows; the 13 bytes that name the processor become a word without meaning. The chips themselves stay as they were |
| `lantern/menu/rooms.c` | rights 7 and 8, the words OLD CHIP and PLAIN CPU; `RIGHTS` and `RIGHT_MEMORY` are 9 (were 7), so memory is `@may 9` | the menu of a room, and its page in SETTINGS, are made from this |

Not changed: the walls, the engine, the BIOS, saves, disks, the network. XP uses all of them as they are.

**If `test/rooms/pc.asl` or `dsdt_` ever changes:** `T_CPU` (54) is where the processor's 13 bytes begin in `dsdt_` (5b 83 0b "CPU0" ...). Look whether that's still true.

## The guides

`guides/user/14-rooms.md` (the two words, and how to install XP), `guides/user/03-settings.md`, `guides/developer/20-mantle.md`, `21-adding.md` (new: how to add a setting of a room), `26-every-file.md`, `notes/SETTINGS.md`.

## The bench: nothing of it reaches the laptop

| File | What |
|---|---|
| `test/rooms/run.sh` | `BIGPEN` big CDs and disks, `HASDISK` a disk with something on it, `KEEPDISK` get it back, `DAY`, `WHO` what stops a room most, the steps `live`, `F 8`, `far 80` |
| `test/rooms/fake.c`, `heavy.c`, `world.c` | the same, inside: big files lie on the bench's own pretend disk; one steady clock |
| `test/rooms/say.py` | new: tells a running room what to press, and fetches its picture |
| `test/look.py` | `FAST=1` and `MEGA`: with a real Intel processor |
| `.github/workflows/rooms-fast.yml` | new: rooms at real speed on GitHub's computers. Only in golem-for-xp, left out of golem6: this repo is private, there it would cost minutes. So `26-every-file.md` is unchanged here |

## Only for golem-for-xp

`notes/XP.md` (comes along, so golem6 knows what was seen), `notes/XP-ADOPT.md` and `notes/xp.patch` (needn't come along).
Windows XP's CD, the keys and the installed disk are in no repo, and must not come into one.
