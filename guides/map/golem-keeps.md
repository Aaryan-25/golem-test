# The map: `golem/keeps/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
5 scripts, 35 pieces.

## `golem/keeps/beat.c`

the part of Eye that never closes: once a second, whatever program is open

Golem stays in memory while Needle, Lantern, Mantle or Eye is open. The firmware's timer calls it here every second. So what is too old is wiped in time (golem/ears.c), also when nobody has Eye open. It takes a few millionths of a second. It also notices when a pendrive of Golem's own is pulled out (golem/keeps/pulled.c). A timer may not touch the pendrive. What stands in the files goes later, when Golem itself has a moment (golem/keeps/diary.c).

- **In:** Golem
- **It uses:** `golem/code/programs.c` (`my_entry`); `golem/ears.c` (`ears_tidy`); `golem/keeps/pulled.c` (`pulled_look`); `golem/tools.c` (`ask`)
- **Used by:** `golem/start.c` (`beat`, `beat_begin`)
- **It keeps:** `beat_timer`

| Piece | Line | What it does |
|---|---|---|
| `beat_begin` | 11 | set the timer, once. Without it the old goes only when a program closes. |
| `beat` | 19 | the timer rang. |

## `golem/keeps/diary.c`

the ears, kept on the pendrive

What was heard is written behind eye\record.txt, one line each, so you can read it like any text. When that file has grown to half a megabyte (a setting) it becomes record-before.txt, and the one that had that name goes. So it never takes more than one megabyte.

WITH A TIME LIMIT (SETTINGS, UPDATES, RECORD: "Keep it for") the time decides, not the size. A full file then becomes record-DATE.txt, and none is thrown away before everything in it is too old (diary_forget). "Forever" is the same without an end. If the limit is ten minutes or less, nothing is written to the pendrive at all: it would be too old before it's there.

```
  2026-12-23 16:55:04 | needle          | read            |      3 |       1204 | lantern\lantern.txt
```

(when, who, did what, how many times, how many bytes, with what)

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `ask` and 7 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 6 more); `golem/ears.c` (`ear_now`, `ear_old`, `ear_take`, `ears_tidy` and 2 more)
- **Used by:** `golem/commands/look.c` (`diary_save`); `golem/open/lantern.c` (`diary_sometimes`); `golem/open/others.c` (`diary_sometimes`); `golem/open/round.c` (`diary_sometimes`)
- **On the pendrive:** `eye\`, `eye\record-before.txt`, `eye\record.txt`

| Piece | Line | What it does |
|---|---|---|
| `diary_now` | 14 | the file that grows. |
| `diary_before` | 16 | the one before it. |
| `diary_cut` | 19 | take the lines that are too old out of this file. If all of them are, the file goes. 1 = it went. |
| `diary_oldest` | 30 | the oldest file with a date in its name. 0 = there's none. (The names sort by their date.) |
| `diary_forget` | 43 | what is too old goes from the pendrive too. It begins with the oldest file, and stops at the first one that has something to keep: all others are newer. |
| `diary_none` | 51 | a very short limit: no record on the pendrive at all. |
| `diary_full` | 60 | the file is big enough: it becomes the one before, and a new one begins. With a time limit (or "forever") the one before gets its date as its name, and stays. |
| `add_wide` | 73 | a text or a number, filled up with spaces to this width, and a line behind it. |
| `add_when` | 79 | 20261223165504 as 2026-12-23 16:55:04. |
| `diary_save` | 88 | write down what isn't there yet. It is put behind the file, so the rest of it isn't touched. |
| `diary_sometimes` | 117 | Golem calls this every time a program closes. It writes when there is a lot, or about every ten minutes: a pendrive doesn't like being written to all the time. |

## `golem/keeps/home.c`

Golem on a pendrive of its own: where are your things on this PC?

"install pendrive" (carapace/disk/stick.c) makes a pendrive that only has what Golem is made of. It may be locked by its switch, so nothing is written there while Golem runs. What Golem and you write goes to the PC. golem/files.c decides that for every name; this script finds the place, once, at the start:

```
  1. A part of a disk inside the PC that Golem was once installed on: it has the folders golem and mantle in its first folder. A disk at a USB socket is never taken. Nothing else on the PC is written to.
  2. If there's none, the PC isn't one of yours. Then the place is a piece of memory: 64 MB that look like a small disk to the firmware. When the PC is switched off, all of it is gone.
