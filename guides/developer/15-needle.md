# 15. Needle: typing, writing, files, its menu

`needle/commands.c` has the line you type on. `own_command` decides: is this word Needle's, an extension, or Golem's? Golem's go back over the desk (`WANTS_RUN`). One word leads to one page wherever it's typed: `info`, `help` and `settings` are Golem's, on purpose.

**The notepad** (`needle/editor/`) is bare (MUST-STAY E1). The text is one piece of memory, `text`, `text_length` letters long; `at` is the cursor. `lines.c` knows which rows are on the screen, `draw.c` draws only rows that changed, `edit.c` has the keys. At each moment it asks the extensions first (chapter 17).

**The file manager** is made of six scripts in `needle/files/`: `pins.c`; `open.c` (one file: open it, the bin, which ones are Golem's); `shelf.c` (the rows of a folder, and the tree); `paint.c` (thin lines, big words, pure white bars); `panes.c` and `look.c` (the three parts, and waiting for a key); `orders.c` (what each key does, and `files` itself).

- A row lies in the list of `pick.c`. Behind its text stand two signs: `ROW_KIND` (`f` folder, `-` file, `g` the row that opens Golem's own) and `ROW_CHOSEN`.
- `golems_own` in `shelf.c` says what is folded away on the first page. A new program or folder of Golem's needs its name there.
- The right part comes in two steps, after 150 and after 600 thousandths of a second without a key, so the arrows stay quick. `hangs` writes into `hang_to` then, else into the list on the screen.
- `look_secret`: files whose name begins with `token` are never shown. While a task presses keys, only Golem's files are, because photos go to GitHub.
- Whoever opens another page over this one sets `pick_drawn` to 0 before and after, or both pictures lie over each other.

**The menu behind Ctrl+E** lies in `needle/menu/`, and has Lantern's light:

- `groups.c`: which extension belongs to which page (`group_of`: a line `// group: look` in its head, or the list there, or MINE), the rows of each page, and `row_about`, the text at the right. Behind each row lies a hidden word; the top of the script says what its first letter means.
- `does.c`: what each row does (`ext_do`, `set_do`). `place.c`: the keys, `menu_enter`, and `open_tabs`, the menu itself. `draw.c`: rows, the explanation (`about.c`), and waiting for a key.
- `board.c`: how it looks. The picture lies at the left up to `light_end`, the firmware's text beside it. After `clear()` call `light_anew()`. Anything that used the screen sets `pick_drawn` to 0, then all is drawn again.
- `lamp.c`: the words as dots. `lantern/look/light.c` wants `new_x`, `new_y`, `new_word` and `ticks`; in Lantern they come from the sand.
- What a piece of code says on the screen can be collected and shown in there: `read_begin()`, the code, `read_show(WORD)`. `wait_key` doesn't wait meanwhile.

**The guide on the screen** lies in `needle/guide/`. It reads `guides\guides.txt`, made by `builder/guidepack.py`: all chapters and the map, with links made out of what stands in `code`.

- `words.c` takes the signs out of a line and lays it out; `rows.c` makes a page of it (tables, lists, headlines); `draw.c`, `find.c`, `guide.c`.
- A page is a list of rows, 257 bytes each: letters, looks, and whether it's a headline. Every link has an entry for each row it stands in.
- A link to code holds the name of the piece, not a line. `gd_line_of` looks for it when the script opens.
- `about.c` makes a page about one thing (`guide about:...`; the kinds stand at its top): the piece of the guide that tells about it, then the map and Eye's strings (`map_ready`, `strings_of`). Nothing in it is written by hand for one thing: a command is found by its word in quotes in the code, a setting by its line in `lantern/sets/list.c`. So a new one works at once.
- The first page of an opened guide is where Esc goes: the start page, or the page about the thing.
- Kinds of links stand at the top of `guide.c`. A new kind needs a line in `gd_follow` and in `guidepack.py`.

A new extension of ours needs its group in `groups.c` and a line in `sets_needle` (`lantern/sets/more.c`).


## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `needle/commands.c` | If it doesn't open, the Needle before comes (`needle\failed`) | `test/quick.py` |
| `needle/editor/lines.c, draw.c, edit.c` | His writing. The worst fault here is a letter that's lost | `test/quick.py`; long lines, the end of the text, page down in a big file |
| `needle/files/pins.c, open.c, shelf.c, panes.c, look.c, orders.c` | Deleting and moving his files (E6, E8, N1) | Copy, move, delete, a full bin, a file that Golem needs |
| `needle/files/hangs.c` | It warns before a file goes that others need | d on `golem\screen.c` |
| `needle/files/paint.c` | Big words and white bars; the menu uses it too | Files, and the menu |
| `needle/menu/about.c, board.c, does.c, draw.c, groups.c, lamp.c, pick.c, place.c` | The menu (E3) | `test/menu.py` |
| `needle/guide/words.c, rows.c` | Laying out a page. A link that isn't remembered for each of its rows can't be clicked there | `guide`, the longest page of the map, a narrow screen |
| `needle/guide/draw.c` | How it looks | `test/look.py` |
| `needle/guide/find.c` | The first page, searching, "Yours" | `guide wifi`; an extension of your own |
| `needle/guide/buttons.c` | What a button means in three programs. It never may answer a question | Both buttons, with "Swap the buttons" off and on |
| `needle/guide/about.c` | The page behind the left button. If it finds nothing it has to say so | `guide about:word health`, `about:set drift`, `about:ext find`, `about:file golem\log.txt`, `about:name golem/tools.c get32` |
| `needle/guide/guide.c` | Following links. A command that changes something must never be done by a click alone | `test/guide.py` |
| `needle/menu/pick.c` | The list under both the files and the menu: 400 bytes for each row | A folder with a few hundred files |
