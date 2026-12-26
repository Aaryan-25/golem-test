# The map: `drivers/board/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
4 scripts, 29 pieces.

## `drivers/board/chip.c`

finding a chip, and talking to it. Every driver of ours starts here (Simple Trick: the PC just works)

WHAT A CHIP LOOKS LIKE TO US

```
  Every chip on the board has two numbers: who made it and which one it is, written like 8086:5a85 (8086 is Intel).
  Its CARD is a small list of facts, the same kind for every chip: those two numbers, what kind of chip it is, and where its places are.
  Its PLACES are where the work is done. They look like memory, but behind each one is a switch or a gauge: read it and the chip tells
  something, write it and the chip does something. They lie in up to six PARTS, and we say "part 0, place c8258".
```

WHY THROUGH THE FIRMWARE, and not straight at the place in memory: a chip wants its places read and written four bytes at once, and our small C only knows one byte or eight. The firmware does it with four. It also knows where the parts lie, and says no if a place doesn't exist.

The command "chip" lists all chips, and "chip 8086:5a85" shows the card of one. Both only read. Nothing here writes to a chip unless a driver calls chip_put or chip_write.

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get32`, `get64` and 5 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`)
- **Used by:** `drivers/usb/look.c` (`chip_card`, `chip_line`, `chip_open`, `chip_read` and 1 more); `drivers/screen/light.c` (`chip_card`, `chip_find`, `chip_read`, `chip_write`); `drivers/sound/chip.c` (`chip_card`, `chip_get`, `chip_of_kind`, `chip_put`); `drivers/usb/own.c` (`chip_card`, `chip_line`, `chip_open`, `chips_ask`); `drivers/sound/sound.c` (`chip_card`, `chip_line`, `chip_of_kind`); `drivers/touch/pad.c` (`chip_card`, `chip_open`, `chips_ask`); `drivers/wifi/wifi.c` (`chip_card`, `chip_line`, `chip_of_kind`); `drivers/power/nap.c` (`chip_read`, `chip_write`); `drivers/usb/beside.c` (`chip_open`, `chips_ask`); and 6 other scripts
- **It keeps:** `chip_no` (1 = the last question to a chip wasn't answered); `chips_many`

| Piece | Line | What it does |
|---|---|---|
| `chip_card` | 23 | four bytes from a chip's card. "c" is the chip, as chip_find or chip_open gives it. The 2 says "four bytes at once", the 1 says "one time". |
| `chip_get` | 29 | read or write one of its places, "size" bytes at once: 1, 2 or 4. (Some places are only one or two bytes wide, with others right next to them.) chip_put answers 1 = it went well. |
| `chip_put` | 34 | write to a chip, through the firmware. |
| `chip_read` | 39 | read four bytes. |
| `chip_write` | 41 | write four bytes. |
| `chips_ask` | 46 | the firmware's list of all chips; "chips_many" says how many. Give it back with give. |
| `chip_open` | 52 | the i-th chip of the list. |
| `chip_find` | 59 | the first chip with these two numbers. 0 = this PC has none. A driver begins with this, so on another PC it simply finds nothing and does nothing. |
| `chip_of_kind` | 70 | the first chip of this kind. For kinds where all makers build the same (sound is one), one driver is enough for every PC. |
| `chip_kind` | 82 | what kind of chip is it, in words? The first two digits are the big group, the last two say it more exactly. |
| `chip_line` | 100 | one line about a chip. |
| `chip_facts` | 108 | the card of one chip, in words. |
| `chip_number` | 143 | read four hex digits. The answer is above ffff if they aren't. |
| `chips` | 153 | what happens when you type "chip". Several chips can have the same numbers, then all of them are shown. |

## `drivers/board/disk.c`

the disk inside the PC. Only looking

Installing Golem comes last, and only when you say so. Before that we have to know what lies on the disk: which parts it has, what is in them, and where there is room. This script ONLY READS. There is no order for writing in it, on purpose.

HOW A DISK IS DIVIDED: at its beginning lies a list of its parts (called GPT). Block 1 says where the list is and how many rows it has; every row has a long number for the kind of part, the first and the last block, and a name.

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `get16`, `get32`, `get64` and 4 more); `golem/files.c` (`way_ends`, `way_is_part`, `way_last`, `way_of`); `golem/screen.c` (`show`, `show_line`, `show_number`); `golem/online/usb.c` (`usb_look`)
- **Used by:** `carapace/disk/install.c` (`disk`); `golem/commands/run.c` (`disk`)
- **It keeps:** `d_disk`, `d_media`, `d_each`, `d_last`, `d_room`; `disk_handle`

