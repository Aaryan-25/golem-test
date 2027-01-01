# The map: `carapace/github/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
6 scripts, 64 pieces.

## `carapace/github/get.c`

mantle get: big disks for Mantle's rooms, from GitHub

```
  mantle get            which disks are there?
  mantle get ubuntu     bring this one: onto the second part (2:\mantle\disks) if there is one, or else into mantle\disks, if there's room
  mantle browser        the word BROWSER in Lantern: bring the disk "browser", if it isn't here yet, and start a room from it
```

GitHub sends a file in one go, and the memory for its answers has 4 MB. So a disk lies there in pieces of 3 MB, on a branch of its own called "disks" (builder/pieces.sh makes them):

```
  disks/ubuntu/list.txt       its name (ubuntu.img), its size in bytes, the number of pieces, and then a line for each piece: its fingerprint (SHA-256). "zeros" behind it: there's nothing
                              but zeros in it, so it isn't on GitHub at all
  disks/ubuntu/00, 01, ...    the pieces
```

They are put together in ubuntu.img.part. Each one is checked when it comes, and once more when it has been read back from the pendrive. Only when all are there it gets its real name, so there's never half a disk called ubuntu.img. If something stops it (the phone, the power, Esc), the next mantle get ubuntu looks at what is there already, and only brings the rest.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `ask` and 10 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 5 more); `golem/screen.c` (`key_now`, `page_tell`, `show`, `show_line` and 1 more); `carapace/github/github.c` (`github`, `golem_repo`, `token_letter`); `golem/ears.c` (`ear_file`); `golem/seal/prints.c` (`sha256`)
- **Used by:** `golem/open/mantle.c` (`browser_ready`, `disk_get`)
- **On the pendrive:** `mantle\disks`, `mantle\disks\`, `mantle\rooms`, `mantle\rooms\browser.txt`

| Piece | Line | What it does |
|---|---|---|
| `get_good` | 18 | may this be the name of a file? It comes from GitHub, or from you, and must not lead to another folder. |
| `get_line` | 26 | the next line of a text (at most 99 letters of it) into "to". The answer: where the one after it begins. |
| `get_count` | 33 | a line that is a number, and nothing else. 0 = it isn't. |
| `get_right` | 43 | do these bytes have the fingerprint that this line begins with? |
| `get_place` | 51 | the name of this disk's file: on the second part (two = 1), or on Golem's own. |
| `get_room` | 59 | how many bytes are free there? |
| `get_size` | 67 | how many bytes a file has. 0 = it isn't there. |
| `get_read` | 78 | one piece, at its place in the open file. |
| `get_write` | 90 | write one piece at its own place in a big file. In bites of 64 KB, because the firmware is slow or fails with bigger ones. 1 = all of it is on the disk. |
| `get_far` | 104 | how far it is: on the screen a number now and then, and on Lantern's picture one line at the bottom. |
| `get_pieces` | 116 | bring all pieces that aren't there yet into the open file f. have = how long it was. 0 = all is well, or else what isn't. |
| `get_names` | 156 | which disks are there on GitHub? |
| `disk_get` | 174 | bring this disk. Without a name: which ones are there? |
| `browser_disk` | 237 | is the browser's disk on the pendrive, on its second part or on Golem's? |
| `browser_ready` | 244 | is all there for the room with the browser: its disk, and the script with its settings? What is missing is fetched or written. 1 = the room can start. |

## `carapace/github/github.c`

talking to GitHub

With the phone plugged in, everything goes to and from your private repos on GitHub. Without it, the same three folders on the pendrive are used, and you carry the files. Either way they pass through these folders, so you can always look:

```
  tasks\NAME.txt     a task Claude wrote: one Golem command on each line   (GitHub: golem-reports, folder golem6/tasks)
  reports\NAME.txt   what happened                                          (GitHub: golem-reports, folder golem6)
  update\golem.efi   a newer Golem                                          (GitHub: golem6, branch "ready")
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 10 more); `golem/screen.c` (`key_within`, `show`, `show_line`, `show_number`); `golem/seal/talk.c` (`tls_close`, `tls_open`, `tls_read`, `tls_write`); `golem/files.c` (`exists`, `read_file`, `write_file`); `carapace/github/key.c` (`token_open`); `golem/ears.c` (`ear`); `golem/online/online.c` (`go_online`); `golem/online/way.c` (`way_out`)
- **Used by:** `golem/open/mantle.c` (`github`, `golem_repo`, `token_forget`, `token_prints`); `carapace/github/get.c` (`github`, `golem_repo`, `token_letter`); `carapace/disk/stick.c` (`need_token`, `token_forget`); `carapace/github/report.c` (`send_file`, `token_letter`); `carapace/github/task.c` (`github`, `reports_repo`); `carapace/updates/guides.c` (`github`, `golem_repo`); `carapace/updates/update.c` (`github`, `golem_repo`); `drivers/blue/chip.c` (`github`, `golem_repo`); `drivers/wifi/chip.c` (`github`, `golem_repo`); and 3 other scripts
- **On the pendrive:** `token.txt`
- **It keeps:** `token`; `token_wrong` (GitHub refused the one in token.txt: ask for a new one); `answer`, `answer_size` (what GitHub sent back); `status` (its verdict: 200 good, 201 made, 404 not there (or not for you) )

