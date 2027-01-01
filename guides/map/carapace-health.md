# The map: `carapace/health/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
7 scripts, 49 pieces.

## `carapace/health/check.c`

is everything fine with this PC?

It changes nothing: it writes one small file to the pendrive and takes it away again.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add_date`, `ask`, `fill`, `get16` and 6 more); `golem/files.c` (`delete`, `exists`, `lives_on`, `way_ends` and 3 more); `golem/code/programs.c` (`in_folder`, `installed`, `program`, `version_of` and 1 more); `golem/screen.c` (`pause`, `show`, `show_hex`, `show_line` and 1 more); `golem/online/online.c` (`go_online`, `show_ip`); `golem/seal/dice.c` (`do_order`, `orders_start`); `golem/seal/talk.c` (`tls_close`, `tls_open`); `drivers/wifi/pick.c` (`wifi_fits_kept`); `golem/online/names.c` (`find`); and 1 other scripts
- **Used by:** `carapace/health/parts.c` (`memory_mb`, `since`, `ticks`); `carapace/health/hands.c` (`since`, `ticks`); `carapace/health/whole.c` (`since`, `ticks`); `drivers/blue/agree.c` (`since`, `ticks`); `drivers/blue/headset.c` (`since`, `ticks`); `drivers/blue/pair.c` (`since`, `ticks`); `drivers/power/battery.c` (`since`, `ticks`); `drivers/power/nap.c` (`since`, `ticks`); `drivers/usb/loud.c` (`since`, `ticks`); and 15 other scripts
- **On the pendrive:** `golem\built`, `golem\check`, `golem\failed`
- **It keeps:** `problems` (how many things weren't fine); `ticks_each`; `name_file_room`; `name_disk`; `name_chip`; `name_picture`

| Piece | Line | What it does |
|---|---|---|
| `fine` | 6 | the start of a line that says something is all right, or that you should look at it. look also counts. |
| `look` | 9 | something you should look at: it's shown with LOOK in front, and counted, so the page can say at the end how many there are. |
| `ticks` | 15 | how many the processor has counted since it was switched on. |
| `since` | 16 | how long ago was that, in thousandths of a second? |
| `show_time` | 18 | how many thousandths of a second have passed since "start", behind the line that is being shown. |
| `check_processor` | 27 | which one it is, and how hot. The processor answers a few questions about itself (the order "cpuid"), and Intel ones keep their heat as "so many degrees below too hot". |
| `check_pendrive` | 44 | is there room left, can it be written to, and does it give back what it was given? |
| `check_disks` | 69 | every disk the firmware sees, and how big it is. Only that one question is asked: nothing on them is read or written. |
| `check_chips` | 91 | go through all the chips on the board and ask each for its kind and its two numbers (who made it, which one it is). Those numbers tell which driver a chip would need one day. |
| `memory_mb` | 115 | how much memory this PC has, in MB. It goes through the firmware's list of memory pieces and adds up the ordinary ones. |
| `check_internet` | 132 | one step after the other, each with a stopwatch: the phone, a name, a sealed connection to GitHub. It stops at the first step that fails, so you see exactly where the trouble is. |
| `check` | 149 | all of it. First it measures how fast the processor counts (for the stopwatch), then it goes through the list. |

## `carapace/health/drivers.c`

who runs what: every chip, and its driver

*It belongs to carapace/health/found.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `get16` and 4 more); `carapace/health/found.c` (`found_line`, `found_put`); `golem/files.c` (`exists`, `on_disk`); `drivers/power/battery.c` (`battery_seen`); `drivers/screen/light.c` (`light_works`); `drivers/wifi/pick.c` (`wifi_fits`)
- **Used by:** `carapace/health/health.c` (`drivers_chips`, `drivers_rest`, `drivers_usb`); `drivers/tongue/things.c` (`add_hex4`)
- **On the pendrive:** `golem\touch-off`

| Piece | Line | What it does |
|---|---|---|
| `driver_row` | 8 | one line for the page DRIVERS: who runs it, which part, its numbers, a few words, and how hard a driver of our own would be. |
| `add_hex4` | 14 | write a number as four signs from 0 to f, the way makers write the number of a chip. |
| `chip_row` | 21 | what kind of chip is it, who runs it, and what would it need? n = how many there are of this kind. |
| `drivers_chips` | 68 | a line for every chip in the PC: who made it, and who looks after it (we, the firmware, or nobody). |
| `drivers_usb` | 92 | everything that is plugged into USB, inside the PC or outside. Each thing once. |
| `drivers_rest` | 125 | parts that no list of chips tells about. A PC without a battery or a touchpad gets these rows too, so they say "if it has one". |

## `carapace/health/found.c`

health: what was found, and the page while it tests

*It goes on in carapace/health/parts.c, carapace/health/whole.c, carapace/health/hands.c, carapace/health/drivers.c, carapace/health/health.c.*

How healthy is every part of this PC, and who runs it? (Simple Trick: diagnostics)

The command "health" tests everything, writes what it found to eye\health.txt, and opens Eye, which draws it (eye/pages/health.c). It changes nothing on the PC: it writes one file of 1 MB on the pendrive and takes it away again, and it only asks the disk inside for its own record.

THE FILE, one line for each thing, its pieces apart by |

```
  tested|2026-12-23_1840-10
  health|VERDICT|PART|IN WORDS            the verdict: fine, look or unknown ("can't tell")
  driver|WHO|PART|NUMBERS|IN WORDS|HOW HARD     who runs it: golem, firmware, nobody, or idle (it needs no driver)
  raw|...                                 the disk's own numbers, for reports only
