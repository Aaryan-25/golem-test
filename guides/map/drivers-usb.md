# The map: `drivers/usb/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
9 scripts, 79 pieces.

## `drivers/usb/beside.c`

beside the firmware's driver: one device, and a borrowed row of orders

*It goes on in drivers/usb/pipe.c, drivers/usb/faces.c.*

One more pipe on the USB controller, beside the firmware

WHY: a USB loudspeaker and a webcam need a steady stream: a piece at every tick of the clock. The firmware can't carry that. Our own driver (drivers/usb/own.c) could, but it takes the whole controller, and Golem's own pendrive hangs on the only one the Dell has. So here the firmware KEEPS the controller, and the pendrive. We only add one pipe to a device that the firmware has set up already.

NOT TRIED YET, on no PC and on no pretend PC: written on 24 Dec 2026. If it goes wrong, the controller can stop, and the pendrive with it. So nothing here writes until you typed "usb beside on" once.

HOW IT STAYS OUT OF THE FIRMWARE'S WAY

```
  OUR PIPE has its own row of notes, in our own memory. Only the bell of that pipe is rung.
  ITS ANSWERS go into a row of answers of our own. The controller has several places to put answers ("interrupters"). The firmware uses number 0; we use number 1, and say so in every note.
  ORDERS to the controller ("this device gets one more pipe") are the difficult part: there is only one row for them, and it's the firmware's. We don't write a new order into it, because the firmware wouldn't know, and would
  write over it. Instead, for a few thousandths of a second:
    1. stop the row of orders. The controller then says in an answer where it stood (number 24, "stopped").
    2. point it to a small row of our own, and give our orders there.
    3. stop it again, and point it back to where it stood. A row may only begin at a multiple of 64 bytes, so up to three old, finished orders in front are turned into "do nothing", and those run once more.
  Meanwhile the firmware may not run (we raise our importance to the highest, with keys_raise from drivers/keys/doors.c). But a HIDDEN part of the firmware (SMM) can't be held back by anybody, and on the Dell it says that it holds this
  controller. If it gives an order in those few moments, there is trouble. That is the risk that is left, and only trying it can tell how big it is.
```

```
  usb look beside     only reads: are all places there?       usb beside on, off     may it be used?
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `get16`, `get32`, `get64` and 4 more); `drivers/usb/look.c` (`xh_get`, `xh_hangs_on`, `xh_is`, `xh_open` and 2 more); `drivers/keys/doors.c` (`keys_lower`, `keys_moment`, `keys_raise`); `drivers/usb/rows.c` (`xh_put`, `xh_put_long`, `xh_until`); `drivers/board/chip.c` (`chip_open`, `chips_ask`); `drivers/tongue/things.c` (`flip`)
- **Used by:** `drivers/usb/faces.c` (`be_device`, `be_long`, `be_note`, `be_open` and 1 more); `drivers/usb/pipe.c` (`be_orders`)
- **On the pendrive:** `golem\usb-beside`
- **It keeps:** `bm`, `be_on` (our memory: taken once, and kept until the PC restarts; 1 = our pipe is open); `be_stuck` (1 = the controller may still use our memory: then never again until a restart); `be_slot`, `be_kept`, `be_where` (the device's number, what the controller keeps about it, and our pipe's number); `be_order`; `be_at`, `be_turn`, `be_seen`, `be_seen_turn` (the next free place in the row of the pipe, and the next answer, each with its turn); `be_clock` (where the clockwork of number 1 is); `be_before`, `be_table`, `be_tables` (a copy of the firmware's row of answers; where its list of pieces is, and how many); `be_broken` (1 = the row of orders couldn't be put back)

| Piece | Line | What it does |
|---|---|---|
| `be_long` | 45 | read eight bytes of the chip. |
| `be_note` | 47 | the file that says "trying". |
| `be_open` | 51 | the controller that this device hangs on. It only reads. 1 = everything that is needed is there, else xh_why says what isn't. |
| `be_device` | 80 | which number did the firmware give the device at this port (counted from 1)? Exactly one must fit, straight at the controller and not behind a hub. |
| `be_port` | 92 | at which port of the controller is this thing? 0 = behind a hub, or it doesn't say. |
| `be_row` | 104 | piece number i of the firmware's answers, copied to be_before (way = 0), or searched for a new "stopped" (way = 1). The answer is where the row of orders stood. |
| `be_halt` | 119 | stop the row of orders, and say where it stood. 0 = that isn't known. |
| `be_orders` | 126 | "many" orders (at most 3) that lie at "list_" (16 bytes each), one after another. 1 = the controller did all of them. Our importance is the highest in here: no files, no memory, no words. |

## `drivers/usb/cam.c`

the webcam. Only a look: what could it do?

THIS TAKES NO PICTURE, and the webcam's little light stays off. It only asks the webcam what it can do, with the same harmless question that the firmware asks everything that is plugged in: "tell me about yourself". The firmware carries the question (golem/online/way.c says how).

WHAT COMES BACK is a row of notes, one behind the other. Each note begins with its own length (1 byte) and its kind (1 byte), so we walk from one to the next. Every length is checked before it is believed: a webcam can be broken, and the row can be cut off. The rules for webcams are open and the same for all makers (they're called UVC).

FACES, SETTINGS, PIPES: a webcam has two faces: one for orders, one for pictures. The picture face has several SETTINGS. In setting 0 nothing flows; in the others a pipe is open, and every setting keeps more room free on the USB wire than the one before. There are two kinds of pipes:

```
  bulk          everything arrives, but nobody promises when. The firmware can carry this kind
  isochronous   a piece at every tick of the clock, 8000 a second, whether somebody is ready or not. What is missed is gone
