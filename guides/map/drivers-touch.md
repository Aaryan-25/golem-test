# The map: `drivers/touch/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 30 pieces.

## `drivers/touch/finger.c`

your finger on the touchpad, for every program

drivers/touch/pad.c (in Golem) finds the touchpad and wakes it. What is needed to read its messages are ten numbers: which chip, which address, and which bits mean what. Golem writes them on a small note in memory, and puts that on the firmware's list of things everybody can find. Lantern and Spider find it there, and read the touchpad themselves. Without the note there's no finger, and nothing here does anything.

- **In:** Golem, Lantern, Needle, Eye, Spider, Mantle, Danger
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get16`, `get32` and 3 more); `golem/screen.c` (`key`, `key_within`)
- **Used by:** `drivers/touch/pad.c` (`l_get`, `l_put`, `l_wait`, `line_talk`); `drivers/touch/touch.c` (`finger_there`, `touch_message`); `drivers/pointer/moves.c` (`finger_moved`); `mantle/chips/mouse.c` (`finger_moved`)
- **It keeps:** `line_chip`, `line_to` (the chip, and the address we talk to); `touch_why` (what went wrong); `m_long` (how many bytes a message can have); `m_number`, `m_button`, `m_x`, `m_x_bits`, `m_y`, `m_y_bits`; `touch_back`; `touch_x`, `touch_y`, `touch_left`, `touch_up`, `touch_press`; `name_finger`; `finger` (where the note is. 0 = there is none); `finger_state` (0 = not looked yet, 1 = there is one, 2 = there is none); `finger_far`, `finger_up`, `finger_held` (how far it went, which way, and is it pressed)

| Piece | Line | What it does |
|---|---|---|
| `l_get` | 19 | read or write one place of the chip, through the firmware (drivers/board/chip.c says why; here it's done directly, so that Lantern and Spider needn't bring that along). |
| `l_put` | 21 | write to the chip that has the touchpad's line. |
| `l_wait` | 23 | wait until these bits look like that, at most so long. 0 = they never did. |
| `line_talk` | 30 | send n bytes, then read m. 1 = it went well. The chip can hold a few dozen bytes; so we never ask for more than 32 ahead. |
| `touch_far` | 61 | a number out of a message. If its highest bit is set it means "back": then the answer is that many, and touch_back is 1. |
| `touch_message` | 71 | has the finger moved? 1 = yes: touch_x, touch_y how far (touch_left, touch_up: to the other side), touch_press the buttons. |
| `finger_there` | 88 | is the touchpad on, and are its numbers there? |
| `finger_moved` | 102 | read a message, if there is one. If the line fails 20 times in a row, the touchpad is given up until the next start, so it can't slow everything down. |
| `finger_key` | 119 | the finger as keys, for menus: far enough up or down = the arrow, a press = Enter, a press at the right = Esc (back). To the side does nothing: too easy to do by mistake. |
| `finger_wait` | 132 | wait for a key or the finger, at most so many thousandths of a second (0 = for ever). Without a touchpad it's the usual waiting. With one we look about 15 times a second, and sleep in between. |

## `drivers/touch/pad.c`

the touchpad: finding it, waking it, and reading it

*It goes on in drivers/touch/touch.c.*

The touchpad

THE WAY TO IT: in newer laptops the touchpad hangs on a "small line": two wires, over which one byte after the other goes (it's called I2C). A chip on the board drives the line: we give it bytes to send, and it says what came back. On the line sit up to 100 little parts, each with an address of its own.

```
  Which chip, and which address? Both stand in the firmware's tables (drivers/tongue/things.c).
```

ITS LANGUAGE is the same for all of them (the standard is called "HID over I2C"). At a place that also stands in the tables lies a card of 30 bytes: who it is, and where its other places are. Then there's a longer text that says what its messages look like: which bits are the buttons, which ones say how far the finger moved. So we never have to know the touchpad itself: it explains itself.

After it's switched on a touchpad plays a mouse: each message says "so far to the right, so far down, this button". That's what we use. (It can also tell where every finger is. That's for later.)

Reading its messages is in drivers/touch/finger.c, because Lantern and Spider do that too.

```
  touch on, touch off   other programs may use it (that is how it is by itself), or not
  touch         find it, and show what it says about itself      touch try     a pointer that follows your finger, until you press a key
