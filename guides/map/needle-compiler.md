# The map: `needle/compiler/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
6 scripts, 50 pieces.

## `needle/compiler/build.c`

the command build

*It belongs to needle/compiler/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `golem/code/programs.c` (`changed`, `fingerprint`, `in_folder`, `list_of` and 2 more); `golem/tools.c` (`copy`, `give`, `put64`, `same` and 1 more); `golem/code/scripts.c` (`find_line`, `next_script`, `pack_scripts`); `golem/screen.c` (`show`, `show_line`, `show_number`); `golem/code/guides.c` (`says_its_job`); `golem/files.c` (`write_file`); `needle/compiler/outer.c` (`compile`)
- **Used by:** `needle/commands.c` (`build`); `needle/extensions/build.c` (`make_program`); `needle/extensions/try.c` (`build`)
- **It keeps:** `made_size`; `mistake_row` (the line in that script (its name is in script_name))

| Piece | Line | What it does |
|---|---|---|
| `make_program` | 9 | packed scripts in, one file with everything in it out, like the ones from GitHub: the program, its scripts, and the fingerprint. Its size is in made_size. 0 = there's a mistake, and it was shown. |
| `must_say` | 29 | tell what's missing, and how to write it. |
| `all_say` | 37 | does each of these packed scripts say in its first line what it's for? The guide shows that line, so nothing runs here that nobody can look up (his words, 25 Dec 2026). If one doesn't, its name is shown. |
| `build_one` | 47 | the scripts of this program on the pendrive become the newest one. The one you have stays, as the one before. |
| `build` | 60 | what you type. Alone, it builds what you changed; "build needle" (or golem, or lantern) builds that one in any case. A script that several use (golem/screen.c) counts for all of them. 1 = there's a new Needle or Lantern. |

## `needle/compiler/lines.c`

the compiler, 3: whole lines: if, while, for, return

*It belongs to needle/compiler/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `needle/compiler/orders.c` (`fetch`, `order`, `order_32`, `order_byte` and 2 more); `needle/compiler/words.c` (`expect`, `new_name`, `next`, `type_word` and 2 more); `golem/tools.c` (`get32`, `put32`); `needle/compiler/sums.c` (`expression`)
- **Used by:** `needle/compiler/outer.c` (`go_back`, `statement`)
- **It keeps:** `room_used` (how much of the pile this function uses for its own variables); `gives` (what this function gives back (a type)); `loop_again`, `loop_out`; `in_loop`; `things` (how many things this function is given)

| Piece | Line | What it does |
|---|---|---|
| `jump_if_not` | 12 | jump away if the sum just read is 0. Gives the gap. |
| `jump` | 19 | go somewhere else. Where to is not known yet, so it gives the gap. |
| `land` | 21 | the jump that has its gap there comes here. |
| `land_all` | 24 | many jumps that all wait for the same place: each one holds where the one before it stands. Now the place is known, so all of them get it. |
| `jump_back` | 26 | go to a place further up, which is known already. |
| `own_variables` | 29 | a function's own variables, like u64 a = 1, b; or u8 t[64]; Each gets its place on the pile, below the mark. |
| `go_back` | 63 | the end of a function: take the pile back to how it was, and return to whoever called. |
| `statement` | 69 | one line, or several in { }. For each kind it writes the orders that decide where to go on: |

## `needle/compiler/orders.c`

the compiler, 3: orders for the processor