```

WHY THE FIRMWARE CAN'T CARRY THE SECOND KIND: its list of USB offers does have two lines for it (at 32 and 40). But the well-known firmware that most others are made from only answers "I can't do that" there, for this kind of USB controller, and no part of a firmware needs it. We don't try it out here. That is read and thought, not measured on the Dell. So a webcam with isochronous pipes needs a USB driver of our own (drivers/usb/own.c), and that one may not run as long as Golem's pendrive hangs on the same controller.

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get16`, `get32` and 5 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`)
- **Used by:** `drivers/usb/faces.c` (`cam_ask`); `drivers/usb/photo.c` (`cam`)
- **It keeps:** `cam_steady`, `cam_bulk`, `cam_best` (was there an isochronous pipe, a bulk pipe; the most bytes a tick)

| Piece | Line | What it does |
|---|---|---|
| `cam_ask` | 25 | one question to a device about its notes. "kind" 1 = the device itself, 2 = the whole row. 1 = it answered. |
| `cam_letters` | 34 | four letters that name a kind of picture, like YUY2. Anything that isn't a letter becomes a point. |
| `cam_rate` | 40 | how many pictures a second. The webcam says how long one takes, counted in ten-millionths of a second. |
| `cam_size` | 48 | one size of picture. "p" is its note, "l" how long the note is, "at" where the times are in it (this differs between the kinds). |
| `cam_pipe` | 65 | one pipe of the picture face in one setting. |
| `cam_notes` | 82 | walk along the row "d", which is "n" bytes long, and say what is in it. 1 = the row was whole. |
| `cam_one` | 120 | one webcam, asked over this face. "d" is what the firmware knows about the device. |
| `cam` | 147 | what happens when you type it. A webcam is known by its orders face (group 14, kind 1), and each webcam has one of those. |

## `drivers/usb/faces.c`

the safety note, the command usb beside, and finding a face of a device

*It belongs to drivers/usb/beside.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `fill`, `get16` and 6 more); `drivers/usb/beside.c` (`be_device`, `be_long`, `be_note`, `be_open` and 1 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `golem/screen.c` (`show`, `show_line`, `show_number`); `drivers/keys/doors.c` (`keys_doors_close`, `keys_doors_open`); `drivers/usb/look.c` (`xh_get`, `xh_port`); `drivers/tongue/things.c` (`flip`); `drivers/usb/cam.c` (`cam_ask`); `drivers/usb/own.c` (`xh_note`)
- **Used by:** `drivers/usb/loud.c` (`be_may`, `be_over`, `us_find`, `us_order` and 1 more); `drivers/usb/photo.c` (`be_may`, `be_over`, `us_find`, `us_order` and 1 more); `drivers/usb/look.c` (`be_command`)
- **It keeps:** `us_face`, `us_handle`, `us_number`, `us_row_size`, `us_speed`, `us_row`

| Piece | Line | What it does |
|---|---|---|
| `be_may` | 6 | may we write to it at all? Always asked first. It also puts the safety note there; be_over takes it away. |
| `be_over` | 26 | the end, good or bad: close our doors, and take the note away. |
| `be_look` | 33 | usb look beside. NOTHING here writes. |
| `be_command` | 66 | the words of "usb" that belong here. 1 = it was one of them. |
| `us_find` | 85 | the first face of this group and kind (14, 2 = a webcam's pictures; 1, 2 = sound that flows). us_row: all the notes of its device. 1 = found, and its controller can be used. |
| `us_order` | 118 | an order or a question to it, carried by the firmware. 1 = done. |
| `us_pace` | 128 | how often is it this pipe's turn? In steps of the controller: 2 to the power of this, in eighths of a thousandth of a second. |

## `drivers/usb/look.c`

the USB ports: looking, and the command usb

*It goes on in drivers/usb/rows.c, drivers/usb/own.c.*

The USB controller. A look at it, and a driver of our own

THE CONTROLLER is the chip that everything on USB hangs on. All of today's work the same way, whoever made them (kind 0c03, and the rules are called xHCI), so this is one driver for every PC.

THE DANGER: only one can drive it. Now that is the firmware, and through it Golem reads its own pendrive. If we took the controller away from the firmware, the pendrive would be gone in the middle of everything, and the phone and the keys that hang on it too. The Dell has only one such controller. So there are two halves here:

```
  usb        only looks. It READS the controller's places and writes nothing at all. Safe on every PC, always
  usb own    our own driver. It only starts on a controller that Golem didn't come from and that has no storage on it. On the Dell it therefore always says no, and that is right
