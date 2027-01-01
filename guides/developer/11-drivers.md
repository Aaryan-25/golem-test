# 11. Drivers

The firmware runs screen, keys, disk and USB. Our own drivers are for what it does nothing with. All go through `drivers/board/chip.c`.

**The one rule:** a driver that could stop the PC writes a note `golem\NAME-trying` before it touches the chip, sets the alarm clock, and takes both away afterwards. If the note is there at the next start, it isn't tried again by itself. `NAME again` allows it.

**The CRT** (`drivers/screen/glass.c`, `crt.c`) isn't a driver for a chip. It puts Golem in the place of the firmware's order `Blt`, through which every dot goes: the firmware's letters, Lantern, Eye, Spider, extensions, rooms. The clean picture lives in memory (`g_clean`). Whoever reads the screen gets that one, so photos and the pointer work as before. Traps:

- Ask for the place of `Blt` each time (`get64(picture + 16)`), as all programs do. One that remembers it from before draws past the CRT.
- `glass_order` runs in the middle of other programs' work, and `glass_tick` out of the timer. Both may only use what begins with `g_`.
- The memory of the screen itself isn't clean any more. Never read it directly.

**What works on the Dell, and what nobody has tried there:**

| Folder | Part | State on the Dell |
|---|---|---|
| `power` with `board` and `tongue` | battery, by running the firmware's own small language | works |
| `touch`, `pointer` | touchpad, mouse, the pointer | works |
| `screen`: light | brightness | works |
| `wifi` | Intel 7265 | works |
| `screen`: picture, `board` | fast picture, looking | works |
| `screen`: glass, crt | the CRT over everything | works: 17 ms for a whole new picture, 1.8 ms when only the static moves |
| `power`: nap | sleep: dark, and at rest | rests, but once only went dim |
| `sound` | sound | works from the loudspeaker. The Dell's headphone plug is broken |
| `blue` | Bluetooth | listening works, headphones not tried |
| `keys` | keyboard | `keys try` works, `keys on` not tried |
| `power`: clock | finer clock | not tried |
| `usb` | USB beside the firmware, loudspeaker, webcam | looking works. Sound and pictures not tried: `usb beside on` may cut off the pendrive |

A script without a test says so in its own first lines ("NOT TRIED YET"). Don't take that away before a report from the Dell shows that it works.

**Staying joined** (`drivers/wifi/stay.c`). The box hands out a new key every few minutes, and throws out whoever doesn't answer in time. So a timer reads the chip four times a second while another program is open. While Golem itself works, `stay_free` is 0 and the timer does nothing: two of them at the chip at once would lose letters. Whoever adds a way into Golem from another program (like `lantern_asks`, `carry_packets`) that may use the internet has to set `stay_free` to 0 first, and to 1 at the end.
Joining never gives up for good. After three starts that stopped in the middle, it only waits longer (`wifi_again`), and says so.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `drivers/board/chip.c` | Everything that talks to a chip goes through it. A wrong place read can stop the PC | `chip`, `chip 8086:5a85` |
| `drivers/board/tables.c, disk.c, measure.c` | Only looking | `tables`, `disk`, `measure` |
| `drivers/tongue/hardware.c, names.c, orders.c, run.c, things.c, tongue.c, values.c, words.c` | The battery and the touchpad: both are found through the firmware's language | `test/drivers/dell.py` runs the Dell's own tables with a pretend helper chip |
| `drivers/power/battery.c` | HEALTH's line, the warning, `battery` | the same, and `battery` on the Dell |
| `drivers/power/clock.c` | How well the processor rests while Lantern moves | `clock on`, `mantle measure` on the Dell |
| `drivers/power/nap.c, sleep.c` | A lamp that doesn't come back: the alarm clock restarts the PC then | `test/drivers/sleep.py`, by hand and with a lamp that stays dark |
| `drivers/screen/light.c` | The brightness. Under 10 % he couldn't see how to go back | `light 60`, wait ten seconds: does it go back? |
| `drivers/screen/picture.c` | How quickly anything appears | `measure` before and after |
| `drivers/screen/glass.c, crt.c` | Every dot of every program goes through it | `crt try` in a task: how long one takes, and a photo |
| `drivers/touch/finger.c, pad.c, touch.c` | The touchpad | `test/drivers/touch.py`; `touch try` on the Dell |
| `drivers/pointer/arrow.c, mouse.c, moves.c` | The pointer in four programs. It must be hidden before anything else is drawn | Move it over text in Needle, and over sand in Lantern |
| `drivers/keys/bytes.c, doors.c, keys.c, try.c` | If our driver has the keyboard and is dead, only the power button helps. `keys-ours` and `keys-trying` are the net | `test/drivers/keys.py`, then `keys try` on the Dell |
| `drivers/sound/chip.c, codec.c, play.c, sound.c` | Noise at night. A task is always silent | `test/drivers/sound.py` and `hear.py` measure what was played |
| `drivers/blue/agree.c, blue.c, chip.c, headset.c, pair.c, pipes.c, squeeze.c, talk.c` | The chip needs its maker's file, exactly the right one | `test/drivers/blue_mock.py` |
| `drivers/usb/look.c, cam.c` | Only looking | `usb`, `cam` |
| `drivers/usb/rows.c, own.c` | Our own USB driver may never take the controller that Golem's pendrive hangs on | `test/drivers/usb.py`, with two controllers |
| `drivers/usb/beside.c, pipe.c, faces.c, loud.c, photo.c` | It borrows the firmware's own row of orders. If that goes wrong, the pendrive is gone | Nowhere yet. Not on the Dell without his yes |
| `drivers/wifi/air.c, chip.c, hands.c, join.c, kept.c, networks.c, pick.c, program.c, shelf.c, stay.c, talk.c, wifi.c, wpa.c` | His internet | `test/drivers/wpa.py` for the locks, `wifi_mock.py` for the chip; then `wifi list` on the Dell |
