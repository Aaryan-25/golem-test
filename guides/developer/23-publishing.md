# 23. Publishing

1. Work on a branch of your own. Say in `notes/KEEPER-NOW.md` that you take the Dell.
2. Raise `VERSION` in the list of every program that changed, also if only a shared script did.
3. Redo the third stage (chapter 1), and write the new numbers under the title of both guides.
4. `python3 builder/guides.py` makes the map. (`build.sh` makes `guides.txt` out of all of it; `publish.sh` gives it to `ready` along with the programs.)
   `--look` must say OK.
   `python3 test/eye.py` must say OK too: `publish.sh` asks both.
5. Go through `notes/MUST-STAY.md`. Run the tests that fit.
6. `bash builder/keeper/publish.sh "message"`. It pushes `main`, builds, checks, and gives it to `ready`.
7. Look at the report that the Dell sends by itself after the update. Tell him in a line or two what changed.

The task `install by task` must never be sent.