```

- **In:** Golem
- **It uses:** `drivers/tongue/tongue.c` (`t_ask`, `t_find_kind`, `t_from_path`, `t_name_is` and 4 more); `golem/tools.c` (`ask`, `fill`, `get16`, `get64` and 4 more); `drivers/tongue/things.c` (`name_real`, `number_`, `sort_`, `t_take` and 1 more); `drivers/touch/finger.c` (`l_get`, `l_put`, `l_wait`, `line_talk`); `drivers/board/chip.c` (`chip_card`, `chip_open`, `chips_ask`); `drivers/tongue/values.c` (`number_of`, `plain_`); `drivers/tongue/run.c` (`t_run`); `golem/screen.c` (`pause`)
- **Used by:** `drivers/touch/touch.c` (`card_`, `touch_sleep`, `touch_wake`)
- **It keeps:** `touch_question`; `touch_place` (where its card is); `touch_name`; `touch_card`; `touch_text`, `touch_text_long`; `touch_ready` (1 = it plays a mouse, and we know how to read that)

| Piece | Line | What it does |
|---|---|---|
| `line_wake` | 26 | switch the chip on, and set how fast the line goes: at most 400 thousand steps a second. The numbers are ticks of its own clock (133 million a second in this kind): how long the wire stays up, how long down. |
| `line_sleep` | 51 | switch the touchpad's line off. |
| `touch_wires` | 60 | in a list of what a part uses, look for the entry "small line" (8e, sort 1). It says the address, and the name of the chip that drives the line. 1 = found. |
| `touch_find` | 83 | look for the touchpad in the firmware's tables. 1 = found, and the tables are closed again. |
| `card_` | 118 | one number (two bytes) of the card with which the touchpad describes itself. |
| `touch_read` | 120 | read from the touchpad, from this place on. |
| `touch_order` | 122 | an order to the touchpad. |
| `touch_understand` | 126 | walk through the text. It's a row of little notes: "the next things are so many bits", "so many of them", "they mean this", and then "here they are". |
| `touch_wake` | 159 | find it, read its card and its text, and switch it on. 1 = messages can come. |
| `touch_sleep` | 176 | let it rest, and give its memory back. |

## `drivers/touch/touch.c`

a pointer that follows your finger, and the command touch

*It belongs to drivers/touch/pad.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `get32`, `get64` and 5 more); `golem/screen.c` (`key_now`, `page_drop`, `pause`, `show` and 3 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `drivers/touch/pad.c` (`card_`, `touch_sleep`, `touch_wake`); `drivers/touch/finger.c` (`finger_there`, `touch_message`); `drivers/board/chip.c` (`chip_card`); `golem/ears.c` (`ear_part`)
- **Used by:** `golem/commands/run.c` (`touch`); `golem/start.c` (`touch_begin`)
- **On the pendrive:** `golem\touch-off`, `golem\touch-trying`
- **It keeps:** `pointer_screen`, `pointer_x`, `pointer_y`, `pointer_wide`, `pointer_high`, `pointer_under`, `pointer_dots`

| Piece | Line | What it does |
|---|---|---|
| `blt` | 9 | the firmware's order for pictures, for our little arrow: from the screen, or onto it. |
| `pointer_hide` | 15 | put back what lay under the arrow. (For the test page touch.) |
| `pointer_draw` | 17 | keep what lies there, and draw the arrow. |
| `touch_try` | 27 | the pointer follows the finger, until you press a key. In a task: for 5 seconds. |
| `touch_share` | 56 | write the note for the other programs (drivers/touch/finger.c says what is on it), or empty it. |
| `touch_unwanted` | 71 | the note that says: you switched the touchpad off. |
| `touch_wished` | 73 | you haven't switched it off. |
| `touch_note` | 75 | the file that says "trying". |
| `touch_begin` | 78 | at every start, unless you typed "touch off". With the note on the pendrive around it, like everything that may freeze. |
| `touch` | 92 | the command touch: is the touchpad on, switch it on or off, try it, look at it. |
