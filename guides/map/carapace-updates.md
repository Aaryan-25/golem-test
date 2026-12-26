# The map: `carapace/updates/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
4 scripts, 29 pieces.

## `carapace/updates/auto.c`

auto: tasks and updates by themselves

When the command screen has been idle for a while (idle_first), and then again and again (idle_again): look on GitHub, quietly. New tasks are run and reported. A new Golem is put in, and started. "auto off" stops all that, "auto on" brings it back.

```
  - If you changed a script yourself, or built your own Golem, no update comes by itself: yours stays until you type update.
  - On a pendrive of Golem's own (golem/keeps/home.c) it only joins the Wi-Fi. It looks on GitHub when you type update or task, or
    by itself after you typed auto on, until a restart (carapace/github/key.c).
  - If something hangs, the PC's own alarm clock restarts it after a while, and the fallback does the rest.
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `alarm_clock`, `ask` and 6 more); `golem/screen.c` (`cursor`, `cursor_row`, `key_within`, `page_begin` and 5 more); `carapace/github/task.c` (`fetch_tasks`, `next_task`, `run_task`, `write_log`); `golem/files.c` (`delete`, `exists`, `read_file`, `write_file`); `golem/online/way.c` (`way_begin`, `way_end`, `way_out`); `carapace/github/report.c` (`unsent_send`, `write_report`); `carapace/updates/update.c` (`bring_update`, `look_for_news`); `golem/code/programs.c` (`program`, `yours_`); `carapace/github/key.c` (`token_open`); and 6 other scripts
- **Used by:** `golem/open/round.c` (`auto_now`, `auto_tell`); `golem/commands/run.c` (`auto_`); `golem/open/lantern.c` (`auto_now`); `golem/open/others.c` (`auto_now`); `golem/start.c` (`auto_begin`)
- **On the pendrive:** `golem\auto-off`, `golem\done.txt`, `golem\tell`, `tasks\`
- **It keeps:** `auto_line` (is the line above this one auto's? Then it's written over next time); `auto_note` (while Lantern is open: the line goes here instead, and Lantern shows it (0 = Lantern isn't open)); `nested`, `nested_waits`; `yours_news`, `yours_was`, `yours_turn`

| Piece | Line | What it does |
|---|---|---|
| `auto_says` | 18 | one line above the prompt, written over every time, so you always see that it looked, when, and what it found. |
| `auto_clear` | 31 | something is going to be shown. While Lantern is open, it goes onto a page that nobody needs: Lantern's picture stays, with one line about what is going on. (What tasks and updates did stands in the log, and in golem-reports.) |
| `news_names` | 34 | which programs are new, in words: "Golem, Needle". (One bit for each, as look_for_news gives them.) |
| `task_calm` | 53 | does every line of this task only look and read? Then nothing of it needs the screen. A command that isn't in this row makes the whole task wait until Eye has closed. |
| `yours_among` | 72 | which of these new ones wait for you, because you changed or built yours? To find out, all scripts of that program have to be read and compared. As long as the same ones are new, that is only done at every tenth look: |
| `auto_now` | 80 | one look, called when the command screen is idle. The order: get online, run every new task, then see if there is a new Golem. An alarm clock of half an hour runs meanwhile: if anything hangs, the PC restarts. nested: |
| `auto_tell` | 145 | after a restart by itself, say on GitHub how it went (also if the fallback had to step in). 1 = the check found something to look at. |
| `auto_begin` | 162 | at every start auto is on again, also if you typed "auto off" the last time (his words, 25 Dec, 13:46: "the auto is always on for now, like as a default when it starts"). It's also what joins the Wi-Fi network you kept, a few seconds after the start: |
| `auto_` | 166 | what happens when you type auto, auto on, auto off or auto now. "Off" is a small file on the pendrive. It lasts until the next start (auto_begin). |

## `carapace/updates/guides.c`

the guides come along with an update, and what isn't in them stays out

His words, 25 Dec 2026: "make sure that its impossible for code or file gets on the system without being on the guides". builder/guides.py refuses that before publishing. But somebody could give update something without asking it. So Golem looks too, before it puts anything in:

```
  - the guides have to say that they're true for exactly this version of each new program,
  - and every script of it has to stand in them (golem/code/guides.c says how the file looks).
```

If one is missing, nothing of that update is put in.

- **In:** Golem
- **It uses:** `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 4 more); `golem/tools.c` (`add`, `ask`, `fill`, `get64` and 4 more); `golem/code/guides.c` (`guides_file`, `guides_for`, `guides_know`, `guides_print` and 1 more); `golem/code/programs.c` (`program`, `version_of`, `whole`); `carapace/github/github.c` (`github`, `golem_repo`); `golem/screen.c` (`show`, `show_line`); `carapace/github/task.c` (`write_log`); `golem/code/scripts.c` (`next_script`)
- **Used by:** `carapace/updates/update.c` (`guides_check`, `guides_fetch`, `guides_fresh`, `guides_here` and 1 more)
- **On the pendrive:** `update\`, `update\guides.txt`

| Piece | Line | What it does |
|---|---|---|
| `guides_fresh` | 11 | where the new ones wait until they're put in. |
| `guides_here` | 15 | the fingerprint of the guides on the pendrive, out of their last line. 0 = there are none. If you gave something another name in Eye, they changed along (eye/rename/guides.c), and guides\from holds the fingerprint of the ones that came. |
| `guides_fetch` | 29 | get the new ones from GitHub into the folder update. 1 = they're there, and whole. |
| `guides_agree` | 36 | does everything in this new program stand in the guides t? If not, it says what is missing. |
| `guides_check` | 55 | look at all new programs that wait in the folder update (one bit for each in "there"). 1 = all of them stand in the guides: the new ones, or, if there are no new ones, those you have. |
| `guides_in` | 71 | put the new ones in, if there are any. 1 = there are new ones now. |

## `carapace/updates/old.c`

scripts of an older Golem that the newest one doesn't have any more: away with them

An update puts every new script there, but it never takes one away. When scripts get other names (as on 25 Dec 2026, when they were sorted into subfolders), the old ones would lie beside the new ones for ever. So the newest Golem looks once, at its first start:

```
  - which scripts did the programs before these ones have (before.efi knows), that no program has now?
  - one that lies there exactly as it came goes into the bin, into the folder old-scripts
  - one that YOU changed goes into the folder mine, and you're told
