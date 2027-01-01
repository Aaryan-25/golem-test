# The map: `drivers/power/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
4 scripts, 32 pieces.

## `drivers/power/battery.c`

how full the battery is, if it's charging, and how worn it is

The maker's own small programs in the firmware's tables know how to ask it (drivers/tongue/things.c reads them). Three are used, and they're called the same in every laptop:

```
  _STA   is one in?      _BIF or _BIX   what it could hold when it was new, and what it can hold now      _BST   what it does now, and what is left
```

While it's tried a note lies on the pendrive (golem\battery-trying). If the PC freezes, the next try sees the note and leaves it alone.

- **In:** Golem
- **It uses:** `drivers/tongue/tongue.c` (`ec_start`, `t_ask`, `t_find_kind`, `t_name_is` and 2 more); `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 2 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `carapace/health/check.c` (`since`, `ticks`); `drivers/tongue/values.c` (`number_of`, `plain_`); `golem/screen.c` (`pause`, `show_line`); `drivers/tongue/things.c` (`sort_`); `golem/ears.c` (`ear_part`); `golem/seal/dice.c` (`orders_start`)
- **Used by:** `carapace/health/parts.c` (`battery_seen`, `battery_try`, `battery_words`, `battery_worn`); `carapace/disk/install.c` (`battery_look`, `battery_seen`); `carapace/health/drivers.c` (`battery_seen`); `carapace/health/health.c` (`battery_short`); `golem/commands/run.c` (`battery`); `golem/open/lantern.c` (`battery_warn`)
- **On the pendrive:** `golem\battery-trying`, `golem\battery-works`
- **It keeps:** `battery_there`, `battery_full`, `battery_new`, `battery_left`, `battery_does`, `battery_rate`, `battery_volt`, `battery_rounds`; `battery_unit`; `charger_in` (0 no, 1 yes, 2 can't tell); `battery_name`; `battery_why`; `charger_was` (for Eye: was the charger in, the last time? 2 = not asked yet); `battery_said`, `battery_asked` (the step that was told last; when it was asked)

| Piece | Line | What it does |
|---|---|---|
| `list_number` | 18 | number i of a list. Laptops write ffffffff for "I don't know". |
| `battery_look` | 27 | ask everything. 1 = there's a battery and it answered. |
| `battery_percent` | 76 | how full, compared with what it can hold now. |
| `battery_worn` | 82 | how much the battery can still hold, in hundredths of what it could when it was new. |
| `add_hours` | 88 | an amount of energy with its unit. The tables say in which one this battery counts. |
| `battery_words` | 95 | all of it in sentences. (Never its serial number.) |
| `battery_seen` | 132 | a note that it answered once on this pendrive. From then on HEALTH asks it too; before that only the command does. |
| `battery_note` | 136 | the note that lies there while the battery is asked. If it's still there at the next start, it isn't asked again by itself. |
| `battery_try` | 138 | ask the battery. A file says "trying" meanwhile: if the PC stops, it isn't asked again until you say so. |
| `battery` | 154 | what happens when you type it. |
| `battery_warn` | 166 | a line for Lantern when the battery runs low, and only while the charger isn't in (his decision, 24 Dec, 14:05). Asked while nobody types, at most once a minute; it says it once for each 5% less, as it came. "to" gets the words. 1 = there is something to say. |
| `battery_short` | 187 | for the history of HEALTH. |

## `drivers/power/clock.c`

a finer clock, so the processor can rest between two pictures

THE TROUBLE: a processor at rest is only woken by a clock. The firmware's clock ticks 18 times a second, but Lantern shows 30 pictures a second. So Lantern couldn't rest between them: it would sleep through the next one.

HOW: the firmware has an official order for its own clock ("tick so often from now on"), and does the rest itself. It tells everybody how much time went by, so timers and the PC's alarm clock stay right. With 500 ticks a second Lantern can sleep between its pictures (lantern/start/clock.c, picture_key). It lasts until the PC restarts.

NOT TRIED YET. So it only begins when you type "clock on". Then it's kept, and set at every start. A note (golem\clock-trying) makes sure that a freeze isn't repeated.

```
  clock    how it is        clock on, clock off
```

- **In:** Golem
- **It uses:** `golem/screen.c` (`pause`, `show`, `show_line`, `show_number` and 2 more); `golem/files.c` (`delete`, `exists`, `write_file`); `golem/online/way.c` (`alarm_rang`, `alarm_set`); `golem/tools.c` (`ask`, `same`)
- **Used by:** `drivers/power/nap.c` (`clock_again`, `clock_coarse`); `golem/commands/run.c` (`clock_command`); `golem/start.c` (`clock_start`)
- **On the pendrive:** `golem\clock-fine`, `golem\clock-trying`
- **It keeps:** `clock_usual`, `clock_on`

| Piece | Line | What it does |
|---|---|---|
| `clock_kept` | 18 | the note that says: you want the finer clock at every start. |
| `clock_note` | 20 | the file that says "trying". |
| `clock_set` | 22 | ask the firmware for this time between two ticks. |
| `clock_begin` | 24 | set it, and look whether time really goes on: in 50 thousandths of a second a timer of 20 has to ring. |
| `clock_start` | 35 | at every start: switch the finer clock on, if you kept it. |
| `clock_coarse` | 37 | in a long sleep few ticks are better. |
| `clock_again` | 39 | set it again: some programs put it back. |
| `clock_command` | 41 | clock, clock on, clock off. |

## `drivers/power/nap.c`

sleep: dark and at rest, until a key

*It goes on in drivers/power/sleep.c.*

Sleep: the screen goes dark, and the processor rests as deeply as it can, until you press a key

WHAT THIS IS, AND WHAT IT ISN'T: when you close a laptop with Windows on it, nearly every chip loses its power, and only the memory stays awake ("S3"). On waking, every chip must be started again from nothing: that was the firmware's work, and it doesn't do it a second time for us. So that is not tried here, and nothing is written to the places that would do it. Instead everything stays on, but with as little to do as possible: the lamp behind the screen is off (that needs the most of all), Wi-Fi is left, the processor goes back to its usual speed, and rests. It costs more battery than true sleep, but nothing can get lost.

```
  sleep         until a key is pressed         sleep again   if the PC stopped in the middle of it once: try it fully again
  sleep test    5 seconds, by itself. Also inside a task; there the lamp only goes down to 10%, and Wi-Fi stays (the report needs it)
  sleep look    what the firmware's tables say about true sleep. It only reads
