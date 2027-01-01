# The map: `lantern/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
1 scripts, 1 pieces.

## `lantern/desk.c`

where things lie on the desk

The desk: the piece of memory that Golem and Lantern share. (golem/open/program.c has the other half; the numbers must be the same.)

- **In:** Lantern
- **It uses:** `golem/tools.c` (`get64`)
- **It keeps:** `desk`

| Piece | Line | What it does |
|---|---|---|
| `room_waits` | 10 | does a room stand still, waiting for you to come back to it? (Mantle leaves a note about it on the desk.) |
