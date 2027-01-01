# 13. The laptop

Everything here also stands in SETTINGS, PC (chapter 3).

**When a driver ever froze the PC,** Golem remembers it, and doesn't try it again by itself. It says "the PC stopped in the middle of it last time". The same command with `again` behind it allows it: `touch again`, `sound again`, `blue again`, `wifi again`, `keys again`, `sleep again`.

## Brightness

| Command | What it does |
|---|---|
| `light` | how bright it is |
| `light 60` | 60 percent. From 10 to 100 |
| `light up`, `light down` | one step |
| `light forget` | the firmware chooses again, from the next start on |

When it asks whether you can see it, press y within ten seconds: then it stays, also after a restart. Else the old one comes back by itself.
**The screen is too dark to read:** don't press anything for ten seconds. If you had pressed y: type `light 60`, Enter, y without seeing it.

## Sound

| Command | What it does |
|---|---|
| `sound` | the chip, and how loud |
| `sound tone` | one second of a tone. `sound tone 880` is higher |
| `sound song.wav` | plays a file. Esc stops it |
| `sound loud 40` | how loud, 0 to 100. It's remembered |
| `sound parts` | what hangs on the sound chip |

**Only WAV files play:** 16 bits, one or two ears. Make one out of an MP3 on another PC.
**The headphone plug of the Dell is broken.** The loudspeaker works.
**(not tried)** `sound usb` and `sound usb song.wav`: a USB loudspeaker. It needs `usb beside on` first; read what that says.

## Battery

`battery` says how full it is, whether it's charging, how worn it is, and how long it lasts.
Yours holds 2 percent of what it could when it was new. So keep the charger in: without it the laptop goes off within minutes.
At 20 percent the spider writes LOW BATTERY, and again every 5 percent.

## Touchpad

| Command | What it does |
|---|---|
| `touch` | wakes it, and says how it is |
| `touch on`, `touch off` | also after a restart |
| `touch try` | an empty screen, where a pointer follows your finger. Any key ends it |

What the pointer looks like: in Lantern it's the lantern itself, in Needle a spider, in Eye an arrow the eye looks at, and the program Spider hunts it.
**It doesn't move:** `touch`. If it says "the tables know of no touchpad", this PC has another kind. A USB mouse works without anything.

## Sleep

`sleep`, or POWER, SLEEP. The screen goes dark and the processor rests, until you press a key.

- It isn't the deep sleep of other systems: the battery still goes down.
- Wi-Fi is left, and comes back when it's needed.
- While it sleeps, no task and no update comes.
- Dark by itself after a while: SETTINGS, PC, POWER, "Sleep after".

| Command | What it does |
|---|---|
| `sleep test` | five seconds, then it says how well it rested |
| `sleep look` | what the firmware says about sleep. It only reads |
| `sleep again` | the full sleep again, after one that went wrong |

**It only went dim, not dark** (the Dell did that once): `light 60`, y, then `sleep` again.
**It doesn't wake:** press another key, wait ten seconds, then hold the power button.

## Speed and heat

| Command | What it does |
|---|---|
| `speed` | is the faster mode on, how fast, how warm |
| `speed on`, `speed off` | also after a restart |
| `measure` | how fast processor, memory, screen and pendrive are. Three seconds |

The faster mode is on. Above 85 degrees it goes back to the usual speed by itself, below 70 it's fast again.

## The screen

- **`crt on`, `crt off`:** the flat old screen over everything. All its parts: chapter 3, LOOK, CRT. `crt try` says how long one picture takes.
- **`picture`:** is the quick way to the screen on? `picture off` counts from the next start on. Leave it on, unless the PC froze with it.

## Clock

- `date` says the day and the time. The clock is the laptop's own; Golem doesn't set it.
- **(not tried for long)** `clock on` lets the clock tick 500 times a second, so the processor rests between Lantern's pictures. `clock off` puts it back.

## The keyboard with our own driver

**(not tried for long)** The firmware reads the keys. Golem's own driver can too, and then the keys for louder and quieter work.

1. `keys try`: press keys, also several at once. It shows which are down. Esc, or 30 seconds, ends it.
2. `keys on`: Golem's driver has the keyboard, until the next start.
3. Does everything type well? `keys keep`: from now on at every start.

`keys` says who has it now, `keys off` gives it back.
**Nothing comes when you type:** hold the power button. The next start gives the keyboard back.

## Bluetooth headphones

Pairing works on the Dell (27 December 2026). **(not tried)** Whether you hear the tone and the files well.

**Pair them once.** Golem keeps their key, also over a restart: `blue tone` and `blue play` call them by themselves, as long as they're switched on and not joined to your phone. Nothing plays, then nobody is called.
**On a pendrive of Golem's own** they're known too: `install pendrive` asks whether they shall come along. A pendrive without any gets them from the PC's disk at the next start, if it isn't locked.
A room can't use them: it has no Bluetooth, and only an old loudspeaker.

**The page BLUETOOTH** is made like the one for Wi-Fi: SIMPLE TRICK, BLUETOOTH, or type `blue`. Your paired headphones stand on top, then everything that answered.

| Key on the page BLUETOOTH | What it does |
|---|---|
| up, down | another line |
| Enter on headphones or a loudspeaker | pair them. Keep them blinking meanwhile |
| Enter on paired ones | a tone in them |
| Delete on paired ones | forget them, all of them. It asks, and only y does it |
| Enter on "Look for devices" | listen again, about twenty seconds |
| Esc or left | back |

Nothing paired yet: then it listens as soon as the page opens. Phones and other things stand there too, but Golem can only talk to headphones and loudspeakers.

**The same with commands:**
1. Hold the headphones' button until they blink.
2. `blue pair`. Or with a piece of their name: `blue pair sony`.
3. `blue tone`. Then `blue play song.wav`; Esc stops it.

| Command | What it does |
|---|---|
| `blue` | in Lantern the page BLUETOOTH. On the screen where you type: wakes the chip, and says who it is |
| `blue start` | gives it the file it needs from its maker |
| `blue list` | who is around, twenty seconds. That works on the Dell |
| `blue forget` | forgets the headphones |

**Nobody answers:** headphones only answer while they blink; a phone only while its Bluetooth page is open.

## Looking into the PC

These only look, and change nothing.

| Command | What it shows |
|---|---|
| `chip` | every chip. `chip 8086:5a85` shows one |
| `tables` | the firmware's tables. `tables DSDT` shows one |
| `usb` | the USB ports, and what is in them |
| `disk` | the disk inside: its parts, and free places |
| `cam` | which pictures the webcam can take |

**(not tried)** `cam photo` takes a picture with the webcam and keeps it in `photos`. It needs `usb beside on` first, and only works by your own hand, never from a task.
