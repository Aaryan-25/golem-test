# The map: `golem/commands/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 8 pieces.

## `golem/commands/help.c`

the command help: every command, in groups

*It goes on in golem/commands/look.c, golem/commands/run.c.*

The commands Golem itself understands Needle is where you type; what Needle doesn't know, it passes on to here. Tasks run here too. And if Needle can't be opened, Golem has a small command line of its own, so you are never locked out.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `give`, `length`, `take`); `golem/screen.c` (`show_line`, `show_pages`)
- **Used by:** `golem/commands/run.c` (`help`)
- **It keeps:** `help_text` (all of it, while it's being made)

| Piece | Line | What it does |
|---|---|---|
| `help_line` | 12 | one command, and what it does. |
| `help_group` | 19 | the title of a group, with an empty line above it. |
| `help` | 25 | make the whole list, and show it one screen at a time. |

## `golem/commands/look.c`

list, info, restart and off

*It belongs to golem/commands/help.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `ask` and 7 more); `golem/code/programs.c` (`installed`, `program`, `version_of`, `who_started`); `golem/files.c` (`close`, `get_info`, `next_in`, `open`); `golem/screen.c` (`show`, `show_line`, `show_number`); `carapace/health/check.c` (`memory_mb`); `drivers/keys/keys.c` (`keys_well`); `drivers/screen/crt.c` (`glass_well`); `drivers/wifi/join.c` (`air_stop`); `golem/keeps/diary.c` (`diary_save`); and 1 other scripts
- **Used by:** `golem/commands/run.c` (`info_pc`, `list`, `own_text`, `stop`); `golem/filing/paths.c` (`list`, `own_text`); `carapace/github/task.c` (`stop`); `carapace/updates/auto.c` (`stop`); `drivers/power/nap.c` (`stop`); `golem/filing/bin.c` (`list`); `golem/filing/copy.c` (`own_text`); `golem/keeps/pulled.c` (`stop`)
- **On the pendrive:** `reports\`, `tasks\`
- **It keeps:** `open_lantern`, `open_eye`, `open_spider` (you typed lantern, eye or spider: open it next (golem/open/program.c)); `open_settings` (1 = and Lantern shows its SETTINGS first)

| Piece | Line | What it does |
|---|---|---|
| `own_text` | 6 | is this file one of yours (your notes), and not a script, or something in the folders of Golem's programs, tasks and reports? |
| `list` | 17 | go through a folder, and show each name with its size in front. |
| `info_pc` | 38 | the command info: which Golem this is and what it runs on. |
| `stop` | 58 | restart the PC, or switch it off. |

## `golem/commands/run.c`

one line that you typed: which command is it?

*It belongs to golem/commands/help.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`bare_name`, `copy`, `give`, `lower` and 2 more); `golem/commands/look.c` (`info_pc`, `list`, `own_text`, `stop`); `golem/screen.c` (`clear`, `show`, `show_line`, `show_pages`); `carapace/health/health.c` (`health_file`, `health_history`, `health_test`); `carapace/github/report.c` (`is_token`, `report`); `carapace/github/task.c` (`show_log`, `task`); `carapace/health/hands.c` (`health_keys`, `health_screen`); `golem/ears.c` (`ear`, `ear_as`); `golem/files.c` (`exists`, `read_file`); and 31 other scripts
- **Used by:** `carapace/github/task.c` (`run`); `golem/open/lantern.c` (`run`); `golem/open/others.c` (`run`); `golem/open/round.c` (`run`)

| Piece | Line | What it does |
|---|---|---|
| `run` | 7 | the first word is the command, the rest is what it works on. |