```

WHERE ITS PLACES ARE: all in part 0. First what it can do; how long that piece is, its first byte says. Behind it the switches, and one row of 16 bytes for each port. Further on the bells and the clockwork; where those are is written in the first piece.

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `get16`, `get64`, `give` and 2 more); `drivers/board/chip.c` (`chip_card`, `chip_line`, `chip_open`, `chip_read` and 1 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`); `drivers/usb/faces.c` (`be_command`); `drivers/usb/own.c` (`xh_own`)
- **Used by:** `drivers/usb/own.c` (`xh_get`, `xh_hangs_on`, `xh_is`, `xh_open` and 5 more); `drivers/usb/beside.c` (`xh_get`, `xh_hangs_on`, `xh_is`, `xh_open` and 2 more); `drivers/usb/faces.c` (`xh_get`, `xh_port`); `drivers/usb/pipe.c` (`xh_get`); `drivers/usb/rows.c` (`xh_get`); `golem/commands/run.c` (`usb`)
- **It keeps:** `xh`, `xh_handle` (the controller, and the firmware's name for it); `xh_base`, `xh_ports`, `xh_slots` (where the switches begin, how many ports, how many devices at most)

| Piece | Line | What it does |
|---|---|---|
| `xh_get` | 29 | read one of the controller's switches. |
| `xh_port` | 31 | the state of port number i, counted from 0 |
| `xh_way` | 37 | that row for one of the firmware's things. 0 = it has none. |
| `xh_way_long` | 39 | how many bytes it has, without the end mark (kind 7f). 0 = it makes no sense. |
| `xh_hangs_on` | 48 | does this thing hang on that controller? Then its way begins with the controller's whole way. |
| `xh_open` | 57 | take a chip in hand and find its pieces. It only reads. 1 = its places can be read and make sense. |
| `xh_speed` | 71 | the speeds of USB, in words. |
| `xh_extras` | 83 | a chain of notes about special things. Each says how far it is to the next (counted in fours; 0 = the last one). At most 64, so it always ends. |
| `xh_thing` | 111 | what is this, in words? "kind" is the group a face says it belongs to. |
| `xh_known` | 123 | what the firmware knows on this controller. It only looks into the firmware's own notes. The port is by the firmware's count; every number after it is a port of a hub. |
| `xh_look` | 140 | everything about one controller. NOTHING here writes to it. |
| `xh_is` | 165 | is this chip a controller that works our way? |
| `usb` | 170 | what happens when you type it. |

## `drivers/usb/loud.c`

USB loudspeakers

*It goes on in drivers/usb/photo.c.*

What flows without a pause over USB: loudspeakers, and the webcam's pictures

Both stand on drivers/usb/beside.c, so they only work after "usb beside on". NOT TRIED YET, on no PC: written on 24 Dec 2026.

A PIECE of the stream goes at every tick, whether it's ready or not. So many pieces are handed over ahead of time, and each one that is finished makes room for the next. If a piece gets lost nobody sends it again: in sound that's a small click, in a picture a wrong line. That's how USB wants it.

```
  sound usb                a tone through a USB loudspeaker      sound usb FILE.wav    a file. Esc: stop
  cam photo                one picture from the webcam, kept as photos\DATE.bmp. Its light goes on. Only when you type it: never in a task
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`alarm_clock`, `copy`, `fill`, `get16` and 3 more); `drivers/usb/pipe.c` (`be_add`, `be_begin`, `be_done`, `be_end` and 2 more); `drivers/sound/play.c` (`sound_loud`, `tone_into`, `wav_into`, `wav_look` and 1 more); `drivers/usb/faces.c` (`be_may`, `be_over`, `us_find`, `us_order` and 1 more); `golem/screen.c` (`key_now`, `pause`, `show`, `show_line` and 1 more); `carapace/health/check.c` (`since`, `ticks`); `golem/ears.c` (`ear_part`); `golem/files.c` (`read_file`)
- **Used by:** `drivers/sound/sound.c` (`sp_command`)
- **It keeps:** `sp_face`, `sp_setting`, `sp_pipe`, `sp_size`, `sp_times`, `sp_pace`, `sp_tunes`, `sp_first`, `sp_loud`

| Piece | Line | What it does |
|---|---|---|
| `sp_look` | 20 | go through the device's description, and find the setting with this sound. |
| `sp_run` | 53 | "all" moments (4 bytes each) that lie at "from". 1 = they were carried. |
| `sp_play` | 89 | play this through a USB speaker or headset. |
| `sp_command` | 115 | sound usb, or sound usb FILE. |

## `drivers/usb/own.c`

our own USB driver: one device in our hand, from taking it to giving it back

*It belongs to drivers/usb/look.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get16` and 8 more); `drivers/usb/look.c` (`xh_get`, `xh_hangs_on`, `xh_is`, `xh_open` and 5 more); `drivers/usb/rows.c` (`row_new`, `row_place`, `xh_ask`, `xh_carry` and 4 more); `golem/screen.c` (`pause`, `show`, `show_hex`, `show_line` and 1 more); `drivers/board/chip.c` (`chip_card`, `chip_line`, `chip_open`, `chips_ask`); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `golem/online/usb.c` (`usb_look`)
- **Used by:** `drivers/usb/faces.c` (`xh_note`); `drivers/usb/look.c` (`xh_own`)
- **On the pendrive:** `golem\usb-trying`
- **It keeps:** `xh_device_on` (1 = it has a number, which must be given back)

