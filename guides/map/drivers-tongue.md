# The map: `drivers/tongue/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
8 scripts, 70 pieces.

## `drivers/tongue/hardware.c`

the hardware behind the names: ports, memory, the small chip for keys and battery

*It belongs to drivers/tongue/things.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/tongue/things.c` (`flip`, `letters_`, `name_below`, `number_` and 3 more); `drivers/tongue/values.c` (`bytes_of`, `number_of`); `golem/tools.c` (`ask`, `get64`); `drivers/tongue/run.c` (`t_ask_name`)
- **Used by:** `drivers/tongue/run.c` (`field_get`, `piece_get`); `drivers/tongue/values.c` (`field_set`, `piece_set`)
- **It keeps:** `o_doors`; `doors` (where they are, in memory that may be run); `ec_data`, `ec_order` (the ports. Nearly always 62 and 66, else the table says so); `t_dry`

| Piece | Line | What it does |
|---|---|---|
| `door` | 21 | go through one of the doors to the hardware: read or write a port, with 1, 2 or 4 bytes. |
| `port_in` | 26 | read one of the PC's doors. |
| `port_out` | 28 | write to one. |
| `memory_in` | 30 | read memory that belongs to a chip. |
| `memory_out` | 32 | write to it. |
| `ec_ready` | 42 | wait until the helper chip has taken the last byte, or has one for us. 0 = it didn't. |
| `ec_talk` | 51 | speak with the small helper chip that knows battery and fans. Nobody may interrupt meanwhile, because the firmware talks to it too. |
| `card_place` | 65 | open the card of the chip this region belongs to, at this place. The answer is the port behind which it lies. |
| `region_in` | 72 | read from a region: memory, a door, a chip's card, or the helper chip. |
| `region_out` | 84 | "size" bytes at a place of a region. The sorts: 0 memory, 1 ports, 2 a chip's card, 3 the helper chip. a chip's card through the two old ports cf8 and cfc: say which chip and place, then read. Which chip: the name _ADR near the region says so |
| `field_size` | 103 | in units of how many bytes this field is read. |
| `unit_in` | 105 | read one unit of a field. Some have to be chosen first, by writing their number somewhere else. |
| `unit_out` | 113 | the same for writing. |
| `field_get` | 121 | what a field holds. Up to 64 bits: a number. More: bytes. |
| `field_set` | 135 | write into a field of a region. Fields can be a few bits wide, so what stands beside them is read first and put back. |
| `piece_get` | 153 | the same for bits in a row of bytes. |
| `piece_set` | 164 | write some bits in the middle of a row of bytes. What stands around them stays. |

## `drivers/tongue/names.c`

reading names and lengths

*It belongs to drivers/tongue/things.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/tongue/things.c` (`name_below`, `name_make`, `name_real`, `t_take`); `golem/tools.c` (`get32`, `get64`, `put64`)
- **Used by:** `drivers/tongue/orders.c` (`is_name`, `t_byte`, `t_end`, `t_length` and 1 more); `drivers/tongue/words.c` (`is_name`, `t_byte`, `t_end`, `t_name`); `drivers/tongue/run.c` (`is_name`, `t_name`)
- **It keeps:** `t_lost` (the letters of the last name that wasn't there)

| Piece | Line | What it does |
|---|---|---|
| `t_byte` | 6 | the next byte of the program that is being read. |
| `t_length` | 9 | a length is written in one to four bytes; the first two bits say in how many more. t_end: the place where a block ends (its length counts from its own first byte). |
| `t_end` | 15 | where this piece ends: its length stands in front of it. |
| `is_name` | 17 | may a name in the tables begin with this letter? (92 is the sign \ for the top) |
| `t_name` | 22 | read a name, and find it in the tree. make 0: it must be there; 1: make the last part of it new. "here" is where in the tree we are. \ = from the top ^ = one up one part alone: look here, then one up, and so on, until it's found |

## `drivers/tongue/orders.c`

every order: if, while, a new name

*It belongs to drivers/tongue/things.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/tongue/names.c` (`is_name`, `t_byte`, `t_end`, `t_length` and 1 more); `drivers/tongue/things.c` (`name_make`, `sort_`, `t_stop`, `t_take`); `golem/tools.c` (`get32`, `get64`, `put64`); `drivers/tongue/run.c` (`t_lines`, `t_number`); `drivers/tongue/values.c` (`another`, `plain_`); `drivers/tongue/words.c` (`t_term`)
- **Used by:** `drivers/tongue/run.c` (`t_do`)

| Piece | Line | What it does |
|---|---|---|
| `t_fields` | 6 | the list of fields in a block: for each one its letters and how many bits. Some entries are only gaps, or change how the next ones are read. |
| `t_inside` | 24 | a block of the tree with a name: everything in it lies below that name. |
| `t_do` | 31 | one line. First the orders that make names, then if and while. Everything else is a sum whose answer nobody wants. |

## `drivers/tongue/run.c`

running it: names, numbers and places

*It belongs to drivers/tongue/things.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/tongue/things.c` (`name_real`, `number_`, `sort_`, `t_stop` and 2 more); `drivers/tongue/values.c` (`bytes_of`, `number_of`, `plain_`, `store` and 1 more); `golem/tools.c` (`copy`, `get64`, `put64`, `starts`); `drivers/tongue/hardware.c` (`field_get`, `piece_get`); `drivers/tongue/names.c` (`is_name`, `t_name`); `drivers/tongue/orders.c` (`t_do`); `drivers/tongue/words.c` (`t_term`)
- **Used by:** `drivers/tongue/words.c` (`fits`, `place_`, `put_and_give`, `smaller` and 7 more); `drivers/tongue/tongue.c` (`t_ask_name`, `t_lines`, `t_run`); `drivers/tongue/orders.c` (`t_lines`, `t_number`); `drivers/tongue/hardware.c` (`t_ask_name`); `drivers/tongue/values.c` (`t_ask_name`); `drivers/touch/pad.c` (`t_run`)
- **It keeps:** `t_answer` (what a program gave back)

| Piece | Line | What it does |
|---|---|---|
| `t_lines` | 12 | line after line until "end". 0 = came to the end, 1 = the program gives back something and stops, 2 = leave the loop, 3 = the next round of the loop |
| `t_run` | 15 | run a program from the tree. "given": a row of boxes with what it's given. |
| `t_ask_name` | 29 | what a name stands for. A program (that is given nothing) is run. |
| `t_number` | 41 | the next thing in the program, as a number. |
| `place_` | 43 | a place where something can be put (a variable of these tables). |
| `t_place` | 45 | where to put something. Read from the orders. |
| `put_and_give` | 59 | give back x, and also put it at the place that comes next: most sums also put their answer somewhere. |
| `t_list` | 62 | a row of things in { }. Names in it stay names, they aren't asked yet. |
| `two_texts` | 73 | two texts, or two rows of bytes, one behind the other. The first says which of both they become. |
| `smaller` | 80 | which of two is smaller, numbers or texts: 0 = the same, 1 = a is, 2 = b is. |
| `truth` | 92 | yes or no as a number: yes is all bits 1. |
| `fits` | 97 | does this one fit the rule? |

## `drivers/tongue/things.c`

the firmware's own language (AML): its memory, and what a thing is

*It goes on in drivers/tongue/names.c, drivers/tongue/hardware.c, drivers/tongue/values.c, drivers/tongue/run.c, drivers/tongue/words.c, drivers/tongue/orders.c, drivers/tongue/tongue.c.*

Reading the firmware's own little language

WHY: how to ask the battery how full it is differs in every laptop. The maker wrote it down in the firmware's tables (drivers/board/tables.c), as small programs in a language made for that (AML, from the ACPI book). Whoever can read that language can ask any laptop's battery, and also finds the touchpad. So this is a reader: it takes in the tables, and runs the one small program we ask for.

HOW IT WORKS

```
  1. THE TREE. Everything in the tables has a name of four letters and lies in a tree, like files in folders: \_SB_.PCI0.BAT0._BST. First all tables are read once, and the tree is built.
  2. RUNNING. A program there is a row of bytes. Each byte is an order: add, compare, if, while, store. We read one after the other and do what it says. An order can have others
     inside it, so the functions here call each other again and again.
  3. FIELDS. Some names stand for places in the hardware. To read such a name means asking the hardware: memory, a numbered door ("port"), a chip's card, or the helper chip on the
     board that looks after the battery (it's called the EC).
```

WHAT IT CHANGES: reading the tables changes nothing. The programs themselves may write to the hardware, that is how the maker made them; Windows and Linux run the same ones every few seconds. We only ever run those that somebody asks for. If one runs too long, or needs something that isn't here, we stop and say so.

All memory for this is taken at once and given back at once at the end (tongue_start, tongue_end), so nothing has to be tidied up one by one.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `fill`, `get32`, `get64` and 2 more); `carapace/health/drivers.c` (`add_hex4`)
- **Used by:** `drivers/tongue/tongue.c` (`letters_`, `name_below`, `name_make`, `name_real` and 4 more); `drivers/tongue/words.c` (`flip`, `name_below`, `number_`, `sort_` and 4 more); `drivers/tongue/hardware.c` (`flip`, `letters_`, `name_below`, `number_` and 3 more); `drivers/tongue/run.c` (`name_real`, `number_`, `sort_`, `t_stop` and 2 more); `drivers/tongue/values.c` (`number_`, `sort_`, `t_stop`, `t_take` and 1 more); `drivers/touch/pad.c` (`name_real`, `number_`, `sort_`, `t_take` and 1 more); `drivers/tongue/names.c` (`name_below`, `name_make`, `name_real`, `t_take`); `drivers/tongue/orders.c` (`name_make`, `sort_`, `t_stop`, `t_take`); `drivers/power/battery.c` (`sort_`); and 2 other scripts
- **It keeps:** `t_room`, `t_used` (our memory, and how much of it is used); `t_at` (where we are reading); `t_steps`, `t_deep`; `t_root` (the top of the tree); `t_all` (all bits of a number that count: old tables only know 32); `t_wrong` (if something is wrong: what. Empty = all is well)

