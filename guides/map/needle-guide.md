# The map: `needle/guide/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
7 scripts, 85 pieces.

## `needle/guide/about.c`

the guide on the screen: a page about one thing: what the guide says, and what it's connected to

*It belongs to needle/guide/words.c, which says what all of it is about.*

The left button asks for it (needle/guide/buttons.c), or you type guide about:word wifi. The page is made at that moment, out of two things: the piece of the guide that tells about it, and right under that everything it hangs on in the code. That comes out of the map in the guide, and out of Eye's strings (eye/code/). What stands behind "about:"

```
  word LINE     a word of a menu, or a command: what stands behind it in lantern.txt (health, >ROOMS, !files, %wifi, =)
  set KEY       a setting, by its short name
  ext NAME      an extension
  file PATH     a file, a folder or a script
  name SCRIPT NAME     a piece of the code
  part NAME     a part of the PC, from the page HEALTH
  page HEADLINE a tab or a page of SETTINGS: its headline in the guide
```

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `get64` and 7 more); `eye/code/ask.c` (`comment_of`, `def_name`, `kind_name`, `strings_of`); `eye/code/words.c` (`def_at`, `name_letter`, `script_at`); `needle/guide/find.c` (`gd_add`, `gd_page_end`, `gd_title_of`); `golem/code/guides.c` (`guides_know`, `guides_line`); `golem/code/programs.c` (`list_of`, `program`); `needle/extend.c` (`number_in`, `put_short`); `eye/code/strings.c` (`is_copy_`); `needle/files/hangs.c` (`is_it`); and 1 other scripts
- **Used by:** `needle/guide/guide.c` (`gd_about`)
- **It keeps:** `gd_says` (1 = the guide had something to say)

