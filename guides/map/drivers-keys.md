# The map: `drivers/keys/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
4 scripts, 43 pieces.

## `drivers/keys/bytes.c`

our own keyboard driver: understanding the bytes

*It goes on in drivers/keys/doors.c, drivers/keys/try.c, drivers/keys/keys.c.*

The keyboard, with our own driver

THE PART: between the keys and the processor sits an old, simple controller, the "i8042". Every PC with a built-in keyboard still has one, or a small chip that plays one. It has two doors (ports). Door 64: how is it? Bit 0 = "a byte lies here for you", bit 1 = "I haven't taken yours yet", bit 5 = "that byte is from a mouse". Door 60: the byte. For every key that goes down it gives one number, and when the key comes up the same number + 128. Newer keys (the arrows, the right Ctrl) have e0 in front.

WHY OUR OWN: the firmware only tells which letter was typed. It never says when a key comes up, and nothing about Shift alone or two keys together. A game needs that.

TWO WHO WANT THE SAME BYTE: the firmware looks at these doors too, each time its clock ticks, and who reads the byte first has it. So while we work, we raise our own importance (the firmware calls it the TPL):

```
  - to 31, for about 2 thousandths of a second at a time: nothing may interrupt us, and we look at the doors many times. Nobody can take a byte away.
  - then for a moment back to normal, so the clock, the USB sockets and the PC's alarm clock go on. The firmware looks too then, but we emptied the controller just before.
  - to 16 while something is written on the screen: the firmware's own look at the keys has to wait, the screen still works.
```

What is typed meanwhile isn't lost: a keyboard keeps a few bytes back until the controller is free.

WHAT THAT COSTS: a byte that we read never reaches the firmware. So it's only done while you try it (keys try), and for the settings (keys): that question takes the next byte, and if you press a key or touch the touchpad at that very moment, it can be yours. Nothing else in Golem or Mantle reads door 60: Lantern, Needle and the rooms get their keys from the firmware.

WHAT WE NEVER DO: we only read. The one order we give the controller is 20, "tell me your settings". Nothing is switched, so there is nothing to put back, and the keyboard can't be left switched off. With "keys on" it is also the keyboard that Golem uses (see THE KEYBOARD FOR EVERYBODY, further down).

```
Typing it:   keys             how the controller is
             keys try         shows which keys are down, for 30 seconds or until Esc
             keys again       after a freeze: it may be tried again
             keys on, off     our driver is the keyboard, for everything, until the PC restarts        keys keep   ... and at every start
```

FOR OTHER PROGRAMS:

```
  if (keys_take()) {                       the keyboard is ours now
      while (...) {
          keys_look(10);                   collect what happens, for 10 thousandths of a second. Call it often: in between the firmware can take bytes
          u64 e; while ((e = keys_next())) ...      what happened, one after the other: the key is e & 255, and see KEY_UP, KEY_AGAIN, keys_letter, keys_with
          if (keys_held(K_LEFT)) ...       is this key down now?
          keys_hold(); ... keys_free();    around painting a picture. No files in between. keys_look may stand in between too: the fewer breaths the firmware gets, the less it
                                           can take. keys_try below does it like that, with a breath five times a second
      }
      keys_give();                         always: the firmware gets it back
  }
```

- **In:** Golem
- **Used by:** `drivers/keys/keys.c` (`keys_any`, `keys_forget`, `keys_letter`, `keys_next` and 1 more); `drivers/keys/try.c` (`keys_held`, `keys_letter`, `keys_letter_of`, `keys_next` and 1 more); `drivers/keys/doors.c` (`keys_any`, `keys_forget`, `keys_understand`)
- **It keeps:** `keys_down` (256 bits, one for each key: 1 = it is down); `keys_e0`, `keys_skip`, `keys_caps`; `keys_row`, `keys_first`, `keys_many`, `keys_lost`