```

- **In:** Golem
- **It uses:** `golem/screen.c` (`clear`, `color`, `cursor`, `page_drop` and 2 more); `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 2 more); `golem/files.c` (`on_disk`)
- **Used by:** `carapace/health/health.c` (`found_put`, `test_low`, `test_now`, `tests_begin` and 1 more); `carapace/health/parts.c` (`found_put`, `health_says`, `say_`, `say_number` and 1 more); `carapace/health/whole.c` (`health_says`, `say_`, `say_number`, `test_row`); `carapace/health/hands.c` (`health_says`, `say_`, `say_number`); `carapace/health/drivers.c` (`found_line`, `found_put`)
- **It keeps:** `found_text`, `found_size`; `h`; `tests_on` (1 = the list is on the screen)

| Piece | Line | What it does |
|---|---|---|
| `found_put` | 18 | add some text to what the test found (that becomes the file which Eye shows). When it's full, the rest is left out. |
| `found_line` | 24 | one line of that file, its first four fields with bars between them: what kind of line, which part, and two more. |
| `say_` | 33 | put more behind it. put words into the row of health that is being written, as long as they fit. |
| `say_number` | 35 | the same as say_, for a number. |
| `test_part` | 43 | the name of part number i, in the order they're tested. |
| `test_high` | 56 | how many lines each part gets: as many as fit, at most 3. (The title needs 2 lines, the lowest one 2.) |
| `test_put` | 63 | a text at this place, and nothing of an older one behind it. It isn't part of a report. |
| `test_row` | 74 | what stands beside this part now: a word at the left, and the sentence, broken at its spaces. (If it's too long for the place, the end is missing here. Eye shows all of it afterwards.) |
| `test_now` | 88 | this part is being tested now. |
| `test_low` | 90 | one line at the bottom, about what goes on. |
| `tests_begin` | 92 | put the list there. Lantern's page isn't needed for it: this needs the whole screen. |
| `tests_end` | 102 | from here on the screen is an ordinary one again. |
| `health_says` | 109 | the verdict about one part: into the file for Eye, and onto the screen. "h" holds the sentence, and is empty again afterwards. |

## `carapace/health/hands.c`

the screen and the keys, which only you can judge; the internet, and Golem itself

*It belongs to carapace/health/found.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `get32`, `get64`, `give` and 5 more); `golem/screen.c` (`clear`, `key`, `page_drop`, `show` and 3 more); `carapace/health/found.c` (`health_says`, `say_`, `say_number`); `golem/code/programs.c` (`in_folder`, `program`, `who_started`); `carapace/health/check.c` (`since`, `ticks`); `golem/files.c` (`exists`, `read_file`); `golem/seal/talk.c` (`tls_close`, `tls_open`); `drivers/wifi/pick.c` (`wifi_fits_kept`); `golem/online/names.c` (`find`); and 2 other scripts
- **Used by:** `carapace/health/health.c` (`health_golem`, `health_internet`); `golem/commands/run.c` (`health_keys`, `health_screen`)
- **On the pendrive:** `golem\failed`, `golem\log.txt`