```

A script that never came with Golem isn't on any of these lists, so it's never touched.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `give` and 5 more); `golem/code/programs.c` (`in_folder`, `installed`, `keep_yours`, `program` and 1 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `read_file` and 1 more); `golem/screen.c` (`show`, `show_line`, `show_number`); `golem/code/scripts.c` (`next_script`, `script_mark`); `carapace/github/task.c` (`write_log`)
- **Used by:** `golem/open/round.c` (`old_away`, `old_tell`)
- **On the pendrive:** `EFI\BOOT\BOOTX64.EFI`, `bin\old-scripts`, `bin\old-scripts\`, `golem\tidied`
- **It keeps:** `old_file`, `old_at`, `old_long` (the programs before these ones, and where their scripts are); `old_kept` (how many of them had changes of yours)

| Piece | Line | What it does |
|---|---|---|
| `old_names` | 13 | all scripts the six programs have now, one on each line, with a line end before the first. 0 = one of them can't be read. (Then nothing may be done: it would look as if its scripts were old.) |
| `old_has` | 35 | does this name stand on that list? |
| `old_came` | 43 | did this script come exactly like this with one of the programs before? |
| `old_into_bin` | 55 | this script into bin\old-scripts, with its folder. It's only taken away when the copy is there. |
| `old_away` | 64 | all of it, once for each new Golem. The note golem\tidied says for which one it was done. |
| `old_tell` | 102 | some of the old scripts had changes of yours: say it on the first page of Lantern. |

## `carapace/updates/update.c`

update: put in what is newer

Golem, Needle and Lantern are fetched one by one, and only if they changed. Only a new Golem needs a restart. The one you have is kept as the one before, and changes of your own are never lost.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `ask` and 8 more); `golem/files.c` (`close`, `delete`, `exists`, `get_info` and 4 more); `golem/code/programs.c` (`in_folder`, `installed`, `program`, `put_code` and 3 more); `carapace/updates/guides.c` (`guides_check`, `guides_fetch`, `guides_fresh`, `guides_here` and 1 more); `golem/screen.c` (`show`, `show_line`, `show_n`, `show_number` and 1 more); `carapace/github/github.c` (`github`, `golem_repo`); `golem/keeps/home.c` (`stick_locked`, `stick_says`); `carapace/github/task.c` (`write_log`); `golem/open/page.c` (`page_yes`)
- **Used by:** `carapace/updates/auto.c` (`bring_update`, `look_for_news`); `golem/commands/run.c` (`update`); `golem/open/round.c` (`bring_update`); `golem/start.c` (`finish_updates`)
- **On the pendrive:** `EFI\BOOT\BOOTX64.EFI`, `golem\before.efi`, `lantern\pig.bin`, `update\`
- **It keeps:** `looked` (did the look itself work?); `print_known`, `print_size`, `print_when`, `print_tail`; `pig_asked` (1 = it was asked for since the start); `news_sum`, `news_refused` (all fingerprints of the last look in one number; and the one that was refused); `news_refused_now` (1 = something new is there, but it was refused); `is_new` (a new one is in: open that one next time); `tell_new` (... and when it has opened, say so on GitHub)

| Piece | Line | What it does |
|---|---|---|
| `print_of` | 18 | the fingerprint of the one that is installed, 0 = it's damaged or not there. To be sure of it the whole file has to be read, and for all six that is 5 MB: a sixth of a second at each look, in which the screen stood still. |
| `pig_bring` | 39 | his dancing pig (lantern\pig.bin, lantern/avatar/pig.c) isn't in a program, so it comes by itself, once. The Golem before this one doesn't know of it: so it isn't fetched along with the update, but at the first look afterwards. |
| `look_for_news` | 50 | fetch the list of fingerprints from GitHub, and compare it with what is installed. The answer has one bit for each program that is new. "looked" says whether GitHub answered at all. |
| `halfway_note` | 77 | write that note into the folder of this program ("who"), with the fingerprint of the new one ("p", n bytes). |
| `finish_updates` | 85 | at the start (golem/start.c): is there such a note? Then put the scripts there now, out of the program itself. What you changed is kept, as in any update: a script that isn't one of the program before this one is yours, and goes into the folder mine. |
| `bring_one` | 109 | put in the new one that lies in the update folder. 1 = it's in. |
| `bring_update` | 139 | fetch what is new, and only that; ask (if "asking"); put it in. The answer is like the one of look_for_news. On a locked pendrive nothing can be put in, so nothing is fetched either. |
| `update` | 214 | what happens when you type it. |
