# The map: `lantern/menu/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
5 scripts, 75 pieces.

## `lantern/menu/face.c`

which face stands beside the menu: the eye, the pig or Matsya

Each of the three words on the first screen has a face of its own (his plan, 26 Dec 2026). It stands in the menu itself: the fourth piece of a word's line, behind the explanation: "word MANTLE OF LIES | >ROOMS | ... | pig". Whatever you open from that word keeps its face. A word that names none takes the one of the word that led to its menu; and if nobody up to the first screen names one, it's Matsya. SETTINGS, LOOK, EYE, "Picture" can choose one face for all words instead.

- **In:** Lantern
- **It uses:** `lantern/menu/menu.c` (`menu_find`, `menu_row`); `golem/tools.c` (`same`); `lantern/avatar/pig.c` (`pig_start`)
- **Used by:** `lantern/eye/gaze.c` (`face_ring`); `lantern/menu/place.c` (`face_here`); `lantern/start/pages.c` (`face_here`); `lantern/start/start.c` (`menu_up`); `lantern/start/wake.c` (`face_word`)
- **It keeps:** `up_menu`, `up_word` (the word that leads to a menu: its menu, and its place there)

| Piece | Line | What it does |
|---|---|---|
| `menu_up` | 11 | find the word that leads to menu m (its line says >NAME). 0 = there is none. |
| `face_word` | 22 | the face that the word i of menu m names, in the menu or further up. The words are the ones of the setting "Picture". |
| `face_here` | 40 | the face for the word you're on now. The pig needs its file: if that isn't on the disk, the eye stands in for it. |
| `face_ring` | 47 | does the ring (who talks to whom) stand around this face? It belongs to the eye; the other two have a setting. |

## `lantern/menu/menu.c`

the menu: lantern.txt, and how it's read

*It goes on in lantern/menu/place.c, lantern/menu/face.c.*

The menu: which words there are, what they do, and where their dots are

THE CONFIG FILE. Everything about Lantern stands in one text on the pendrive, lantern\lantern.txt: the menus, the words, what each word does, what the text box may run, and how everything looks (the lines with "set"). Its first lines explain how. Change it in any editor; Lantern reads it each time it opens. SETTINGS only changes the lines with "set" in this same file. If there is no such file, Lantern writes one, as it was made.

A new Lantern can bring new words. So that they reach you too, there is a line "made" with a number, worked out from all the words. While you haven't changed a word, the number fits, and the words of the new Lantern are used. As soon as you change one, all words are yours, and stay as they are.

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `give` and 5 more); `golem/files.c` (`exists`, `read_file`); `lantern/menu/rooms.c` (`rooms_cut`, `rooms_menu`)
- **Used by:** `lantern/sets/use.c` (`line_after`, `made_number`, `menu_file`, `word_here` and 1 more); `lantern/menu/peek.c` (`line_after`, `menu_find`, `menu_row`, `piece_of`); `lantern/start/act.c` (`auto_is_off`, `menu_file`, `menu_find`, `menu_load`); `lantern/box/find.c` (`line_after`, `piece_of`, `word_here`); `lantern/box/how.c` (`line_after`, `piece_of`, `word_here`); `lantern/sets/taken.c` (`line_after`, `piece_of`, `word_here`); `lantern/start/start.c` (`menu_count`, `menu_load`, `menu_row`); `lantern/menu/face.c` (`menu_find`, `menu_row`); `lantern/menu/rooms.c` (`menu_find`, `txt`); and 9 other scripts
- **On the pendrive:** `golem\auto-off`, `lantern\lantern.txt`
- **It keeps:** `menu_text` (the whole menu text); `row_word`, `row_does`, `row_says`, `row_face`; `trouble`; `words_yours` (1 = you changed the words); `fell_back` (1 = there is a file of yours, but it couldn't be used); `set_lines` (the file as it was read, for its lines with "set" (settings.c takes them from here))

| Piece | Line | What it does |
|---|---|---|
| `txt` | 20 | add one line to the menu that is being made. |
| `built_in_menu` | 23 | the menu that Lantern has in itself, as the text of lantern.txt. It's used when you have none, or when yours can't be read. |
| `menu_file` | 70 | where your own menu and settings lie. |
| `line_after` | 73 | the start of the next line. |
| `word_here` | 75 | does the line at p begin with this word? Then the answer is the place behind it, else 0. |
| `piece_of` | 85 | copy up to a / or the end of the line, without the spaces at the end. Gives the place behind the /. |
| `menu_find` | 95 | the number of the menu with this name (0, 1, 2 ...), or 99. |
| `auto_is_off` | 112 | did you switch auto off? (carapace/updates/auto.c leaves this note.) |
| `menu_row` | 114 | read the i-th word of menu number m into row_word, row_does, row_says and row_face. 0 = there's no such word. |
| `menu_count` | 133 | how many words this menu has. |
| `words_number` | 141 | a number worked out from all the lines with menu, word and bar: it's another one as soon as one letter is different. |
| `made_number` | 156 | for which version of the menu a lantern.txt was written. A smaller number means: the built-in one has changed since. |
| `menu_load` | 173 | your file, or the built-in one. If your file has a line Lantern doesn't understand, "trouble" says which; if there is no menu with a word in it at all, the built-in one is used. (Lines with "key" did something in Lantern 16 and older. |
| `menu_read` | 175 | read lantern.txt. If it's missing, broken or too big, the built-in menu comes instead, and Lantern says so. |

## `lantern/menu/peek.c`

what stands at the right: a look at the thing you're on

The log shows its last lines, health its last result, files what's on the pendrive. For all other words nothing stands there. (Another menu, the settings and the info showed their whole next page here before; but Enter shows it anyway, so it was twice the same. To have that back: set PEEK_AHEAD to 1.)

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `copy`, `get64`, `give` and 4 more); `golem/files.c` (`close`, `next_in`, `open`, `read_file`); `lantern/menu/menu.c` (`line_after`, `menu_find`, `menu_row`, `piece_of`); `lantern/menu/place.c` (`col_of`); `lantern/pages/info.c` (`info_line`)
- **Used by:** `lantern/pages/page.c` (`right_lines`, `right_wide`); `lantern/start/words.c` (`right_lines`, `right_wide`); `lantern/start/pages.c` (`peek_make`); `lantern/start/start.c` (`peek_make`)
- **On the pendrive:** `eye\health.txt`, `golem\log.txt`
- **It keeps:** `peek`