```

The place's name goes into the ears (golem/ears.c), where every program finds it when it opens.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `ask`, `copy`, `fill` and 7 more); `golem/files.c` (`close`, `get_info`, `on_disk`, `open_in` and 3 more); `golem/screen.c` (`show`, `show_line`); `golem/code/programs.c` (`program`)
- **Used by:** `carapace/github/key.c` (`stick_locked`, `stick_says`); `carapace/updates/update.c` (`stick_locked`, `stick_says`); `carapace/disk/install.c` (`home_in_memory`); `carapace/disk/stick.c` (`home_mark`); `carapace/updates/auto.c` (`stick_locked`); `drivers/blue/headset.c` (`stick_locked`); `golem/commands/look.c` (`home_info`); `golem/open/round.c` (`home_tell`); `golem/start.c` (`home_begin`)
- **On the pendrive:** `golem\mainframe`, `update\lock-try`
- **It keeps:** `o_ram_read`; `o_ram_write`; `o_ram_fine` ("nothing to do": say 0)

| Piece | Line | What it does |
|---|---|---|
| `home_mark` | 11 | the file that says "this pendrive has only Golem on it". |
| `home_has` | 13 | is there a folder with this name below this top folder? |
| `home_usb` | 19 | does the way to this thing lead over a USB socket? (Without a way nobody knows, and it counts as yes.) |
| `home_look` | 29 | go through every part that the firmware can read. The answer: the first one that is ours. 0 = none. |
| `home_wake` | 42 | at a quick start the firmware only wakes what it needs. So: wake everything, and what hangs behind it. |
| `ram_empty` | 70 | write an empty file system into it, of the older kind (FAT16): one block in front, the list of pieces twice, the first folder with room for 512 names, and then the pieces ("each" blocks in one). |
| `home_memory` | 80 | make such a disk, and tell the firmware. The answer: its name there. 0 = it doesn't work. |
| `home_folder` | 99 | make a folder in the place, if it isn't there. |
| `home_begin` | 102 | is this such a pendrive? Then find the place, make the folders there, and leave its name in the ears. The first Golem does it, and hands over to the newest one, which finds it done. |
| `home_in_memory` | 120 | is everything of yours only in this PC's memory? |
| `home_tell` | 122 | a line about it on Lantern's first page, but only if something would be lost. |
| `stick_reads` | 128 | does the firmware say that the pendrive can only be read? This only looks. |
| `stick_locked` | 135 | is the pendrive locked by its switch? The surest way to know is to try. (Only asked for a pendrive that has nothing but Golem on it: on any other every note would fail long before.) |
| `stick_says` | 144 | say that it's locked, and what to do. "what": who wanted to write. |
| `home_info` | 150 | for the command info: where Golem lives, and where your files are. |

## `golem/keeps/pulled.c`

the pendrive is pulled out: save, and switch off

Only for a pendrive of Golem's own (golem/keeps/home.c). Golem is in memory, and your files are on the PC, so both go on working without it. The PC is Golem's as long as the pendrive is in; without it, it switches off.

WHO DOES WHAT:

```
  1. Every second the firmware's timer asks: is the pendrive still there (pulled_look)? Two times no, and it's out.
  2. If a room is open, Mantle finds a 1 on the desk (DESK_PULLED). It writes a 2 there ("I heard it"), saves the room, and closes.
  3. If a room only waits, the program that is open has to close first. Then Golem opens Mantle with the word "pulled": it saves the room.
  4. Then the PC goes off. If nobody answers for too long, the timer switches it off by itself: nothing may keep it on.