| Piece | Line | What it does |
|---|---|---|
| `hand_new` | 6 | a new note to hand over about the device. "which" says which parts of it count. |
| `hand_pipe` | 8 | describe one of a device's pipes to the chip: which list, how big its pieces are. |
| `xh_begin` | 17 | a device at port i gets its number and its address. 1 = it can be talked to. |
| `xh_finish` | 52 | give the device's number back, so that the memory is free for the next one. 0 = the controller doesn't answer any more, then stop. |
| `xh_pipes` | 59 | open the two bulk pipes, and choose the device's setting number "chosen". 1 = open. |
| `xh_talk` | 70 | read what the device says about itself, and show it. With "words", and if it is a plain serial line (0403:6001), send them through it and show what comes back. |
| `xh_reset` | 125 | stand still, and forget everything. 1 = it did. |
| `xh_wake` | 131 | our memory, the reset, and our rows. The firmware has let go before. 1 = it runs, for us. |
| `xh_give_back` | 169 | stop it, and only then give our memory back. If it doesn't stop, it may still write there: then that memory stays its own. |
| `xh_any_disk` | 182 | is there anything on this controller that the firmware reads and writes as a disk, or storage it doesn't use? When something can't be asked, the answer is yes. |
| `xh_no` | 198 | why our driver may not have this controller. 0 = it may. "home" says whether we know at all which chip Golem's own pendrive hangs on: if we don't, the answer is always no. |
| `xh_note` | 209 | the file that says "trying". |
| `xh_own` | 212 | the command "usb own". It looks for a controller that is free, says why the others aren't, and drives the first free one. |

## `drivers/usb/photo.c`

a picture from the webcam

