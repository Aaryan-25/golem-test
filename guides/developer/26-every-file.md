# 26. Every file

What lies on the pendrive (or on the laptop's disk) and isn't a script, and what lies in the repo beside the scripts. Whoever lets Golem write a new file gives it a line here in the same update: `guides.py --look` compares this chapter with the names in the code, and refuses.
For the scripts there is the map: `../map/`. **May it go?** says what happens if you delete it.

## The top folder

| File | What it is | May it go? |
|---|---|---|
| `EFI\BOOT\BOOTX64.EFI` | the first Golem, in the folder `EFI\BOOT`. The PC starts it. Nothing ever changes it | no: the PC wouldn't start |
| `token.txt` | your token for GitHub | then no tasks, reports and updates |
| `golem\mainframe` | the mark: this pendrive has only Golem on it, and your files are on the PC (`golem/keeps/home.c`) | then it's a pendrive with everything on it, as before |
| `golem\token-locked.bin` | your token, locked with your password. Only on such a pendrive. Every name that begins with `golem\token` belongs onto it | then `token new` |
| `pendrive\golem\trying` | on the PC's disk: the notes of a Golem that lives on a pendrive, a folder for each program | yes |
| `update\lock-try` | is the pendrive locked? Made and taken away at once | yes |
| `lantern.txt` | an older place of `lantern\lantern.txt`; still read if the other one is missing | yes |
| `lantern-old.txt` | the same for `lantern\lantern-old.txt` | yes |
| `guides\guides.txt` | all guides and the map in one text (`golem/code/guides.c`). Updates bring it | the next look on GitHub brings it back |
| `guides\from` | after you gave something another name in Eye: which guides yours were made from | then the next look on GitHub brings the old names back into the guide |

## In each program's folder

These five stand in `golem\`, `needle\`, `lantern\`, `eye\`, `spider\` and `mantle\`.

| File | What it is | May it go? |
|---|---|---|
| `golem\newest.efi`, `needle\newest.efi`, `lantern\newest.efi`, `eye\newest.efi`, `mantle\newest.efi` | the one in use | then the one before is used |
| `golem\before.efi`, `mantle\before.efi` | the one before it, the fallback | then there's no fallback |
| `needle\trying`, `lantern\trying`, `eye\trying`, `spider\trying`, `mantle\trying`, `golem\trying` | a note: it's being started. It goes away as soon as the program works | yes |
| `golem\failed` | a note: the newest one never started | then it's tried again |
| `golem\built` | a note: it was built here, so no update replaces it by itself | then updates come by themselves again |
| `halfway` | a note: an update is being put in, and isn't finished | no: the next start needs it |

## What Golem remembers

| File | What stands in it | May it go? |
|---|---|---|
| `golem\settings.txt` | the settings that Golem uses (SETTINGS writes it) | then all of them are as they came |
| `golem\log.txt` | what tasks and updates did | yes |
| `golem\done.txt` | the tasks that ran | no: all old tasks would run again |
| `golem\unsent.txt` | reports that wait for internet | they'd be lost |
| `golem\health-history.txt` | one line for each time HEALTH ran | yes |
| `golem\auto-off` | a note: nothing comes by itself (`auto off`) | then it does again |
| `golem\tell` | a note: after the restart, send a check | yes |
| `golem\stay` | a note: open Needle instead of Lantern | then Lantern opens |
| `golem\check` | a file that `check` writes and reads to try the pendrive | yes |
| `golem\tidied` | a note: the scripts from before the tree are put away | then it looks once more |
| `golem\light`, `golem\loud` | the brightness and the loudness you chose | then as it came |
| `golem\light-works` | a note: you could see the brightness that was set | then `light` asks again |
| `golem\token-wifi.txt` | the Wi-Fi networks you joined, with their passwords. Never shown, never sent | then you join again |
| `golem\token-blue.txt` | the headphones you paired, with their keys. Never shown, never sent | then you pair again |
| `golem\wifi-last.txt` | what the Wi-Fi chip said the last time | yes |
| `golem\battery-works` | a note: asking the battery went well once | then it's tried again |
| `golem\keys-ours` | a note: our own keyboard driver is on | then the firmware has the keyboard |
| `golem\clock-fine` | a note: the finer clock is on | then the usual one |
| `golem\picture-off`, `golem\touch-off`, `golem\sound-off`, `golem\speed-off` | notes: that part is switched off | then it's on |
| `golem\usb-beside` | a note: our own USB driver may run beside the firmware's | then it may not |

**The notes `-trying`:** `golem\battery-trying`, `golem\blue-trying`, `golem\clock-trying`, `golem\glass-trying`, `golem\keys-trying`, `golem\picture-trying`, `golem\sleep-trying`, `golem\sound-trying`, `golem\speed-trying`, `golem\touch-trying`, `golem\usb-trying`, `golem\wifi-trying`. A driver writes its note before it touches the chip, and takes it away when it went well. If one is still there at the next start, the PC froze with it, and that driver stays out.

**From installing:** `golem\old-disk-front.bin`, `golem\old-disk-end.bin` and `golem\old-disk`: how the disk was divided before, to look at later. `golem\parts-` and a number: how the pendrive was divided before `part make`. Keep them.

## Tasks, updates, and what is yours

| Folder or file | What it is | May it go? |
|---|---|---|
| `tasks\` | tasks to run, `reports\`: what came out | yes |
| `update\` | what `update` fetched, until it's put in; a second pendrive can bring it in the same way, with `update\guides.txt` | yes |
| `fingerprint.txt`, `changes.txt` | only on GitHub, on the branch `ready`: what is new, and what changed | |
| `bin\` | what you deleted | that's what `bin empty` does |
| `bin\old-scripts` | the scripts from before Golem 72 | yes |
| `mine\` | your changed scripts and texts, kept when something new came | they're yours |

## Needle and its extensions

| File | What it is | May it go? |
|---|---|---|
| `extensions\settings.txt` | your keys and settings of all extensions, and of Needle | then all as they came |
| `extensions\failed.txt` | why an extension couldn't be built, or froze | yes |
| `extensions\running` | a note: this extension is running. Still there after a start: it froze | yes |
| `extensions\pins.txt` | what you pinned in the file manager | then no pins |
| `extensions\places.txt` | your last texts, and where you were in them | yes |
| `extensions\copied.txt` | what you copied last, so it can be put into another text | yes |
| `extensions\given`, `extensions\given\version` | the extensions as they came, and from which Needle | then they're put there again |
| `needle\guide.txt` | the page of the guide you read last | yes |

`needle\own` holds the scripts of the extensions that come along; `extensions\` has the copies that are yours to change.

## Lantern, Eye, Spider

| File | What it is | May it go? |
|---|---|---|
| `lantern\lantern.txt` | everything about Lantern: menus, words, how it looks | then as it came |
| `lantern\lantern-old.txt` | the one before, if yours couldn't be read | yes |
| `lantern\lines.txt` | the lines you typed in the text box | yes |
| `lantern\look-` | and a name: a look you kept | yes |
| `lantern\picture.bmp` | your own picture, instead of the eye | then the eye |
| `lantern\pig.bin` | the dancing pig (`lantern/avatar/pig.c`) | then the eye stands in for it |
| `lantern\speed.txt`, `spider\speed.txt`, `speed.txt` | how quick this PC draws, measured once | then it measures again |
| `eye\record.txt`, `eye\record-before.txt`, `record-before.txt` | who talked to what: today's, and the one before | yes |
| `record-`, then a date and `.txt`, in `eye\` | older ones, if you set a time limit or "forever" | yes |
| `eye\health.txt` | what HEALTH found last | yes |
| `eye\renaming.txt` | a note: a name is being changed everywhere. Still there after a start: it was cut off | no: it's needed to put things right |

## Rooms

| File | What it is | May it go? |
|---|---|---|
| `mantle\rooms`, `mantle\rooms\browser.txt` | the rights of each room, one text for each | then those rooms are gone |
| `mantle\disks`, `2:\mantle\disks` | disks for rooms | with everything on them |
| `mantle\disks\attack.img` | an empty disk that `mantle attack` makes | yes |
| `mantle\saves`, `2:\mantle\saves` | what you saved with F5 (`NAME.` and a date, `.room`), and the last moments of the rooms: `NAME.last` is the list, `NAME.pages1` or `NAME.pages2` the pages | with what was in them. The two of a last moment only together |
| `win.img.was`, `win.img.was.1` in the same folder | what stood on a disk that stays before it changed, for older saves | then those saves don't load any more |
| `2:\mantle\disks\browser.img`, `mantle\disks\browser.img` | the browser's disk | `mantle browser` fetches it again |
| `mantle\shared`, `2:\mantle\shared` | folders that rooms may share (`.img`; `shared.img` is the one for all), and your files for SHARED ROOM | |
| `mantle\net` | what each room did on the internet, `mantle\reports`: what a room was refused | yes |
| `mantle\linux.bin` | the small Linux | `mantle linux` fetches it again |
| `mantle\ovmf.fd` | the firmware for rooms like a new PC | the same |
| `mantle\found.txt` | what `mantle check` found out about this PC | yes |
| `mantle\keys-trying` | a note: our keyboard driver is being tried in a room | yes |
| `mantle\push.tmp` | a test's file, for a moment | yes |

## In the repo, beside the scripts

| File | What it is |
|---|---|
| `drivers/iwlwifi-7265D-29.ucode`, on the laptop `drivers\iwlwifi-7265D-29.ucode` | the program that Intel's Wi-Fi chip runs itself. Licence: `drivers/iwlwifi-LICENCE.txt` |
| `drivers/ibt-hw-37.8.bseq`, `drivers/ibt-hw-37.8.10-fw-1.10.2.27.d.bseq`, `drivers/ibt-hw-37.8.10-fw-1.10.3.11.e.bseq`, `drivers/ibt-hw-37.8.10-fw-22.50.19.14.f.bseq` | the same for its Bluetooth part; which one fits depends on the chip. Licence: `drivers/ibt-LICENCE.txt` |
| `mantle/linux/` | the small Linux: `linux.bin` ready, and how it's made (`make.sh`, `init`, `online`, `try`, `switches.txt`, `starter.asm`, `SOURCE.txt`) |
| `mantle/uefi/` | the firmware for rooms, `ovmf.fd`, with `SOURCE.txt` and `LICENCE.txt` |
| `mantle/lie/checker.asm`, `mantle/tries/` | small programs that run inside a room, to try its walls: `clock.asm`, `rtc.asm`, `tries.asm`, `waits.asm` |
| `builder/` | `build.sh` makes everything, `pack.py` puts scripts into one text, `pieces.sh` cuts big disks, `tidy.py`, `guides.py`, `guidepack.py`; in `keeper/` publishing: `publish.sh`, `same.sh`, `split.py`, `start-once.py`, `tokens.py` |
| `lantern/avatar/pig.py`, `lantern/avatar/pig.bin` | the first makes the second out of `notes/plan-26dec/pig.txt`: the dancing pig, as it lies on the disk. Run it only if his pictures change |
| `test/` | the tests (chapter 22), with their helpers in `rooms/`, `drivers/`, `disks/` and `part/`. None of it reaches the laptop |
| `.github/workflows/golem.yml`, `.gitignore` | what GitHub builds by itself, and what isn't kept |
| `old/`, `notes/` | earlier Golems, and what the chats write down. Neither reaches the laptop |
