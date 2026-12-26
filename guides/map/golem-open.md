# The map: `golem/open/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
6 scripts, 32 pieces.

## `golem/open/lantern.c`

Lantern is open: what it asks for

*It belongs to golem/open/program.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/screen.c` (`clear`, `color`, `key_within`, `page_begin` and 4 more); `golem/tools.c` (`copy`, `get64`, `give`, `length` and 3 more); `golem/open/page.c` (`online_down`, `page_down`, `page_keep`, `page_new` and 1 more); `golem/open/program.c` (`open_program`, `tell_about`); `carapace/github/report.c` (`report`); `carapace/updates/auto.c` (`auto_now`); `drivers/power/battery.c` (`battery_warn`); `drivers/wifi/pick.c` (`wifi_fits_kept`); `golem/code/programs.c` (`my_entry`); and 5 other scripts
- **Used by:** `golem/open/round.c` (`lantern_round`, `looked_for`); `golem/start.c` (`lantern_asks`)
- **On the pendrive:** `golem\auto-off`
- **It keeps:** `looks` (how many times it looked since your last key); `idle_wait` (how long to wait for a key before looking on GitHub)

| Piece | Line | What it does |
|---|---|---|
| `looked_for` | 5 | how long nobody typed, after so many looks: the first 30 come quickly, the others seldom. |
| `lantern_asks` | 11 | Lantern is open, and calls us: do the line on the desk (what = 1), or look on GitHub (2). Meanwhile the firmware's timer lets Lantern draw, so the sand goes on. The answer, added up: 1 = done, 2 = the plain screen was used, 4 = Lantern has to close now: |
| `lantern_round` | 39 | open Lantern, and do what it wants, until you leave it. What a command shows, Lantern shows on a page. |

## `golem/open/mantle.c`

Mantle: what it needs, and what Golem carries for it

*It belongs to golem/open/program.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `copy`, `fill`, `get64` and 6 more); `carapace/github/github.c` (`github`, `golem_repo`, `token_forget`, `token_prints`); `golem/files.c` (`exists`, `read_file`, `write_file`); `carapace/github/get.c` (`browser_ready`, `disk_get`); `drivers/sound/sound.c` (`sound_hum`, `sound_hum_end`); `golem/code/programs.c` (`fingerprint`, `my_entry`); `golem/online/packets.c` (`next_packet`, `send_ethernet`); `golem/screen.c` (`show`, `show_line`); `carapace/github/key.c` (`token_room`); and 4 other scripts
- **Used by:** `golem/commands/run.c` (`mantle_open`); `golem/keeps/pulled.c` (`mantle_open`); `golem/start.c` (`carry_packets`)
- **On the pendrive:** `mantle\found.txt`, `mantle\linux.bin`, `mantle\ovmf.fd`, `mantle\rooms\`
- **It keeps:** `linux_seen` (1 = it was looked at, or fetched, since the start)

| Piece | Line | What it does |
|---|---|---|
| `linux_mark` | 8 | the fingerprint of the small Linux that belongs to this Golem. |
| `linux_right` | 10 | is this file our Linux for the rooms, whole and in the version we know? |
| `linux_here` | 15 | is it on the pendrive (mantle\linux.bin)? If not, get it from GitHub: 3 MB, once. (mantle/making/linux.c says what it is.) An older one is exchanged: the first ones had no driver for the network card. |
| `room_has_linux` | 33 | "start NAME": do the settings of this room say that it starts from the disk "linux"? (mantle/walls/may.c reads them properly; this is only to have Linux there in time.) |
| `uefi_here` | 43 | the same for the UEFI of the rooms (mantle\ovmf.fd, 3.5 MB; mantle/making/uefi.c says what it is). |
| `carry_now` | 72 | Mantle's door to the internet (mantle/web/log.c) asks for one of a few things. Golem keeps the phone and the Wi-Fi in its own hands, and Mantle never sees a password or the token. n is Mantle's note: 0 what 1 = are we online? If not, try. The answer: |
| `carry_packets` | 101 | the same. Meanwhile the timer of drivers/wifi/stay.c keeps its hands off the chip. |
| `room_opens` | 104 | may a room run with these words? Only the ones here just show or change something. What isn't here counts as a room. |
| `mantle_open` | 114 | open Mantle (Mantle of Lies: rooms) with the words behind the command. It works, closes, and you're back. In a task, what it said goes into the report. |

## `golem/open/others.c`

Eye and Spider are open

*It belongs to golem/open/program.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/open/program.c` (`open_program`, `tell_about`); `golem/screen.c` (`clear`, `show_line`); `carapace/updates/auto.c` (`auto_now`); `golem/code/programs.c` (`my_entry`); `golem/commands/run.c` (`run`); `golem/files.c` (`exists`); `golem/keeps/diary.c` (`diary_sometimes`); `golem/keeps/pulled.c` (`pulled`); `golem/keeps/wishes.c` (`wishes_read`); and 1 other scripts
- **Used by:** `golem/open/round.c` (`eye_round`, `spider_round`); `golem/start.c` (`eye_asks`)
- **On the pendrive:** `golem\auto-off`

