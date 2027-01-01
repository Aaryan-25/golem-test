# The map: `lantern/box/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
5 scripts, 40 pieces.

## `lantern/box/answer.c`

the two places beside the text box: what a command does (left), and its answer (right)

```
       the menu                                    the eye
  WHAT IT DOES          the list                   ANSWER        1 to 6 of 9
  in a few lines        [ the text box ]           the answer itself, to scroll
```

So a command never throws you out of Lantern: you see the menu, the box and the eye all the time. (Before, every answer longer than five lines took the whole page.) On a screen too narrow for that there's only the list, and an answer gets a page. The answer is the same text as a page's (lantern/pages/page.c), and is cut into lines and scrolled by the same pieces. The numbers of the places (lantern/pages/words.c): 3 the explanation, 4 the answer's title, 5 the answer.

- **In:** Lantern
- **It uses:** `lantern/pages/page.c` (`answer_col`, `page_count`, `page_draw`, `page_go` and 3 more); `lantern/pages/words.c` (`keep_none`, `keep_part`, `keep_set`, `put_at` and 1 more); `golem/tools.c` (`add`, `add_number`, `copy`, `length`); `lantern/box/find.c` (`cmd_find`, `first_word`, `tip`); `lantern/avatar/matsya.c` (`matsya_when`); `lantern/box/box.c` (`bar_x`); `lantern/box/how.c` (`how_find`); `lantern/box/pool.c` (`has`); `lantern/look/ground.c` (`line`); and 2 other scripts
- **Used by:** `lantern/start/act.c` (`answer_beside`, `answer_off`, `answer_take`); `lantern/start/draw.c` (`answer_off`, `side_draw`, `side_lines`); `lantern/start/start.c` (`answer_key`, `answer_off`, `answer_take`); `lantern/start/words.c` (`side_draw`, `side_size`); `lantern/start/pages.c` (`answer_off`); `lantern/start/type.c` (`answer_key`)
- **It keeps:** `answer_left` (how much of that is left. 0 = it stays until Esc); `side_name`, `side_text`

| Piece | Line | What it does |
|---|---|---|
| `side_fits` | 15 | is the screen wide enough for both places beside the box? |
| `answer_beside` | 17 | does an answer stand beside the box (a setting), or on a page? |
| `answer_off` | 20 | the answer goes away. |
| `answer_take` | 23 | the text from Golem becomes the answer. A short one fades by itself, a longer one, which you have to read, stays until Esc or until the next one comes. |
| `side_words` | 30 | the title and the explanation for the row you're on, or for what you typed if there's no list. 0 = nothing to say. |
| `side_size` | 48 | make room for both places, or free it. (Before anything is written: a place that goes is wiped.) |
| `side_draw` | 57 | write them. An answer gets fainter in its last two seconds. |
| `side_lines` | 82 | the line under the title, and at the edge the bar that says how far you are. They are part of the picture, so they are drawn with each one. |
| `answer_key` | 93 | page up and page down go through the answer. 1 = the key was for it. |

## `lantern/box/box.c`

the text box: where it stands, and how it's drawn

