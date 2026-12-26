# Eye, finished: for whoever takes it into golem6

26 December 2026. Made in the repo `eye` from golem6 `70c43aa` (Golem 75, Eye 27). Here it's Golem 77, Lantern 62, Needle 48, Eye 29, Spider 22, Mantle 29, danger mode 4.
**Not published, not on the Dell.** His words, 26 Dec: "Dont touch dell, or publish". Adoption waits for his yes.

## What he asked for, and what was built
| His words (12:12) | Built |
|---|---|
| contents of files: "Not yet. Not needed." | nothing: the record still never says what is in a file |
| "an option to set a time limit to it. Like one sec, forever or anything" | SETTINGS, UPDATES, RECORD: "Keep it for" and "Counted in". `golem/keeps/beat.c`, `ears_tidy`, `diary_forget` |
| "Borrowed code also needs to come in the eye, atleast in some form" | the page BORROWED. `eye/known/borrowed.c`, `eye/pages/borrowed.c` |
| "For records, we should get it under the eye" | drivers (`ear_part`) and rooms (`mantle/keeping/heard.c`) speak to the ears. This was understood as: what was missing in the record |
| "for live, we have to make the eye run in the background" | Eye stays open while Golem looks on GitHub and runs calm tasks (`eye_asks`, `golem_look`, `busy_draw`, `live_news`). What other programs do is recorded all the time |

## How to take it over
1. Merge, or `git diff` from this repo's first commit to its last one: that's everything. If golem6 has gone on, look first at `golem/start.c`, `golem/open/`, `carapace/updates/auto.c`, `eye/start.c`.
2. New numbers for the versions, if golem6 has used these. `python3 builder/guides.py`, then `--look`, then `test/eye.py`.
3. `ROOM_MARK` is new, so Eye reads everything anew the first time.
4. golem6's README, not this one.
5. `MUST-STAY.md` F1 names four pages now: LIVE, STRINGS, FILES, BORROWED. He said yes to that on 26 Dec, 14:43. Take that line along.

## The bug hunt, and what is left
See the end of this file. Only the real Dell can show: how fast LIVE draws there while Golem works, the drivers' lines (webcam, Bluetooth, battery, Wi-Fi), a room of his own in Eye, a real task from golem-reports while Eye is open.

**Found and mended:**
1. After a task Golem asked for the GitHub token behind Eye, where nobody could see it, and took all keys. While Eye is open it asks nothing now.
2. A task line that begins with a space got past the check "does it only look?".
3. A timer could change an entry just while somebody copied it: a half line in the record.
4. Eye stays open longer now, so STRINGS and FILES could be old. They're read again when something changed.
5. Back from "forever" to "by size": the old files stayed for ever.
6. `danger.c` belonged to NOBODY.
7. BORROWED on a screen of 640 dots: the eye covered the list, and the text ran into the last line.
8. BORROWED said "no function names its file" about Bluetooth. That was false.
9. A space in a room's name became a ?. And "Keep it for" didn't say that it needs a unit.

**Tried, all good:** the guard (14 points), the third stage's check, Golem's own compiler with all programs, every command (`every.py`), Needle, build and the fallbacks (`quick.py`), task, report, update and an impostor (`carapace.py`), nothing below zero in all programs and rooms (`minus.py`), a small Linux with a pretend internet in a room, a limit of 20 seconds and of 2 hours, SETTINGS by hand, six minutes of Eye with keys at the wrong moments, screens of 1360 and 640 dots.
Once `quick.py` failed at the frozen extension, while three other tests ran at the same time. Alone it passed. The untouched Golem 6 passed too.
**Known, and as before:** after F2 out of Eye, Esc in Needle leads to the typing screen, not back to Eye. Without a token, a task that comes while Lantern is open asks for one, and takes the keys.

## A room that wants to hide from Eye (his yes: 26 Dec, 14:50)
He asked how a hostile program can target Eye. Four gaps were in this new part, and are closed: a connection that never ends, words hidden in names, noise, restarts. `mantle/keeping/heard.c` says how; `NET=7` of `test/rooms/run.sh` tries all of it (11 lines "SLY ok").
**Not closed, he knows:** code outside of rooms (an extension, somebody with his GitHub account, the pendrive in other hands) can stop or change the record: the mainframe has no walls. And Eye can't see inside a room.