| Piece | Line | What it does |
|---|---|---|
| `health_screen` | 8 | the whole screen in one colour, then the next. A dot that never changes is broken. |
| `health_keys` | 27 | press them one after the other, and see if each one arrives. |
| `say_ms` | 62 | how long it took, in brackets. |
| `health_internet` | 64 | try the way out: get online, ask GitHub something, and say how long that took. 1 = it worked. |
| `health_golem` | 88 | which Golem runs, whether all six programs open, and whether one is set aside. |

## `carapace/health/health.c`

the command health: all of it, one part after the other

*It belongs to carapace/health/found.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `copy` and 6 more); `carapace/health/found.c` (`found_put`, `test_low`, `test_now`, `tests_begin` and 1 more); `carapace/health/parts.c` (`health_battery`, `health_disk`, `health_memory`, `health_pendrive` and 1 more); `golem/screen.c` (`pause`, `show_line`, `show_n`, `show_pages`); `carapace/health/drivers.c` (`drivers_chips`, `drivers_rest`, `drivers_usb`); `golem/files.c` (`make_folder`, `read_file`, `write_file`); `carapace/health/hands.c` (`health_golem`, `health_internet`); `carapace/health/whole.c` (`health_cores`, `health_places`); `golem/seal/dice.c` (`do_order`, `orders_start`); and 4 other scripts
- **Used by:** `golem/commands/run.c` (`health_file`, `health_history`, `health_test`)
- **On the pendrive:** `eye\health.txt`, `golem\health-history.txt`

| Piece | Line | What it does |
|---|---|---|
| `health_file` | 6 | where the last test lies. Eye reads it for its page HEALTH. |
| `history_file` | 10 | the file with one line for each test. |
| `health_note` | 13 | add today's line to the history, and take the oldest ones away. |
| `health_history` | 38 | show the line that each earlier test left behind, so you see how battery and heat change over the weeks. |
| `health_test` | 46 | test all nine parts, one after the other, and write down what was found. 1 = it's done, and in the file. |

## `carapace/health/parts.c`

the processor, the memory, the pendrive, the battery and the disk inside

*It belongs to carapace/health/found.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `fill` and 10 more); `golem/files.c` (`delete`, `exists`, `lives_on`, `on_disk` and 2 more); `carapace/health/found.c` (`found_put`, `health_says`, `say_`, `say_number` and 1 more); `drivers/power/battery.c` (`battery_seen`, `battery_try`, `battery_words`, `battery_worn`); `carapace/health/check.c` (`memory_mb`, `since`, `ticks`); `golem/code/programs.c` (`in_folder`, `program`, `whole`); `golem/screen.c` (`key_now`, `key_within`); `golem/seal/dice.c` (`do_order`); `golem/speed.c` (`speed_words`)
- **Used by:** `carapace/health/health.c` (`health_battery`, `health_disk`, `health_memory`, `health_pendrive` and 1 more)
- **On the pendrive:** `EFI\BOOT\BOOTX64.EFI`, `golem\check`
- **It keeps:** `name_ata`; `disk_room`

| Piece | Line | What it does |
|---|---|---|
| `health_processor` | 8 | which processor it is, how fast it runs, how hot it is, and whether it was ever too hot. |
| `health_memory` | 59 | write into each free piece of memory and read it again: does it keep what it's told? |
| `health_pendrive` | 106 | how much is free, how fast it writes and reads, and whether what comes back is the same. |
| `health_battery` | 150 | ask the battery, but only if it answered well once before. |
| `disk_ask` | 170 | ask the disk one of these three things, through the firmware. 0 = no answer. |
| `health_disk` | 182 | the disks inside the PC: ask each one for its own notes about its health (S.M.A.R.T.), and read a piece of it to see how fast it is. It only reads. |

## `carapace/health/whole.c`

all the processor's cores, and every place on the pendrive

*It belongs to carapace/health/found.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 4 more); `carapace/health/found.c` (`health_says`, `say_`, `say_number`, `test_row`); `carapace/health/check.c` (`since`, `ticks`); `golem/files.c` (`on_disk`); `golem/online/packets.c` (`sum`); `golem/screen.c` (`key_now`)
- **Used by:** `carapace/health/health.c` (`health_cores`, `health_places`)
- **It keeps:** `name_cores`; `o_sum`

| Piece | Line | What it does |
|---|---|---|
| `health_cores` | 14 | wake each core, let it do a sum, and look whether the answer is right. |
| `health_places` | 54 | read each place once, and say how many can't be read or are very slow. |