| Piece | Line | What it does |
|---|---|---|
| `github_name` | 11 | where everything is on GitHub. |
| `golem_repo` | 13 | where Golem's own code lies on GitHub: updates come from here. |
| `reports_repo` | 15 | where reports and photos go, and where tasks come from. Another repo, so that a report can never touch the code. |
| `token_letter` | 20 | may this letter be in a token? |
| `need_token` | 29 | get the token ready in "token". Read it from token.txt, and leave out everything that cannot belong to a token (an empty line, a space). If there is none, or GitHub refused it, ask you, and keep it in token.txt. 1 = there is one now. |
| `header` | 63 | find a line like "Content-Length: 12" in the top part of an answer; gives the place after the colon, or 0. |
| `token_forget` | 77 | the token shouldn't be in memory now. The next time it's needed, need_token reads it again. (Only if it can: a token that was typed, and couldn't be kept on the pendrive, stays until the task is done, or its report couldn't be sent.) |
| `token_print` | 90 | the fingerprint of one piece of 8 letters, with the number that is mixed in. |
| `token_prints` | 97 | fingerprints of every eight letters of your token. A room's letters are compared with these, so the token itself needn't lie where a room's door can read it. |
| `github_heard` | 109 | tell the ears what went over the line: api.github.com/golem6/fingerprint.txt (never the token). |
| `github_once` | 119 | one question. way "GET" or "PUT". 1 = a whole answer came (status says what they think of it). |
| `github` | 183 | the same, but it goes online first if needed, tries again once, and explains what's wrong. 1 = they said yes. |
| `base64` | 213 | any bytes as plain letters, three bytes to four letters. GitHub wants files that way. |
| `send_file` | 227 | put a file into golem-reports: in base64, inside a small note. |

## `carapace/github/key.c`

the token on a pendrive of Golem's own: locked with your password

(The script isn't called token: a file whose name begins like that is never shown or copied.) On such a pendrive (golem/keeps/home.c) the token lies only locked: golem\token-locked.bin (golem/seal/password.c). His answers, 26 Dec 2026:

```
  - The password is asked for only when you want something from GitHub: update, task, report, auto on. Nothing goes there by itself, unless you typed auto on.
  - It's asked for once. Then the token stays in memory until the next restart.
  - When a room opens, the token is wiped, and GitHub stays closed until Golem starts anew. Whoever broke out of a room could be watching the keys, so the password isn't asked for again.
  - The Wi-Fi password isn't locked: the PC joins by itself, as always.
```

Everywhere else (Golem on a PC's disk) the token lies in token.txt as before.

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `fill`, `give`, `length` and 1 more); `golem/files.c` (`delete`, `exists`, `read_file`, `write_file`); `golem/screen.c` (`key_within`, `page_drop`, `show`, `show_line`); `golem/keeps/home.c` (`stick_locked`, `stick_says`); `golem/seal/password.c` (`lock`, `unlock`); `carapace/github/github.c` (`token_letter`)
- **Used by:** `carapace/disk/stick.c` (`token_file`, `token_locked`); `carapace/github/github.c` (`token_open`); `carapace/updates/auto.c` (`token_open`); `golem/commands/run.c` (`token_command`); `golem/open/mantle.c` (`token_room`)
- **On the pendrive:** `golem\token-locked.bin`, `token.txt`
- **It keeps:** `token_shut` (1 = a room was opened since the start: GitHub is closed); `token_auto` (1 = you typed auto on: it may look by itself while the token is open)

| Piece | Line | What it does |
|---|---|---|
| `token_file` | 16 | where it lies, locked. |
| `token_nobody` | 18 | can't anybody answer now? (It looks by itself, or a task runs, or Eye covers the screen.) |
| `token_word` | 20 | ask for a line that nobody may see: a star for each letter. 1 = you typed something and Enter. |
| `token_choose` | 33 | choose a new password: twice the same. 1 = it's in "to". |
| `token_locked` | 46 | lock this token with a new password that you choose, into "to". The answer: how long it is. 0 = not now. |
| `token_keep` | 54 | the same, and write it onto the pendrive. 1 = it's there. |
| `token_clean` | 62 | leave out what can't belong to a token (an empty line, a space). The answer: how long it is then. |
| `token_new` | 68 | a new one, typed by you. It counts from now on, and is locked onto the pendrive. |
| `token_open` | 75 | get the token ready: ask for the password. 1 = it's in "token". |
| `token_room` | 106 | a room is about to open. Nothing of the token stays in memory, and nothing more goes to GitHub until a restart. |
| `token_command` | 112 | the command token. |

## `carapace/github/photo.c`

a picture of the screen

Goes with every report, so it shows what you see.

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `give`, `take`); `golem/online/way.c` (`put_big32`); `golem/play.c` (`screen_copy`)
- **Used by:** `carapace/github/report.c` (`take_photo`); `drivers/screen/crt.c` (`make_png_of`); `golem/open/round.c` (`make_png`)
- **It keeps:** `png`, `png_size`, `png_bits`, `png_count`; `png_from`