*It belongs to needle/compiler/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `needle/compiler/words.c` (`expect`, `find_name`, `next`, `wrong`); `golem/tools.c` (`hex_value`, `put32`); `needle/compiler/sums.c` (`expression`)
- **Used by:** `needle/compiler/sums.c` (`can_move`, `fetch`, `fetch_into`, `order` and 6 more); `needle/compiler/lines.c` (`fetch`, `order`, `order_32`, `order_byte` and 2 more); `needle/compiler/outer.c` (`order`, `order_32`, `size_of`)
- **It keeps:** `orders_out`, `orders_size` (the new program's orders); `gaps`, `gaps_count`; `where`, `value`, `kind_of` (kind_of: its type)

| Piece | Line | What it does |
|---|---|---|
| `order` | 7 | write an order into the program: "4889c1" = the bytes 48 89 c1. |
| `order_byte` | 14 | one byte. |
| `order_32` | 16 | put four bytes behind the orders made so far. |
| `gap` | 22 | leave 4 empty bytes, and note what belongs in them. |
| `touch` | 40 | an order that works on memory. "t" is the order's own bytes, box 0 = rax, 1 = rcx. |
| `number_into` | 50 | a plain number into a box, with the shortest order that does it (a 0 has a very short one of its own). |
| `fetch_into` | 59 | write the order that brings a value into this box of the processor. |
| `fetch` | 68 | into rax, where the next step expects it. |
| `waits` | 70 | can it stay where it is while something else is worked out? |
| `call` | 75 | a function of ours. Everything it needs is put on the pile, first to last; it cleans up the pile itself. |
| `smallest` | 104 | read the smallest piece of a sum: a number, a text, a name, or something in ( ). |
| `size_of` | 127 | how many bytes a thing of this type takes. |
| `can_move` | 132 | a place that is known already (w, v), and it moves to v2: can that be worked out now? Not if it's too far for the processor's short way of writing a distance. And in the data not from the part that is in the file into the part that starts as 0, or back: |

## `needle/compiler/outer.c`

the compiler, 4 and 5: functions, shared variables, and the finished file

*It belongs to needle/compiler/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `golem/tools.c` (`copy`, `give`, `length`, `put16` and 4 more); `needle/compiler/words.c` (`expect`, `find_name`, `new_name`, `next` and 3 more); `needle/compiler/orders.c` (`order`, `order_32`, `size_of`); `needle/compiler/lines.c` (`go_back`, `statement`); `needle/compiler/sums.c` (`expression`)
- **Used by:** `eye/rename/do.c` (`compile`); `needle/compiler/build.c` (`compile`)
- **It keeps:** `far_size`; `program_size`

| Piece | Line | What it does |
|---|---|---|
| `function_` | 8 | one function: its name was just read, now what it is given, and its inside. |
| `outermost` | 40 | what can stand outside of any function. It is called again and again until the text is finished. |
| `round_up` | 102 | up to the next whole step. The PC wants the parts of a program to start at round places. |
| `section` | 104 | one line of the list in the file that says which part of it goes where in memory, and what may be done with it there. |
| `own_mark` | 114 | the line at which the compiler stops: behind it come the extensions, and they aren't part of the program. |
| `compile` | 118 | a whole text to a whole program. Line by line it makes orders at once, with no second reading; jumps and calls to places that come later are filled in at the end. Then the head that the firmware wants is put in front. |

## `needle/compiler/sums.c`

the compiler, 3: sums

*It belongs to needle/compiler/words.c, which says what all of it is about.*

- **In:** Needle, Eye
- **It uses:** `needle/compiler/orders.c` (`can_move`, `fetch`, `fetch_into`, `order` and 6 more); `needle/compiler/words.c` (`expect`, `next`, `type_here`, `type_word` and 1 more); `golem/tools.c` (`put32`)
- **Used by:** `needle/compiler/lines.c` (`expression`); `needle/compiler/orders.c` (`expression`); `needle/compiler/outer.c` (`expression`)

| Piece | Line | What it does |
|---|---|---|
| `piece_` | 6 | a piece of a sum, with everything that stands behind it. |
| `front` | 36 | read what can stand in front: !x -x *place &name (type)x |
| `strength` | 72 | how strongly a sign holds together what is left and right of it. In 1 + 2 * 3 the * is stronger, so it goes first. |
| `work_out` | 88 | when both sides are plain numbers, the sum is done now, and the new program only gets the answer. |
| `sum_order` | 109 | the order for each sign, for numbers that are only known when the program runs. |
| `between` | 132 | this number, but not further from 0 than "most". |
| `expression` | 199 | a whole sum, or something = a whole sum |

## `needle/compiler/words.c`

the compiler, 1 and 2: words, and what they mean

*It goes on in needle/compiler/orders.c, needle/compiler/sums.c, needle/compiler/lines.c, needle/compiler/outer.c, needle/compiler/build.c.*

Build: turn the scripts into a new Golem

Type "build", and this turns the scripts into a new Golem that the PC can start. No other computer is needed.

HOW IT WORKS, in one walk through the text, from top to bottom:

```
  1. WORDS     the text is cut into words: names, numbers, texts in quotes, and signs like + or (
  2. MEANING   what each name stands for is looked up: a number, a place in memory, a function
  3. ORDERS    for each piece of a line, the processor's own orders are written down straight away, as bytes
  4. FILLING   jumps to places further down aren't known yet: a gap is left, and filled in when the place is reached
  5. THE FILE  the orders and the data are packed the way the PC's firmware wants a program (called PE)
```

HOW THE NEW PROGRAM WORKS INSIDE

```
  The processor has a few very fast boxes. Every little sum ends up in the box called rax; rcx is the helper. Things
  waiting for later are put on a pile (the stack): "push" puts one on top, "pop" takes it off. A function's own
  variables also live on the pile, at a fixed distance from a mark (rbp).
  The orders are written here the way the processor's handbook gives them: pairs of letters, each pair one byte.
```

If something is wrong, it says which line and what, and nothing on the pendrive is changed.

- **In:** Needle, Eye
- **It uses:** `golem/tools.c` (`copy`, `hex_value`, `length`, `lower` and 1 more)
- **Used by:** `needle/compiler/outer.c` (`expect`, `find_name`, `new_name`, `next` and 3 more); `needle/compiler/lines.c` (`expect`, `new_name`, `next`, `type_word` and 2 more); `needle/compiler/sums.c` (`expect`, `next`, `type_here`, `type_word` and 1 more); `needle/compiler/orders.c` (`expect`, `find_name`, `next`, `wrong`)
- **It keeps:** `mistake`, `mistake_line`, `mistake_word` (0 = all is well so far); `src`, `src_end`, `line_now` (where we are in the text); `word`, `word_at`, `word_length`, `word_number` (the word we are looking at); `word_line`; `stock`, `stock_size` (everything the new program starts with: tables and texts); `names`, `names_count`, `names_shared` (names_shared: how many of them everybody can see); `type`

| Piece | Line | What it does |
|---|---|---|
| `is_letter` | 35 | can this be in a name? |
| `is_digit` | 37 | is this letter a digit? |
| `wrong` | 39 | remember what is wrong, on which line, and at which word. |
| `letter_in_quotes` | 49 | one letter of a text, where \n and the like are one letter |
| `next` | 62 | go to the next word |
| `word_is` | 111 | is the word we are looking at this one? |
| `expect` | 113 | this sign has to stand here: step over it, or say what's wrong. |
| `find_name` | 127 | look up the word just read. The newest first, so a function's own names win. 0 = nobody knows it. |
| `new_name` | 136 | put a name on the list, with everything about it. |
| `type_here` | 146 | is the word a type? |
| `type_word` | 154 | read a type at the start of something: u64, u8, void or firmware_function, and a * for every "place of". 0 = no type stands here. |
