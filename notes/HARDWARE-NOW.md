# HARDWARE: where the work stands (23 Dec 2026, 23:55)

For whoever goes on as the HARDWARE chat, also from another account. Read `DECISIONS.md`, `CHATS.md` and `chats/HARDWARE.md` first, then this.

**His words:** "You dont need my yes for anything, just of the keepers" (20:16). "U r responsible for my devixes health, performance, and drivers. No need to stop" (20:31). "Never wait, keep building something and use your slots wisely" (20:59).
"Dont stop till the next few hours, untill the pc is ready for a install, and I have efficient performance, and brilliant health, as compared to a macbook" (21:22). The pointer in Lantern and Spider isn't this chat's job (21:19): that's LOOKS.

**Only one chat works as HARDWARE at a time.** The first one has a wake-up at midnight (24 Dec, 00:00). If another one has gone on by then, it should see that here: write below who works, and since when.

## Everything is on `main` (Golem 33). `hardware-next` and `speed` are joined

Measured on the Dell, 23 Dec, before and after: processor 1094 -> 2288 MHz; one whole picture 69 -> 2.7 ms; asleep while waiting 0 -> 100%; heat 46 -> 48 C; copying memory 2252 -> 2569 MB a second.

| Part | Command | State |
|---|---|---|
| Faster mode | `speed` | **works on the Dell** (22:04), at every start, with the watch on its heat |
| The way to the screen | `picture` | **works on the Dell**: the firmware is asked for "write-combining" memory (`drivers/picture.c`) |
| Rest while waiting | (always) | `rest_now` in `golem/screen.c` (the order hlt). The firmware's own waiting ran in circles. While Lantern moves, it still waits between pictures at full power: the firmware's clock only ticks 18 times a second, too slow for 30 pictures |
| Wi-Fi: chip and its program | `wifi start` | **works on the Dell** (22:13) |
| Wi-Fi: the networks around | `wifi list` | **works on the Dell** (22:13): 40 networks |
| Wi-Fi: join | `wifi join`, `wifi on`, `off`, `kept`, `forget` | **works on the Dell** (23:27): updates and reports go over it, no phone |
| Sound | `sound tone` | **heard on the Dell**, from its own loudspeaker (21:42). The plug isn't tried |
| Battery | `battery` | answers on the Dell: 100% full, 12.7 V, but only 0.1 of 3.6 Ah. Worn out, or the gauge is wrong: he was asked how long it lasts |
| Touchpad | `touch`, `touch try`, `touch on` | found on the Dell and gives its text. `touch try` needs his finger |
| Brightness | `light` | looking works. Changing: he said yes to everything (21:49), but not while he may be asleep |
| Disk inside | `disk` | reads it right: Windows in two big parts (61 and 55 GB), 1 MB free |

### Wi-Fi, for whoever goes on

