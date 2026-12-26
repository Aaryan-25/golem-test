# The map: `drivers/screen/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
4 scripts, 37 pieces.

## `drivers/screen/crt.c`

the flat CRT: on and off, and the command crt

*It belongs to drivers/screen/glass.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `ask`, `copy` and 5 more); `drivers/screen/glass.c` (`glass_fade`, `glass_picture`, `glass_row`, `glass_tables`); `golem/screen.c` (`pause`, `show`, `show_line`, `show_number`); `golem/files.c` (`delete`, `exists`, `write_file`); `golem/keeps/wishes.c` (`wish_set`, `wishes_read`); `carapace/github/github.c` (`send_file`); `carapace/github/photo.c` (`make_png_of`); `carapace/health/check.c` (`ticks`); `golem/code/programs.c` (`my_entry`); and 2 other scripts
- **Used by:** `golem/start.c` (`glass_tick`, `glass_wish`); `golem/commands/look.c` (`glass_well`); `golem/commands/run.c` (`glass_command`); `golem/keeps/wishes.c` (`glass_wish`); `golem/open/program.c` (`glass_over`)
- **On the pendrive:** `golem\glass-trying`, `reports\`
- **It keeps:** `glass_why`, `g_seen` (why it isn't on; 1 = it ran well since the start); `name_glass`; `g_share`, `g_away`, `g_program` (where the note is; hidden by it; which program is open); `g_since` (when it was switched on); `g_mark` (the settings that the tables were made for); `glass_may` (1 = the start is over, so it may begin)

| Piece | Line | What it does |
|---|---|---|
| `glass_note` | 7 | the note that lies there while the CRT is started. Still there at the next start: the CRT stays off. |
| `glass_forget` | 9 | give the memory back. |
| `glass_ready` | 16 | find the screen, take the memory, and begin with what is on the screen now. 0 = it can't be done, glass_why says why. |
| `glass_begin` | 42 | step into the place of the firmware's order. |
| `glass_end` | 61 | give the order back, and show the clean picture. |
| `glass_note_out` | 72 | a note in memory that every program can find (as in drivers/touch/finger.c). Needle's extension crt writes 1 there to hide the CRT for a moment, and 0 to show it again. |
| `glass_over` | 81 | program number i is opened now. Does the CRT lie over it? (The setting: only Needle, all but rooms, or everything.) |
| `glass_tick` | 89 | the timer: make what is still to be made. And look whether somebody wants it hidden. |
| `glass_well` | 98 | it has run for a while without a freeze, or the PC is switched off properly: the note may go. (Golem comes by here whenever Lantern calls it or closes, and at the end.) |
| `glass_wish` | 105 | the settings were read: make them real. |
| `glass_try` | 126 | how long does a picture take? Every strip, with everything that can be on, 20 times; first only the making, then with handing it to the screen. In a task the photo goes to golem-reports. |
| `glass_command` | 165 | crt, crt on, crt off, crt try. On and off are kept like in SETTINGS. |

## `drivers/screen/glass.c`

the flat CRT: making a picture

*It goes on in drivers/screen/crt.c.*

The CRT: a flat old screen over everything that Golem shows

Nothing is bent. What it does to a picture: a soft light around everything bright (glow), dark lines between the rows (lines), what goes away fades out (fading), the dark is alive with a faint noise (static), all of it can tremble a little (flicker), and a weak light lies on the glass. (His words, 24 and 25 Dec: a modern flat CRT, one look, everywhere. The drawing: notes/audit-25dec, 5.)

HOW IT GETS OVER EVERYTHING. The firmware has one order that carries dots to the screen ("Blt"). Letters, Lantern's sand, Eye, a room: all of it goes through that order in the end. So we put ourselves in its place. What anybody draws, goes into a copy in memory (g_clean), and nobody notices: who asks what is on the screen, gets the clean copy too. From it we make the picture with the CRT (g_made), and only that one is handed to the screen, by the old order.

WHEN. A new picture is made at once if the last one is old enough, and else by the firmware's timer, which calls us again and again. Only the strips of 16 lines in which something changed, or still fades, are made anew. The static needs new pictures all the time, so each time a sixth of the screen gets its turn.

THE NET. While it's switched on for the first time a note lies on the pendrive (golem\glass-trying). If the PC freezes, the next start leaves it alone. "crt off" gives the firmware its order back.

```
Typing it:  crt   how it is     crt on, crt off     crt try   how long a picture takes, and a photo of it
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `get32`, `get64`); `carapace/health/check.c` (`ticks`)
- **Used by:** `drivers/screen/crt.c` (`glass_fade`, `glass_picture`, `glass_row`, `glass_tables`); `golem/start.c` (`glass_order`)
- **It keeps:** `g_gop`, `g_old`, `g_wide`, `g_high`, `g_strips` (the firmware's picture part, its own order, the screen, its strips); `g_row` (room for one line, for a piece that moves on the screen); `g_clean`, `g_made` (what was drawn, and what is on the glass: 4 bytes for each dot); `g_light`, `g_fade`, `g_side` (for each dot: how bright, how bright with what still fades, and that spread to the sides); `g_column` (for each column: the sum of g_side over the lines around this one); `g_when`, `g_white` (for each strip: when it faded last, and 1 = it's mostly white); `g_new`, `g_redo` (which strips have something new, and which have to be made anew); `g_on`, `g_plain`, `g_busy`, `g_last`, `g_turn`, `g_dice`, `g_timer` (is it on; 1 = only pass on; making one now; when the last one was); `g_even`, `g_odd`, `g_around`, `g_less`, `g_noise`, `g_gleams`, `g_colour`; `o_glass`; `g_door` (where these orders lie, in memory that may be run)