| Piece | Line | What it does |
|---|---|---|
| `peek_add` | 10 | add to the text at the right, as long as there is room. |
| `peek_pad` | 12 | fill up with spaces, so that what comes next stands in its own column. |
| `right_wide` | 15 | how many letters fit into the place at the right. It ends before the eye. |
| `right_lines` | 24 | how many lines the space at the right has. |
| `peek_menu` | 27 | the words of another menu, and what they're for. |
| `peek_files` | 35 | a look into FILES: first the folders, then the files, as many as fit. |
| `peek_log` | 53 | a look into LOG: its last lines. |
| `peek_health` | 67 | from the file that the command health wrote: tested/WHEN and health/VERDICT/PART/IN WORDS. |
| `peek_make` | 88 | is there something to show for the word you're on? Then it's in "peek". |

## `lantern/menu/place.c`

where the words of the menu are, and their dots

*It belongs to lantern/menu/menu.c, which says what all of it is about.*

- **In:** Lantern
- **It uses:** `lantern/look/fly.c` (`fly_start`, `form_dot`, `form_grain`, `form_start` and 1 more); `lantern/look/letters.c` (`glyph_half`, `letter_dot`, `letter_names`, `letter_of` and 1 more); `lantern/start/words.c` (`page_of`, `pages_`); `golem/tools.c` (`length`); `lantern/eye/gaze.c` (`gaze_place`); `lantern/look/glyph.c` (`glyph`); `lantern/look/light.c` (`shadow_words`); `lantern/look/pixels.c` (`text_over`); `lantern/look/sand.c` (`even`); and 3 other scripts
- **Used by:** `lantern/start/pages.c` (`menu_dots`, `menu_place`, `word_x`, `word_y` and 1 more); `lantern/start/wake.c` (`menu_dots`, `menu_place`, `words_move`); `lantern/start/words.c` (`col_of`, `word_x`, `word_y`); `lantern/start/point.c` (`big_room`, `word_y`); `lantern/start/start.c` (`menu_dots`, `menu_place`); `lantern/menu/peek.c` (`col_of`); `lantern/pages/spider.c` (`word_dots`); `lantern/pages/words.c` (`text_left`); `lantern/sets/board.c` (`word_small`); and 1 other scripts
- **It keeps:** `menu_now`, `on` (which menu, and which word of it you are on); `panel`, `line_on` (is a panel open ("on" is its page then)? And the line you're on); `menu_step`, `menu_top`, `menu_left`, `menu_wide`, `menu_items`; `look_choice`, `look_picture`; `pig_missing` (the pig should stand there, but its file isn't on the disk); `asleep` (the idle screen: the wind has taken the words); `gaze_on` (is the eye there now?); `ring_wide`, `ring_high` (the ring of points around the eye: so far to the side, and up and down); `picture_size`, `picture_x`, `picture_y` (how big (0 = none now), and its middle); `picture_left` (where it begins at the left (in cells): texts end before it); `peek_on` (1 = at the right is a text now); `right_col` (where it starts, in letters); `big_part` (how big the chosen word is, of 256: smaller if a word is very long); `word_from`