*It belongs to lantern/box/pool.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `length`); `lantern/box/find.c` (`cmd_find`, `first_word`, `tip`); `lantern/look/sums.c` (`less`, `wave`); `lantern/box/pool.c` (`begins`); `lantern/look/pixels.c` (`dot`); `lantern/pages/words.c` (`put_at`)
- **Used by:** `lantern/start/draw.c` (`bar_draw`, `bar_left`, `bar_text`); `lantern/start/words.c` (`bar_text`, `bar_x`); `lantern/box/answer.c` (`bar_x`); `lantern/eye/gaze.c` (`bar_left`); `lantern/pages/page.c` (`bar_x`); `lantern/pages/spider.c` (`bar_left`); `lantern/start/point.c` (`bar_x`)
- **It keeps:** `pluck` (thousandths of a second: the box shakes (nothing fits; or the spider's leg taps on it)); `leg_clock`; `leg_words`; `bar_again`; `bar_was` (how the edge was in the last picture)

| Piece | Line | What it does |
|---|---|---|
| `bar_x` | 9 | the column where the box begins, so that it stands in the middle. |
| `bar_left` | 12 | where the box begins, in dots of the picture. |
| `bar_text` | 24 | what you typed, the cursor (a white block), and faint behind it what comes next: the rest of the word that Tab would fill in, or what the command wants to know. |
| `bar_draw` | 47 | the edge of the box. "ms": how long since the last picture. "on_": is there a box on this page? 1 = it moves. |

## `lantern/box/find.c`

looking: the list above the text box, and the older lines

*It belongs to lantern/box/pool.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `copy`, `give`, `length` and 4 more); `lantern/box/pool.c` (`begins`, `has`, `piece_line`); `lantern/menu/menu.c` (`line_after`, `piece_of`, `word_here`); `golem/files.c` (`read_file`, `write_file`); `lantern/box/how.c` (`how_find`, `how_short`); `lantern/sets/file.c` (`put_text`)
- **Used by:** `lantern/start/type.c` (`cmd_find`, `first_word`, `older_add`, `tip` and 1 more); `lantern/start/words.c` (`cmd_find`, `first_word`, `tip`, `tip_rows` and 1 more); `lantern/box/answer.c` (`cmd_find`, `first_word`, `tip`); `lantern/box/box.c` (`cmd_find`, `first_word`, `tip`); `lantern/start/point.c` (`tip`, `tip_rows`); `lantern/start/act.c` (`first_word`); `lantern/start/start.c` (`older_read`)
- **On the pendrive:** `lantern\lines.txt`
- **It keeps:** `searching` (1 = you are typing in the bar); `find`, `find_size` (what you typed: at most FIND_MOST letters); `tips`, `tip_count`, `tip_on` (tip_on: the one that Tab or Enter takes); `tip_top` (the first row you see); `from_board` (1 = the box was opened on the page SETTINGS: Esc goes back there); `stem` (what you typed yourself: the list stays the same while Tab goes through it); `tabbed` (1 = what stands in the bar was filled in by Tab); `cmd_who`, `cmd_args`, `cmd_says`; `older` (0 = the line you're typing, 1 = the last one, and so on)

| Piece | Line | What it does |
|---|---|---|
| `bar_line` | 12 | what the line "bar" in lantern.txt allows. Without such a line: everything. |
| `bar_can` | 25 | the smaller one of the two. |
| `tip_rows` | 33 | how many rows are seen. |
| `tip_window` | 35 | scroll, so that the row you're on is among them. |
| `tip` | 45 | one piece of row i of the list: what it fills in, what it does, or what it says. |
| `tip_put` | 47 | put one line into the list above the bar, unless it stands there already. |
| `first_word` | 57 | the first word of a line, in small letters. The answer: where the rest begins. |
| `cmd_read` | 70 | cut a command's line into its name and those three pieces. |
| `cmd_find` | 79 | is this a command? Then cmd_who, cmd_args and cmd_says are filled in. |
| `tips_make` | 91 | the list for what you typed. Commands come first, then what begins with it, then what has it anywhere. |
| `older_file` | 150 | the file with the older lines. |
| `older_read` | 152 | read the lines that you typed before, from the last time. |
| `older_add` | 162 | remember a typed line: it goes to the front, the others move back, the oldest falls out. |

## `lantern/box/how.c`

what every command and each of its choices does, in words

While you type, the list above the box shows a few words about each line, and at the left of the box stands more about the one you're on. Both come from here. A line of it is: how WHAT YOU TYPE | A FEW WORDS | MORE They're kept in the same text as everything else that can be found (pool, lantern/box/pool.c). TO ADD ONE: a line here, with the command in small letters. Without one, the list shows the command's own explanation.

- **In:** Lantern
- **It uses:** `lantern/menu/menu.c` (`line_after`, `piece_of`, `word_here`); `golem/tools.c` (`same`); `lantern/box/pool.c` (`pool_text`)
- **Used by:** `lantern/box/pool.c` (`how_find`, `how_pc`, `how_rest`, `how_short`); `lantern/box/find.c` (`how_find`, `how_short`); `lantern/box/answer.c` (`how_find`)
- **It keeps:** `how_few`, `how_more`

| Piece | Line | What it does |
|---|---|---|
| `how` | 9 | put one such line into the pool. |
| `how_pc` | 11 | the commands about the PC itself. |
| `how_rest` | 68 | files, the internet, tasks, and the other programs. |
| `how_find` | 127 | the line for this row of the list. 1 = there is one, and its words are in how_few and how_more. |
| `how_short` | 138 | the few words of the line that was found, for the list. |

## `lantern/box/pool.c`

all that can be found from the text box

*It goes on in lantern/box/find.c, lantern/box/box.c.*

The text box under the menu: a command line

Type anything, and it stands in the box. It works like the command line of Minecraft: the menu stays where it is, and a small list above the box shows what fits. Up and down go through that list, Tab fills in, faint words behind the cursor say what comes next, and Enter does it. In an empty box, up brings back older lines. The answer stands at the right of the box (lantern/box/answer.c). Golem does its own commands while Lantern stays open; Needle's, and your extensions, go to Needle and come back.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `copy`, `get64`, `give` and 5 more); `golem/files.c` (`close`, `get_info`, `next_in`, `open` and 1 more); `lantern/box/how.c` (`how_find`, `how_pc`, `how_rest`, `how_short`); `golem/code/programs.c` (`program`); `lantern/menu/menu.c` (`piece_of`); `lantern/sets/taken.c` (`set_piece`)
- **Used by:** `lantern/box/find.c` (`begins`, `has`, `piece_line`); `lantern/start/type.c` (`begins`, `has`, `pool_make`); `lantern/box/answer.c` (`has`); `lantern/box/box.c` (`begins`); `lantern/box/how.c` (`pool_text`); `lantern/pages/blue.c` (`piece_line`); `lantern/start/act.c` (`has`); `lantern/start/news.c` (`has`); `lantern/start/words.c` (`has`)
- **On the pendrive:** `extensions\`
- **It keeps:** `pool`, `pool_size`

| Piece | Line | What it does |
|---|---|---|
| `piece_line` | 18 | one line of a text. |
| `has` | 30 | is this in that text? Big and small letters are the same. |
| `begins` | 40 | does t begin with these letters? Capitals or not is the same. |
| `pool_text` | 43 | add to the big text in which all that can be found stands. |
| `pool_line` | 52 | the same for one word: what it's called, what it does, what it says. |
| `pool_folder` | 58 | the texts in a folder. Enter on one opens it in the editor. |
| `cmd` | 77 | the same for one command. |
| `pool_commands` | 80 | every command that Lantern can offer: its name, who runs it (g: Golem, n: Needle, c: Lantern closes first), what may follow, and what it does. A new command needs a line here. |
| `pool_make` | 155 | collect all of it once: commands, the words of all menus, settings, info pages and files. |
