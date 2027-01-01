# The map: `golem/filing/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
5 scripts, 27 pieces.

## `golem/filing/bin.c`

the bin: what you deleted

*It belongs to golem/filing/paths.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/files.c` (`delete`, `exists`, `make_folder`, `path_plain`); `golem/filing/copy.c` (`copy_all`, `filing_yours`, `last_part`, `remove_all`); `golem/screen.c` (`page_drop`, `show`, `show_line`, `yes`); `golem/tools.c` (`add`, `add_number`, `same`, `starts`); `golem/filing/paths.c` (`in_bin`, `is_folder`, `lower_all`); `golem/commands/look.c` (`list`)
- **Used by:** `golem/filing/find.c` (`bin_command`, `into_bin`)
- **On the pendrive:** `bin\`, `mantle\disks\`

| Piece | Line | What it does |
|---|---|---|
| `disk_drop` | 7 | a disk of the rooms that you made or fetched (2:\mantle\disks\NAME.img, or in mantle\disks). It's far too big for the bin, so it goes for good, and only after your yes. A task may not. 1 = it was one of those, so there's nothing more to do. |
| `into_bin` | 21 | the name in the bin gets a number if there is one like it already. |
| `bin_command` | 57 | bin shows what lies in the bin, bin empty takes it away for good, after a question. Never from inside a task. |

## `golem/filing/copy.c`

copy and move

*It belongs to golem/filing/paths.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/files.c` (`close`, `delete`, `exists`, `make_folder` and 7 more); `golem/tools.c` (`add`, `ask`, `copy`, `get64` and 7 more); `golem/filing/paths.c` (`in_bin`, `is_folder`, `lower_all`, `path_join` and 1 more); `golem/screen.c` (`show`, `show_line`, `show_number`); `golem/commands/look.c` (`own_text`)
- **Used by:** `golem/filing/bin.c` (`copy_all`, `filing_yours`, `last_part`, `remove_all`); `carapace/disk/files.c` (`filing_yours`, `last_part`); `golem/filing/find.c` (`copy_or_move`, `filing_yours`); `carapace/disk/stick.c` (`last_part`)
- **On the pendrive:** `drivers\`, `extensions\`, `mine\`, `update\`
- **It keeps:** `filing_full` (1 = something wasn't copied, because there's no room)

| Piece | Line | What it does |
|---|---|---|
| `room_for` | 7 | would this many bytes fit there, and still leave some for Golem? Without room Golem can't keep its own notes, no driver is tried, and no update comes in. So a copy never takes the last 6 MB. |
| `copy_one` | 21 | a file. It's read back and compared. 1 = it's there, whole. |
| `copy_all` | 34 | a file, or a folder and everything below it. The names of a folder are collected first: opening files in between would disturb the list. |
| `remove_all` | 70 | a file, or a folder with everything in it. Only used after a good copy, and for the bin. 1 = it's gone. |
| `two_names` | 85 | "a b", or "a name" "another": the names with spaces stand in quotes. |
| `last_part` | 100 | the name at the end of a path, without its folders. |
| `filing_yours` | 103 | may this be moved or deleted? Golem's own folders and files, and the first folder of everything, not. (The disks of the rooms, 2:\mantle\disks, have a word of their own: see into_bin.) |
| `copy_or_move` | 114 | the commands copy and move. All refusals come first (Golem's own files, tokens, a folder into itself, too little room), and only then something is written. Moving is copying, and then taking the old one away. |

## `golem/filing/find.c`

where: finding a word in your files; the date; and which command is which

*It belongs to golem/filing/paths.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 7 more); `golem/files.c` (`close`, `exists`, `get_info`, `make_folder` and 4 more); `golem/filing/paths.c` (`in_bin`, `is_folder`, `path_join`); `golem/screen.c` (`show`, `show_line`, `show_number`); `golem/filing/bin.c` (`bin_command`, `into_bin`); `golem/filing/copy.c` (`copy_or_move`, `filing_yours`)
- **Used by:** `golem/commands/run.c` (`filing`)
- **It keeps:** `find_many`

| Piece | Line | What it does |
|---|---|---|
| `holds` | 5 | is the word in this text? Big and small letters count as the same. The answer is the line, 0 = no. |
| `find_in` | 19 | look through one folder and all folders in it, for a word in names and in texts. The names are collected first, because the firmware can't keep many folders open. |
| `find_command` | 64 | the command where: which of your files have this word in their name or text? |
| `day_name` | 74 | a day of the week. The count begins at Saturday, because the sum that finds the day does. |
| `date_command` | 85 | the command date: the day of the week, the date and the time. |
| `filing` | 103 | is this one of the words here? Then do it. 1 = it was. |

## `golem/filing/paths.c`

the names of files and folders, and where they lead

*It goes on in golem/filing/copy.c, golem/filing/bin.c, golem/filing/find.c.*

Commands for files and folders, and the date

```
  A second pendrive is 3: (list 3:\, copy 3:\photo.bmp photo.bmp). Only FAT ones.
  copy FROM TO       a file, or a folder with all that is in it       move FROM TO     the same, and the old one goes into the bin
  folder NAME        make a folder                                    delete NAME      into the bin: the folder bin\, from where "move" brings it back
  bin                what lies in the bin      bin empty   for good, after your yes
  where WORD         in the names of your files, and inside your texts         date     day and time
