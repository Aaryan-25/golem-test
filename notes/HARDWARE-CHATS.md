# The hardware (Simple Trick) in four chats and a lead

**Replaced on 23 Dec, 20:00: he wants four chats in all, see `CHATS.md`. One chat does all the jobs below, in order, on one branch, and only KEEPER joins and publishes. The technical notes still count.**

His decision, 23 Dec 2026, 19:52: "devide the work to atkeast 4 chats, so this happens quickly. Our goals are too grand for us." The goal: every part of the Dell works in Golem, with a
driver of our own where the firmware has none. The page DRIVERS (command `health`, then Tab) shows who runs what today. `DECISIONS.md` says how he works: read it first.

| Chat | Branch | Its job, in this order | Its own scripts |
|---|---|---|---|
| **LEAD** (the chat that made Eye and HEALTH) | `main` | 1. `drivers/chip.c`: find a chip, read and write its places, for all four. 2. the health checks that need no driver: screen, keys, second core, whole pendrive. 3. (joining and publishing: KEEPER) | `carapace/health.c`, `eye/health.c`, `drivers/chip.c`, and the lines in `golem.c`, `golem/commands.c`, `golem/start.c` |
| **1 POWER** | `hw-power` | 1. brightness. 2. battery: how full, charging or not, how worn. 3. what waits on the branch `speed`. 4. less waiting at full power. 5. sleep, last | `drivers/light.c`, `battery.c`, `sleep.c`, `golem/speed.c` |
| **2 SOUND** | `hw-sound` | 1. a tone from the loudspeaker. 2. loudness, plug or loudspeaker. 3. playing a sound file. 4. small sounds for Lantern (its look and feel: ask him) | `drivers/sound.c` |
| **3 TOUCH** | `hw-touch` | 1. the touchpad moves a pointer. 2. the keyboard by our own driver (keys held down, special keys). 3. USB by our own driver. 4. on top of that a mouse, Bluetooth, the webcam | `drivers/touch.c`, `keys.c`, `usb.c`, `bluetooth.c`, `webcam.c` |
| **4 AIR** | `hw-air` | Wi-Fi, the hardest: 1. wake the chip and load its maker's file into it. 2. list the networks around. 3. join one with a password (WPA2). 4. the internet part of `golem/internet.c` over it | `drivers/wifi.c`, `wpa.c` |

The numbers of the Dell's chips: graphics (brightness) 8086:5a85, sound 8086:5a98, Wi-Fi 8086:095a, Bluetooth 8087:0a2a, webcam 1bcf:28c0, small lines for the touchpad 8086:5aac 5aae 5ab0.

## Rules for all

- **First list exactly what you'll build, in plain words, and wait for his yes.** Then go on without stopping.
- **Only change your own scripts, on your own branch, never on `main`.** Fetch `main` often. Do you need something elsewhere? Write it under "Asked of each other", and go on with something else.
- **Only KEEPER joins the branches and publishes, only after his yes.** Before publishing: fetch `main`, look that no other "Build Golem 6"
  is running, and write under "Published" what goes out. Whatever is on `main` goes to his Dell by itself.
- **Look before you touch.** The first thing for the Dell only reads, and its report shows what is really there. Only then something that writes to a chip.
- **A driver that may freeze the PC** leaves a note on the pendrive before it tries, and takes it away afterwards. Is the note still there at the next start? Then it isn't tried again (see `golem/speed.c` on the
  branch `speed`: it also has a net for orders the processor refuses).
- **Never write to the disk inside.** Never change the PC's firmware settings.
- **Nothing starts by itself** until he has seen it work: first a command, later maybe at every start.
- **Files from makers** (Wi-Fi needs one) are "closed code": kept with the system, named as such, with where they came from and their licence.
- Golem's small C only, it must build with Golem's own compiler too, and every piece is explained in plain words.
- When you stop, write two lines below: what's done, what's next.

## Where each chat stands

- LEAD: not started
- POWER: not started (the faster processor mode is built, and waits on the branch `speed`)
- SOUND: not started
- TOUCH: not started
- AIR: not started

## Asked of each other

(nothing yet)

## Published

(nothing yet)
