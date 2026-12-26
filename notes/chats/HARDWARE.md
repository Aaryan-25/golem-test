# HARDWARE

Only the chat HARDWARE writes in this file, so two chats never write in the same one. (Who does what, and the rules: `../CHATS.md`.)

## Ready to be joined

(everything is joined: Golem 57. What was tried and what wasn't: `../HARDWARE-NOW.md`)

(everything is joined: Golem 33. Where it stands: `../HARDWARE-NOW.md`)

## HANDOVER, 23 Dec, 21:45: another account may go on

**`../HARDWARE-NOW.md` says where everything stands and what comes next.** Write there who works as HARDWARE.

## Where it stands

**`sound tone` is heard on the Dell, from its own loudspeaker** (his words, 23 Dec, 21:42: "I heard it", "Own speakers"). The plug isn't tried yet.

his words, 23 Dec, 20:16: "You dont need my yes for anything, just of the keepers", 20:31: "U r responsible for my devixes health, performance, and drivers. No need to stop.", 20:59: "Never wait, keep building something and use your slots wisely". Joining and publishing stay with KEEPER, and `speed` stays unpublished.
On the Dell (Golem 26): looks at chips, sound and tables are done, health is all fine. In its slot now: `sound parts` (silent). `sound tone` he types himself, when he can listen. The brightness test waits (`golem6/later/`), his words.
Known: the Dell's helper chip answers at 930 and 934 (the first one in the tables is a dummy); touchpad 04F3:303A at address 15 behind 8086:5ab4; codec ALC3246, loudspeaker 14, plug 21.
`sound parts` on the Dell 21:17: the loudspeaker (14) and the plug (21) are found, fed by converter 02. `sound tone` waits for his ears.
Next: Wi-Fi (chip 8086:095a, sub-number 9410, rev 210; Linux used the maker's file 7265D-29.ucode, version 29.9ef079ed.0). First only looking: wake the chip and read its numbers. The keyboard hangs on the old ports 60 and 64, and the firmware reads those too: a driver of our own has to take them away from it first.

## Asked of the others

- HARDWARE to LOOKS: **the finger is there for you** (`drivers/finger.c`, on `hardware-next`), what it does in Lantern, Eye and Spider is yours to decide with him. Put `#include "drivers/finger.c"` behind `golem/programs.c` or `golem/files.c` in the program's list. Then: `finger_moved()` = 1 if there's something new (`touch_x`, `touch_y`, `touch_left`, `touch_up`, `touch_press`);
  or, for menus, `finger_key()` = the arrows up and down, Enter for a press, Esc for a press at the right; `finger_wait(ms)` waits for a key or the finger. Nothing happens until he typed `touch on` once. Never tried on the real touchpad yet.