| Piece | Line | What it does |
|---|---|---|
| `glass_tables` | 41 | make them. "Soft" and "strong" are the numbers here: change them if you like. |
| `glass_fade` | 68 | strip s: what is new shines at once, what is gone fades. Then it's spread to the sides. 1 = something still fades. |
| `glass_strip` | 103 | put strip s together, and hand it to the screen. |
| `glass_picture` | 137 | one picture. all: 1 = every strip, whether it's new or not. |
| `glass_row` | 164 | a row of dots was drawn, w long: into the clean copy, and how bright each is. 1 = something is different now. |
| `glass_order` | 179 | what the firmware's order would have done, with the copy instead of the screen. The answer is the firmware's: 0 = done. |

## `drivers/screen/light.c`

how bright the lamp behind the screen is

HOW A LAMP IS DIMMED: it isn't made weaker. It's switched on and off, hundreds of times a second, too quickly to see. If it is on for half of the time, it looks half as bright. The graphics chip does the switching, and two of its numbers say how:

```
  FULL   how long one round of on and off takes (counted in ticks of the chip's clock)
  ON     for how many of those ticks the lamp is on
```

So the brightness is ON out of FULL: 300 of 400 is 75%.

WHERE THOSE NUMBERS ARE: that differs from one kind of graphics chip to another, so only the kind that is in the Dell is known here (Intel 5a84 and 5a85, "Apollo Lake"). It has two such switchers, and a maker can use either one. The one that is switched on is the one with the lamp on it. The places are from Intel's open Linux driver (drivers/gpu/drm/i915/display/intel_backlight_regs.h, there called BXT_BLC_PWM).

CHANGING IT is writing one number: ON. Three things keep you from sitting in the dark:

```
  - it never goes below 10%,
  - it only writes if everything light_look finds makes sense, and reads the number back afterwards,
  - the old brightness comes back by itself after 10 seconds, unless you press y.
```

What you kept with y is remembered (golem\light), and set again at every start. "light forget": the firmware chooses again.