| Piece | Line | What it does |
|---|---|---|
| `keys_held` | 65 | is this key held down now? |
| `keys_letter` | 67 | the letter in what a key told us. |
| `keys_with` | 69 | which of Shift, Ctrl and Alt were held with it. |
| `keys_any` | 71 | is any key down at all? |
| `keys_now_with` | 74 | Shift, Ctrl, Alt, Caps Lock, as they are now. (Fn never arrives: the keyboard's own chip keeps it, and sends other numbers for the keys pressed with it.) |
| `keys_forget` | 83 | start from nothing: no key is down, nothing happened. |
| `keys_letter_of` | 87 | which letter is on this key (American keys). The rows are written as they lie on the keyboard; a space in a row means "no letter here". 0 = none. |
| `keys_happened` | 107 | put it into the ring. |
| `keys_next` | 112 | the oldest thing that happened and wasn't asked for yet. 0 = nothing. |
| `keys_understand` | 118 | one byte from the controller. |

## `drivers/keys/doors.c`

the two doors of the keyboard's chip, and taking it and giving it back

*It belongs to drivers/keys/bytes.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/keys/bytes.c` (`keys_any`, `keys_forget`, `keys_understand`); `golem/tools.c` (`ask`, `copy`, `give`); `golem/screen.c` (`pause`)
- **Used by:** `drivers/keys/try.c` (`keys_doors_close`, `keys_doors_open`, `keys_free`, `keys_give` and 5 more); `drivers/keys/keys.c` (`keys_doors_close`, `keys_empty`, `keys_take`); `drivers/usb/beside.c` (`keys_lower`, `keys_moment`, `keys_raise`); `drivers/usb/faces.c` (`keys_doors_close`, `keys_doors_open`)
- **It keeps:** `keys_doors`; `keys_ours` (1 = our driver has the keyboard all the time (keys on, further down)); `keys_bytes`, `keys_mouse`, `keys_full`; `keys_why` (if something didn't work: what); `keys_was` (what our importance was before); `keys_before` (the settings, as they were when we came)

| Piece | Line | What it does |
|---|---|---|
| `keys_in` | 8 | read one of the two doors. |
| `keys_order` | 10 | tell the keyboard's chip something. |
| `keys_doors_open` | 12 | two tiny programs that read and write the PC's doors: our C can't say that. |
| `keys_doors_close` | 20 | give the memory of the doors back, unless our driver has the keyboard for good. |
| `keys_raise` | 23 | raise our importance, and say what it was. |
| `keys_lower` | 25 | let the others interrupt again. |
| `keys_moment` | 27 | wait so many millionths of a second. |
| `keys_empty` | 32 | take everything that lies in the controller. At most 32 at once, so a broken one can't keep us here. |
| `keys_settings` | 45 | ask the controller for its settings byte. An ordinary key can come in between, so it's asked until it says the same twice. 256 = it doesn't say. |
| `keys_take` | 73 | from now on the keys are ours. 0 = it can't be done, and keys_why says why. |
| `keys_look` | 87 | watch the doors for so many thousandths of a second. In pieces of 2, with a short breath for the firmware between them. 0 = the controller has gone mad: stop. |
| `keys_hold` | 100 | around everything that takes a while, like painting: the firmware's own look at the keys has to wait so long. Keep it under a fifth of a second, and no files in between. What came meanwhile is fetched at the end, before the firmware may look. |
| `keys_free` | 102 | take what lies in the chip while nobody can interrupt. |
| `keys_give` | 106 | give it back. Keys that are still down get up to 3 seconds to come up, so the firmware doesn't see half of it. Then what the firmware caught by the way is thrown away: the answer is how many keys that were. (0 is what we want: nobody took anything from us.) |

## `drivers/keys/keys.c`

keys on: our driver reads the keyboard for everybody

*It belongs to drivers/keys/bytes.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add_number`, `ask`, `get16`, `get32` and 6 more); `drivers/keys/bytes.c` (`keys_any`, `keys_forget`, `keys_letter`, `keys_next` and 1 more); `golem/files.c` (`delete`, `exists`, `way_ends`, `way_of` and 1 more); `drivers/keys/doors.c` (`keys_doors_close`, `keys_empty`, `keys_take`); `drivers/keys/try.c` (`keys_note`, `keys_state`, `keys_try`); `drivers/sound/play.c` (`loud_note`, `sound_loud`, `sound_off_note`); `golem/screen.c` (`pause`, `show`, `show_line`); `golem/code/programs.c` (`my_entry`); `golem/ears.c` (`ear_part`)
- **Used by:** `golem/start.c` (`keys_start`, `keys_stroke`); `golem/commands/look.c` (`keys_well`); `golem/commands/run.c` (`keys_command`); `golem/online/way.c` (`keys_waiting`)
- **On the pendrive:** `golem\keys-ours`
- **It keeps:** `name_typing`; `keys_list`, `keys_old`, `keys_part` (the firmware's list, what stood there before, and its name for the keyboard); `keys_first_one` (1 = the note is still there: no key came yet); `loud_before`

| Piece | Line | What it does |
|---|---|---|
| `keys_kept` | 28 | the note that says: you want our own keyboard driver at every start. |
| `keys_special` | 31 | the firmware's number for a key without a letter. 0 = it has none. |
| `loud_key` | 49 | the keys for silent (160), quieter (174) and louder (176). They only come through our own driver: the firmware keeps them to itself. Silent remembers how loud it was, for the next press. |
| `keys_stroke` | 64 | somebody asks for the next key. It's written to "to" as the firmware does it: two bytes for a special key, two for a letter. 0 = there is one. |
| `keys_find` | 77 | the firmware's name for the built-in keyboard: something that gives keys, and whose way leads over the card PNP0303. |
| `keys_on` | 92 | take it. 1 = it's ours; else everything is as it was, and keys_why says why. |
| `keys_off` | 108 | give the keyboard back to the firmware. All keys have to be let go first, or it would think they're still held. |
| `keys_start` | 116 | at every start, if you typed "keys keep" once. |
| `keys_well` | 124 | the PC is switched off or restarted properly. Nobody pressed a key since the start? Then the note is still there, but only because nobody was at the keyboard (an update restarts the PC by itself). That's no reason to leave our driver out next time. |
| `keys_switch` | 126 | keys on, keys off. Never from inside a task. |
| `keys_command` | 150 | what happens when you type it. (The word keys itself is the firmware's list for the keys: golem/screen.c) |
| `keys_waiting` | 161 | is there a key that nobody has read yet? It stays where it is. (For way_out in golem/online/way.c. The firmware has an event for that; our own driver looks through its row, where a key coming up doesn't count.) |

## `drivers/keys/try.c`

the command keys, and keys try

*It belongs to drivers/keys/bytes.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/keys/doors.c` (`keys_doors_close`, `keys_doors_open`, `keys_free`, `keys_give` and 5 more); `golem/screen.c` (`cursor`, `cursor_row`, `page_drop`, `pause` and 4 more); `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 2 more); `drivers/keys/bytes.c` (`keys_held`, `keys_letter`, `keys_letter_of`, `keys_next` and 1 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `carapace/health/check.c` (`ticks`); `golem/seal/dice.c` (`orders_start`)
- **Used by:** `drivers/keys/keys.c` (`keys_note`, `keys_state`, `keys_try`)
- **On the pendrive:** `golem\keys-trying`

| Piece | Line | What it does |
|---|---|---|
| `keys_name` | 6 | what is written on the key, behind the text "to". |
| `keys_line` | 41 | one line of the picture, with spaces behind it so nothing old is left there. |
| `keys_note` | 48 | the file that says "trying". |
| `keys_begin` | 52 | the note on the pendrive, and the PC's alarm clock: if this freezes, the PC restarts by itself, sees the note, and leaves it alone. (In a task the alarm clock runs already, and belongs to the task.) |
| `keys_end` | 66 | it went well: take the alarm clock and the note away. |
| `keys_state` | 69 | how it is. Only a look. |
| `keys_try` | 99 | show live what is down. It ends when Esc was pressed and has come up again, or after 30 seconds. |