| Piece | Line | What it does |
|---|---|---|
| `item` | 13 | word i of what is open: it goes into row_word. 0 = there is none. |
| `item_count` | 20 | how many words stand on the screen now. |
| `text_left` | 42 | where the text of the menu begins, in letters. |
| `col_of` | 44 | which letter of a line stands at this cell? |
| `board` | 49 | is this SETTINGS, which has a layout of its own? |
| `big_room` | 51 | so much room the chosen word needs. |
| `menu_place` | 55 | work out where everything stands: how wide the words are, how far apart, and how big the picture at the right can be. |
| `word_x` | 100 | where a word begins, from the left. |
| `word_y` | 102 | how high a word stands. The chosen one is bigger, so those below it stand lower. |
| `word_part` | 111 | a big word, "big_part" of its full size: each dot asks the letter's picture what stands there. Its foot stays where it would be. |
| `word_dots` | 124 | one big word at x, y, as homes for grains. |
| `word_small` | 135 | a word that isn't chosen, in small letters of sand. |
| `word_middle` | 146 | a word in between: each dot of a letter is one and a third dots wide. For the page you're on, in SETTINGS. |
| `diamond_dots` | 158 | the small diamond in front of the word you are on. Its grains belong to "word" 200. |
| `menu_dots` | 173 | the homes of all words, and of the diamond. word_from: where the homes of each word begin in the list. |
| `words_move` | 191 | you went to another word. Only the words and the diamond move, quickly and without a hit; the picture stays. Each word keeps its own grains. The one that gets bigger takes some from the spare ones, the one that gets smaller gives some back. |

## `lantern/menu/rooms.c`

MANTLE OF LIES in the menu: your rooms, as words

Lantern's menu is a text (lantern/menu/menu.c). This writes a few more menus into it, each time Lantern opens, so nothing needs typing. The first is called ROOMS (that's the name in ">ROOMS"; if your own lantern.txt has a menu of that name, yours counts), and has four words (his, 26 Dec 2026):

```
  GO ON         back into the room that waits; or, after the PC was off, into the one you were in last
  SAVES         every room. A room is a save: its disk, what it may do, and its last moment belong together
  SHARED ROOM   a file for the room that waits: it finds it on its CD (mantle/drives/given.c)
  NEW ROOM      choose the system, then what it may do, then it starts
```

A word that could do nothing now isn't there: GO ON without any room that can go on, SAVES without a room.

Each room has a menu of its own: GO ON or START, THROW AWAY, PERMISSIONS, DELETE. And one for its permissions: Enter on such a word turns it round, in the room's file (mantle/walls/rights.c). Only one room can wait. If you choose another, a small menu asks first: save the one that waits, or throw it away? What the words do:

```
  @may 0 NAME     turn number 0 round (see right_name)      @may 9 NAME   the next step of memory      @may < NAME   of the disk's size
  @drop NAME      delete the room: its settings and its last moment, after a yes          @new DISK     make a room that starts from this disk
  mantle room go NAME, throw, give FILE: Mantle does it (mantle/making/go.c)
```

