# Audit of 25 Dec 2026: what isn't nicely usable yet

His words, 12:45: "Whatever you deem fit. Can you do the audits? The pc is yours." Looked at: Golem 64, Lantern 47, Needle 34, Eye 20, Spider 16. **Nothing was built or changed. Every line waits for his yes or no.**

How bad: **1** gets in his way, **2** annoying, **3** small.
How I know: **seen** = on a pretend PC with real key presses, or on a photo of the Dell. **code** = only read, not seen happening.
MUST = it touches `MUST-STAY.md`, so it needs his yes for that line too.

## 1. Broken

| | How bad | What, where | How I know | What I'd do |
|---|---|---|---|---|
| B1 | 1 | The spider says SOMETHING FAILED when Wi-Fi was just joined, and all is well. `auto_now` takes any hidden line as trouble, also "wifi: joined ..." (`carapace/auto.c` 91, `drivers/join.c` `air_welcome`) | **seen**, 13:36 (`audit-25dec/seen-b1-false-alarm.png`; there's no Wi-Fi chip there, so its sentence was put in by hand) | only real trouble counts as trouble |
| B2 | 1 | The same news brings the spider again and again. The text it remembers has the time in it, so a minute later it's "new" (`news`, `lantern/start.c`) | **seen**, 13:35: NEW GOLEM five times in five minutes, once a minute. It happens as long as he has changed or built something himself, because then the update waits for him | remember the news without its time |
| B3 | 1 | Ctrl+E does nothing in the file manager. It works on the typing screen, in a text and in Lantern | seen | it opens the menu there too. MUST B4 names the other three |
| B4 | 2 | `clock` can't be run from the command box: it isn't in the list, so Enter turns it into `clock.c` | seen | put it in the list |
| B5 | 2 | `start` from the command box shows its whole page squeezed into one line. From the typing screen it's right | seen | give it an empty screen, as `view` gets |
| B6 | 2 | The sixth choice is missing: `wifi` has six, the list shows five (`TIPS`) | seen | goes with U1 |
| B7 | 2 | Long messages run into the LIVE list, and LIVE runs into the dent (against MUST C7) | seen, also on the Dell | goes with L1 |
| B8 | 1 | Lantern comes back broken: the sand of the page before (NET) lies over the menu, the words have no edge, and the eye is missing in its ring. It stayed so until another word was chosen | **seen on the Dell**, 13:38 (`audit-25dec/seen-b8-dell-old-sand.png`), while a task pressed the keys and a page was open. **Done again on a pretend PC,** 13:49: `spider-twice.py b8`. It didn't come when he opens files himself, nor with a task that presses no keys, and it stayed after the task had ended. Likely cause, from the code: in `efi_main` of `lantern/start.c`, "if (!read_text) { panel = 0 ...": the page is gone, so it goes to the menu, but the sand isn't formed again | when the page is gone, form the menu's sand anew |

## 2. Slow or stuck

| | How bad | What, where | How I know | What I'd do |
|---|---|---|---|---|
| S1 | 2 | While Wi-Fi listens (10 s) or joins (15 s) only Esc ends it. Every other key is swallowed | code | any key ends it, and counts |
| S2 | 2 | HEALTH tests for half a minute the first time, on a nearly empty screen | seen | show each part as it's tested |
| S3 | 3 | The old hanging without internet: mended in Golem 61. Nobody wrote down that it's gone on the Dell | open | his word, or a test without internet |

## 3. Doesn't tell you

| | How bad | What, where | How I know | What I'd do |
|---|---|---|---|---|
| U1 | 1 | The list above the box stops at five, and doesn't say there's more | seen | it scrolls, and says "5 of 6" |
| U2 | 1 | SOMETHING FAILED never says what. The reason stands small at the bottom, and the first key wipes it | seen | the spider names it: NO INTERNET, NOT SENT ... |
| U3 | 1 | The leg comes without any words, also for "the battery is at 15%" | code | low battery is worth the whole spider; for small things, words beside the leg |
| U4 | 1 | The CRT's settings are lines 27 to 31 of one long list, and it has no key. He never saw them | seen | drawings 2 and 3 |
| U5 | 2 | All choices of a command have the same explanation: six times "the networks around, and joining one" | seen | one of its own for each |
| U6 | 2 | Explanations are cut after about 36 letters | seen | drawing 1 |
| U7 | 2 | Ten settings are on a page MORE that nothing leads to. Typing "more" doesn't find it either | seen | drawing 2 |
| U8 | 2 | ROOMS offers GO ON, SAVE and LAST SAVE when no room waits and no save exists | seen | show them only when they can do something |
| U9 | 3 | `help` breaks its lines in Lantern, and has two columns that don't line up | seen | one command for each line, in groups |
| U10 | 1 | When Lantern rests, the spider comes without the line that explains it: only NEW GOLEM, not "you changed yours, type update" | seen | the reason comes with it, and stays until he has read it |

## 4. Throws you out

| | How bad | What, where | How I know | What I'd do |
|---|---|---|---|---|
| T1 | 1 | `files`, `edit`, `menu`, `extensions` leave Lantern for a plain black screen that looks like a terminal | seen | they get Lantern's look (drawings 3 and 4) |
| T2 | 1 | Every answer longer than 5 lines takes the whole page, and menu, box and eye are gone | seen | the answer scrolls beside the box (drawing 1) |
| T3 | 2 | `wifi list`, `task`, `photo`, `sleep`, `install`, `backup` close Lantern and open it again, only to show some text | code | let them work while Lantern stays open, those that can |
| T4 | ? | He says `wifi` led him to the terminal. Here `wifi`, `wifi join` and `wifi list` all came back in Lantern. A guess: he means the answer's page. It's black, with the same plain letters as the terminal, and the menu is gone | not found | T2 mends it if the guess is right. Ask him, or look on the Dell |

## 5. Not the same everywhere

| | How bad | What, where | How I know | What I'd do |
|---|---|---|---|---|
| N1 | 1 | Deleting: `delete` puts it into the bin, d in the file manager deletes for good | code | the bin, always |
| N2 | 2 | `info` typed in Lantern: versions of this PC. On the typing screen: Needle's guide. `settings` too: two different pages | seen | one word, one page |
| N3 | 2 | Left means back (menu), change (settings), forget this network? (WI-FI), other tab (Needle), folder up (files) | code | left and right only move or change; forget gets a key of its own |
| N4 | 2 | Letters search in Lantern and Needle's menu, but are orders in files and extensions: d there means delete | seen | drawing 4: orders are shown as keys, and / searches |
| N5 | 3 | Three looks: Lantern (sand), Eye and Health (lines), Needle (plain) | seen | goes with T1 |

## 6. Lost on the way

| | How bad | What, where | Where it was | What I'd do |
|---|---|---|---|---|
| L1 | 1 | The words inside the eye: who did what, to what, how big, when. The desktop has a list of 13 lines instead | Eye 20, page LIVE | exactly those lines, inside the ring. The list goes |
| L2 | 1 | The CRT over everything, with fading, flicker and static. Now: glow and lines, only on an open text | Golem 5, `extensions/crt` | one look, "shadow", flat, everywhere (drawing 5). First measure what the Dell can do: there's no driver for the graphics chip |
| L3 | 1 | Settings as a game menu: tabs, pages, rows, help at the right | Golem 5, Lantern | drawing 2. MUST A10 says SETTINGS is one page |
| L4 | 2 | The folder tree beside the page, by itself in the file manager | Golem 5, `files` | drawing 4 |
| L5 | 3 | Needle's start screen like an old arcade game; sounds; the reader for the guides | Golem 5 | only if he misses them. The guides are in `STAGE-4.md` already |

## 7. Not needed

| | What | What I'd do |
|---|---|---|
| X1 | Three of the CRT's four looks (his words, 12:29: "just the one thats needed") | they go to `old/` |
| X2 | The long LIVE list on the desktop | goes with L1 |
| X3 | Four pages that explain things: INFO, `info`, `help`, Needle's Info | one guide. Together with stage 4 |
| X4 | Settings in two places: Lantern's SETTINGS and Needle's Settings | one place (drawing 2) |
| X5 | All 38 extensions listed one below the other, all on | keep them on (MUST E2), but in groups (drawing 3) |

## 8. Better design: five drawings, in `audit-25dec/`

**Changed at 13:20, after his words of 13:09:** 2 and 3 now have Lantern's real light (`lantern/shadow.c`: the diamond hangs beside the chosen word and is the only light); 2b is new; 5 shows the CRT beside the same screen without it, three times as big as on the Dell; 1 keeps the sand floor. All settings: `SETTINGS.md`.

They're drawings, not photos: names and numbers in them are made up.

1. **Command box and eye.** The list stays on top and shows everything. At the left: what the chosen command does. At the right: its answer, to scroll. The words are inside the eye. (While he types, the sand floor at the left makes room: MUST C4.)
2. **Settings as a game menu,** as in Golem 5, with everything in one place, the CRT too.
3. **Needle's menu:** extensions in groups, and beside each one its settings, its key, and what it needs.
4. **Files:** his own first, Golem's folded away, a look at the file, and what hangs on it.
5. **The CRT, flat:** the old look "shadow" without its curve and frame. Drawn with bigger letters, so the glow can be seen.

## The Dell

It ran the task at 13:38 (report `2026-12-25_1340-37.txt`, nine photos). Seen there as here: Ctrl+E dead in files (B3), five of six choices and the same words for all (B6, U5), LIVE down into the dent (B7), HELP with broken lines (U9), the pages. `wifi` stayed in Lantern, on its page (T4 is still a guess). The CRT was on in the text and can hardly be seen: it needs drawing 5's strength (L2). New: B8.
Still open: S3 (the hanging without internet), how fast a moving CRT can be, and T4: ask him.

## An order, if he says yes to all

1. B1, B2, U2, U3, U10: the spider, and B8.   2. L1, X2, B7: the eye.   3. U1, B6, U5, U6, T2, B4, B5: the command box.   4. N1, B3: files, the two urgent ones.
5. L3, U7, X4: settings.   6. T1, L4, X5, U4, N4: Needle and files.   7. L2, X1: the CRT, after measuring.   8. The rest.
**This list is step 0 of `STAGE-4.md`** (his words, 25 Dec, 13:15). One chat does all of stage 4.

**Done (25 Dec, 18:15):** L4 and N4, and from N3 the files (Needle 39).
**Done (25 Dec, 18:35):** X5, T1, X4 (Needle 40, Lantern 54).
