# 5. The desk

Golem stays, the other programs come and go. They share 8192 bytes, the desk. What stands where is written at the top of `golem/open/program.c`, and **each program has its own copy of these numbers**. Change one, and change it everywhere: `needle/commands.c`, `lantern/desk.c`, `lantern/start/close.c`, `eye/start.c`, `spider/start.c`, `mantle/begin.c`.

A program closes with a wish on the desk: do this line, nobody is typing, something was built, open Needle. Golem does it, and opens it again.
Lantern can also stay open and call Golem (`golem_call`), and Golem calls Lantern back so that the sand moves meanwhile (`page_stop`, `call_other`). Mantle calls Golem the same way for internet and tones (`carry_packets`).

5568 belongs to Mantle and whoever notices that the pendrive is gone: chapter 20.

New places on the desk go behind the used ones. An older program must be able to ignore them: a new Golem may meet an old Lantern for a moment during an update.

**A place for a wish of one program to another.** Example: `settings`, typed in Needle, has to open Lantern at its SETTINGS. Needle doesn't know the word and passes it to Golem. Golem's `run` sets `open_settings`, `lantern_round` writes a 1 to `DESK_PLACE`, Lantern reads it when it opens, puts it back to 0, and opens the page. An older Lantern doesn't look there, and simply opens its menu.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `golem/open/program.c` | The top of it is the list of all places. Two programs that disagree about a number write over each other's memory | Open and close all six, one after the other |
| `golem/open/page.c` | What a command shows in Lantern. A photo could show the token if `kept_token` is lost | `check`, `log`, `help` in Lantern's box; then `show token.txt`, and look that no photo is sent |
| `golem/open/lantern.c` | Commands typed in Lantern, and looking on GitHub while it's open | `update`, `check` and `health` from the box, and a task that waits |
| `golem/open/others.c` | Opening Eye and Spider, and the way back | `eye`, `spider`, `health`, each from Lantern and from the typing screen |
| `golem/open/mantle.c` | Rooms with internet, and the files they need from GitHub | `mantle net test`, `mantle golem test 60` on the Dell |
| `lantern/desk.c` | Lantern's copy of the numbers | as `program.c` |
| `mantle/begin.c` | Mantle's copy of the numbers | as `program.c` |