- **In:** Lantern
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 9 more); `mantle/walls/rights.c` (`may_default`, `may_file`, `may_good`, `may_good_name` and 7 more); `golem/files.c` (`close`, `delete`, `exists`, `next_in` and 1 more); `lantern/menu/menu.c` (`menu_find`, `txt`)
- **Used by:** `lantern/sets/change.c` (`right_is`, `right_memory`, `right_name`, `rooms_menu` and 1 more); `lantern/menu/menu.c` (`rooms_cut`, `rooms_menu`); `lantern/sets/more.c` (`right_name`, `rooms_no_disk`); `lantern/sets/use.c` (`rooms_cut`, `rooms_menu`); `lantern/sets/board.c` (`right_says`); `lantern/start/act.c` (`rooms_do`)
- **On the pendrive:** `2:\mantle\disks`, `2:\mantle\disks\browser.img`, `2:\mantle\saves`, `2:\mantle\shared`, `mantle\disks`, `mantle\disks\`, `mantle\disks\browser.img`, `mantle\saves`, `mantle\saves\`
- **It keeps:** `right_row`; `rooms_at` (where it begins in the menu's text. 0 = it isn't there); `rooms_inner`; `rooms_on`

| Piece | Line | What it does |
|---|---|---|
| `rooms_same` | 23 | is it this name? Big or small letters don't matter: a pendrive may give a short name back in big ones. |
| `rooms_note` | 30 | where the note of the room that waits is. 0 = none waits. (The desk is what Golem gave Lantern at its start.) |
| `rooms_waits` | 32 | the name of the room that waits. Empty: it has none. 0 = no room waits. |
| `rooms_last` | 39 | when was it? "to" gets the date in words. 0 = it has none. |
| `rooms_word` | 57 | one line of the menu text: the word, something behind it, what it does (in two pieces), and what stands under it. |
| `rooms_has` | 64 | does one of your rooms start from this disk? Then it's a save already, and no system for a new one. |
| `rooms_disks` | 75 | one word for each disk and each CD in this folder that a new room could start from. |
| `right_name` | 104 | what the file calls this right. |
| `right_word` | 121 | the big word for what a room may do. |
| `right_says` | 138 | the explanation beside it, for how it is now. |
| `right_is` | 178 | may the room do it, says its script? |
| `right_memory` | 193 | how many MB of memory the room gets. Nothing written: 64. |
| `memory_next` | 195 | the next step: 64, 128, 256, 512, 1024, and then 64 again. |
| `size_next` | 198 | the next step for the size of a new disk: 2, 4, 8, 16, 32, 64 GB, and then 2 again. |
| `rooms_no_disk` | 201 | is the room's own disk still to be made (the first name in its line "disk" that ends in .img)? Then its size can be chosen. |
| `right_at` | 215 | which right stands at place k? They stand on two pages, or the words would be too small to read: PERMISSIONS has what matters for every room (page 0), and MORE the rest (page 1). RIGHTS_ALL = there are no more. |
| `rooms_goes` | 224 | the command that goes into this room, without its name. (Golem looks at the first word, and fetches the small Linux or the UEFI if they aren't here yet.) |
| `rooms_enter` | 231 | the word that goes into this room: GO ON or START. If another one waits, it leads to the question first. |
| `rooms_first` | 247 | another room waits, and only one can. The question, as a menu with two words. |
| `rooms_rights` | 264 | a word for each right on this page, with how it is now. |
| `rooms_may` | 286 | the pages PERMISSIONS and MORE of a room. PERMISSIONS begins with START, so a new room is one key away from running. |
| `rooms_one` | 293 | the menu of one room. A locked room (one with "virus room yes", from before) only has the way out. |
| `rooms_cut` | 320 | take the menus of the rooms away again, so they can be made anew. |
| `saves_in` | 322 | is there a save (NAME.room, made with F5) in this folder? |
| `rooms_go_on` | 329 | the word GO ON: the room that waits; or, after the PC was off, the one with the newest last moment. |
| `rooms_shared` | 348 | SHARED ROOM: the files in mantle\shared, on both parts. Enter: the room that waits finds this one on its CD. |
| `rooms_menu` | 371 | build all of it from the files of the rooms, and the disks there are. |
| `may_menu` | 408 | the number of the page PERMISSIONS that belongs to this room. 99 = there's none. (MORE is the one behind it.) |
| `rooms_sorry` | 410 | say why it can't be done. 99 = stay in the menu where you are. |
| `rooms_new` | 413 | make a room for a system: its settings, with a free name, and careful: everything is off that isn't needed. "disk": linux, golem, a disk (.img), or a CD (.iso): then the room gets an empty disk of its own beside it. |
| `rooms_drop` | 445 | delete this room: its settings, and its last moment (first the list: without it the pages mean nothing). |
| `rooms_do` | 458 | do what a word of these menus stands for: a new room, take one away, or change one of its settings. |