| Piece | Line | What it does |
|---|---|---|
| `t_stop` | 35 | something isn't as it should be: stop reading, and remember why. |
| `t_stop_order` | 44 | the tables have an order we don't know. Stop there: guessing could do harm. |
| `t_take` | 49 | a piece of our memory, all zeros. If it's full we stop, but still give a place, so that nobody writes to nowhere. |
| `thing` | 66 | a new thing of this sort, with its three numbers. |
| `number_` | 68 | a number as a thing of this language. |
| `flip` | 70 | every bit turned round |
| `sort_` | 72 | what kind of thing is it? |
| `name_below` | 84 | is there a name with these four letters below n? 0 = no. |
| `name_make` | 89 | a new name below n. If it's there already, that one is used again |
| `name_real` | 99 | some names only stand for another one. Go on to the real one. |
| `letters_` | 101 | a name of four letters, as one number. |

## `drivers/tongue/tongue.c`

beginning and end, and asking for one thing by its name

*It belongs to drivers/tongue/things.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `ask`, `copy`, `get16` and 8 more); `drivers/tongue/things.c` (`letters_`, `name_below`, `name_make`, `name_real` and 4 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_n` and 1 more); `drivers/tongue/run.c` (`t_ask_name`, `t_lines`, `t_run`); `drivers/tongue/values.c` (`bytes_of`, `number_of`, `plain_`); `drivers/board/tables.c` (`table_at`, `tables_find`); `golem/seal/dice.c` (`orders_start`)
- **Used by:** `drivers/touch/pad.c` (`t_ask`, `t_find_kind`, `t_from_path`, `t_name_is` and 4 more); `drivers/power/battery.c` (`ec_start`, `t_ask`, `t_find_kind`, `t_name_is` and 2 more); `drivers/power/sleep.c` (`show_thing`, `t_ask`, `t_name_is`, `tongue_end` and 1 more); `drivers/board/tables.c` (`tables_ask`)
- **It keeps:** `t_left_out` (how many tables weren't read to the end); `t_table_wrong`

| Piece | Line | What it does |
|---|---|---|
| `tongue_table` | 8 | read one table into the tree. If something in it isn't understood, the rest of that table is left out, and we go on with the next. |
| `t_name_is` | 14 | is this its name? |
| `tongue_end` | 16 | give its memory back. |
| `tongue_start` | 19 | read all tables, and build the tree of names out of them. 1 = the tree is there. |
| `t_ask` | 47 | run or read what is called "l" below n, given up to two numbers. 0 = there's nothing with that name, or it went wrong (then t_wrong says why). |
| `t_is_kind` | 55 | does this one say it is of that kind? Kinds are written as a number, or as a text like PNP0C0A. |
| `t_next` | 71 | the next name in the whole tree after n: first down, then beside, then up and beside. 0 = that was all. |
| `t_find_kind` | 77 | the next device that says it's of this kind, such as a battery. |
| `t_path` | 83 | the whole name, from the top. |
| `t_there` | 91 | does this one say it's really there? Tables are often made for several laptops, and the parts of the others say no. (_STA, bit 0. If it says nothing, it's there.) |
| `ec_start` | 101 | find the helper chip, its two ports, and let the tables know that it can be asked now (that's the program _REG, given 3 = the helper chip, 1 = yes). Without that most laptops pretend there is no battery. |
| `show_thing` | 121 | what is in a thing, for looking. |
| `t_from_path` | 148 | the thing with this whole name, such as \_SB_.PCI0.BAT0. 0 = there's none. |
| `tables_ask` | 161 | tables NAME: run what this name stands for, and show the answer. |

## `drivers/tongue/values.c`

what is in a place, and one sort of thing as another

*It belongs to drivers/tongue/things.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add_number`, `copy`, `fill`, `get64` and 5 more); `drivers/tongue/things.c` (`number_`, `sort_`, `t_stop`, `t_take` and 1 more); `drivers/tongue/hardware.c` (`field_set`, `piece_set`); `drivers/tongue/run.c` (`t_ask_name`)
- **Used by:** `drivers/tongue/words.c` (`another`, `bytes_of`, `number_of`, `plain_` and 3 more); `drivers/tongue/run.c` (`bytes_of`, `number_of`, `plain_`, `store` and 1 more); `drivers/tongue/tongue.c` (`bytes_of`, `number_of`, `plain_`); `drivers/power/battery.c` (`number_of`, `plain_`); `drivers/tongue/hardware.c` (`bytes_of`, `number_of`); `drivers/tongue/orders.c` (`another`, `plain_`); `drivers/touch/pad.c` (`number_of`, `plain_`)