*It belongs to drivers/usb/loud.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_date`, `copy`, `fill` and 8 more); `drivers/usb/pipe.c` (`be_add`, `be_begin`, `be_done`, `be_end` and 2 more); `drivers/usb/faces.c` (`be_may`, `be_over`, `us_find`, `us_order` and 1 more); `golem/screen.c` (`key_now`, `pause`, `show`, `show_line`); `carapace/health/check.c` (`since`, `ticks`); `golem/files.c` (`make_folder`, `write_file`); `drivers/usb/cam.c` (`cam`); `golem/ears.c` (`ear_part`)
- **Used by:** `golem/commands/run.c` (`cam_command`)
- **It keeps:** `ph_kind`, `ph_which`, `ph_time`, `ph_setting`, `ph_pipe`, `ph_size`, `ph_times`, `ph_pace`

| Piece | Line | What it does |
|---|---|---|
| `ph_look` | 11 | which number have that kind and that size? |
| `ph_choose` | 27 | which way of the camera fits best into the room the USB line has? |
| `ph_take` | 45 | let it flow, and put the pieces together until picture number PH_THROWN + 1 is whole. In front of each piece stand a few bytes: how many, and marks (1 changes with every picture, 64 = something went wrong). |
| `ph_keep` | 71 | only the light of each dot, as a BMP with 256 greys (the lowest line first). |
| `cam_photo` | 91 | one photo. Only when you ask at the keys, never from a task. |
| `cam_command` | 124 | what happens when you type cam. |

## `drivers/usb/pipe.c`

a pipe for pictures and sound, beside the firmware's driver

*It belongs to drivers/usb/beside.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get32` and 5 more); `drivers/usb/rows.c` (`xh_put`, `xh_put_long`); `drivers/usb/beside.c` (`be_orders`); `drivers/usb/look.c` (`xh_get`)
- **Used by:** `drivers/usb/loud.c` (`be_add`, `be_begin`, `be_done`, `be_end` and 2 more); `drivers/usb/photo.c` (`be_add`, `be_begin`, `be_done`, `be_end` and 2 more)

| Piece | Line | What it does |
|---|---|---|
| `be_kept_pipe` | 6 | what the controller keeps about our pipe. |
| `be_piece` | 8 | where in our memory piece number i lies. |
| `be_free` | 10 | the second place for answers off. Not if the controller may still write there. |
| `be_begin` | 16 | one more pipe for the device. "pipe" as the device says it; "size": how big a parcel, "times" how many of them at a tick (1 to 3); "pace": one tick every 2^pace eighths of a thousandth of a second. 1 = it's open. |
| `be_add` | 49 | piece number be_at of the stream goes on its way: "size" bytes at be_piece(be_at), in parcels of "each". (Bit 31: as soon as you can. 32: tell us when it's done. 1 &lt;&lt; 22: at the second place.) |
| `be_ring` | 60 | tell the chip that there's something new in the list. |
| `be_done` | 63 | the next piece that is finished: its number + 1, 0 = none yet. xh_code says how it went, and xa_state (its lowest 24 bits) how many bytes were missing. |
| `be_end` | 79 | stop the pipe, and take it away again. Only then our memory goes back. |

## `drivers/usb/rows.c`

our own USB driver: its rows of orders

*It belongs to drivers/usb/look.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get32`, `put32` and 1 more); `drivers/board/chip.c` (`chip_write`); `drivers/usb/look.c` (`xh_get`); `golem/screen.c` (`pause`)
- **Used by:** `drivers/usb/own.c` (`row_new`, `row_place`, `xh_ask`, `xh_carry` and 4 more); `drivers/usb/beside.c` (`xh_put`, `xh_put_long`, `xh_until`); `drivers/usb/pipe.c` (`xh_put`, `xh_put_long`)
- **It keeps:** `xm`, `xm_pages`, `xh_was`; `xr_at0`, `xr_at1`, `xr_at2`, `xr_at3`, `xr_turn0`, `xr_turn1`, `xr_turn2`, `xr_turn3`; `xa_at`, `xa_turn` (the same for the row of answers); `xa_state`, `xa_control` (the last answer); `xh_bells`, `xh_clock`, `xh_note_size`; `xh_slot`, `xh_code`; `xh_why`

| Piece | Line | What it does |
|---|---|---|
| `xh_put` | 44 | write to the USB chip. |
| `xh_put_long` | 46 | put 8 bytes into the chip, the lower half first: that's the rule. |
| `xh_until` | 48 | until these bits are what we want, at most so many thousandths of a second. 1 = they are. |
| `row_place` | 54 | where a row lies. |
| `row_keep` | 56 | remember how far we are in a list, and which way round its marks count now. |
| `row_new` | 64 | begin a list from the start. |
| `row_add` | 67 | one more note at the end of a row. "what" and "size" are its first parts, "control" the last one (without the turn). The answer is where it lies. |
| `answer_next` | 82 | the next answer, at most so many thousandths of a second later. 1 = there is one. |
| `answer_for` | 98 | wait for the answer of this kind, and step over others (a port changed, for example). Only answers about our device count. |
| `xh_order` | 109 | one order to the controller itself. 1 = done. |
| `xh_ask` | 116 | one question or order to the device, over its pipe for orders. The first byte's top bit says that it answers. What is carried lies at XM_DATA. 1 = done. |
| `xh_carry` | 129 | a bulk pipe: "size" bytes (at most 4096) at XM_DATA, in or out. "pipe" is its number as the device says it. The |
