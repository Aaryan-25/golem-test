# Golem 6

Private. Started 23 Dec 2026 from copied code only: Golem 5 (the version that starts on the real laptop) is the living
system in `mask/`, with its history; every older repo is in `old/`, unchanged. Only names were changed, so Carapace
talks to this repo: `update` reads golem6, `task` and `report` use golem-reports, folder `golem6/`.

Kept on purpose: the names `golem5` (computer name, disk label) and `/root/golem5`, so a laptop with Golem 5 on it can
become Golem 6 with `update`, without a new install. Tests run on the real laptop, through `task`.

What follows is Golem 5's own page, as it was.

---

# Golem 5

Private. Golem 5 is Mask: three parts, and everything we write lives under `mask/`.

| Part | Like | What it is |
|---|---|---|
| **Where is my eye** | TempleOS | the mainframe: open, live, no walls; see and change any program's code and what every program asks for and gives (`mask/where-is-my-eye/`: `eye`) |
| **Mantle of Lies** | Qubes OS + GPU passthrough | rooms and saves (KVM/QEMU), walls only inside them (`mask/mantle-of-lies/`: `mantle`) |
| **Simple Trick** | NixOS's "it just works" | the kernel, the store and builder, Carapace, the start-up, the installer (**built first**) |

On top of them: **Lantern** (`mask/lantern/`, the desktop; type `lantern`) shows the rooms, **Needle** (`mask/needle/`, the
notepad) shows the eye. What others wrote and we carry is in `mask/outside/`.

## Simple Trick as a custom NixOS (the current way)

`mask/simple-trick/nixos/`: see its README. Decisions: `DECISIONS.md`. The rest below is the earlier own-builder way, kept as it is.

## Simple Trick (what's here now)

`mask/simple-trick/`:

| Folder | What |
|---|---|
| `trick/` | **trick**, the store and builder (C, ours). Nix's design, our own code: recipe → fingerprinted folder in `/store` → the system. |
| `recipes/` | one recipe per program: where its source comes from, what it needs, how to build it. |
| `system.list` | what Golem 5 is made of. |
| `start-up/` | golem-init (ours, from Golem 4): the first program that stays running. |
| `carapace/` | **drivers** (looks at the PC's chips, fetches the missing drivers from this repo's `drivers` branch), **report** (to golem-reports), hwmatch, golem-token. |
| `installer/` | **golem-install** (beside Windows: shrinks Windows, adds Golem 5, adds the boot menu) and bootentry. |
| `glue/` | `/init`, start-up, network, `wifi`, the shell's settings. |

Pieces copied in from other projects (built from their own source, licence files kept in `/share/licences`):
Linux, musl, Toybox, mksh, Limine, wpa_supplicant, dhcpcd, curl, util-linux (sfdisk), btrfs-progs, dosfstools,
ntfs-3g (ntfsresize), starter firmware, Intel microcode, wireless-regdb, certificates.
Pre-made pieces baked in from the build machine (to replace later): OpenSSL (inside curl and wpa_supplicant), libnl.

## Getting it onto the pendrive

1. Releases → newest `golem5-N` → `golem5.img.xz`. Flash it with Rufus (DD mode) or balenaEtcher.
2. In Windows, open the pendrive (`GOLEM5`) and put your GitHub token in `golem\token`.
3. Start the Dell from the pendrive (F12). It runs in memory; nothing on the PC is touched.
4. To install beside Windows: switch off Fast Startup in Windows first, keep your backup ready, then `golem-install`.

## The build

`.github/workflows/golem5.yml`: kernel (+ the `drivers` branch) → pieces → image → tests (start from a pendrive;
install beside a pretend Windows and start from that disk) → Releases. Same recipe = same fingerprint = reused.
