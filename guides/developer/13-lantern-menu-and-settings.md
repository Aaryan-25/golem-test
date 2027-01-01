# 13. Lantern: menu, box and settings

**How `lantern.txt` is read.** `menu_load` (`lantern/menu/menu.c`) reads the file into `menu_text`. If it isn't there, `built_in_menu` has the text that Lantern carries in itself. The line `made N` holds a number worked out from all words as Lantern wrote them (`words_number`). Does it still fit? Then he changed no word, and a new Lantern may bring its own menu. If not, his menu counts, always. A file that can't be used is put aside as `lantern-old.txt`.
Nothing is turned into lists: `menu_row(m, i)` goes through the text each time and leaves the word, what it does and what it says in `row_word`, `row_does`, `row_says` and `row_face`. The file is small, so that's quick, and there's nothing that could be out of date.
A line `set NAME VALUE` belongs to the settings. `look_load` reads them, `look_save` changes only those lines and leaves everything else as he wrote it.

**What a word does** is decided in `act` (`lantern/start/act.c`), by its first letter: `>MENU` another menu, `=` or `=KEY` the settings, `!LINE` close Lantern and let Needle do it, `?LINE` ask for the rest in the box, `@` and `%` things of Lantern's own, else a command of Golem's.

**The three words and their faces.** The first menu has WHERE IS MY EYE, MANTLE OF LIES and SIMPLE TRICK, and nothing else (MUST-STAY A3). The fourth piece of a word's line names its face. `face_here` (`lantern/menu/face.c`) asks the word you're on, and if that names none, the word that led to its menu, and so on (`menu_up`). `menu_place` writes the answer into `look_picture`; `look_choice` is the setting. If `go_to` comes to a word with another face, all sand is formed anew.
A menu whose longest word is too long for the room beside the ring gets smaller big words: `big_part`, `word_part` (`place.c`).

**The two buttons** (his words, 26 Dec 2026). `button` (`needle/guide/buttons.c`) says what a button means, in Lantern, Needle and Eye: `P_CLICK` tells about it, `P_RIGHT` opens it. Telling is always the same: Needle gets the line `guide about:KIND NAME`, and `needle/guide/about.c` makes the page. The kinds stand at its top. Whoever makes a new page with things to point at does both. A command needs nothing for it: it's found by its word.

**The text box.** `pool` is one long text, a line for each thing that can be found: commands (`pool_commands`), what each choice does (`how.c`), menu words, settings, files. `tips_make` goes through it and makes the list, up to 60 rows, 6 of them seen. `find_enter` decides what Enter means. The explanation stands at the left and the answer at the right (`answer.c`). An answer is the same text as a page (`page.c`), only at another place: `answer_on` changes `page_wide`, `page_high`, `page_col` and `page_row`. If Lantern has to close for a command, `ROOM_ANSWER` remembers that what comes back is an answer. On a screen of less than 160 letters every answer gets a page.

**Settings.** One line for each in `lantern/sets/list.c` and `more.c`; the top of `list.c` explains its pieces. `sets_build` takes the list apart once. `set_kind` says where the value lies: `l` in `lantern.txt`, `g` in `golem\settings.txt`, `f` a file that is there or not, `h` the same the other way round, `n` a number in a file or a command, `d` something to do, `i` only to read, `r` what a room may do. `look_use` makes Lantern's own ones real.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `lantern/menu/menu.c` | The menu, and his own `lantern.txt` (G5) | Change a word in the file, leave Needle: is it there? Write rubbish: is his kept as `lantern-old.txt`? |
| `lantern/menu/place.c` | Where words stand. SETTINGS shares it | Every menu, on 1366 by 768 and on 1280 by 800 |
| `lantern/menu/face.c` | Who stands beside the menu | Go through the three words, into each menu, and back with Esc |
| `lantern/menu/rooms.c` | MANTLE OF LIES, the menu called ROOMS: its four words, each room, its permissions. Which words are there depends on what waits | With and without a room; GO ON with a room that waits (only on the Dell) |
| `lantern/menu/peek.c` | What stands at the right of a word | LOG, HEALTH, FILES |
| `lantern/box/pool.c` | Whether a command can be found at all. A new one needs a line here | Type its first letters |
| `lantern/box/find.c` | The list above the box (A7) | `wifi`: do all six choices come? Up in an empty box |
| `lantern/box/how.c` | The words for each choice | Type a command and go through its choices |
| `lantern/box/box.c, answer.c` | The box itself, and both sides of it | `check` (long answer), `date` (short one), page up and down |
| `lantern/sets/list.c, more.c` | A row that is wrong here is wrong on the page, in the search and in the file | SETTINGS: change it, Delete, leave, restart. `guides.py --look` wants the row in the user's guide |
| `lantern/sets/taken.c, file.c, use.c, change.c` | All settings at once. `sets_many` has a limit | Change one of each kind |
| `lantern/sets/board.c` | How SETTINGS looks (A10) | q, e, up, down, a click, a search |
| `lantern/start/act.c` | Every word and key | Each word of each menu once |
| `lantern/start/type.c` | Typing | Tab, Enter on a file, a word that doesn't exist |
| `lantern/start/words.c, pages.c` | Which text stands where, and going from page to page. B8 was here: sand of the page before over the menu | Open a page, let a task press keys, come back (`notes/audit-25dec/spider-twice.py b8`) |
| `lantern/start/news.c` | When the spider comes. False alarms are worse than none (B1, B2) | the same script, without `b8` |
| `lantern/start/point.c` | The pointer. A click never answers a question (B9) | Both buttons on words, rows, tabs, the list above the box, the box |
| `lantern/start/close.c` | Coming back exactly where he was. What `lantern_says` keeps, `efi_main` must read | Close it from every page with a command |
| `lantern/start/start.c` | All keys | The walk of MUST-STAY |
| `lantern/pages/air.c` | The page WI-FI | On the Dell only: list, join, Delete then n |
| `lantern/pages/blue.c` | The page BLUETOOTH. It takes apart what `blue list` shows (`bl_show_all`, `drivers/blue/blue.c`): change both together. The names of the paired ones come out of the file with their keys, so that memory is wiped at once | On the Dell only: list, pair, Delete then n |
| `lantern/pages/page.c, info.c` | Reading an answer; the lines beside the word INFO (INFO itself opens the guide, `needle/guide/`) | `help`, page down to the end |
