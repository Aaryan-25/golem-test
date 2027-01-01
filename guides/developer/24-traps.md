# 24. Traps

- **The firmware is slow and sometimes wrong.** Its "wait" runs in circles on the Dell, so Golem sends the processor to sleep itself (`rest_now`). Its clock ticks only 18 times a second: many short waits add up to a long one.
- **It can keep only few files open.** Collect the names of a folder first, close it, then work.
- **What `ask` gives you is yours to give back.** `give` for memory, `close` for files, `files_end` when a program ends.
- **`found` and `info` are shared.** `next_in` and `get_info` overwrite them. Copy what you still need.
- **`in_folder` gives one of three texts in turn.** Don't hold on to more than three.
- **A list that grows can move** (`list_fit`). Remember how far you are in it, not the place.
- **Black letters from the firmware stand on grey.** Its text has no pure white ground. `line_turn` (`golem/screen.c`) writes white on black and turns it round.
- **Text beyond the edge of the screen** writes over other memory. `put_at` guards that, `cursor` doesn't.
- **A script's name may not begin with `token`:** such files are never shown, copied or read by a task (26 December 2026).
- **A phone can be pulled out** in the middle of everything.
- **A pretend PC's keyboard over a serial line** swallows a letter right after Esc. That's not Golem.
- **`git fetch` alone doesn't bring the branch `ready`.** Ask with `git ls-remote origin ready`.
- **A script in `golem/` that Golem doesn't have** never reaches the laptop (chapter 3). `golem/pointer.c` was missing there for a day, and `build needle` couldn't work.
- **A note belongs to the piece right under it,** and begins with its name. Eye and the map take it from there. A headline (`// ----`) isn't a note.
- **Pictures of a pretend PC show thinner or thicker letters than the Dell.** What he sees counts.
- **The alarm clock restarts the PC after 60 seconds without `alarm_clock`.** Every loop that reads or writes many small pieces must wind it up itself. A slow pendrive made a save of Windows XP too long for it (26 December 2026): the PC restarted, and the installed system was gone. `big_moves` does it now at every 64th piece.
- **A room's keyboard lets 16 bytes of keys wait, not more** (`key_fits`, `mantle/view/screen.c`). Linux takes a longer row for "there's no keyboard" and stays deaf until the room restarts. A key with Shift or Ctrl goes in whole or not at all, or Shift stays down (1 January 2027).
- **No page may stay at the place of a part that answers by being asked** (`plugs_answer`, `mantle/chips/plugs.c`). It's lent for one step; otherwise the room reads ones there for ever.
