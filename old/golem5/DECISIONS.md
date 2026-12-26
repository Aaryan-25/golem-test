# Golem 5: decisions

What has been decided, newest at the bottom of each part. Nothing here is built unless it says so.

## Simple Trick (built: `mask/simple-trick/nixos/`)

- Simple Trick = the installer program that puts Golem 5 on a PC, and Carapace that keeps it up (update, check,
  task, report), plus the config file the system is built from.
- NixOS is chosen for now. Later, Simple Trick becomes raw: separated from NixOS (its own), while still using it.
- Order: Where is my eye and Mantle of Lies are built on NixOS first; separating comes after, guided by the eye's map
  (it shows every NixOS piece and what depends on it). First cut then: the start-up (systemd -> our golem-init from
  Golem 4); then Nix's builder (-> our trick).

- Simple Trick is a custom NixOS: the whole system from one config file (`configuration.nix`), pre-made, nothing compiled.
- Newest kernel, all firmware, btrfs, root only, text screen, Wi-Fi + cable + phone tethering, India time.
- NVIDIA, KVM/QEMU and vfio GPU passthrough are there but off until switched on.
- Carapace's `report` sends to golem-reports.
- The live pendrive image is built on GitHub only when Run is pressed.
- Simple Trick needs no picture of its own: graphics come by adding a line to Lantern's config, or through a Needle
  extension or config edit.
- The installer: text-screen menus (arrow keys), opening by themselves on the pendrive; beside Windows (shrinks it),
  empty space, or whole disk; asks every Simple Trick choice (name, password, time zone, switches, Wi-Fi, token).
  Switches ticked during install are fetched from the internet (the pendrive stays small).
- Carapace on NixOS: report, task, update, check. Its old `drivers` isn't needed (NixOS carries all of them).
- **Priority now:** clean Simple Trick's code, remove bugs, organise the code into better files and folders, and write
  the code's logic beside it in plain words. This comes before Where is my eye and Mantle of Lies.

## Where is my eye (built: `mask/where-is-my-eye/`)

- Strict TempleOS: the whole system's code open, live, no walls.
- Every program's source code is on the system: on the ISO where it fits. Code too big for the ISO is downloaded during
  install, or the moment the live ISO gets online.
- Commands to see any program's code, edit it and rebuild just that program (the kernel too, then restart).
- The recorder: how programs and files talk to each other, meaning what each one asks for and what it gives. It records
  the asks and answers (which file, which program, which address, allowed or refused) **and the full contents**.
- The record cleans itself: a storage or time limit, after which big, useless or old records are deleted first.
- Where is my eye shows itself through **Needle**.

## Mantle of Lies (built: `mask/mantle-of-lies/`, rooms in `configuration.nix`)

- Strict Qubes OS: rooms as virtual PCs on KVM/QEMU, written in `configuration.nix` (microvm.nix, like Spectrum OS).
- One save runs at a time (like game saves), with one small helper room beside it: the **net room**, which owns the
  Wi-Fi card and is the only door to the internet (everything a save sends passes, and is recorded, there). Shared
  folders are folders handed to the running save, not rooms of their own.
- Every save is a room, and the mainframe is itself a room: the mainframe is what runs underneath, listed and limited
  like any other room (the Qubes way).
- Kinds of rooms, as examples (more will come): virtual PCs for other OSes, a room that runs Wi-Fi, an internet-only
  room, a room to test Wi-Fi networks, a games room, shared-folder rooms to pass things between rooms, the mainframe.
- Many permissions per room (more will come): internet, hardware (Wi-Fi card, GPU, USB, sound, camera, mic), shared
  folders (read / write), memory and processor limits, throwaway or kept, which rooms it may talk to.
- Mantle of Lies shows itself through **Lantern**.

## Build plan (agreed 22 Dec 2026; built in this order, one test at the end of each part)

Where is my eye, part 1 (built: `mask/where-is-my-eye/`):
1. All code on the system: the GitHub job collects the exact source of every program in Golem 5 (kernel included) into
   `/src/NAME`; what doesn't fit on the ISO is fetched during install or when the live system first gets online.
   Kept **packed**, unpacked the moment `eye` opens it. Includes NixOS's patches (the exact code that runs), each
   with its fingerprint. Pieces with no source: NixOS-written files show their recipe; closed firmware and NVIDIA's
   closed parts are marked "closed" on the map, with where they came from.
2. The map: per program, its files, what it needs, what needs it (from Nix's own records).
3. `eye NAME` (its code and place on the map), `eye edit NAME` (an editable copy), `eye build NAME` (rebuild just that
   program from your copy and switch; the kernel needs a restart). NixOS's store stays read-only: "live" = rebuild and
   switch in seconds.

Mantle of Lies (built):
4. The room engine: microvm.nix, rooms written in configuration.nix, run on QEMU/KVM.
5. Permissions per room: internet (none / through the net room), hardware handed over (Wi-Fi card, GPU, USB, sound,
   camera, mic), shared folders (read / write), memory and processor limits, throwaway or kept, more later.
6. The mainframe listed and limited like a room; the net room; other-OS saves (Windows: a full virtual PC), games
   save (GPU via vfio). One save at a time + the net room.
7. Saves: a save is a btrfs snapshot of a room; copy, run, delete.

Where is my eye, part 2 (built: `mask/where-is-my-eye/recorder/`):
8. The recorder: eBPF watcher (C) recording program starts, file reads/writes, network, program-to-program messages,
   with full contents, allowed/refused; on its own btrfs part.
9. The cleaner: size and time limits; big, useless, old records go first.

Last (built: `mask/needle/extensions/eye/`, `mask/lantern/configs/golem5.conf`):
10. Needle and Lantern onto Golem 5: the eye shown through Needle (map, code, record, edit-and-build), Mantle of Lies
    through Lantern (saves and rooms, start/stop, permissions written into configuration.nix and rebuilt).

### Small choices made while building (22 Dec 2026; change any of them)

- Your changes to a program are kept as one small patch (`mask/where-is-my-eye/edits/`), laid on at every build, so they
  survive updates. Only the edited program is rebuilt.
- The recorder leaves out what's typed at a password question, and the contents of the programs that check passwords.
  Everything else goes in, private things too. It's on by default: 2 GB, 7 days (`golem.eye.record`).
- "Its own btrfs part" = a subvolume, `/record`.
- Mantle of Lies is off until ticked in the installer or `golem.mantle.enable = true;`.
- The net room takes the Wi-Fi card when the PC can hand it over. If it can't, or the net room stops, the mainframe has it.
- Rooms have a read-only program disk of their own: they never see the mainframe's `/nix/store`.
- Needle and Lantern were copied from Golem4 into `mask/`. Lantern starts by typing `lantern`; the start stays a text screen.
- Needle's `map` extension (it asks the older Mask, on Guix) isn't installed here: `eye` stands in for it, on its keys.
