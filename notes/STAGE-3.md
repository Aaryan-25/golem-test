# Stage 3: clean, explained, two guides (25 Dec 2026)

His words, 24 Dec, 18:48: "Clean the code. Sort it on a deeper level. Comment code logics. And then write two guides about everything in the system. One for the user, and one for the developer. ... be granular, and then make it as must rule that no other update is done without redoing the third stage." His yes to begin: 25 Dec, 01:21.
Published 25 Dec, 11:40, with his yes (11:26), as Golem 64, Lantern 47, Needle 34, Eye 20, Spider 16, Mantle 23.

- **Clean:** 173 scripts had lines with many steps in one. Opened by `builder/tidy.py`: one step after another, at most 130 letters wide.
- **Explained:** 1013 pieces had no note of their own. All 3032 have one now. Over 350 notes were put inside long pieces, for their steps.
- **Sorted:** every script stands in a list, the lists are lined up, outdated notes are put right. What is doubled on purpose, used by nobody, or unfinished stands in `guides/DEVELOPER.md`, chapter 20. Nothing was taken away.
- **Guides:** `guides/USER.md`, `guides/DEVELOPER.md`, and `guides/map/` with every script and every piece, made out of the code by `builder/guides.py`.
- **The must rule:** in `MUST-STAY.md` (L1, L2), `CHATS.md` and `DECISIONS.md`. `publish.sh` refuses to publish without the OK of `builder/guides.py --look`.
- **Proof:** after tidying and explaining, all seven programs came out the same to the last byte. Only three things do something else than in Golem 63: `health` says the right thing about the disk and the touchpad, Eye has room for 4 MB of code instead of 3, and Lantern stays open while a task waits.

What was not done: 30 to 70 lines in a row without a note still exist in some long pieces, mostly in tests and tables. The check allows 70.