```

A text that you have open is saved by the extension autosave, 10 seconds after your last key. The first wait is for that. Mantle's half: hurry_heard (mantle/view/screen.c), and the word "pulled" (mantle/start.c).

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `get64`, `put64`); `golem/screen.c` (`clear`, `show_line`); `golem/commands/look.c` (`stop`); `golem/open/mantle.c` (`mantle_open`)
- **Used by:** `golem/keeps/beat.c` (`pulled_look`); `golem/open/lantern.c` (`pulled`); `golem/open/others.c` (`pulled`); `golem/open/program.c` (`pulled_now`)
- **It keeps:** `pulled_missed`, `pulled_for`, `pulled_busy` (how often it wasn't there; since how many seconds; 1 = Golem is at it)

| Piece | Line | What it does |
|---|---|---|
| `pulled` | 20 | is it out? |
| `pulled_look` | 22 | once a second, from the timer (golem/keeps/beat.c). It touches no file: a timer may come in the middle of one. |
| `pulled_now` | 40 | a program has just closed, and the pendrive is out: save the room that waits, write down what isn't written yet, off. |

## `golem/keeps/wishes.c`

the numbers of Golem that you can change, in SETTINGS

They were fixed in the code once. Now each has a line in golem\settings.txt ("set low-battery 20"), and Lantern's SETTINGS writes those lines (lantern/sets/list.c has the whole list, with the least and the most of each). No line, or a number that can't be: then it stays as it came. Golem reads them at its start, and again whenever Lantern calls it or closes (golem/open/program.c), so a change counts at once.

- **In:** Golem
- **It uses:** `golem/files.c` (`lines_empty`, `make_folder`, `read_file`, `wish` and 3 more); `golem/tools.c` (`add`, `copy`, `give`, `length` and 3 more); `drivers/screen/crt.c` (`glass_wish`); `golem/speed.c` (`speed_heat`)
- **Used by:** `drivers/screen/crt.c` (`wish_set`, `wishes_read`); `golem/open/lantern.c` (`wishes_read`); `golem/open/others.c` (`wishes_read`); `golem/open/round.c` (`wishes_read`); `golem/start.c` (`wishes_read`)
- **It keeps:** `idle_first`, `idle_again`, `idle_long`; `auto_at_start` (1 = at every start auto is on again); `update_restarts` (1 = after an update of Golem itself the PC restarts by itself); `wifi_by_itself` (1 = a remembered Wi-Fi network is joined without asking); `lantern_after` (minutes without a key, then Lantern comes back); `battery_low`, `battery_step` (the warning: below so many hundredths, and again after so many less); `heat_slow`, `heat_fast` (in degrees: too hot for the faster mode, and cool enough again); `diary_most` (one file of Eye's record may get so big (golem/keeps/diary.c)); `diary_time` (0 = only the size counts 1 = a time does 2 = it's kept forever); `crt_wanted`, `crt_where`, `crt_glow`, `crt_lines`, `crt_fading`, `crt_flicker`, `crt_static`, `crt_gleam`

| Piece | Line | What it does |
|---|---|---|
| `wish_word` | 26 | for a setting whose value is one of several words: which one stands in the file, counted from 0? |
| `diary_wish` | 44 | how long does Eye remember? A number, and what it counts: seconds, minutes ... Every program finds the limit in the ears. (A month counts as 30 days, a year as 365.) |
| `wish_set` | 58 | write one of them yourself (the command crt): its line is changed, or comes at the end. |
| `wishes_read` | 73 | take all of them from the file. (Heat: never above 90, whatever stands there. The processor protects itself at 105, and there has to be room below that. And between hot and cool there are at least 5 degrees, or it would switch all the time.) |
