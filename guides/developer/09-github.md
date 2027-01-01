# 9. GitHub: tasks, reports, updates

| What | Where |
|---|---|
| the code | repo `golem6`, branch `main` |
| what `update` fetches | branch `ready`: six programs, `guides.txt`, `fingerprint.txt` (its seventh line is for the guides), `changes.txt` |
| disks for rooms | branch `disks`, in pieces |
| tasks | repo `golem-reports`, `golem6/tasks/DATE_name.txt` |
| reports and photos | the same repo, `golem6/` |

**Auto is on at every start** (`auto_begin`): it takes away the note `golem\auto-off`. That's also what joins the remembered Wi-Fi, because only `auto_now` goes online by itself. After a failed try `wifi_again` waits 3 looks, then 6 each time (`AGAIN_MOST`).

**On a pendrive of Golem's own** none of that comes by itself (his answers, 26 December 2026): `auto_now` only goes online. `need_token` leads to `token_open` in `carapace/github/key.c`, which asks for the password. `token_room` wipes the token when a room may run (`room_opens`, `golem/open/mantle.c`: whatever isn't on its list counts as a room), and then nothing goes to GitHub until a restart. A task only runs there if it was fetched since the start (`task_names`): the folder `tasks` lies on the PC, where a virus may have been.

**What the spider may say:** a line that Golem says quietly counts as trouble only if it came after going online, and not from a look that GitHub answered. `news` in `lantern/start/news.c` compares lines without their time (`news_bare`), and `news_failed` turns the reason into the spider's words.

**`auto_now` in `carapace/updates/auto.c`** runs when nobody types: get online, run every new task, then send reports that waited, then look for something new. While Lantern is open it only looks. If there's something to do, Lantern closes first.
**Tasks run before an update.** So a task that needs the new version must be sent when a report from it has come.
**A task** is one command on each line, at most 255 letters, at most 12 photos. It's written down as done before it runs, so one that stops the PC never runs twice. Inside a task `record` isn't 0. Everything that could do harm has to refuse then: look for `if (record`. `play` presses keys, and there `play` isn't 0. In a room it also has the mouse: `<move 10 -20>` and `<click>` (the head of `golem/play.c` lists all words).
**A report** passes `token_stars`, which wipes out anything that looks like a token. No photo is taken while `token_shown` is 1. Set it wherever something private is shown.
**An update** is only put in if it's whole. If one of the new programs doesn't come, none is used.

**What isn't in the guides stays out** (his words, 25 December 2026). `guides_check` looks at the new programs before one of them is put in: the guides must be made for their versions, and name each of their scripts. If not, nothing goes in, and the same ones aren't fetched again (`news_refused`). There is no way around it, on purpose: a mistake there is mended by publishing again, with right guides.

**An update with other script names.** `put_code` writes what is new, and never deletes. The new Golem tidies up at its first start (chapter 4).

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `carapace/github/github.c` | The token. `token_stars` and `token_forget` are what keeps it out of reports and out of rooms | `test/github.py`, `mantle attack token` |
| `carapace/github/key.c` | The locked token. Never ask for the password while a room is open or waits, nor in a task | `test/stick.py`, step 2 |
| `golem/seal/password.c` | The lock itself. Another way of locking, and his token can't be opened any more | `test/stick_parts.py`: compared with Python's own |
| `carapace/github/report.c` | Reports that wait without internet (`golem\unsent.txt`) | Without internet: `report hello`, then with |
| `carapace/github/task.c` | A task must be written down as done BEFORE it runs, or one that stops the PC runs for ever | `test/carapace.py` |
| `carapace/github/photo.c` | Photos. It asks `token_shown` first | `photo` in Lantern, and after `show token.txt` |
| `carapace/github/get.c` | Disks for rooms, in pieces, each with its fingerprint | `test/get.py` |
| `carapace/updates/update.c` | The way every mended fault reaches the laptop. If this breaks, only a pendrive helps | `test/carapace.py`, `test/mend.py`; and an update from the version that is on the Dell now |
| `carapace/updates/guides.c` | Too strict, and no update gets in any more: then only a pendrive helps. Too loose, and something nobody can look up gets in | `test/guide.py` |
| `carapace/updates/old.c` | It moves files away. A mistake in the list of names, and good scripts land in the bin (never lost: they lie in the bin and in the program) | An image of the older version, one script changed by hand, the new programs in `update\`, `update`, restart; then look into `bin`, `mine` and the tree |
| `carapace/updates/auto.c` | What happens while nobody types | `auto now`, and leave Lantern alone for a minute |