- `drivers/wifi.c` (chip, Intel's file, letters), `networks.c` (listening), `wpa.c` (AES, SHA-1, the locks), `join.c` (joining, handshake, packets). `golem/internet.c` uses it when no phone is plugged in (`air`).
- After `wifi join` failed: `golem/wifi-last.txt` on the pendrive says how far it came (no name, no password). A task can `show` it. "last" = how the last packet went (its lowest two digits: 01 or 02 = it arrived).
- Learned on the real chip: blocks of its program from 40000 to 57fff need the extra memory opened; its address has to be read as one piece of 2048 bytes; both cost one try each.
- The kept network: `golem/token-wifi.txt` (name and master key). Its name begins with "token" on purpose: tasks and reports can't read such a file. In reports the names of networks and half of the address stay out.
- Tests: `test/drivers/wifi_mock.py` (pretend chip and box), `test/drivers/wpa.py` (the official examples).
- Not there: WPA3, networks without a lock, faster kinds of Wi-Fi than 54 million bits a second, saving power.

**His words, 23 Dec, 23:08 to 23:10:** "Wifi works", "Touchpad works", "The battery is worn out. The headphone jack never worked. I have bluetooth ones." So: the battery driver is right (2% is true), the plug needs no more work, and Bluetooth headphones are what he uses.

## Late evening, 23:15 to 23:55: Golem 34 to 39, all on the Dell

**His words:** "Brightness works" (23:13), "Let it remember my wifi", "Connect automatically" (23:19), "Try as much as possible: Our own keyboard driver, sleep, Bluetooth, webcam and our own USB driver" (23:14).

- **Wi-Fi is done:** the Dell updates itself and reports over it without a phone. Up to 8 networks are kept; the loudest is joined 4 seconds after the start, 6.5 seconds later it's online. After a restart its box may say "go away" (reason 8) to the connection from before: a try is only lost by that, not all of them. `wifi kept`, `wifi forget NAME`.
- **Brightness** is remembered (`golem/light`), `light forget`.
- **Bluetooth** (`drivers/blue.c`), proven on the Dell 23:46: the chip answers, takes Intel's repairs (22.50.19.14.f, repairs 43), `blue list` heard 3 low-energy things. It goes through the firmware's USB, so it needs no USB driver of ours. **Next: pairing, then sound for his Bluetooth headphones (A2DP, the SBC way of packing sound).** They only answer while they're in pairing mode.
- **Webcam** (`drivers/cam.c`), proven 23:46: MJPEG up to 1280 by 720, YUY2 up to 640 by 480, 30 pictures a second, over an isochronous pipe. A picture needs our own USB driver.
- **USB** (`drivers/usb.c`): `usb` looks, proven 23:46: ONE controller (8086:5aa8), with the pendrive at port 2, the webcam at 4, Bluetooth at 6. Our own driver (`usb own`) works on a pretend PC with a second controller and refuses on the Dell, because it would take Golem's own pendrive away. To use it there, it must first read the pendrive itself (or Golem lives in memory or on the disk inside).
- **Keyboard** (`drivers/keys.c`): `keys` looks, proven. `keys try` (our own driver, held keys, letting go) only on a pretend PC: he has to try it.
- **Sleep** (`drivers/sleep.c`): `sleep look` proven: true sleep S3 exists on the Dell (value 5), "low power S0" doesn't; the processor can rest with mwait 20. `sleep test` and `sleep` (dark, resting, any key wakes it) only on a pretend PC. True sleep isn't begun: afterwards every chip would have to be woken by us.
- `golem.efi` is over 1 MB now: GitHub still gives it (`.raw`). `test/quick.py` passed whole on Golem 37.

## TO BE COMPLETED BEFORE INSTALL (his words, 23 Dec, 23:54: "put them up as something to be completed before install")

- [ ] **Bluetooth headphones**: pairing, then sound (A2DP). The headphone plug is broken, so this is his only way to listen in private
- [ ] **Our own USB driver on the Dell**: it has to read the pendrive itself first, because Golem lives on it
- [ ] **Webcam**: take a picture (needs the USB driver)
- [ ] **Keyboard by our own driver**: `keys try` worked on the Dell (his words, 24 Dec, 13:58). Using it all the time (`keys on`) is on the branch `hardware-rest`, not tried
- [ ] **Sleep**: he tried it on the Dell, 23:54: "The screen got dimmer not dark". By hand, both `sleep` and `sleep test` go dark only if `golem/light-works` is there (he pressed y once after `light 60`) and no note `golem/sleep-trying` was left; else 10%. So first: `light 60`, y, `sleep` again. Still only dim? Then look into `drivers/sleep.c`
- [ ] **True sleep (S3)**: not begun
- [ ] **Small Linux in Mantle** on the Dell's real Intel (branch `mantle`, `mantle linux test`)

Install itself still waits for his own word, and for his choice: beside Windows, or the whole disk.

## Mouse, touchpad, speakers, webcam (his words, 24 Dec, 12:21)

"When will my touch pad work? I need to use the mouse as well. Connecting speakers, mouse, webcam, to the usb cable." And at 12:26: "Go ahead and build it all." So his yes for all of it is there.

- **Touchpad and USB mouse: built** (branch `pointer`, `golem/pointer.c`), on the Dell from 14:00.
- **USB speakers and webcam: to be built.** They need a steady stream (isochronous), which the firmware can't carry.

**The trouble:** the Dell has ONE USB controller, and Golem's own pendrive hangs on it. `usb own` (drivers/usb.c, 478) refuses there, rightly.

**Two ways. Both are only thought, nothing of it is tried:**
1. **Beside the firmware (look at this first).** The firmware keeps the controller, and the pendrive. We only add ONE pipe to a device that it has already set up: our own row of notes for that pipe in our own memory, and one order ("this device gets one more pipe") put into the controller's row of orders.
   Then only the bell for our pipe is rung. A sound stream needs no answers at all: where the controller is stands in the device's own notes, which can be read.
   To find out by reading only (safe, in a task): where the list of devices lies (the switch at 48 can be read back), where the firmware's row of answers lies (the clockwork), and in it the last "order done", which says where its row of orders is. That one can't be read from the controller directly.
   Open and dangerous: the Dell's firmware has a hidden part that holds the controller too (`usb` said so). If both write into the row of orders at the same moment, the controller stops, and with it the pendrive. So: between two of the firmware's looks, with the clock's interruptions held back, and always the safety note `golem\usb-trying`.
2. **Taking it over whole.** Then our driver must also carry the pendrive, for the firmware's own file reader (its BlockIo). Every byte of Golem goes through it: one mistake can damage his files. Only if way 1 can't work.

**Steps, each tried on a pretend PC first** (QEMU: `-device usb-audio`, `usb-storage` on the same `qemu-xhci`; it has no webcam):
1. `usb look beside`: only reads, and says whether all places are found. The first thing for the Dell.
2. One pipe beside the firmware on the pretend PC, while files are read and written all the time (compare every byte).
3. USB speakers: `sound` chooses them when they're plugged in. (Kinds: class 1; 48000 a second, 16 bits, two ears is enough.)
4. The webcam: the same towards us; a picture as MJPEG or YUY2, shown in black and white (`needle/own/view.c` can already make the dots). Its light goes on, so only when he asks for it, never in a task or at night.
Never on his real pendrive before step 2 has run for a long time without one wrong byte, and tell him first.

## INSTALL (branch `install`, 24 Dec, 14:42 to 15:20). Not joined

His decision, 24 Dec, 14:42: "Give golem the whole.disk." So Windows goes. `carapace/install.c` says how.
- `install` only looks. `install start` (by hand, never in a task, only after typing: erase the whole disk). `install copy`: goes on after a cut. `backup`: onto a second pendrive.
- **Tried on a pretend PC** with a 119 GB disk like the Dell's: a wrong sentence writes nothing; the whole way; both file systems checked with fsck; it starts without the pendrive, builds Golem there and restarts into it; the power cut while copying, then `install copy`; the pendrive's second part comes along; names with accents, the rupee sign and Hindi.
- **Not tried:** the Dell's own disk and firmware; the power cut while the disk is being divided; the line in the Dell's list of what it starts.
- Before the Dell: `install` in a task (it only looks): does it find exactly one disk, with 119 GB? The Bluetooth, sleep and battery lines of Golem 57 should be tried first too.
- `MUST-STAY.md`, G2 and G3 stay as they are until the install itself: only his own hand types the sentence.

## Golem 57 (24 Dec, 14:45): the new hardware, joined with `pointer`

**On a pretend PC:** `clock on` (500 ticks a second), `keys on` with real key presses, `sleep`, `sleep test`, SETTINGS, the file commands: good. Golem builds itself with it.
**Only compiled, never run:** Bluetooth headphones (`blue pair`, `tone`, `play`), the lamp's power in sleep, the webcam and the USB loudspeaker, the battery's warning.
**`usb beside on` stays forbidden on the Dell.** The pretend PC can't prove it: its controller doesn't show if its row of orders runs, and doesn't say where it stood. `usb look beside` only reads, and is fine. (The first run found a real mistake: the address of the second place for answers was the first one's. Mended.)

