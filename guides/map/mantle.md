# The map: `mantle/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
2 scripts, 10 pieces.

## `mantle/begin.c`

small things that both starts need: Mantle's own (mantle/start.c) and danger mode's (mantle/making/danger.c)

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `ask`, `give`, `is_number` and 1 more); `golem/files.c` (`write_file`); `mantle/chips/look.c` (`look`); `mantle/making/run.c` (`room_run`); `mantle/view/page.c` (`screen_letters`); `mantle/view/screen.c` (`key_into`)
- **Used by:** `mantle/start.c` (`all_back`, `note_trying`, `number_in`, `on_screen` and 2 more); `mantle/making/danger.c` (`all_back`, `note_trying`, `number_in`, `quiet_look`); `mantle/bios/bios.c` (`on_screen`, `type_in`); `mantle/drives/back.c` (`note_trying`, `number_in`); `mantle/making/linux.c` (`on_screen`, `type_in`); `mantle/walls/proof.c` (`on_screen`, `type_in`); `mantle/trials/link.c` (`type_in`); `mantle/trials/measure.c` (`number_in`); `mantle/trials/nasty.c` (`number_in`); and 1 other scripts
- **On the pendrive:** `mantle\trying`

| Piece | Line | What it does |
|---|---|---|
| `number_in` | 11 | the next number in these words, from "at" on. 0 = there is none. |
| `note_trying` | 24 | write the note that says "a room is being tried". Which command it was stands in it, and Golem says so if it finds the note later. |
| `quiet_look_` | 31 | never say anything. |
| `quiet_look` | 33 | can this PC make rooms? The reasons are only shown if it can't. |
| `all_back` | 36 | the paper for what a room says, the orders, and the list of saves: back to the firmware. |
| `on_screen` | 44 | does the room's screen say this? |
| `type_in` | 55 | type a text into the room, as fast as a person would. |

## `mantle/start.c`

the start of Mantle

Golem opens Mantle with a line on the desk: the words you typed behind "mantle". What Mantle has to say, it writes on a page (golem/screen.c), and leaves that on the desk when it closes. Golem shows it where it belongs: on the screen, on Lantern's page, or in a task's report. Only a room draws on the screen itself.

```
  mantle              the tests: can this PC make rooms, and do the walls hold?      mantle check   only look
  mantle room         the room that waits, or a new one      mantle room new, load (the newest save), throw
  mantle room test    makes one, types in it, saves, goes back to the save, and throws it away; no keys needed. (It isn't shown.)
  mantle linux        the same with a small Linux in it                              mantle linux test  the same test, with Linux
  mantle disk         which disks are there?      mantle disk NAME   a room that starts from this disk, with Golem as its BIOS ("linux": Mantle makes that one)
  mantle disk new NAME 20      an empty disk of 20 GB (1 to 64)      mantle room forget   like throw, but a disk that stays doesn't get what the room wrote either
  mantle disk test NAME 20     the same without a screen: 20 seconds, then what stands on its screen
  mantle saves        the saves: name, date, size, and what ran in each      mantle save load NAME, copy NAME NEW, rename NAME NEW, throw NAME
  mantle shared       the shared folders      mantle shared new NAME 16   an empty one of 16 MB
  mantle disk NAME memory 256     the same with 256 MB of memory for the room (16 to 2048; otherwise 64). Bigger systems need that
  mantle golem        a room with Golem itself in it, started by a UEFI (mantle/making/uefi.c)      mantle golem test 60   the same without a screen
  mantle uefi NAME    like disk NAME, but with a UEFI instead of a BIOS: for new Windows and new Linux
  mantle net NAME     like disk NAME, but this room may go to the internet, through the door that writes down everything (mantle/web/log.c)
  mantle net show     what went through it      mantle net try NAME   fetch a page through it, without a room      mantle net attack   nasty packets: does the door hold?
  mantle net test     one room goes to the internet, another one can't      mantle shared test   a file goes from one room to another, and only through a shared folder (mantle/trials/link.c)
  mantle room go NAME a room with settings of its own (mantle\rooms\NAME.txt says what it may do): go on where it was, or start it. The other words: mantle/making/go.c. mantle start NAME: the same      mantle may   which are there; mantle may NAME; mantle may new NAME DISK
  mantle lie          would a program notice that it's in a pretend PC?
                      (its lines: disk, memory, internet, shared, sound, disk read only, disk stays, letters only, hide the date, minutes, throw away afterwards, virus room: mantle/walls/may.c)
  mantle virus        why the virus room is still locked
  mantle keys         what this PC tells about Esc, short and held; no room needed      mantle keys again   after a freeze in it
  mantle attack       200 rooms with nasty random programs: do the walls hold?        mantle attack 5 1000    1000 others, from the number 5 on
  mantle attack tries          harmless programs that try, one by one, what a virus would try
  mantle attack bios 5 100     the same with strange calls to the BIOS        mantle attack saves 5 100     the same with damaged saves
  mantle attack all            everything on the list "Before the first virus" (mantle/walls/broken.c), about four minutes; at the end OK or NO for each line
  mantle attack settings 5 300, attack big 5 400, attack wipe     single parts of it: settings with rubbish, a big disk piece by piece, throwing away
  mantle attack token          is your GitHub token still somewhere in the memory? Shows only numbers (mantle/trials/seek.c)
  mantle measure      how much slower is a room than the PC itself?       mantle measure NAME 60   how well does the processor rest while this disk waits for a key? (up to 60 seconds to start)
```

If something goes really wrong here, the whole PC stands still, and no program can notice that. So before the tests, and before you go into a room, there's a note on the pendrive (mantle\trying), and the PC's alarm clock is set to a minute. If Mantle never gets to the end, the clock restarts the PC, Golem finds the note, and doesn't open this Mantle again until update brings another. While a room waits, the note is gone: a room that stands still can't hang. (Switching the laptop off inside a room looks the same as a hang from here. So press F12 or hold Esc first.)

- **In:** Mantle
- **It uses:** `golem/tools.c` (`alarm_clock`, `copy`, `get32`, `get64` and 7 more); `golem/screen.c` (`page_begin`, `screen_join`, `show`, `show_line` and 2 more); `mantle/begin.c` (`all_back`, `note_trying`, `number_in`, `on_screen` and 2 more); `golem/files.c` (`delete`, `exists`, `files_end`, `files_start` and 1 more); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_pause`, `room_run` and 1 more); `mantle/chips/look.c` (`bad`, `good`, `look`, `memory_look`); `mantle/keeping/saves.c` (`save_room`, `save_words`, `saves_show`); `mantle/bios/bios.c` (`disk_test`, `memory_words`); `mantle/chips/chips.c` (`ticks`, `watch_start`); and 24 other scripts
- **On the pendrive:** `mantle\found.txt`, `mantle\trying`

| Piece | Line | What it does |
|---|---|---|
| `mantle_work` | 41 | look, and try the first rooms. "check" only looks. |
| `room_test` | 59 | everything the room with a screen can do, without anybody pressing keys. The save it makes is taken away again. |
| `efi_main` | 106 | Mantle begins here. Golem opens it with a line on the desk; it does that one thing, and leaves its answer there. |