| Piece | Line | What it does |
|---|---|---|
| `gd_put` | 19 | add n letters to the page that is being made. |
| `gd_has` | 25 | the first place between p and end where these letters stand. 0 = nowhere. |
| `gd_text_of` | 32 | where the text of a page begins. 0 = there is no such page. |
| `gd_headline` | 38 | does a headline begin here? (p isn't the very first letter of the text.) |
| `gd_piece` | 40 | copy the piece of this page that "at_" lies in, from its headline to the next one, with a link to the page. |
| `gd_piece_with` | 61 | the piece of this page where these letters stand. 0 = they don't. |
| `gd_any_with` | 68 | the same, in the first page of this kind (user/ or developer/) that has them. |
| `gd_row_with` | 82 | the row of a table where these letters stand, with the names of its columns, out of the first page of this kind. (For a script: the developer's guide has long tables, and only its own row counts.) 0 = there's none. |
| `gd_next_head` | 100 | the next headline behind p, or the end of the page. |
| `gd_begins` | 102 | how a page begins: its first piece, and if that is only a line or two, the next one too. |
| `gd_heads_under` | 109 | the headlines of the pieces under this one, as links. (A tab of SETTINGS: its pages.) |
| `gd_chapter` | 120 | the name of the user's chapter with this number. "" = there is none. |
| `gd_code_head` | 130 | the headline of the second half of the page. |
| `gd_map` | 132 | what the map says about a script: what it uses, who uses it, its files and its pieces. 0 = it isn't in the map. |
| `gd_def_link` | 141 | one piece of the code, as a link to where it's written. |
| `gd_row_of` | 154 | a row with such links. |
| `gd_strings` | 162 | a piece of the code: what is written about it, who uses it, and what it uses. (Eye's page STRINGS knows the same.) |
| `gd_def` | 176 | the piece with this name (n letters). script: "" any, but not a small tool that everybody uses; else only there. NONE = there's none. |
| `gd_script` | 189 | the number of the script with this name. NONE = there's none. |
| `gd_quoted` | 191 | the first place in this script, behind "from", where this word stands in quotes. 0 = nowhere. |
| `gd_asks` | 199 | which pieces of the code ask for this word: every place where it stands in quotes. |
| `gd_worker_` | 217 | which piece does the work of a command? Behind the place where the command is asked for, it's the first piece that is called and isn't one of the small tools. NONE = none is found. |
| `gd_worker` | 238 | the same; a place that also asks for a second word only counts if there's no other. |
| `gd_program` | 241 | what a program is connected to: the list of its scripts, and where it begins. 0 = there's no program with this name. |
| `gd_touched` | 253 | which pieces of the code name this file, or something in this folder. The answer: how many. |
| `gd_about_ext` | 270 | an extension. |
| `gd_about_command` | 277 | a command, by its first word. |
| `gd_about_set` | 300 | a setting. All about it stands in Lantern's list (lantern/sets/list.c): the row NAME / KEY / KIND / VALUES / AS IT CAME / WHAT IT MEANS / WHERE / COMMAND, and its page above it. |
| `gd_about_file` | 357 | a file, a folder or a script. |
| `gd_about_word` | 380 | a word of a menu: what stands behind it says what it is. |
| `gd_about` | 426 | make the page about this thing. |

## `needle/guide/buttons.c`

the two buttons: left tells about it, right opens it

His words, 26 Dec 2026: the left button tells about the thing you point at, the right one opens it. It's the same in Lantern, Needle (its files, its menu, the guide) and Eye, so all three have this script. Inside a text both stay as they always were. "Tells" means: the guide opens with a page about it, made at that moment (needle/guide/about.c). Esc goes back. SETTINGS, PC, TOUCHPAD, "Swap the buttons" turns the two round.

- **In:** Lantern, Needle, Eye
- **It uses:** `golem/files.c` (`read_file`, `wish`, `wish_file`); `golem/tools.c` (`give`)
- **Used by:** `eye/start.c` (`button`); `lantern/start/point.c` (`button`); `needle/files/look.c` (`button`); `needle/guide/guide.c` (`button`); `needle/menu/draw.c` (`button`); `needle/menu/pick.c` (`button`)

| Piece | Line | What it does |
|---|---|---|
| `button` | 9 | what a button means here: P_CLICK = tell about it, P_RIGHT = open it. Anything else stays what it is. |

## `needle/guide/draw.c`

the guide on the screen: how it looks

*It belongs to needle/guide/words.c, which says what all of it is about.*

At the left the headlines of the page, at the right its text. A link has a thin line under it, and the one you stand on is black on white. Headlines and strong words are drawn one dot thicker, because there's only one white.

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `copy`, `is_number`, `length` and 2 more); `needle/files/paint.c` (`ink_box`, `ink_order`, `ink_turn`, `ink_word` and 1 more); `needle/guide/words.c` (`gd_kind`, `gd_letter`, `gd_look_at`); `golem/screen.c` (`clear`); `needle/files/panes.c` (`key_cap`); `needle/menu/pick.c` (`draw_bar`)
- **Used by:** `needle/guide/guide.c` (`gd_draw`, `gd_go`, `gd_head_now`, `gd_link_at` and 2 more)
- **It keeps:** `gd_side`, `gd_side_wide`, `gd_from`, `gd_high` (in letters: the left part, where the text begins; and how many rows fit); `gd_top`, `gd_row`, `gd_col` (the first row on the screen; and where you stand); `gd_side_top` (the first headline that is shown at the left)

| Piece | Line | What it does |
|---|---|---|
| `gd_place_all` | 12 | work out where everything stands. A narrow screen has no left part. |
| `gd_thick` | 20 | make so many letters one dot thicker. |
| `gd_link_at` | 29 | the link at this place: its number + 1. 0 = there is none. |
| `gd_draw_row` | 37 | one row of the text, on its line of the screen. |
| `gd_head_now` | 58 | under which headline do you stand? Its number + 1. 0 = above the first one. |
| `gd_draw_side` | 64 | the headlines, the one you're under in black on white. There may be more than fit: then they move along. |
| `gd_keys_draw` | 79 | the line at the bottom: which key does what. |
| `gd_title_draw` | 88 | the title in big letters. Those have no : and no comma, so of "3. SETTINGS: every setting" only SETTINGS stands there, and the whole title in small letters at the right. |
| `gd_draw` | 102 | all of it. |
| `gd_go` | 113 | stand at this place, and move the page along if it isn't on the screen. |
| `gd_show_from` | 129 | this row becomes the first one on the screen (a headline that was chosen). |

## `needle/guide/find.c`

the guide on the screen: finding a page, searching in all of them, and what is yours

*It belongs to needle/guide/words.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `copy`, `give`, `length` and 2 more); `golem/files.c` (`close`, `exists`, `next_in`, `open` and 1 more); `golem/code/programs.c` (`list_of`, `program`); `needle/extensions/keys.c` (`ends`, `line_into`); `golem/code/guides.c` (`says_its_job`); `golem/code/scripts.c` (`script_line`); `needle/guide/rows.c` (`gd_line`)
- **Used by:** `needle/guide/guide.c` (`gd_keep`, `gd_kept`, `gd_line_has`, `gd_page_end` and 2 more); `needle/guide/about.c` (`gd_add`, `gd_page_end`, `gd_title_of`); `needle/menu/groups.c` (`gd_title_of`)
- **On the pendrive:** `extensions\given\`, `needle\guide.txt`
- **It keeps:** `gd_text`, `gd_text_size` (guides\guides.txt, all of it); `gd_made` (a page that was made just now: the first one, or what a search found); `gd_page` (the name of the open page); `gd_words` (the words of the last search)

| Piece | Line | What it does |
|---|---|---|
| `gd_add` | 9 | add to the page that is being made, if there's still room. |
| `gd_page_end` | 11 | where a page ends: at the next line that begins with "//#". |
| `gd_title_of` | 17 | the title behind the / in the first line of a page. |
| `gd_yours_row` | 28 | one row for a script of yours: a link to it, and what its first line says. |
| `gd_yours` | 42 | your own extensions, and scripts that you put into a list (golem.c, needle.c ...) yourself. |
| `gd_place_file` | 78 | a small note: the page you read last, and the row. |
| `gd_keep` | 80 | write it down. (Not for a page that was made just now: that one is gone.) |
| `gd_kept` | 87 | read it: the name of the page, and the row as the answer. An empty name: there is none. |
| `gd_start_page` | 96 | the first page: the chapters, as they stand in the file, the page you read last, and what is yours. |
| `gd_line_has` | 111 | does this line (n letters) hold all of these words? Big and small letters are the same. |
| `gd_search` | 130 | make a page of all lines that hold these words: where each stands, as a link, and the line. At most a few from each page, and so many together that you can still look through them. |

## `needle/guide/guide.c`

the guide on the screen: opening pages, following links, and the command guide

*It belongs to needle/guide/words.c, which says what all of it is about.*

Where a link can lead (builder/guides.py writes them, and refuses one that leads nowhere):

```
  page:NAME#HEADLINE     another page, or a place in it
  code:SCRIPT#NAME       a script, at the piece with this name. It's found by its name, because lines move
  open:LINE              a command that only opens something: done at once
  do:LINE                a command that does something: it's written on the line at the bottom first, and Enter does it. A ? at its end:
                         something has to be added
  last:                  the page you read last
```

- **In:** Needle
- **It uses:** `golem/tools.c` (`add`, `copy`, `get32`, `give` and 7 more); `needle/guide/draw.c` (`gd_draw`, `gd_go`, `gd_head_now`, `gd_link_at` and 2 more); `needle/guide/find.c` (`gd_keep`, `gd_kept`, `gd_line_has`, `gd_page_end` and 2 more); `needle/menu/pick.c` (`ask_text`, `draw_bar`, `say_note`, `wait_key`); `drivers/pointer/moves.c` (`pointer_column`, `pointer_row`, `pointer_wait`); `golem/code/guides.c` (`guides_file`, `guides_line`, `guides_whole`); `golem/screen.c` (`clear`, `cursor`, `show_line`); `golem/files.c` (`exists`, `read_file`); `needle/files/paint.c` (`ink_end`, `ink_start`); and 10 other scripts
- **Used by:** `needle/commands.c` (`guide`); `needle/files/look.c` (`guide`); `needle/menu/place.c` (`guide`)
- **It keeps:** `gd_back`, `gd_back_many`

| Piece | Line | What it does |
|---|---|---|
| `gd_push` | 16 | remember this page and place, for Backspace. |
| `gd_open` | 25 | open the page with this name. "find": the one that gd_search made. "about:...": made now (needle/guide/about.c). 0 = there is no such page. |
| `gd_to_head` | 38 | go to the headline that begins with these words. |
| `gd_to_words` | 48 | from here on, go to the first row that has the words of the last search. They may stand in two rows: then to the first word. |
| `gd_line_of` | 68 | in which line of a script does the piece with this name begin? It's the line that begins with u64, u8 or void, has the name with a bracket behind it, and isn't only announced (;). Else a line outside of functions that has the name. 0 = it isn't there. |
| `gd_follow` | 90 | do what the link with this target says. 1 = the guide closes: "line" holds a command to do now. |
| `gd_next_link` | 127 | go to the next link behind the place where you stand; behind the last one, to the first. |
| `gd_ask` | 141 | a search: what you typed already stands there. Enter shows what was found. |
| `gd_take` | 153 | get the memory, and read the file. 0 = something is missing, and it was said. |
| `gd_give` | 166 | give all of it back. |
| `gd_before` | 173 | the page before this one. 0 = there is none. |
| `gd_tell` | 181 | the left button on a link: the page about what it leads to. A link to another page simply leads there: that is its page in the guide. |
| `gd_click` | 201 | a button. At the left it goes to that headline, whichever it is. At the right you stand there; and if there is a link, the left button tells about it, and the right one follows it. |
| `gd_enter` | 215 | Enter: the link you stand on, or the first one in this row. |
| `gd_head_go` | 222 | to the next headline, or to the one before. |
| `guide` | 230 | read the guide. words: "" the first page (or where you were, a setting), the name of a page, about:... (a page about one |

## `needle/guide/rows.c`

the guide on the screen: a page of the text becomes rows

*It belongs to needle/guide/words.c, which says what all of it is about.*

- **In:** Needle
- **It uses:** `needle/guide/words.c` (`gd_flatten`, `gd_kind`, `gd_lay`, `gd_need` and 1 more); `golem/tools.c` (`copy`, `fill`, `is_number`, `starts`)
- **Used by:** `needle/guide/guide.c` (`gd_layout`, `gd_line`); `needle/guide/about.c` (`gd_line`); `needle/guide/find.c` (`gd_line`)
- **It keeps:** `gd_head_row`, `gd_heads`, `gd_heads_many`; `gd_title` (the title of the page (its first headline))

| Piece | Line | What it does |
|---|---|---|
| `gd_line` | 10 | how long the line at p is. |
| `gd_cells` | 13 | where the cells of a line of a table begin, and how long they are. The answer is how many there are. A / with a \ in front of it, or inside `code`, isn't a border. |
| `gd_table` | 30 | lay out a table: all lines from p on that begin with /. First: how wide does each column want to be? If that's too much together, the widest gets narrower, until it fits. The answer is the place behind the table. |
| `gd_heading` | 62 | a headline: remember it for the left side, and give it a row of its own with air above. |
| `gd_layout` | 79 | the whole page, from p up to "end". |

## `needle/guide/words.c`

the guide on the screen: its words, its links, and where a line is broken

*It goes on in needle/guide/rows.c, needle/guide/draw.c, needle/guide/find.c, needle/guide/guide.c.*

The guides are written in a small language for texts (Markdown), the same that GitHub shows: # is a headline, - a list, | a table, **bold**, `code`, and a link is its words in [ ], with where it leads in ( ) behind them. This part takes a piece of such a text apart, and lays it out in lines of the screen.

A page becomes rows: for each row GD_WIDE letters, and as many looks (0 plain, 1 bold, 2 a link). Every link has one entry for each row it stands in: the row, from which letter, up to which, and where it leads.

- **In:** Needle
- **It uses:** `golem/tools.c` (`fill`, `starts`)
- **Used by:** `needle/guide/rows.c` (`gd_flatten`, `gd_kind`, `gd_lay`, `gd_need` and 1 more); `needle/guide/draw.c` (`gd_kind`, `gd_letter`, `gd_look_at`); `needle/guide/guide.c` (`gd_letter`)
- **It keeps:** `gd_rows`, `gd_many`, `gd_room` (the rows; how many there are, and how many fit); `gd_links`, `gd_links_many` (four numbers for each: row, from, to, and the place of its target); `gd_flat`, `gd_look`, `gd_leads`, `gd_long` (one piece without its signs: letters, looks, targets); `gd_text_wide` (how wide the text may be)

| Piece | Line | What it does |
|---|---|---|
| `gd_letter` | 18 | a letter of a row, and how it looks. The byte behind both says what kind of row it is (1: a headline). |
| `gd_look_at` | 20 | the looks of a row. |
| `gd_kind` | 22 | where the kind of a row stands. |
| `gd_need` | 24 | there have to be so many rows. New ones are empty. 0 = the room is full. |
| `gd_one` | 34 | one more letter for gd_flat. |
| `gd_bracket` | 42 | does a link begin at p (words in [ ], and a target in ( ) behind them)? Then the place of its target, else 0. (The words may hold brackets of their own, in pairs: `list [FOLDER]`.) |
| `gd_flatten` | 52 | take the signs out of a piece of the text (n letters from p), and remember what they meant. |
| `gd_link_add` | 78 | remember a piece of a link in this row. |
| `gd_break` | 84 | how many of the letters from i on fit into so much width: up to a space, if there is one. |
| `gd_lay` | 94 | lay out what stands in gd_flat, from row r on, at this column, in lines of at most so many letters. "hang": the lines after the first one begin so much further to the right. The answer is how many rows it took. (r counts from 0; gd_need makes them.) |