```

HOW DEEP CAN A PROCESSOR REST? With the order hlt it stops working, but stays warm and ready. Newer ones know a pair of orders, monitor and mwait: "watch this place in memory, and rest until somebody writes there, or something interrupts". With it goes a number that says how deep: at 20 (Intel calls it C6) a core puts its notes away and switches its own power off. Nobody ever writes to the place we give, so only an interruption wakes it: the firmware's clock, about 18 times a second. Then we look for a key. (On this family of processors the watching itself has a known mistake, a write isn't always noticed. That doesn't matter here, because we don't wait for one.) Still deeper numbers aren't used: they also switch off things around the processor.

YOU MUST NEVER BE LEFT IN THE DARK. So:

```
  - The lamp goes off all the way, its power too (nap_dark; that part isn't tried yet). Only inside a task, and after a sleep that went wrong, it goes down to 10%.
  - First it rests for a moment with the lamp still on. If resting goes wrong, it goes wrong there, where you can see it.
  - Any key ends it. Then the lamp's old number is written back and read again, several times if needed. If it's still dark after that, the PC is restarted: the firmware sets the lamp anew.
  - The PC's alarm clock is set to 5 minutes, and set again every minute. If Golem hangs, nobody sets it, and the PC restarts.
  - A note on the pendrive, golem\sleep-trying, is there as long as it sleeps. If the next sleep finds one, the last sleep ended badly: then only the gentle way is used (10%, and hlt).
```

- **In:** Golem
- **It uses:** `golem/screen.c` (`key_now`, `page_drop`, `pause`, `rest_now` and 4 more); `golem/tools.c` (`alarm_clock`, `ask`, `copy`, `fill` and 4 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `golem/speed.c` (`setting_read`, `speed_fast`, `speed_net`, `speed_slow`); `drivers/screen/light.c` (`light_look`, `light_percent`, `light_write`); `carapace/health/check.c` (`since`, `ticks`); `drivers/board/chip.c` (`chip_read`, `chip_write`); `drivers/power/clock.c` (`clock_again`, `clock_coarse`); `golem/seal/dice.c` (`do_order`, `orders_start`); and 3 other scripts
- **Used by:** `drivers/power/sleep.c` (`nap`, `nap_choose`, `nap_note`)
- **On the pendrive:** `golem\sleep-trying`
- **It keeps:** `o_nap`; `nap_at` (where the order lies. The place to watch is 256 bytes behind it); `nap_how` (how deep: 0 = 00 (C1), 1 = 10, 2 = 20 (C6). NAP_HLT = with hlt); `nap_wakes` (how many times it was woken); `nap_switch` (which one we switched off. 0 = none)

| Piece | Line | What it does |
|---|---|---|
| `nap_choose` | 47 | ask the processor what it knows (cpuid), before anything is tried. Deep is only allowed if its stopwatch goes on in there, and its own timer too: that one may be the firmware's clock, and if it stood still, nothing would wake us. |
| `nap_rest` | 65 | sleep until something happens, as deep as this processor can. |
| `nap_until` | 74 | rest until a key is pressed (1), or so many thousandths of a second are over (0; if "most" is 0 there is no end). |
| `nap_lamp` | 86 | the lamp to this number. A few tries, and each time everything about it is looked up anew. 1 = it's there. |
| `nap_dark` | 95 | take the lamp's power away, so the screen is really dark. |
| `nap_lit` | 105 | the power back on. 1 = it's on (or was never off). |
| `nap_note` | 123 | the file that says "trying". |
| `nap_share` | 125 | a part of the whole, in hundredths with one place. |
| `nap` | 132 | the whole of it. test: 5 seconds, and nothing more than a task may do. |

## `drivers/power/sleep.c`

what the tables say about true sleep, and the command sleep

*It belongs to drivers/power/nap.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/tongue/tongue.c` (`show_thing`, `t_ask`, `t_name_is`, `tongue_end` and 1 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_n` and 1 more); `golem/tools.c` (`fill`, `get32`, `get64`, `same` and 1 more); `drivers/power/nap.c` (`nap`, `nap_choose`, `nap_note`); `drivers/board/tables.c` (`table_at`, `tables_find`); `golem/files.c` (`delete`); `golem/seal/dice.c` (`do_order`)
- **Used by:** `golem/commands/run.c` (`sleep`)

| Piece | Line | What it does |
|---|---|---|
| `nap_yes` | 6 | one line of the look: what it is, and yes or no. |
| `nap_look` | 12 | the table FACP has the switches and the places, and \_S3 in the big tables says which number means "sleep". Nothing is written, and no program in the tables is asked for except _S0 to _S5. |
| `sleep` | 64 | what happens when you type it. |
