# 7. Files

`golem/files.c` is the only place that opens files. Paths begin at Golem's part. `2:` is the second part, `3:` another pendrive.

- `read_file` takes memory that you must `give` back. `file_size` holds the size of the last one.
**Two places.** On a pendrive of Golem's own (`golem\mainframe` lies on it) `root` is the pendrive and `root_pc` the place on the PC. `route` in `golem/files.c` says for every name where it belongs, and `open` asks it. So no other script has to know. What runs inside Golem (scripts, programs, extensions) is always the pendrive's; everything else is the PC's. A folder that is in both (`golem`, `extensions`, the first one) opens as a pair, and `next_in` shows from each half only what belongs there. A new file that Golem writes lands on the PC by itself, if its name has a dot and doesn't end in `.c` or `.efi`; without a dot too, unless a folder with that name lies on the pendrive.
Whoever asks the firmware about `root` itself (how much is free?) has to take `root_pc` when it isn't 0.
`golem/keeps/home.c` finds the place at the start and leaves it in the ears (`EAR_PC`). If the PC has none, it makes a small disk out of memory.

- `write_file` is safe against a power cut: it writes `NAME.new`, reads it back, moves the old one to `NAME.was`, and only then gives the new one its name. At the start, `mend_files` puts right what was cut off.
- `golem/filing/paths.c` has the commands. `path_plain` first makes `..`, dots at the end and short names (`extens~1`) into a real path. **Every question "is this Golem's?" has to be asked after that**, with `filing_yours`.
- `room_for` keeps 6 MB free, or Golem couldn't write its notes any more.
- A file whose name begins with `token` is never shown, copied, moved or searched.
## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `golem/code/guides.c` | How `guides.txt` is read. Golem and Needle have it. Another form of it needs `builder/guidepack.py` too, and older Golems must still find their lines | `test/guide.py` |
| `golem/keeps/home.c` | Which part of the PC's disk is taken for his things. A wrong one, and Golem writes on a stranger's disk | `test/stick.py`, steps 2 and 6 |
| `golem/files.c` | Everything. `route`: a name on the wrong side, and a virus on the PC could bring code into Golem, or a locked pendrive stops working (`test/stick_parts.py`). `write_safe` is what keeps his texts whole in a power cut | `test/mend.py`: the power cut in the middle of saving; `test/part/cuts.py` for the second part |
| `golem/filing/paths.c` | The walls around Golem's own files and the token | `test/every.py` tries short names, `..`, dots and big letters |
| `golem/filing/copy.c` | Copying and moving whole folders. Never let it write over something that's there | `copy`, `move` with a folder in a folder, and with a full pendrive |
| `golem/filing/bin.c` | The bin. First the copy, and only then the old one goes | `delete` the same name three times, then `bin` |
| `golem/filing/find.c` | `where`, `date`, and which of these commands a word is (`filing`) | `where`, `date` |
| `golem/filing/pdf.c` | The places in a PDF are counted in bytes. One byte too many, and readers refuse it | `pdf notes.txt`, then open it on another PC |
