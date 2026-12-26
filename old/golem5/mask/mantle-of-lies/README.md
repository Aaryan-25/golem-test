# Mantle of Lies

Every save is a room: a virtual PC of its own (QEMU/KVM). The mainframe is the room underneath. A room may do nothing
except what `configuration.nix` says (`golem.rooms`). Off until `golem.mantle.enable = true;` (or ticked in the installer).

| Type | What happens |
|---|---|
| `mantle` | every room and what it may do, the mainframe too |
| `mantle run ROOM [SAVE]` | runs it; the room running before is shut down first |
| `mantle enter ROOM` | a shell inside (`exit` leaves) |
| `mantle stop ROOM` | shuts it down |
| `mantle saves ROOM`, `copy ROOM SAVE NEW`, `delete ROOM SAVE` | its saves; copies are btrfs snapshots: instant, no space |
| `mantle wifi` | join a Wi-Fi network (the net room keeps its own list once it owns the card) |

**Permissions per room:** internet, sound, mic, camera, gpu, pci, usb, folders (read / write), memory, processors, disk,
keep (or throwaway). All explained at the top of `../simple-trick/nixos/parts/mantle.nix`.

**The net room** runs beside your room and is the only door to the internet. It takes the Wi-Fi card when the PC allows it
(VT-d on); then the mainframe goes out through it too. If the card can't be handed over, or the net room stops, the
mainframe has it. Everything that passes is recorded in `/rooms/net/.record` (at most 1 GB, oldest first out;
`tcpdump -A -r FILE` reads it).

**The mainframe's limits:** it keeps `golem.mantle.mainframeKeeps` MB of memory; a room that wouldn't leave that doesn't start.

**Another system (Windows):** `kind = "other"`, its image at `/rooms/NAME/install.iso`. It shows itself on the monitor of
the graphics card it was given, or by VNC on `/run/rooms/NAME/screen.sock`.

| File | What |
|---|---|
| `mantle` | the command |
| `room` | the engine: gets a room ready, runs it, cleans up |
| `net-room.nix` | the inside of the net room |
| `test.nix` | GitHub's test |
| `../simple-trick/nixos/parts/mantle.nix` | turns `golem.rooms` into real rooms, and builds the walls |

`eye` shows the rooms' programs on the map; `eye build` changes the mainframe's programs, not the ones inside rooms.
