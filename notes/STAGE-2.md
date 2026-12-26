# Stage 2: does everything work as it should? (24 Dec 2026)

His words, 18:48: "Conduct an performance audit. See whether everything works as its indented to. What are the gaps, what's wrong, whats more needed ... Run every command. ... fix all the bugs."
Looked at: Golem 61, then Golem 62. The mends are on the branch `stage-2`, as Golem 63, Lantern 46, Needle 33, Eye 19, Spider 15, Mantle 22.
**On the Dell since 25 Dec, 11:21** (reports `2026-12-25_1121-39` and `1132-25`):
- Golem 63 starts from the Dell's own disk, with no pendrive plugged in. The check says that everything is fine.
- The sealed connection: 130 and 186 ms, before about 1160. Only the first one after a start takes long (1662 ms): then the certificates are checked once.
- Memory, both cores and all 16 GB of Golem's part were read without a mistake. The disk itself is healthy.
- Lantern was awake after 185 seconds. But it was opened again twice in that time, by the test. Mended in Lantern 47. Then, with Golem 64 (report `2026-12-25_1148-17`): 200 seconds at rest in one go, opened once, and the first key woke it.

## How it was looked at
- Every command typed, with slips: about 180 forms. New: `test/every.py` types about 100 of them and checks the answers.
- The quick test, the whole online test (pretend GitHub, broken update, impostor), both compilers, 10,664 checks of the encryption, rooms and 120 attacks in Mantle.
- Every page looked at (41 pictures), long use (12 rounds, no memory lost), a program that searches code for mistakes, and the drivers read line by line.
- Golem on an inner disk with the pendrive beside it: the situation since 18:33.

## Mended: could lose something
1. `delete three\..\spider` threw away one of Golem's own programs. `..`, dots at the end and the short names of files (`extens~1`) are now understood before asking "is that Golem's?".
2. `delete .` copied the whole pendrive into its own bin until it was full. Refused now. Copying keeps 6 MB free for Golem itself.
3. `copy box BOX\in` copied a folder into itself, without end. Folders deeper than 12 couldn't be deleted.
4. A token file could be copied under another name, where nothing protected it. Not possible any more, and anything that looks like a GitHub token is starred out in every report.
5. Two places that could write outside their memory: text placed beyond the screen (`put_at`), and a touchpad that reports a size of 0 (`touch_far`).

## Mended: slow, or wasting power
6. Opening the sealed connection waited 17 times for the firmware's slow clock, about 0.9 of 1.16 seconds on the Dell (calculated from its reports, not measured again yet).
7. Every look on GitHub (each 30 seconds) read about 5 MB of programs only to see that they are the same. Now their fingerprints are remembered.
8. A phone that doesn't answer could hold Golem for up to 50 seconds. Now 3, and a key ends it.
9. At rest, Lantern lets the processor sleep between its pictures.
10. `<wait 185>` in a task was silently cut to 120 seconds. So the note "Lantern alone for 185 seconds: awake" only tested 120.

## Mended: wrong or unclear
11. After the install: Golem called the pendrive "where Golem runs from" because of its name, advised making room for an install that was already done, and called its own disk "pendrive".
12. More than 64 Wi-Fi networks: late ones were never shown, also not a loud one. Now the faintest makes room.
13. A typing slip after `wifi` cut the connection. `wifi forget` alone forgot everything without asking.
14. LIST, List, and names in quotes work. `mantle` and unknown words say what is possible. A report that is neither sent nor kept says so.
15. Closing Needle, Eye, Spider and Lantern gave only one of two parts of the pendrive back.
16. A room's own disk can be deleted, after a yes.
17. The online test itself had grown old in four places and didn't run to its end. It does again.

## Not mended: needs his eyes, his hands or his decision
- Whether Lantern also stays awake for hours: 200 seconds at rest are proven.
- `clock on` (a finer clock, more sleep while Lantern moves) and `keys on` (own keyboard driver).
- LIVE shows names of files and websites, so they can be on a photo. LIVE also reaches towards the lowest lines (C7, the dent).

## Not there yet
- The file manager deletes for good, but `delete` uses the bin. It copies files, not folders.
- Real sleep (S3).
- `help` and the explanation under LOG are too wide for narrow screens.
- `golem\done.txt`, `tasks\` and `reports\` grow for ever, slowly.
