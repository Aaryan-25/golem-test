# Golem4

The whole OS in one place, and only our own code. Five parts:

| Folder | What it is |
|---|---|
| `mask/` | **Mask**, the heart of the OS. Its three parts: `where-is-my-eye/` (the map and saves), `mantle-of-lies/` (rooms: what each program may touch), `simple-trick/` (mask get, mask hardware, and **Carapace**: tasks from Claude, reports, updates). |
| `lantern/` | **Lantern**: the desktop and its sand menu, with all its config files (`configs/` for the Dell and the Asus). |
| `needle/` | **Needle**: the notepad, with all its extensions and its SDK. |
| `ascended-mask/` | **Ascended Mask**: our own programs that replace outside pieces, one layer at a time, sorted like Mask. First: `simple-trick/golem-init/` (the first program; replaced BusyBox's init). |
| `starter/` | **The starter pack**: the ISO maker (`make.sh`, which takes the outside recipes from `outside/`), our programs' recipes, the boot menu, the guide (`GUIDE.md`) and the bug log (`BUGS.md`). |

Everything made by others is kept apart, in **`outside/`**:

| Folder | What |
|---|---|
| `outside/code/` | the only code by others that we carry: Lua (runs Needle's extensions) and stb_image / stb_truetype (pictures and fonts), one shared copy used by Needle and Lantern |
| `outside/pieces/` | 28 outside programs (Linux, BusyBox, Mesa, gcc, QEMU, curl, firmware…): only where to download each, its fingerprint, and how to build it, never their code |
| `outside/parts/` | 22 libraries baked into those (wlroots, libinput, SDL3…): the same, recipes only |

`starter/pieces/` keeps only the recipes for our own programs: mask, carapace, lantern, needle and the glue.

Each part keeps its full history (it came from its old repo: needle-terminal, lantern-menu, Mask-security,
golem/scratch). Every file of our own code has plain-words comments explaining its logic.

## Still to do
1. Move Golem's glue (`starter/root/`: start-up, init, firewall, wifi, install, tests) into `mask/`, sorted by part.
2. Make the starter build from this repo itself (today its recipes still fetch Mask, Lantern and Needle from their
   old repos), and move GitHub's build-and-test job here.
3. `mask boot` in Simple Trick: download the outside pieces, check them, add our four parts, write a pendrive.
