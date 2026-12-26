# 21. How to add something

**A command of Golem's:** a line in `run()` (`golem/commands/run.c`), a line in `help()` (`golem/commands/help.c`), one in `pool_commands()` (`lantern/box/pool.c`), one in chapter 19 of the user's guide, and one in `test/every.py`. If it draws on the whole screen itself or closes Golem, also in `needs_all()` (`lantern/start/act.c`). If it could do harm, refuse when `record` is set.
**A setting:** one line in `lantern/sets/list.c`. The page SETTINGS (`lantern/sets/board.c`), the text box and the files are made from that list. The head of the script explains the pieces of a line. Then the setting has to reach the code that uses it:

- Lantern's own (kind `l`): a line in `look_use` (`lantern/sets/use.c`) that puts it into a variable.
- Golem's (kind `g`): a variable in `golem/keeps/wishes.c`, and a line in `wishes_read` with its least and most. They must be the same as in the list. Golem reads the file at the start, and whenever Lantern calls it or closes.
- One that several programs need, such as the empty lines at the bottom: `wish` in `golem/files.c`. Each program asks when it opens the pendrive.
- One that is a small file, or a command (kinds `f`, `h`, `n`): nothing more. `set_change` writes the file, or lets Golem run the command quietly.
**A setting of a room:** a place in `may_next` (`MA_...`), a line in `may_line` and one in `may_text` (`mantle/walls/rights.c`), its line in the head of `mantle/walls/may.c`, a question there (`may_...`), and a word in `may_both`: what counts when an old save is loaded? Then in `lantern/menu/rooms.c` a number in `right_name`, `right_word`, `right_says` and `right_is`, its place in `right_row`, and `RIGHTS_ALL` one higher. The room's pages PERMISSIONS and MORE are made from that. The page in SETTINGS only knows the numbers 0 to 9 (`lantern/sets/more.c`, `room_of` in `change.c`). `rights.c` is in Lantern and in Mantle: both need a new version.
**A word in the menu:** `built_in_menu`. The number behind `made` is worked out by itself. The three words of the first menu only change with his yes. A menu behind a word gets that word's face; a fourth piece in the line gives it another one.
**An extension:** a script in `needle/own/`, a line in `needle.c`, its group in `group_of` (`needle/menu/groups.c`), a line in `sets_needle` (`lantern/sets/more.c`), and a part of its own in chapter 8 of the user's guide.
**A driver:** a script in `drivers/`, a line in `golem.c`, the note `trying`, and a line in `carapace/health/drivers.c` that says who looks after that part.
**A place on the desk:** see chapter 5.
**A script:** put it into the subfolder that fits, name it in the list right behind what it needs, write its job into its first line, and name it in the chapter of this guide that has its folder. `guides.py --look` asks for all of that.
**A file that Golem writes:** a line in chapter 26. `guides.py --look` compares it with the names in the code.
**A command that only opens something:** its word into `OPEN` in `builder/guidepack.py`, so a click in the guide does it at once.
**A user's word for it:** whoever builds something brings its setting (M1) and its words in the user's guide along, in the same update.
