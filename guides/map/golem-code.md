# The map: `golem/code/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 34 pieces.

## `golem/code/guides.c`

the guides, all in one text: is it whole, and is this script or program in it?

The user's guide, the guide for changing Golem and the map come with every update, as one file: guides\guides.txt. builder/guides.py makes it. Needle shows it (needle/guide/), and Golem looks into it before an update is put in (carapace/updates/bring.c).

```
  //#page NAME | TITLE      here begins a page; its text goes on until the next such line
  //#for golem 73           the guides are true for this version, one line for each program
  //#known NAME             this script is explained in them, one line for each
  //#end 16 DIGITS          the last line: the fingerprint of everything before it
```

- **In:** Golem, Needle, Eye
- **It uses:** `golem/tools.c` (`add`, `hex_value`, `is_number`, `length` and 2 more); `golem/code/programs.c` (`fingerprint`)
- **Used by:** `carapace/updates/guides.c` (`guides_file`, `guides_for`, `guides_know`, `guides_print` and 1 more); `needle/guide/guide.c` (`guides_file`, `guides_line`, `guides_whole`); `eye/rename/guides.c` (`guides_file`, `guides_whole`); `needle/guide/about.c` (`guides_know`, `guides_line`); `needle/menu/groups.c` (`guides_file`, `guides_whole`); `needle/compiler/build.c` (`says_its_job`); `needle/extensions/switch.c` (`says_its_job`); `needle/guide/find.c` (`says_its_job`)

| Piece | Line | What it does |
|---|---|---|
| `guides_file` | 12 | where they lie. |
| `guides_print` | 14 | the fingerprint that stands in the last line. 0 = this isn't the end of such a file. |
| `guides_whole` | 24 | is this file whole? A piece that is missing changes the fingerprint. |
| `guides_line` | 31 | the first line from p on that begins with "//#" and these words. Behind the last word the line, or a space, has to follow. 0 = there is none. |
| `guides_know` | 44 | is this script explained in them? |
| `guides_for` | 46 | are they made for this version of this program? |
| `says_its_job` | 51 | does a script begin with a note that says what it's for? It has to be longer than its own name. |

## `golem/code/programs.c`

golem.efi, needle.efi, lantern.efi, eye.efi, spider.efi and mantle.efi, the programs

Golem is the system: it makes the PC work, and stays. Needle and Lantern are programs that Golem opens: Needle is where you type, Lantern is the menu made of sand, Eye shows what is attached to what, Spider is a spider that hunts the pointer, Mantle makes rooms. Each has a folder of the same name with, next to its scripts:

```
  newest.efi   the one in use        before.efi   the one before it, the fallback
  trying       a note: "the newest one is being started". It takes the note away itself as soon as it works
  failed       the note, renamed, if it never did: then the one before is used until the next update
  built        a note: "this one was built here, with build", so no update may replace it by itself
```