| Part | Script | Typing it |
|---|---|---|
| Bluetooth headphones: pairing, kept secret (`golem/token-blue.txt`), sound | `drivers/headset.c` | `blue pair`, `blue tone`, `blue play FILE.wav`, `blue forget` |
| One more USB pipe beside the firmware | `drivers/beside.c` | `usb look beside` (only reads), `usb beside on`, `off` |
| USB loudspeaker | `drivers/stream.c` | `sound usb`, `sound usb FILE.wav` |
| A picture from the webcam (640 by 480, grey, `photos/`) | `drivers/stream.c` | `cam photo` |
| Sleep really dark: the lamp's power off too | `drivers/sleep.c`, `nap_dark` | `sleep test`, `sleep` |
| Our own keyboard driver, all the time, for every program | `drivers/keys.c`, and `efi_main` in `golem/start.c` | `keys on`, `off`, `keep` (at every start) |
| A finer clock, so Lantern rests between pictures | `drivers/clock.c`, and `picture_key` in `lantern/start.c` (LOOKS' folder) | `clock on`, `off` |

**How the pipe beside the firmware works** (way 1 above, but safer): no order is written into the firmware's row. The row is stopped for a moment, the controller says where it stood, our orders run from a row of our own, and it's put back. Our answers go to the controller's second place for answers.
**The danger that is left:** the firmware (American Megatrends) has a hidden part that holds the controller. If it gives an order in that moment, the controller and the pendrive can stop.

**Trying it, in this order:**
1. `test/quick.py`, and Golem's own `build`.
2. `usb look beside` on the Dell (only reads: fine in a task).
3. On a pretend PC: `usb-audio` and `usb-storage` on the same `qemu-xhci`, `sound usb` for a long time while files are written and compared. Not one wrong byte.
4. By hand on the Dell, no USB needed: `blue pair` and `blue tone`; `sleep test`; `clock on`.
5. Only after 3, and with a copy of his files: `usb beside on`, `cam photo`, `sound usb`.

**Not built:**
- **True sleep (S3).** The firmware that Golem stands on (screen, keys, clock, pendrive) is not woken again after S3. Golem would first need its own drivers for all four.
- **`usb own` on the Dell.** Not needed for loudspeakers and webcam any more, if the way above works.
- A Bluetooth mouse; loudspeakers behind a USB hub, or by the newer sound rules (version 2).

## Next, in this order

1. He types: `sleep test`, then `sleep`; `keys try`; `blue list` with his headphones in pairing mode.
2. Bluetooth: pairing, then sound.
3. Rest between Lantern's pictures (needs a finer clock than the firmware's 18 ticks a second).
4. USB of our own for the webcam, true sleep: both big.
5. **Install: only when he says so.** Windows leaves no room now: it would have to make a part smaller first, or he gives the whole disk.

An honest limit: an N3350 can't be as fast as a MacBook. The goal is that Golem gets everything out of the Dell, and that the numbers show it.

## Who works as HARDWARE now

- The first chat, until 23 Dec, 21:40.
- **Another chat, since 23 Dec, 21:44, until 24:00** (his words: "U r the keeper as well for now, try to finih it before 12:00 after that stop"). It is HARDWARE and KEEPER. The first chat: please don't go on at midnight without reading this file.
- Since 24:00: nobody. The next chat writes itself here.
