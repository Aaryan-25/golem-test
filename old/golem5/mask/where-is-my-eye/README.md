# Where is my eye

The code of everything in Golem 5, open: see it, change it, rebuild just that piece.

| Type | What happens |
|---|---|
| `eye NAME` | its place on the map (files, what it needs, what needs it) and its code, unpacked into `/src/NAME`. NAME can be a program, a command, a file's path, or the number of something running |
| `eye map`, `eye map NAME` | the whole map; one piece in full |
| `eye edit NAME` | your own copy: `/src/edit/NAME` |
| `eye build NAME` | rebuilds only that program from your copy and switches to it (the kernel: hours, then a restart) |
| `eye record`, `eye record NAME`, `eye record live` | what programs ask for and give, with the full contents (kept in `/record`, for root only) |
| `eye fetch` | the rest of the code (happens by itself once online) |

| File here | What |
|---|---|
| `eye` | the command |
| `collect` + `attrs.nix` | gathers every program's exact code into one pack with an index (run by the GitHub job; by eye for programs newer than the pack) |
| `edits/` | your changes, one small `.patch` per program; NixOS lays them on (`../simple-trick/nixos/parts/eye.nix`) |
| `recorder/` | the watcher (`watch.bpf.c`, inside the kernel), the recorder that writes it down (`recorder.c`), its cleaner (`clean`), and their test |
| `package.nix` | puts eye and collect into Golem 5 |
| `test` | GitHub's test |

The code is kept packed (`/src/code.pack`) and unpacked when opened. The pendrive holds the kernel and as many programs
as fit; the rest is downloaded during the install or the first time you're online. The live pendrive runs in memory, so
there eye downloads only the program you open. In Needle: Ctrl+Alt+E.

**What the record can't see:** contents a program reads by mapping a file into its memory (that it opened the file is
recorded), and what goes through io_uring (that it's used is recorded). If far too much happens at once, some events are
lost, and the record says how many. Everything private goes by in it too, so don't send it anywhere without looking.

**Closed** pieces (firmware, NVIDIA's own parts) are marked closed.
