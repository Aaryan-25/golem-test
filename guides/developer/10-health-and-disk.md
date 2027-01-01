# 10. Health, and the disks

**HEALTH.** `health_test` goes through nine parts, one function for each, and writes a line for each into `eye\health.txt`. Eye only draws it. A line is: `health|fine, look or unknown|name|words`. A new part needs a function, a name in `test_part` (and `TEST_PARTS` one higher), and its place in `health_test`.
`check` is the short one, for tasks and reports. It looks at everything once and says at the end whether something is wrong.
HEALTH never says "fine" about something it couldn't look at. Then it says "can't tell", and why.

**The pendrive's second part.** Golem's own part has 64 MB. `part make` puts a second one behind it. In this order: copies of all old lists become files in `golem\parts-...`; the new part is filled, while no list names it yet; then the spare list at the end of the pendrive, then the one at the front. Each is read back, and Golem's own part is compared at the end, every byte. Nothing is written if one thing looks different from what is expected (MUST-STAY J6).

**Installing.** `carapace/disk/install.c` is the only script that may write on the disk inside (G2). It asks for a whole sentence. `install by task` was allowed for one disk on one day, and must never be sent again.

**A pendrive of Golem's own** (`install pendrive`, `carapace/disk/stick.c`) is made with the same pieces, on a pendrive that he chooses. What goes onto it, `route` decides. The programs called `before.efi` stay behind: an old one knows nothing of two places. The last file is the one that the PC starts, so half a pendrive never starts.
When it's pulled out, `golem/keeps/pulled.c` switches the PC off. On the desk stands a 1 at `DESK_PULLED` (5568); a Mantle that knows it writes a 2 there and gets ten minutes to save. A room that waits: Golem opens Mantle with the word `pulled`.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `carapace/health/found.c` | The page while it tests, and the lines that Eye reads | `health test` |
| `carapace/health/parts.c, whole.c, hands.c` | One part of the PC would be judged wrong. "Fine" for something broken is the worst | `health test` on a pretend PC and on the Dell; compare the words with what you know |
| `carapace/health/drivers.c` | The page DRIVERS. The number of the last chip must fit into the list | `health`, Tab |
| `carapace/health/health.c` | The order of the tests, and the history | `health history` |
| `carapace/health/check.c` | The report after every update: the first thing one looks at | `check` |
| `carapace/disk/sectors.c, parts.c, look.c` | Reading the list of parts of a pendrive | `test/part/desk.sh`: thousands of cut-off writes in seconds |
| `carapace/disk/fat.c` | An empty FAT32 that Windows must accept too | `test/part/make.py`: Linux' own tools judge it |
| `carapace/disk/part.c` | His pendrive with everything on it | `test/part/cuts.py`, `wrong.py`. Never first on the Dell |
| `carapace/disk/inside.c, files.c, firmware.c, install.c` | The disk inside, and what the laptop starts from | Only on a pretend PC with an empty disk (`test/disks/desk.sh` is for the rooms' disks, not for this) |
| `carapace/disk/stick.c` | A pendrive of his is erased. The choice, the sentence, and `stick_take` right before writing are what guards the others | `test/stick.py`, step 1 |
| `golem/keeps/pulled.c` | The PC goes off, or doesn't | `test/stick.py`, step 4 |
| `carapace/disk/backup.c` | The only copy of his files | `backup` with a second pretend pendrive; compare both |