| Piece | Line | What it does |
|---|---|---|
| `eye_asks` | 8 | Eye is open, and nobody typed for a while: look on GitHub now. Eye stays open, and the firmware's timer lets it draw (busy_draw, eye/start.c): what Golem does here flies through its ring at the same moment. |
| `eye_round` | 21 | open Eye (Where is my eye), and do what it wants, until you leave it. Then you're back where you came from. |
| `spider_round` | 45 | open Spider, until you leave it. Then you're back where you came from. |

## `golem/open/page.c`

what a command shows, on a page of Lantern

*It belongs to golem/open/program.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/screen.c` (`call_other`, `page_end`, `show_line`, `yes`); `golem/tools.c` (`give`, `put64`); `golem/online/online.c` (`net_tell`); `golem/online/usb.c` (`phone_there`); `golem/open/program.c` (`open_program`)
- **Used by:** `golem/open/lantern.c` (`online_down`, `page_down`, `page_keep`, `page_new` and 1 more); `golem/open/round.c` (`page_forget`, `page_keep`, `page_title`); `carapace/github/task.c` (`page_yes`); `carapace/updates/update.c` (`page_yes`); `drivers/wifi/pick.c` (`page_yes`)
- **It keeps:** `kept_page`, `kept_size`, `kept_new`; `kept_token` (1 = your token is on the kept page: no photo as long as Lantern can show it)

| Piece | Line | What it does |
|---|---|---|
| `page_title` | 9 | the big word above it: the first word of the command. |
| `page_forget` | 18 | throw the kept one away. |
| `page_new` | 21 | a command begins, and gets a page of its own. But until that one is shown, the old one is still on the screen: if your token was on it, a photo that this command takes would show it (token_under). |
| `page_keep` | 23 | keep the page that is being shown, so that Lantern can show it again after it was closed and opened. |
| `online_down` | 35 | tell Lantern whether there is internet: the desktop is white as long as there is, and black only when there's none. A key that stopped a look, or one answer that GitHub didn't give, changes nothing: what counts is whether the network is still there. |
| `page_down` | 37 | put a page down on the desk for Lantern. |
| `page_yes` | 46 | ask for a yes. With a page: Lantern opens for a moment, shows it, and asks. The command goes on afterwards, where it was. |

## `golem/open/program.c`

the desk, and opening a program

*It goes on in golem/open/page.c, golem/open/lantern.c, golem/open/others.c, golem/open/mantle.c, golem/open/round.c.*

Opening Needle, Lantern, Eye, Spider and Mantle

Golem and the program it opens share a piece of memory, the desk. Golem puts it down before it opens the program; the program writes on it what it wants before it closes. (needle/commands.c, lantern/start/close.c, eye/start.c and spider/start.c have the other half; the numbers must be the same there.)

```
  0 "NEEDLE-1"   8 what it wants   16 how long to wait for a key   24 was a key pressed?   32 there is a line to do at once
  40 Lantern's own memory, which stays while it's closed   48 the room of Mantle's that waits   56 what Mantle has to say   64 the line   512 the older lines   5000 a line for Lantern to show   5200 the keys a task presses
  5400 the page Lantern shows: its text   5408 how long it is   5416 1 = it's new   5424 1 = it ends with a question   5432 1 = this Lantern can show
  pages (16 and older can't)   5440 1 = Lantern is black on white   5448 the big word above the page
  5480 where Golem begins, and 5488 where Lantern does (0 = it's closed), so they can call each other   5496 1 = Needle does one line, and then
  goes back to Lantern (2 = it also built something)   5504 1 = the page on the desk is from Needle
  5512 the networks, for Lantern's page WI-FI (drivers/wifi/shelf.c)
  5520 where Golem begins, for Mantle: it may ask Golem to carry packets, and to play a tone (carry_packets, below)
  5528 a dark copy of what a room showed last, while it waits: Lantern draws on it (mantle/view/typing.c makes it, lantern/look/pixels.c uses it)
  5536 fingerprints of the token's pieces, while "mantle attack token" looks for it (carapace/github/github.c, token_prints)
  5552 1 = Lantern opens with SETTINGS (somebody typed settings on another screen)
  5560 where Golem begins, for Eye: so it can stay open while Golem looks on GitHub (eye_asks, golem/open/others.c)
  5568 1 = the pendrive was pulled out. Mantle writes a 2 there: "I heard it, and I'm saving" (golem/keeps/pulled.c)
  6000 the spider, while Spider is closed for a moment
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `alarm_clock`, `fill`, `get64` and 4 more); `golem/files.c` (`delete`, `exists`, `read_file`, `rename` and 1 more); `golem/code/programs.c` (`in_folder`, `program`, `start_program`, `whole`); `golem/ears.c` (`ear_open`, `ears_forget`); `golem/screen.c` (`show`, `show_line`); `carapace/github/report.c` (`write_report`); `carapace/github/task.c` (`write_log`); `drivers/screen/crt.c` (`glass_over`); `golem/keeps/pulled.c` (`pulled_now`)
- **Used by:** `golem/open/lantern.c` (`open_program`, `tell_about`); `golem/open/others.c` (`open_program`, `tell_about`); `golem/open/round.c` (`open_program`, `tell_about`); `carapace/disk/stick.c` (`desk_waits`); `golem/open/mantle.c` (`open_program`); `golem/open/page.c` (`open_program`)
- **It keeps:** `desk`; `open_file_`, `open_size` (the programs, kept in memory, so opening one again takes no time); `proved` (it worked at least once since it was read); `open_now` (which one is open (plus 1). 0 = none); `only_back` (which one closed by itself for the look on GitHub (plus 1), and comes back)

| Piece | Line | What it does |
|---|---|---|
| `desk_waits` | 43 | does a room of Mantle's wait? |
| `open_failed` | 49 | it didn't work. The first time that is noted for the newest one ("failed"), so the one before is used. If that one fails too, there's a note "broken", and it isn't tried any more until update brings another. |
| `show_doing` | 59 | Mantle writes into its note which command it was doing. Say it: then it's known what to look at. |
| `get_program` | 70 | read the newest one from the pendrive, or the one before it if the newest didn't work. 0 = there is none. |
| `open_program` | 100 | open it, and wait until it closes. The first time there is a note on the pendrive and an alarm clock, as with a new Golem: the program takes both away when it works. If the newest doesn't open, the one before gets its turn. |
| `tell_about` | 127 | a new one came with an update, and it opened: say so on GitHub, once. |

## `golem/open/round.c`

round and round: open a program, do what it wants; and pressing keys in a task

*It belongs to golem/open/program.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `alarm_clock` and 9 more); `golem/screen.c` (`clear`, `color`, `page_begin`, `page_tell` and 5 more); `golem/code/programs.c` (`in_folder`, `program`, `who_started`); `golem/open/page.c` (`page_forget`, `page_keep`, `page_title`); `golem/play.c` (`play_over`, `play_wait`, `screen_copy`); `carapace/updates/auto.c` (`auto_now`, `auto_tell`); `carapace/updates/old.c` (`old_away`, `old_tell`); `golem/files.c` (`exists`, `write_file`); `golem/open/lantern.c` (`lantern_round`, `looked_for`); and 9 other scripts
- **Used by:** `golem/commands/run.c` (`play_task`); `golem/start.c` (`command_screen`)
- **On the pendrive:** `golem\auto-off`, `golem\failed`, `golem\stay`, `reports\`
- **It keeps:** `with_needle`, `have_files`

| Piece | Line | What it does |
|---|---|---|
| `round_` | 6 | one round: open Needle (or Lantern), do what it wants. Without Needle: ask here. |
| `screen_back` | 58 | put a copy of the screen (screen_copy) back, dot for dot. dots 0: make all of it black, the edges too, where the firmware's own "clear" doesn't reach. |
| `play_task` | 67 | press the keys of this line, one after the other, then send the photos (see golem/play.c). What Golem was doing is put aside, and taken up again afterwards. |
| `command_screen` | 121 | from here on Golem goes round and round. It begins in Lantern. If something went wrong at the start, Lantern shows that on a page. |
