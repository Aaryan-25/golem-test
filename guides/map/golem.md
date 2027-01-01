# The map: `golem/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
7 scripts, 147 pieces.

## `golem/ears.c`

what talks to what, written down while it happens (for Where is my eye)

Every program has a copy of this script, but they all write into the same piece of memory, "the ears". Golem makes it once, and puts it on the firmware's list of things that everybody can find. The places where something happens (a file is read, a connection is opened, a program starts) call ear(...) with a few words. Nothing else in Golem has to know about it.

WHAT IS KEPT: when, who, what they did, with what, how many bytes, how many times. Never what is inside a file, never the token. WHAT IS NOT KEPT: only looking whether a file is there, and the names in a folder. That happens all the time and says nothing.

WHO ELSE SPEAKS HERE: drivers, about their part of the PC ("wifi joined hardware\\Wi-Fi": ear_part), and rooms, about what they do and whom they talk to (mantle/keeping/heard.c).

HOW LONG IT'S KEPT is a setting (SETTINGS, UPDATES, RECORD). As it came, there's no limit in time, only in size. With a limit, everything older is wiped (ears_tidy). Golem's timer asks for that every second, whatever program is open (golem/keeps/beat.c).

NOBODY COMES IN BETWEEN: a timer can interrupt anybody at any moment, and timers write and read here too. So whoever changes the list keeps the timers waiting for that moment (ears_hold, ears_free).

THE EARS: first a page about them, then the newest 4096 things that happened, each 128 bytes.