| Piece | Line | What it does |
|---|---|---|
| `what_is_at` | 6 | what lies in the place p (a T_PLACE). |
| `plain_` | 15 | follow places until there's a real thing |
| `number_of` | 17 | anything as a number. |
| `bytes_of` | 32 | anything as a row of bytes. |
| `text_of` | 40 | any thing as a text. Numbers are written with 16 or with 10 digits ("as"). |
| `another` | 58 | a second one of the same, so that changing one doesn't change the other. |
| `store` | 72 | put a thing into a place. What was there decides a little: a number stays a number, and bytes stay as long as they were. |

## `drivers/tongue/words.c`

every word of the language that gives a value

*It belongs to drivers/tongue/things.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/tongue/run.c` (`fits`, `place_`, `put_and_give`, `smaller` and 7 more); `drivers/tongue/things.c` (`flip`, `name_below`, `number_`, `sort_` and 4 more); `drivers/tongue/values.c` (`another`, `bytes_of`, `number_of`, `plain_` and 3 more); `golem/tools.c` (`ask`, `copy`, `get16`, `get32` and 3 more); `drivers/tongue/names.c` (`is_name`, `t_byte`, `t_end`, `t_name`); `carapace/health/check.c` (`ticks`); `golem/screen.c` (`pause`)
- **Used by:** `drivers/tongue/orders.c` (`t_term`); `drivers/tongue/run.c` (`t_term`)

| Piece | Line | What it does |
|---|---|---|
| `t_term` | 5 | one thing. The first byte says which order it is; a few have two bytes, the first one is 5b. |