| Piece | Line | What it does |
|---|---|---|
| `d_read` | 13 | read so many blocks from this one on into the room for them. 1 = they came. |
| `part_kind` | 16 | what the maker of the part says it is. Four bytes of the long number are enough to tell the usual ones apart. |
| `part_inside` | 27 | what is really in it? The file systems put their name near the beginning. |
| `show_mb` | 40 | so many blocks as MB or GB. |
| `disk_home` | 49 | does Golem run from the part that begins at this block of this disk? (A name alone says nothing: the pendrive you installed from is called GOLEM6 too.) |
| `disk_one` | 56 | show one disk: its size, its parts, and the free places between them. It only reads. |
| `disk` | 100 | what happens when you type it. |

## `drivers/board/measure.c`

how fast is this PC really, and where does the time go?

Before anything is made faster, it's measured; and afterwards again. So we know, and don't guess. "measure" takes about three seconds and changes nothing.

```
  processor   a long sum, on one core                   copying    how much memory can be copied in a second: by copy in golem/tools.c, and by the processor's own copy order
  screen      how long one whole picture takes          pendrive   reading 4 MB of it, place by place (writing is measured by health)
  start       how long the PC's maker needs before Golem is even asked (the firmware writes that down itself, in the table FPDT)
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 9 more); `drivers/board/tables.c` (`table_at`, `tables_find`); `golem/screen.c` (`pause`, `show_line`); `carapace/health/check.c` (`ticks`); `golem/online/packets.c` (`sum`); `golem/play.c` (`screen_copy`); `golem/seal/dice.c` (`orders_start`)
- **Used by:** `golem/commands/run.c` (`measure`)
- **It keeps:** `o_move`

| Piece | Line | What it does |
|---|---|---|
| `measure_line` | 13 | one line: what was measured, and how many MB a second. |
| `a_second` | 19 | so many of something in so many ticks: how many is that in a second? |
| `measure_start` | 22 | how long the firmware itself needed to start. It writes that into a table. |
| `measure` | 33 | the command: how fast are processor, memory, screen, pendrive? Only reading, and one small file. |

## `drivers/board/tables.c`

the firmware's tables about this PC

Before any system starts, the firmware writes down what it knows about the board: how to ask the battery, on which small line the touchpad hangs, how to switch the PC off. The standard is called ACPI. The tables lie in memory, each with a name of four letters:

```
  DSDT and SSDT   the big ones, written in a little language of their own. The battery and the touchpad are in there
  FACP            switching off, and sleep
  the others      lists for special things
```

One of them, MSDM, can hold the key of the Windows that was sold with the PC. Golem never shows what is in that one, so it can't end up in a report either.

"tables" lists them, "tables DSDT" shows what is in the ones with that name, as hex. This only reads memory, it changes nothing.

HOW THEY'RE FOUND: the firmware's own list (system_table) has a row for ACPI, known by a long number. It leads to a small card, that leads to a list of places, and at each place is a table. Every table begins the same: 4 letters name, 4 bytes length.

- **In:** Golem
- **It uses:** `golem/tools.c` (`get32`, `get64`, `same`, `same_bytes` and 1 more); `golem/screen.c` (`show`, `show_line`, `show_n`, `show_number`); `drivers/tongue/tongue.c` (`tables_ask`)
- **Used by:** `drivers/board/measure.c` (`table_at`, `tables_find`); `drivers/power/sleep.c` (`table_at`, `tables_find`); `drivers/tongue/tongue.c` (`table_at`, `tables_find`); `golem/commands/run.c` (`tables`)
- **It keeps:** `name_tables`; `tables_list`, `tables_many` (the list of places, and how many are in it)

| Piece | Line | What it does |
|---|---|---|
| `tables_find` | 22 | find the list. 1 = it's there. |
| `table_at` | 32 | number i. One is hidden: the DSDT isn't in the list, the table FACP says where it is. It gets the number behind the last one. 0 = there is none. |
| `table_hex` | 46 | a table as hex, 48 bytes in each line, so it can be put together again from a report. |
| `tables` | 58 | what happens when you type it. |