- **In:** Golem, Lantern, Needle, Eye
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `ask` and 11 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `read_file` and 1 more); `golem/code/scripts.c` (`next_script`, `script_mark`); `golem/screen.c` (`show`, `show_line`); `golem/ears.c` (`ear_file`)
- **Used by:** `carapace/updates/update.c` (`in_folder`, `installed`, `program`, `put_code` and 3 more); `needle/compiler/build.c` (`changed`, `fingerprint`, `in_folder`, `list_of` and 2 more); `carapace/health/check.c` (`in_folder`, `installed`, `program`, `version_of` and 1 more); `carapace/updates/old.c` (`in_folder`, `installed`, `keep_yours`, `program` and 1 more); `golem/commands/look.c` (`installed`, `program`, `version_of`, `who_started`); `golem/open/program.c` (`in_folder`, `program`, `start_program`, `whole`); `golem/start.c` (`program`, `settle_code`, `start_program`, `whole`); `carapace/health/hands.c` (`in_folder`, `program`, `who_started`); `carapace/health/parts.c` (`in_folder`, `program`, `whole`); and 32 other scripts
- **On the pendrive:** `EFI\BOOT\BOOTX64.EFI`, `golem\before.efi`, `golem\newest.efi`, `mine\`
- **It keeps:** `started_as` (0 the first one, 1 the newest, 2 the one before); `code_at`, `code_size` (where the scripts are inside it); `folder_names`, `folder_turn`

| Piece | Line | What it does |
|---|---|---|
| `who_started` | 13 | the same, in words. |
| `fingerprint` | 27 | one number made from all the bytes. For each byte: mix it in, then multiply by a big number, so every byte moves every digit of the answer. Change one byte anywhere, and the answer is another one. (It finds damage. |
| `whole` | 34 | is this really a whole golem.efi? It must start with "MZ", like every program for this kind of PC, end with our 32 bytes, have the sizes they say, and the right fingerprint. It leaves in code_at and code_size where the raw code is. |
| `version_of` | 44 | which version is a golem.efi? Its raw code says so. |
| `program` | 55 | their names, by number. |
| `in_folder` | 66 | the name of something in its folder, like golem\newest.efi. (Three can be in use at once, then the first is used again.) |
| `list_of` | 73 | the script that lists all others of this program: golem.c, needle.c, lantern.c. (In a folder with no name behind it, the \ at the end becomes .c) |
| `installed` | 76 | the newest one that is there, as it lies on the pendrive (its size in file_size). 0 = there is none. |
| `running_file` | 83 | the golem.efi this Golem was started from. |
| `not_its_own` | 92 | Needle is made with a few of Golem's scripts too (the tools, the screen, the files), and with two of Eye's. Those belong to Golem: an update of Needle doesn't write them, and changing them doesn't count as changing Needle. |
| `changed` | 99 | did you change its scripts? Take the scripts out of the installed one, and compare each with the one on the pendrive. "all": also look at those that belong to Golem. |
| `yours_` | 115 | is this program your own work, because you built it here or changed its scripts? |
| `keep_yours` | 122 |  you changed this script, and a new one comes. Yours goes into the folder "mine", with the date in its name, so no two of them ever overwrite each other. 1 = it is kept. |
| `put_code` | 136 | put new scripts on the pendrive. "code" is all of them, packed. "was" is the packed text that came with the one you have now: a script that is different from that was changed by you, so it is kept first (was = 0: don't look). |
| `put_in` | 171 | make this the newest one. The one you have now becomes the one before. (Not if it's the one that failed: then the good one before it stays.) 1 = it's in. |
| `settle_code` | 185 | at the start. Is Golem's raw code on the pendrive as a tree of scripts? If golem.c is missing, take it all out of this Golem itself. If an older Golem left it there in one piece, take it apart. |
| `my_entry` | 196 | where this program begins in memory: the place of efi_main. The firmware's timer, or another of our programs, can call it there. (As in needle/extensions/live.c: |
| `start_program` | 200 | start a program that is in memory (p, n bytes long). "note" goes along: a few bytes it can read, and write in. 1 = it ran, and is finished now. 0 = the PC refused it. |

## `golem/code/scripts.c`

the scripts, all in one text

On the pendrive the raw code is a small tree of scripts, and golem.c says which ones belong to Golem, and in which order (needle.c does the same for Needle). Inside golem.efi and needle.efi, and for the compiler, they are one long text, "packed": before each script there is a line   //#script NAME

```
  In golem.c the lines that name the scripts (#include "...") get // in front, so the packed text can be read by any C compiler.
```

- **In:** Golem, Lantern, Needle, Eye
- **It uses:** `golem/tools.c` (`copy`, `is_number`, `length`, `lower` and 3 more); `golem/files.c` (`read_file`)
- **Used by:** `needle/extensions/build.c` (`pack_one`, `script_mark`, `uses_line`, `uses_next`); `eye/code/scripts.c` (`script_line`, `uses_line`, `uses_next`); `needle/compiler/build.c` (`find_line`, `next_script`, `pack_scripts`); `carapace/updates/old.c` (`next_script`, `script_mark`); `eye/rename/do.c` (`pack_one`, `script_line`); `golem/code/programs.c` (`next_script`, `script_mark`); `carapace/updates/guides.c` (`next_script`); `eye/rename/find.c` (`script_line`); `needle/guide/find.c` (`script_line`)
- **It keeps:** `script_name`, `script_text`, `script_size`; `packed_size`, `script_missing`

| Piece | Line | What it does |
|---|---|---|
| `script_mark` | 9 | the line that stands before each script in a packed text. |
| `script_line` | 11 | the line with which a list (golem.c, needle.c ...) names a script. |
| `uses_line` | 17 | the place behind "// scripts:" in the first notes of a script. 0 = there is no such line. |
| `uses_next` | 27 | the next name from p on, into "name" (100 letters). The answer: the place behind it. 0 = the line ends. |
| `next_script` | 39 | the script that starts at p in a packed text. Leaves its name in script_name and its text in script_text (that one must be given back), and gives the place where the next one starts. 0 = there is none, or its name is not one of ours. |
| `pack_one` | 68 | put one more script behind the packed ones. 1 = it fitted. |
| `pack_all` | 85 | read a list and every script it names, and put them behind each other into one text. If one is missing, its name stays in script_missing. |
| `pack_scripts` | 104 | read golem.c (or needle.c: "list_") and every script it names from the pendrive, and put them together. 0 = one is not there (its name is left in script_missing). The size is left in packed_size. |
| `find_line` | 110 | line number "line" of a packed text: in which script is that, and which line there? The name goes into script_name. |