- **In:** Golem
- **It uses:** `golem/screen.c` (`key_within`, `page_drop`, `pause`, `show` and 3 more); `golem/tools.c` (`add_number`, `give`, `is_number`, `length` and 3 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `read_file` and 1 more); `drivers/board/chip.c` (`chip_card`, `chip_find`, `chip_read`, `chip_write`); `golem/ears.c` (`ear_part`)
- **Used by:** `drivers/power/nap.c` (`light_look`, `light_percent`, `light_write`); `carapace/health/drivers.c` (`light_works`); `golem/commands/run.c` (`light`); `golem/start.c` (`light_begin`)
- **On the pendrive:** `golem\light`, `golem\light-works`
- **It keeps:** `light_chip` (the graphics chip. 0 = none that we know); `light_at` (the switcher with the lamp on it, LIGHT_A or LIGHT_B. 0 = can't tell); `light_full`, `light_now` (its two numbers); `light_why` (if light_at is 0: why)

| Piece | Line | What it does |
|---|---|---|
| `light_switcher` | 30 | is this one running, with numbers that make sense? (All bits 1 is what you read when nobody answers. The highest bit of the first number means "on".) |
| `light_look` | 39 | find the lamp's numbers. 1 = found. If anything is odd the answer is 0, and nobody may touch the lamp. |
| `light_percent` | 55 | ON out of FULL, rounded. |
| `light_raw_one` | 59 | one of these numbers, with its name. |
| `light_raw` | 64 | the numbers of the chip as they are, for a report. |
| `light_write` | 74 | put this number into ON, and see if it's really there. 1 = yes. |
| `light_wanted` | 81 | what you typed, as percent: a number, up, or down (to the next ten). 0 = it's none of these. |
| `light_seen` | 97 | a note on the pendrive that you pressed y once: you saw that it works. Then the page DRIVERS says that Golem runs it (carapace/health/found.c). |
| `light_works` | 99 | has it once worked on this PC? |
| `light_kept` | 102 | your brightness, for the next start. |
| `light_begin` | 104 | at every start: the brightness you kept. Only if you pressed y once, so it's known to work on this PC. |
| `light_change` | 112 | set it, and ask if it's good. In a task nobody can answer, so there it always goes back, after 3 seconds. |
| `light_quietly` | 138 | "light set 60": what SETTINGS says when you press left or right there. No question, because each step is small, it never goes below 10%, and it only works once you've said y to "light" on this PC: so it's known that this lamp obeys. |
| `light` | 149 | what happens when you type it. Alone it only looks. |

## `drivers/screen/picture.c`

the way to the screen, many times quicker

WHY IT WAS SLOW: a picture is a piece of memory in the graphics chip, and the processor writes the dots into it. Memory of a chip is usually "strict": every write goes out alone, and the processor waits until it has arrived, because for a chip's switches the order matters. For a picture it doesn't. So the processor also knows "gathering": it collects 64 bytes and sends them together. On the Dell one whole picture took 69 thousandths of a second the strict way (measured on 23 Dec 2026).

HOW: we don't change the processor's settings ourselves. The firmware has an official order for it ("this piece of memory: gathering", in its processor part), and says no if it can't. Then everything stays as it was. It lasts until the PC restarts, and Lantern, Spider and Eye get it too.

If the PC freezes while it's tried, a note stays on the pendrive (golem\picture-trying), and the next start leaves it alone.

```
Typing it:  picture   how it is      picture off, picture on
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `get32`, `get64`, `same`); `golem/files.c` (`delete`, `exists`, `write_file`); `golem/screen.c` (`show`, `show_line`, `show_number`)
- **Used by:** `golem/commands/run.c` (`picture`); `golem/start.c` (`picture_begin`)
- **On the pendrive:** `golem\picture-off`, `golem\picture-trying`
- **It keeps:** `name_processor`; `picture_on`, `picture_why`, `picture_no` (picture_no: the firmware's number for its no)

| Piece | Line | What it does |
|---|---|---|
| `picture_note` | 19 | the note that lies there while the quick way is tried for the first time. |
| `picture_off` | 21 | the file that says: you switched it off. |
| `picture_fast` | 24 | make the memory of the screen fast to write to: the processor collects many dots, and sends them together. |
| `picture_begin` | 45 | at every start. |
| `picture` | 55 | picture, picture on, picture off. |