| Piece | Line | What it does |
|---|---|---|
| `png_byte` | 8 | one whole byte. |
| `png_put` | 9 | a few bits. They are collected in png_bits until there are 8, then a byte is written. |
| `png_code` | 17 | the same, but turned round: this picture kind wants its code words that way. highest bit first |
| `png_letter` | 22 | the common ones get short code words and the rare ones longer ones, by a table that is fixed for every PNG. |
| `png_again` | 32 | "the one before, n times more". A picture of text is mostly the same dot over and over, so this saves nearly everything. |
| `png_begin` | 44 | a PNG is a row of parts. Each has its size in front, its name, the content, and a check sum. |
| `png_end` | 45 | a PNG is a row of parts. Each has its size in front, its name, the content, and a check sum. |
| `make_png_of` | 56 | a copy of a screen (w by h dots) as a PNG in "png", with so many bits for each dot: 2 = four shades of grey, 4 = sixteen (for the CRT). The copy is given back. 0 = not enough memory. |
| `make_png` | 90 | the usual one, with four shades. |
| `take_photo` | 93 | the screen as it is now, as a PNG in "png". 0 = there's no picture to take. |

## `carapace/github/report.c`

report: say what happened

To GitHub if there is internet, and always to the pendrive.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `copy` and 7 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 4 more); `golem/screen.c` (`pause`, `show`, `show_line`); `carapace/github/github.c` (`send_file`, `token_letter`); `carapace/github/photo.c` (`take_photo`); `carapace/github/task.c` (`write_log`); `golem/online/way.c` (`way_out`)
- **Used by:** `carapace/updates/auto.c` (`unsent_send`, `write_report`); `golem/commands/run.c` (`is_token`, `report`); `carapace/github/task.c` (`write_report`); `carapace/health/health.c` (`write_report`); `golem/open/lantern.c` (`report`); `golem/open/program.c` (`write_report`)
- **On the pendrive:** `golem\unsent.txt`, `reports\`
- **It keeps:** `report_sent` (did the last one reach GitHub?)

| Piece | Line | What it does |
|---|---|---|
| `unsent_file` | 8 | the file with the names of reports that wait. |
| `unsent_add` | 10 | remember the name of a report that couldn't be sent, so that it goes out the next time there is internet. |
| `unsent_send` | 22 | five at a time. What still can't be sent stays on the list; a file that isn't there any more comes off it. |
| `token_stars` | 65 | the last gate before something leaves. The file token.txt itself can't get into a report, but its words can lie somewhere else too: in a note you pasted it into, or in a copy with another name. |
| `write_report` | 82 | make a report and send it. "about" is its title. It is always written to the pendrive first: if the internet is away, nothing is lost. Then it goes to GitHub, and a photo of the screen after it. |
| `is_token` | 111 | is this the file with your token? |
| `report` | 121 | the command: send words, or a file, to GitHub, with a photo of the screen. |

## `carapace/github/task.c`

task: run what Claude wrote, and send back what happened

A task is a text file with one Golem command on each line. Each task runs once.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `alarm_clock`, `copy` and 7 more); `golem/files.c` (`close`, `exists`, `next_in`, `open` and 2 more); `golem/screen.c` (`show`, `show_line`, `show_pages`); `carapace/github/github.c` (`github`, `reports_repo`); `carapace/github/report.c` (`write_report`); `golem/commands/look.c` (`stop`); `golem/commands/run.c` (`run`); `golem/open/page.c` (`page_yes`)
- **Used by:** `carapace/updates/auto.c` (`fetch_tasks`, `next_task`, `run_task`, `write_log`); `golem/commands/run.c` (`show_log`, `task`); `carapace/github/report.c` (`write_log`); `carapace/updates/guides.c` (`write_log`); `carapace/updates/old.c` (`write_log`); `carapace/updates/update.c` (`write_log`); `drivers/blue/headset.c` (`write_log`); `drivers/wifi/stay.c` (`write_log`); `golem/open/program.c` (`write_log`)
- **On the pendrive:** `golem\done.txt`, `golem\log.txt`, `tasks\`
- **It keeps:** `task_names`; `stop_after` (a task said restart or off: do that when its report is sent)

| Piece | Line | What it does |
|---|---|---|
| `was_done` | 8 | is this name one of the lines in golem\done.txt? |
| `fetch_tasks` | 21 | bring the waiting tasks from GitHub into the tasks folder. |
| `write_log` | 56 | put one line behind the others, with the date. When the log gets longer than 6000 letters, the oldest lines go. |
| `show_log` | 69 | walk back from the end, counting lines, and show from there on. |
| `next_task` | 77 | the oldest one that hasn't run yet (their names start with the date). Its name goes into "first". 0 = none. |
| `run_task` | 94 | show it, ask (if "asking"), run it line by line, and report. Everything shown is recorded, and becomes the report. |
| `task` | 140 | what happens when you type it. Fetch what is waiting on GitHub, take the oldest one, show it, and run it if you say yes. |
