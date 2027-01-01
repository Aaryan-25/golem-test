# The map: `needle/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
2 scripts, 63 pieces.

## `needle/commands.c`

the screen where you type, and the start of Needle

Reads a line. Needle's own commands and your extensions are done here; everything else is passed on to Golem.

- **In:** Needle
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `bare_name`, `copy` and 10 more); `golem/screen.c` (`clear`, `color`, `key`, `page_begin` and 7 more); `golem/files.c` (`delete`, `files_end`, `files_start`); `needle/extensions/moments.c` (`ext_on`, `heads_end`, `heads_read`); `needle/extensions/live.c` (`live_end`, `live_watch`); `needle/extensions/run.c` (`ext_check`, `ext_run`); `needle/menu/place.c` (`menu_open`, `open_tabs`); `drivers/pointer/moves.c` (`pointer_end`); `needle/compiler/build.c` (`build`); and 5 other scripts
- **On the pendrive:** `needle\trying`
- **It keeps:** `desk`

| Piece | Line | What it does |
|---|---|---|
| `after_files` | 15 | was a command chosen in the menu while the files were open? Then it's done now, as if it had been typed. |
| `open_place` | 22 | open one of the four pages behind Ctrl+E. If a command was chosen there, it's shown, and done as if it had been typed. |
| `own_command` | 27 | is this line for Needle itself? Then do it. 0 = it's for Golem (also help, info and settings: one word leads to one page, wherever you type it). 1 = done. 2 = done, and there is a newer Needle now. |
| `for_lantern` | 74 | Lantern's search bar sent this line. Do it, and go back to Lantern. What build or an extension shows goes onto a page for Lantern; a text, the files and the menus need the whole screen, as always. 1 = done, and the desk says the rest. |
| `needle_says` | 95 | write on the desk what we want from Golem, and tidy up. (Memory and files that we don't give back would be lost each time Needle closes, and it closes often.) The firmware goes back to Golem when efi_main ends. |
| `efi_main` | 106 | here Needle begins, each time it is opened. First: is there really a desk? If somebody starts needle.efi by itself, there is none, and it stops at once. Then: a line, and either do it or pass it on. |

## `needle/extend.c`

what Needle and its extensions have in common

scripts: golem/tools.c golem/play.c golem/screen.c golem/ears.c golem/files.c

An extension is a small program that Needle opens. It gets a copy of this script and of those named above, and can use everything in them. If it needs more, it has a line like that too (needle/extensions/build.c). There are two kinds, and one script may be both:

```
  a command             void extension(u8 *words)            runs when you ask for it, and is gone again
  one that stays        void touch(u64 when, u64 what)       is there as long as a text is open. Needle calls it at the moments that
                                                             its first lines name behind "touches:" (see needle/extensions/keys.c)
```

- **In:** Needle
- **It uses:** `golem/tools.c` (`ask`, `copy`, `get32`, `get64` and 9 more); `golem/files.c` (`files_end`, `files_start`, `read_file`); `golem/screen.c` (`rest_end`, `screen_join`)
- **Used by:** `needle/editor/edit.c` (`line_end`, `line_start`, `number_in`, `put_short` and 1 more); `needle/editor/draw.c` (`line_end`, `line_start`, `note_write`, `put_short`); `needle/extensions/live.c` (`line_end`, `put_short`, `same_path`); `needle/extensions/run.c` (`note_read`, `note_write`, `put_short`); `needle/editor/lines.c` (`line_end`, `line_start`); `needle/extensions/turns.c` (`note_write`, `put_short`); `needle/files/orders.c` (`put_short`, `same_path`); `needle/files/shelf.c` (`put_short`, `same_path`); `needle/guide/about.c` (`number_in`, `put_short`); and 10 other scripts
- **On the pendrive:** `extensions\places.txt`
- **It keeps:** `text`, `text_length`, `text_room` (the open text: where it is, how long, and how long it may become); `at` (where the cursor is in it (0 = at the very start)); `editing` (1 = there is an open text, 0 = the extension was started from the command screen); `note`; `setting_now`

| Piece | Line | What it does |
|---|---|---|
| `note_write` | 64 | put where the text lies, how long it is and where you are onto the note that Needle and the extension share. |
| `note_read` | 70 | take the same from the note, because the other side may have changed it. |
| `line_start` | 77 | from a place in the text, go back to the start of its line, or on to its end. |
| `line_end` | 79 | where the line ends that p stands in. |
| `put_short` | 82 | copy a text, but never more than so many letters. |
| `change_text` | 90 | at "place", take "remove" letters away, and put n letters of t there. The cursor moves along. 0 = there's no room. Always change the text with this one (or put_in_text): |
| `put_in_text` | 103 | put a text in at the cursor, as if you had typed it. |
| `change_at` | 107 | at which place the text was changed. |
| `change_old` | 109 | what stood there before the change. |
| `change_old_size` | 111 | how many letters that were. |
| `change_new_size` | 113 | how many letters stand there now. |
| `change_by` | 115 | which extension did it ("needle" = you typed it) |
| `mark` | 119 | show the letters from one place up to another turned round, dark on light ("touches: mark"). mark(0, 0) = nothing any more. |
| `peek` | 122 | while a question for one key is open, show another text instead of the open one, from this place on. Nothing is changed by it. |
| `file_name` | 128 | the open file |
| `is_changed` | 130 | is there something that isn't saved yet? 1 = yes. |
| `saved` | 132 | say that the text is saved, so nobody asks when you leave. |
| `before` | 134 | is it called before the thing happens (or after it)? |
| `hold_keys` | 137 | 1 = from now on every key comes to you first. 0 = that's over. |
| `skip` | 139 | Needle itself shouldn't do its own part this time: the extension did it. |
| `tell` | 141 | a few words on the bottom line |
| `margin` | 143 | what stands in front of this line, such as its number. |
| `bar` | 145 | add something to the line at the bottom. |
| `please_save` | 149 | ask Needle to save this text. |
| `please_leave` | 151 | ask Needle to close the text, as with Esc. |
| `ask_words` | 153 | ask you for some words. The answer comes later, with the moment WHEN_ANSWER. |
| `ask_key` | 155 | ask you for one key. |
| `ask_list` | 159 | a list to choose from, one row for each line of t. You can type to search in it. The answer is the number of the row (0 = none). t has to stay in memory until the answer has come. |
| `please_go` | 165 | leave this text (it asks if it isn't saved), and open that one, at this line (0 = where it opens by itself). If it's this same text, only the cursor goes there. |
| `please_build` | 170 | ask Needle to build the script that is open. |
| `please_try` | 173 | is the open text an extension that is switched on? Then build it and run it, without showing anything. What it said comes with WHEN_ANSWER, in tried() (what = 1). The text is only there until you come back, so copy it. |
| `tried` | 175 | what came out of trying a script (live). |
| `press` | 177 | press these keys, one after the other, as if you did it (numbers, as in golem/screen.c). |
| `paint` | 179 | how letter number i of this line is to look: plain, bold, dim or marked. |
| `panel` | 181 | this row of the strip beside the text. |
| `how_wide` | 183 | how many letters wide that strip should be. |
| `redraw` | 185 | draw everything again: something in a panel changed |
| `marked` | 187 | 1 = some letters are marked now |
| `marked_from` | 189 | which letters are marked: from here ... |
| `marked_to` | 191 | which letters are marked: ... up to there. |
| `draw_again` | 193 | draw the line with this place in it once more (what stands to the left of it has changed). |
| `lines_shown` | 195 | how many lines of the screen the text has |
| `only_text` | 201 | show nothing but the text. |
| `narrow` | 203 | make the text itself narrower (writing). |
| `wrap` | 205 | what to do with long lines: 0 nothing, 1 break between words, 2 break anywhere. |
| `hide` | 207 | which pieces of the text aren't shown (fold): a list of beginnings and ends. |
| `answer` | 209 | the words you gave as an answer. |
| `setting` | 213 | what one of its settings is now. They lie in the note's text as lines NAME = VALUE. |
| `setting_is` | 227 | does this setting have that value? |
| `number_in` | 229 | the number at the beginning of a text. |
| `setting_number` | 231 | a setting that is a number. |
| `recent_file` | 236 | the file with that list. |
| `same_path` | 238 | the same file? Capitals don't matter, and / is the same as \. |
| `recent` | 246 | the text you had open so many texts ago. 0 = there's none. |
| `extension_begin` | 264 | find the screen, the files and the note; and at the end, tidy up. (Needle adds the few lines that call them: see "the ends" in needle/extensions/build.c.) |
| `extension_words` | 275 | what you typed behind the extension's command. |
| `extension_end` | 277 | give everything back that the extension took from the firmware. The page it wrote goes back to Needle. |
