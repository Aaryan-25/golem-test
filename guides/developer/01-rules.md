# 1. The rules

1. **THE MUST RULE (his words, 24 Dec 2026): no update goes out without redoing the third stage.** That means, for everything you touched:
   - the code is clean and sorted,
   - every piece has its explanation above it, which begins with its name (`// read_file: the whole file into memory ...`), and the steps of a long piece have notes inside,
   - both guides and the map are true again.
   `python3 builder/guides.py --look` checks what a computer can check, and `publish.sh` refuses to publish if it says no. Whether an explanation is *true*, only the one who wrote it can check. So read it again.
2. `notes/MUST-STAY.md` is his list of what no change may touch without his yes. Read it before you begin, and go through it before you publish.
3. His code is never thrown away. What is replaced goes to `old/`.
4. The token and Wi-Fi passwords never go to GitHub, into a report, onto a photo, or into a chat.
5. Nothing is written on a PC's disk except by the installer, and in Golem's own part.