- **In:** Golem, Lantern, Needle, Eye, Spider, Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `ask`, `copy`, `fill` and 10 more)
- **Used by:** `lantern/eye/dial.c` (`ear_at`, `ear_now`, `ear_old`, `ear_outside` and 4 more); `eye/known/heard.c` (`ear_now`, `ear_old`, `ear_outside`, `ear_take` and 2 more); `golem/keeps/diary.c` (`ear_now`, `ear_old`, `ear_take`, `ears_tidy` and 2 more); `eye/code/room.c` (`ear_at`, `ear_changes`, `ears_forget`); `golem/files.c` (`ear_file`, `ear_text`, `ears_find`); `mantle/keeping/heard.c` (`ear`, `ear_as`, `ear_text`); `eye/known/owners.c` (`ear`, `ear_text`); `eye/pages/top.c` (`ear_now`, `second_of`); `golem/commands/run.c` (`ear`, `ear_as`); and 38 other scripts
- **It keeps:** `ears` (where they are. 0 = there are none, then nothing is written down); `ear_hush` (more than 0 = don't write anything down now); `ear_who` (who we are); `name_ears`

| Piece | Line | What it does |
|---|---|---|
| `ear_text` | 44 | at most "most" letters of a text, and a 0. |
| `ear_as` | 46 | from now on we write under this name. |
| `ears_find` | 50 | look for them on the firmware's list (each line of it: a name of 16 bytes, and a place). Whoever opened us left our name there. |
| `ears_start` | 57 | only Golem does this, once, at the start. |
| `ears_forget` | 69 | throw away what Eye remembers (EAR_ROOM), with all lists in it. How many lists there are stands at ROOM_LISTS, and they begin at ROOM_FIRST. (The rooms of an Eye before 26 were one piece of memory. They don't have this mark.) |
| `ear_now` | 79 | the time as one number: 20261223165504. |
| `ear_at` | 85 | where number i is. They go round: number 4096 is written over number 0. |
| `ear_changes` | 88 | was this one about changing a file? 0 = no 1 = yes 2 = yes, and it was a script. |
| `second_of` | 98 | that number as seconds, counted from long ago, to see how long ago something was, also over midnight and the end of a month. The year begins in March here, then the day that is sometimes missing is its last one; the months have 153 days in every five. |
| `ears_hold` | 107 | keep all timers waiting for a moment (the firmware's level 16; theirs is 8). |
| `ears_free` | 109 | the timers may come again. |
| `ear_old` | 111 | is something from this moment older than the limit? "now": in seconds. Without a limit nothing ever is. |
| `line_when` | 117 | the moment at the beginning of a line of the record (golem/keeps/diary.c), as the ears count it: only its digits. 0 = there's no date. |
| `ears_tidy` | 125 | wipe what is too old: who, what and when. The place stays empty (0 times), and says only one thing, which Eye needs to know whether its map still counts: 1 = some file was changed, 2 = one of the scripts was. |
| `ear_outside` | 138 | does this word mean that it went out to the internet? Golem's own words, and those of a room (the last four). |
| `ear` | 149 | write one thing down: "we did this, with that, so many bytes". If the same thing happened a moment ago, it isn't written |
| `ear_take` | 175 | a copy of number i, whole: no timer wipes it or moves it just then. 0 = it was wiped, because it was too old. |
| `ear_file` | 180 | the same for a file: its name is always written with \ between the folders. |
| `ear_part` | 185 | a driver says what its part of the PC did: ear_part("wifi", "joined", "Wi-Fi", 0). It stands under "hardware". |
| `ear_open` | 191 | we are going to open this program. It will find its name there. |

## `golem/files.c`

files on the pendrive

Open, read, write, rename, delete. Writing never leaves half a file behind.

- **In:** Golem, Lantern, Needle, Eye, Spider, Mantle, Danger
- **It uses:** `golem/tools.c` (`add`, `ask`, `copy`, `get16` and 12 more); `golem/ears.c` (`ear_file`, `ear_text`, `ears_find`)
- **Used by:** `golem/start.c` (`close`, `data_folder`, `delete`, `exists` and 8 more); `carapace/disk/stick.c` (`close`, `exists`, `next_in`, `open_in` and 7 more); `golem/filing/copy.c` (`close`, `delete`, `exists`, `make_folder` and 7 more); `golem/keeps/diary.c` (`close`, `delete`, `exists`, `get_info` and 6 more); `carapace/disk/install.c` (`close`, `exists`, `make_folder`, `on_disk` and 5 more); `carapace/github/get.c` (`close`, `delete`, `exists`, `get_info` and 5 more); `carapace/disk/files.c` (`close`, `get_info`, `next_in`, `open_in` and 4 more); `carapace/github/report.c` (`close`, `delete`, `exists`, `get_info` and 4 more); `carapace/updates/guides.c` (`close`, `delete`, `exists`, `get_info` and 4 more); and 139 other scripts
- **On the pendrive:** `2:\mantle\disks`, `extensions\`, `golem\settings.txt`, `golem\token`
- **It keeps:** `root` (the top folder of what Golem lives on); `root_pc` (the top folder of the place on the PC. 0 = there's only one place (golem/keeps/home.c finds it)); `file_size` (how big the last file read was); `name_loaded_image`; `name_file_system`; `name_file_info`; `me` (the firmware's note about this running program (which disk it came from, its message)); `route_plain` (the name as route saw it: plain, and in small letters); `name_way`; `root_two`, `two_looked` (the second part's top folder (0 = there is none), and whether we looked for it); `wide_name`; `pair_one`, `pair_other`, `pair_second` (the two halves; 1 = we are in the second one now); `pair_names` (which folder it is); `info`; and more

| Piece | Line | What it does |
|---|---|---|
| `wish_file` | 26 | the file with the settings that more than one program needs. |
| `wish` | 28 | the number behind a name in that file. |
| `part_top` | 45 | the top folder of a part that the firmware can read. It has to be closed again. 0 = it can't be opened. |
| `files_start` | 54 | open the pendrive. We ask in three steps: what do you know about this running program? Which file system did it come from? What is its top folder? From then on every file is opened starting at "root". 0 = it did not work. |
| `path_plain` | 70 | a name as Golem compares it: / becomes \, none at the beginning or end, and no detours. The firmware would follow "box\..\golem" to Golem's own folder, and take "golem." for "golem". So here each piece is looked at on its own: |
| `data_folder` | 88 | folders with things of yours or of the rooms. They hold no scripts, and look after themselves. |
| `route_has` | 94 | is this word (n letters of it) one of those in the row? The row has a space before and behind each. |
| `route_ends` | 100 | does a text end like that? |
| `row_programs` | 102 | the six programs. Each has a folder with its name. |
| `row_golems` | 104 | the folders that have nothing of yours in them. |
| `route` | 114 | where does this name belong? Scripts and programs are always the pendrive's, also in the folder extensions: whatever runs inside of Golem must never come from the PC, because a virus may have been there. |
| `way_of` | 150 | the firmware's description of the way to a drive. |
| `way_ends` | 153 | does the way end here? |
| `way_last` | 156 | a "way" is the firmware's list of steps to a device. Where does its last step begin? For a part of a disk, everything before that is the way to the disk itself. |
| `way_is_part` | 169 | is this step a part of a disk? (kind 4, 1: a piece of a disk. 42 bytes: +4 its number, +8 its first block, +16 how many, +24 its own long number, +40 2 = from a list of the new kind, GPT) |
| `two_find` | 174 | look for the pendrive's second part, once. The answer is its top folder, 0 = there's none. |
| `three_look` | 203 | is there a second pendrive now? If yes, open its top folder. |
| `three_open` | 224 | look; and if there's nothing, ask the firmware to look into everything that is plugged in (at a quick start it only wakes what it needs), and look once more. |
| `on_disk` | 233 | does Golem live on the disk inside this PC (since it was installed), or on a pendrive? The way to where it came from says so: if it leads over a USB socket (kind 3, 5), it's a pendrive. |
| `lives_on` | 245 | where your files are, in a word, for what is shown. |
| `files_end` | 252 | a program closes: give both parts back. |
| `open_in` | 265 | open a file or folder below this top folder. mode 1 = read, 3 = read and write, 3 with make = make it if it isn't there. The firmware wants names with two bytes per letter and with \ between folders, so the name is rewritten first. |
| `pair_of` | 284 | which pair is this open folder? PAIRS = none. |
| `open_both` | 286 | such a folder. When only one half can be opened, that one is all there is. |
| `route_trial` | 300 | the note about a program that is being tried: golem\trying is pendrive\golem\trying on the PC. |
| `route_open` | 302 | there are two places: find out which one is meant, and open it there. |
| `open` | 316 | a file or folder, wherever it belongs. mode, make and folder are the same as in open_in. |
| `close` | 331 | done with this file. (A folder that is in both places: with both halves.) |
| `exists` | 337 | is there a file or folder with this name? Just try to open it. |
| `make_folder` | 339 | make it, if it is not there yet. |
| `delete` | 341 | take a file away. 1 = it is gone. |
| `get_info` | 350 | get the note about an open file into "info". |
| `read_file` | 357 | the whole file into memory, with a 0 after it. 0 = it can't be read. Its size is left in file_size. |
| `wish_empty` | 380 | read that number out of the settings, without the ears noting it, and without losing file_size. |
| `lines_empty` | 386 | use that number. |
| `route_side` | 389 | on which side does this file lie, when there are two places? |
| `route_same` | 397 | would it still lie on the same side with this other name? |
| `rename` | 406 | only the name changes, inside the same folder. (When there are two places: a name that would belong into the other one isn't given. The file would seem to be gone.) |
| `write_safe` | 437 | never leaves half a file, and never none. The steps: 1. write the new text as NAME.new, and read it back to be sure 2. the old one becomes NAME.was 3. the new one becomes NAME 4. NAME.was goes The PC can lose its power between any two steps. |
| `write_file` | 464 | the same, and the ears hear it as one thing, not as all its steps. |
| `mend_one` | 475 | was the power cut while exactly this file was saved? Then NAME is gone, and NAME.was and NAME.new are both there. Only then: the new one becomes NAME (it was checked before the old one moved), and the old one goes. |
| `pair_shows` | 490 | this name was found in one half of a folder that is in both places. Does it belong to that half? What doesn't, isn't shown: it's another one with the same name, such as the scripts of a Golem that lives on the PC's disk. |
| `next_in` | 503 | go through a folder. Each call leaves the next name in "found"; 0 = no more. |
| `mend_own` | 523 | the same for everything in one folder: called when you look into it. After each one the folder is opened again, because its list has changed. (At most 50, so it always ends.) |

## `golem/play.c`

pressing keys by itself, for testing on the real laptop

A task can have a line like:   play lantern&lt;enter>&lt;wait 4>&lt;photo>&lt;down>&lt;enter>&lt;wait 2>&lt;photo> Golem, Needle and Lantern then get these keys as if you had pressed them, one after the other, and you see it all happen. A photo is a copy of the screen, sent to golem-reports afterwards. If you press any key yourself, it stops at once. It only works inside a task, and while it runs the token file can't be opened.

Letters are typed as they are. In &lt; > can be: enter esc up down left right tab back hold (Esc held down: Lantern over a room) pageup pagedown save (Ctrl+S), f1 to f12, ctrl and a letter, wait and a number of seconds (at most 1200), and photo. In a room also the room's own mouse: click (the left button), and move 10 -20 (so far to the right and down; below zero: back). Some boxes of Windows XP hear no key at all, only a click (26 Dec 2026).

THE NOTE where all of this is written down lies on the desk, so whichever program is open finds it ("play" in golem/tools.c is where it is, 0 = nothing is being played):

- **In:** Golem, Lantern, Needle, Eye, Spider, Mantle, Danger
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `get32`, `get64` and 6 more)
- **Used by:** `golem/open/round.c` (`play_over`, `play_wait`, `screen_copy`); `golem/screen.c` (`play_key`, `play_over`, `play_stopped`); `carapace/github/photo.c` (`screen_copy`); `drivers/board/measure.c` (`screen_copy`); `drivers/screen/crt.c` (`screen_copy`); `eye/start.c` (`play_over`); `lantern/start/act.c` (`play_over`); `lantern/start/start.c` (`play_over`); `mantle/view/screen.c` (`play_over`); and 8 other scripts
- **It keeps:** `play_x`, `play_y` (how far to move); `name_screen`; `token_shown`; `token_under` (the same, for the page that Lantern still shows while the next command works); `copy_wide`, `copy_high`

| Piece | Line | What it does |
|---|---|---|
| `play_far` | 21 | a number that may have a minus in front. "at" is where it begins in w, and then where it ended. |
| `play_over` | 30 | has the task pressed its last key? |
| `play_wait` | 32 | set the clock for the next key of the task. |
| `screen_copy` | 41 | the whole screen as the firmware has drawn it, 4 bytes for each dot. 0 = it can't be read. How wide and high it is, is left in copy_wide and copy_high. your token, or something else that is only yours (a network's name, your notes), is on the screen: |
| `play_photo` | 53 | copy the screen, and note where the copy is. Golem makes a PNG of it later, so the sand doesn't have to wait. |
| `play_key` | 63 | the next key, if it's time for it. 0 = not yet. When everything has been played it gives Esc again and again, so whatever is open closes. |
| `play_stopped` | 108 | you pressed a key yourself: that's the end of it. |

## `golem/screen.c`

the screen and the keys

Shows text, reads keys, and reads a whole line you type.

- **In:** Golem, Lantern, Needle, Eye, Spider, Mantle, Danger
- **It uses:** `golem/tools.c` (`add_number`, `ask`, `copy`, `fill` and 10 more); `golem/play.c` (`play_key`, `play_over`, `play_stopped`)
- **Used by:** `needle/commands.c` (`clear`, `color`, `key`, `page_begin` and 7 more); `carapace/updates/auto.c` (`cursor`, `cursor_row`, `key_within`, `page_begin` and 5 more); `golem/open/round.c` (`clear`, `color`, `page_begin`, `page_tell` and 5 more); `mantle/making/danger.c` (`color`, `key`, `page_begin`, `pause` and 5 more); `mantle/view/screen.c` (`clear`, `color`, `cursor`, `key_now` and 5 more); `drivers/keys/try.c` (`cursor`, `cursor_row`, `page_drop`, `pause` and 4 more); `drivers/power/nap.c` (`key_now`, `page_drop`, `pause`, `rest_now` and 4 more); `eye/start.c` (`call_other`, `color`, `key`, `key_now` and 4 more); `golem/open/lantern.c` (`clear`, `color`, `key_within`, `page_begin` and 4 more); and 143 other scripts
- **It keeps:** `screen`, `keys` (the firmware's lists for them); `columns`, `rows` (how many letters fit); `record` (when a task runs, everything shown is written here too); `record_length`; `lines_free`; `all_rows` (the lines the screen really has; "rows" is without the empty ones); `page_text`, `page_length`; `page_on` (1 = a page was begun and not ended yet (it can be gone already: see page_drop)); `page_silent` (1 = Eye is open underneath, and draws the whole screen: nobody may write on it); `page_stop` (where Lantern begins, while it is open underneath a command (0 = it isn't)); `page_face` (is Lantern black on white now? Then the one line of page_tell is too); `wide` (the firmware wants two bytes per letter); `quiet` (1 = show nothing (while "auto" only looks if there's something new)); `quiet_note` (the last line that wasn't shown: if something is wrong, it says what); and more

| Piece | Line | What it does |
|---|---|---|
| `call_other` | 27 | call the other program (Lantern, or Golem) at the place where it begins. |
| `cursor` | 34 | put the cursor at letter x of line y, both counted from 0. The next text appears there. |
| `cursor_row` | 36 | on which line is the cursor now? The firmware keeps that in a note, 16 bytes from its start. |
| `show_wide` | 40 | put the line that lies ready on the screen, and keep the bottom lines empty. |
| `show_n` | 58 | show n letters. Everything that ever appears on the screen comes through here, so this is the one place that - keeps quiet when "quiet" is on (it only remembers the last line), - writes along in "record" when a task runs, - puts it on the page instead, if ... |
| `show` | 94 | a whole text. |
| `show_number` | 96 | show a number, without anything around it. |
| `show_line` | 98 | show a text, and go to the next line. |
| `clear` | 100 | empty the screen. |
| `color` | 103 | which colours the next text gets (see NORMAL, BRIGHT, TURNED below). |
| `page_begin` | 109 | begin a page. |
| `page_drop` | 112 | a command that was writing onto Lantern's page needs the real screen now: stop Lantern's drawing, clear, and show what the page had so far. |
| `line_turn` | 120 | turn black and white round in one line of the screen, so many letters wide. The firmware can write white on pure black, but for black letters it has only a grey ground, and nothing here may be grey. So the line is written white on black first. |
| `page_tell` | 137 | while a page is being made: one line at the bottom, about what is going on. It isn't part of the page, and not of a report. |
| `page_end` | 148 | the page isn't needed any more. |
| `screen_start` | 152 | find the screen and the keys in the firmware's list, choose the text size where the most letters fit, and note how many that are. "rows" leaves out the empty lines at the bottom, so nothing else has to think of them. |
| `key_now` | 179 | is there a key waiting? The firmware gives two numbers: one for special keys (arrows, F2), one for letters. |
| `pause` | 189 | wait so many thousandths of a second. |
| `screen_join` | 191 | for Needle, which is opened while Golem already has the screen: take it as it is, and clear nothing. |
| `rest_now` | 208 | let the processor sleep until something happens. |
| `rest_end` | 216 | for the programs that Golem opens and closes: give that little memory back. |
| `ticker` | 220 | the firmware's own clock, the one that wakes the processor. ticker_each: how long from one tick to the next, in ten-millionths of a second. 0 = it doesn't say. (drivers/power/clock.c can make it finer.) |
| `ticker_each` | 222 | how long the firmware's clock lasts from one tick to the next, in ten-millionths of a second. 0 = it doesn't say. |
| `happened` | 224 | did this already happen (a key, a timer)? It only looks. |
| `key` | 226 | wait for a key. It looks first; if nothing is there, the processor sleeps until the next tick. |
| `key_within` | 240 | the same, but only wait this long (in thousandths of a second). 0 = no key came. The firmware's timer says when the time is over. |
| `read_line` | 263 | what you type, until Enter. "to" may have something in it already (when we come back to a half-typed line); it is shown first. For each key: |
| `prompt` | 286 | the word golem> in front of the line you type. |
| `yes` | 289 | ask for the word yes. |
| `show_pages` | 296 | show a long text one screen at a time. |
| `show_hex` | 315 | a number in hex, with this many digits. Chips and USB devices have their numbers written that way. |

## `golem/speed.c`

the processor's faster mode

The Dell's processor usually works at 1100 MHz, and can go up to 2400 for as long as it stays cool. The firmware leaves that off; a system like Windows switches it on. Here Golem does it, at every start: it asks the processor how fast it can go, and tells it to go there.

THE HEAT: every two seconds a tiny program (o_watch below) looks how hot the processor is, whatever is running. Above 85 C (a setting) it goes back to the usual speed, and below 70 C it's fast again. (By itself the processor would only slow down at 105 C.)

THE NET: the settings lie inside the processor. If it doesn't know a setting, or doesn't want the number, it doesn't say no: it stops what is running and calls the firmware's "something went wrong" program, and that is the end of everything until you hold the power button. So for the moment of the order we put our own program in that place (o_no): it only notes "it said no", and goes on behind the order. And there's a note on the pendrive, golem\speed-trying, while it tries: if the PC freezes in spite of all, the next start sees the note and leaves the speed alone.

"speed" says how it is, "speed off" and "speed on" switch it, and it stays that way (golem\speed-off).

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `ask`, `copy` and 11 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `golem/screen.c` (`pause`, `show`, `show_line`, `show_number`); `golem/seal/dice.c` (`do_order`, `orders_start`); `carapace/health/check.c` (`ticks`); `golem/ears.c` (`ear_part`)
- **Used by:** `drivers/power/nap.c` (`setting_read`, `speed_fast`, `speed_net`, `speed_slow`); `carapace/health/parts.c` (`speed_words`); `golem/commands/run.c` (`speed`); `golem/keeps/wishes.c` (`speed_heat`); `golem/start.c` (`speed_begin`)
- **On the pendrive:** `golem\speed-off`, `golem\speed-trying`
- **It keeps:** `o_see` (where is the list of what to do when something happens? Write it to rcx (sidt)); `o_no`; `o_write`; `o_read`; `o_watch`; `speed_orders`, `speed_notes`, `speed_timer` (where the orders are; the watcher's numbers and our list; its timer); `speed_on` (1 = the faster mode is on); `speed_why` (if not: why); `speed_usual` (its usual speed in MHz, found on the way); `speed_hottest`

| Piece | Line | What it does |
|---|---|---|
| `speed_net` | 61 | put the orders into memory that may be run, and make our own list: a copy of the usual one, only number 13 ("that's not allowed") leads to o_no. |
| `setting_read` | 79 | with the net. 1 = it went well, 0 = the processor said no. |
| `setting_write` | 86 | write one of the processor's own settings. If the processor refuses, our net catches that, and the answer is 0 instead of a frozen PC. |
| `speed_measure` | 95 | how fast does it really run, in MHz? Two counters inside: one counts at the usual speed, one at the real one. Let it work a moment, and compare. 0 = it has no such counters. |
| `speed_heat` | 110 | tell the watcher the two temperatures. It counts the other way round: how many degrees are left until the processor would protect itself (speed_hottest). 0 = the faster mode was never on, so there's no watcher. |
| `speed_not` | 116 | remember why the faster mode isn't on, for whoever asks with speed. |
| `speed_fast` | 118 | switch it on. Every step can say no; then everything stays as it was, and speed_why says why. |
| `speed_slow` | 163 | back to the usual speed, and the watcher rests. |
| `speed_note` | 175 | the note that lies there while the faster mode is switched on. |
| `speed_begin` | 178 | switch the faster mode on at the start. First a file says "trying": if the PC freezes now, the next start finds it and leaves the mode off. |
| `speed_words` | 192 | how it is, in one or two sentences. |
| `speed` | 207 | what happens when you type it. |

## `golem/start.c`

start-up, and the fallback

The PC always starts EFI\BOOT\BOOTX64.EFI: the first Golem, which update never touches. Then:

```
  1. If there's a golem\newest.efi, it writes a note, golem\trying, and hands over to it.
  2. The newest one takes the note away as soon as its screen works and its raw code is in order.
  3. So if the note is still there at the next start, the newest one never got that far. The note is then renamed
     golem\failed, and as long as that is there the one before it is started instead (the next update takes it away).
     If there is none before it, the first Golem goes on by itself.
```

If a new one freezes, the PC's own alarm clock restarts it after a minute, so you needn't even switch it off. You can also choose yourself: press any key in the first second. Nothing is written about that, and no cursor blinks: between the PC's own picture and Lantern the screen is only black (his words, 27 Dec 2026: "No terminal at the start").

- **In:** Golem
- **It uses:** `golem/files.c` (`close`, `data_folder`, `delete`, `exists` and 8 more); `golem/tools.c` (`add`, `alarm_clock`, `ask`, `copy` and 7 more); `golem/screen.c` (`key`, `key_now`, `pause`, `screen_start` and 2 more); `golem/code/programs.c` (`program`, `settle_code`, `start_program`, `whole`); `drivers/keys/keys.c` (`keys_start`, `keys_stroke`); `drivers/screen/crt.c` (`glass_tick`, `glass_wish`); `drivers/wifi/stay.c` (`stay_begin`, `stay_tick`); `golem/keeps/beat.c` (`beat`, `beat_begin`); `carapace/updates/auto.c` (`auto_begin`); and 16 other scripts
- **On the pendrive:** `golem\before.efi`, `golem\failed`, `golem\newest.efi`, `golem\trying`

| Piece | Line | What it does |
|---|---|---|
| `hand_over` | 14 | start another Golem from its file. It only comes back if that one couldn't start. |
| `choose` | 23 | you pressed a key at the start, so ask which Golem. |
| `mend_files` | 35 | was the power cut in the middle of saving? Then a file NAME.was was left behind (see write_safe in golem/files.c). If NAME is gone, bring it back: the new text if it's there (it was checked before the old one moved), or else the old one. |
| `mend_scripts` | 53 | the same for a folder with scripts, and for the folders in it. |
| `efi_main` | 69 | here everything begins. The firmware calls it with two things: its name for us, and its list of everything it can do. The steps: alarm clock on, screen, pendrive. Then: are we the first Golem? Then decide which one to start, and hand over. If not: |

## `golem/tools.c`

the small tools

Text, numbers, memory, the clock. Everything else is made with these. They ask the firmware through one function: ask.

- **In:** Golem, Lantern, Needle, Eye, Spider, Mantle, Danger
- **Used by:** `eye/start.c` (`add`, `add_number`, `alarm_clock`, `ask` and 12 more); `golem/files.c` (`add`, `ask`, `copy`, `get16` and 12 more); `carapace/disk/stick.c` (`add`, `alarm_clock`, `ask`, `copy` and 11 more); `golem/code/programs.c` (`add`, `add_date`, `add_number`, `ask` and 11 more); `golem/speed.c` (`add`, `add_number`, `ask`, `copy` and 11 more); `mantle/bios/bios.c` (`add`, `add_number`, `alarm_clock`, `copy` and 11 more); `mantle/drives/back.c` (`add`, `add_number`, `alarm_clock`, `ask` and 11 more); `carapace/disk/files.c` (`alarm_clock`, `ask`, `copy`, `get16` and 10 more); `carapace/disk/part.c` (`add`, `add_date`, `ask`, `copy` and 10 more); and 326 other scripts
- **It keeps:** `system_table` (the firmware's list of everything it offers, given to us at the start); `boot` (its "boot services": memory, starting programs, finding devices); `runtime` (its "runtime services": the clock, restart, power off); `self` (our own handle (the firmware's name for this running program)); `place`; `alarm_under`; `play` (keys are being pressed by a task (golem/play.c). 0 = no)

| Piece | Line | What it does |
|---|---|---|
| `get16` | 11 | read a number that lies in memory as 2, 4 or 8 bytes. The processor keeps the smallest part first, so the second byte counts 256 times as much as the first, and so on. The bigger ones are simply two smaller ones together. |
| `get32` | 13 | read four bytes. |
| `get64` | 15 | read eight bytes. |
| `put16` | 17 | the other way round: cut a number into bytes, and put them into memory. |
| `put32` | 19 | write four bytes. |
| `put64` | 21 | write eight bytes. |
| `ask` | 27 | call number "slot" of a list of the firmware's functions, with up to six things to go with it. |
| `copy` | 38 | n bytes from one place to another. Eight at a time, because the processor moves eight as quickly as one; what is left over at the end goes one by one. The two places may overlap: |
| `fill` | 50 | n bytes, all the same. Also eight at a time: the byte, eight times beside itself, is one big number. |
| `length` | 59 | how many letters a text has. |
| `same` | 61 | are these two texts equal? Walk along both as long as the letters agree. If both end there, they are. |
| `same_bytes` | 63 | the same question for n bytes, where a 0 is an ordinary byte and not the end. |
| `starts` | 71 | does this text begin with that one? |
| `bare_name` | 73 | a name in quotes, "my text.txt", without them. (Only if they stand around all of it.) It's changed where it lies. |
| `add` | 80 | put more text behind the text that is there. There must be room for it: nothing checks that here. |
| `letter_at` | 85 | the letter that begins here, as a number, and in "used" how many bytes it took. A byte that makes no sense counts as itself. |
| `letter_put` | 93 | the other way round. The answer: how many bytes it needs. |
| `add_number` | 107 | put a number behind a text, as digits. The last digit is what is left when you divide by 10. So the digits come out from right to left, and are written into a small row from its end. |
| `take` | 118 | ask the firmware for memory. It gives 8 bytes more than asked, all zeros, so a text always has its 0 at the end. 0 = there is none left. |
| `give` | 127 | hand memory back. Giving back "nothing" is allowed, so nobody has to check first. |
| `list_start` | 134 | an empty list for things of this many bytes. |
| `list_fit` | 138 | there has to be room for n things. If there isn't, take twice as much as before, and carry everything over. 1 = there is room. 0 = the PC has no memory left: what was there stays, and LIST_LOST counts it. Then say so: never lose anything silently. |
| `list_end` | 150 | give its memory back. It's an empty list again. |
| `lower` | 153 | a big letter becomes a small one, anything else stays. |
| `is_number` | 155 | is this letter a digit? |
| `hex_value` | 157 | the value of one hex digit. Hex counts to 16 with one sign: 0 to 9, then a (10) to f (15). |
| `add_date` | 159 | the date and time as 2026-12-23_0915-30. (The PC's own clock; Windows sets it to local time.) |
| `alarm_clock` | 173 | the PC has an alarm clock of its own. If nobody switches it off in time, it restarts the PC, even if Golem hangs. So it is set before anything risky, and switched off after it. 0 = off. alarm_under: |