```

WHAT IS SAFE HERE: nothing is ever written over (there must be no file with the new name yet). Every copy is read back and compared before the old one may go. What Golem itself needs (own_text in golem/commands/look.c says what is yours) can be copied, but not moved or deleted. The token can't be copied by a task: read_file and rename refuse that.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `copy`, `get16`, `get64` and 4 more); `golem/files.c` (`close`, `get_info`, `open`); `golem/commands/look.c` (`list`, `own_text`)
- **Used by:** `golem/filing/copy.c` (`in_bin`, `is_folder`, `lower_all`, `path_join` and 1 more); `golem/filing/bin.c` (`in_bin`, `is_folder`, `lower_all`); `golem/filing/find.c` (`in_bin`, `is_folder`, `path_join`); `carapace/disk/files.c` (`path_join`)
- **On the pendrive:** `bin\`
- **It keeps:** `filing_many`, `filing_no` (files copied; how many it didn't manage)

| Piece | Line | What it does |
|---|---|---|
| `is_folder` | 22 | is this name a folder? |
| `path_join` | 30 | a folder and a name to one path, with exactly one \ between them. |
| `lower_all` | 38 | a text in small letters. For the firmware "Bin" and "bin" are the same folder, so everything that decides something about a name has to see it that way too. |
| `path_true` | 41 | the same path, but its first piece as it is really called. A long name has a short one too (EXTENS~1 is extensions), so we open the first piece, and the firmware's note says its true name. |
| `in_bin` | 54 | does this lie in the bin? |

## `golem/filing/pdf.c`

a text as a PDF, to print or send from any other PC or phone

```
  pdf TEXT.txt       makes TEXT.pdf beside it. Nothing is written over
```

A PDF is a row of numbered things: the book, its list of pages, the letters it uses, and for each page the page itself and what stands on it. At the end is a table that says at which byte each thing begins. The page is A4: 595 by 842 points (72 points are an inch). The letters are Courier, which every reader brings along, 10 points high; so 87 letters fit in a line, and 60 lines on a page. Courier knows English and the accents of Western Europe. Anything else (Hindi, the rupee sign) becomes a ?, and it's said how many. For those a PDF would have to bring its own letters.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `give` and 3 more); `golem/files.c` (`exists`, `path_plain`, `read_file`, `write_file`); `golem/screen.c` (`show`, `show_line`, `show_number`)
- **Used by:** `golem/commands/run.c` (`pdf`)
- **It keeps:** `pdf_to`, `pdf_n`, `pdf_places`, `pdf_odd`

| Piece | Line | What it does |
|---|---|---|
| `pdf_put` | 14 | add a text to the PDF. |
| `pdf_number` | 16 | write a number into the PDF, with zeros in front if it needs so many digits. |
| `pdf_thing` | 18 | begin the next numbered thing of the PDF, and remember where: at its end a PDF has a list of these places. |
| `pdf_page` | 20 | one page from here on; the answer is where the next one begins. "write" 0 = only count. |
| `pdf` | 60 | the command: a text to a PDF of A4 pages. Long lines are broken between words. It never writes over a file. |
