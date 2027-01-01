# The map: `drivers/sound/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
4 scripts, 37 pieces.

## `drivers/sound/chip.c`

the sound chip: waking it, and putting it to sleep

*It goes on in drivers/sound/codec.c, drivers/sound/play.c, drivers/sound/sound.c.*

Sound

THE PARTS: the sound chip on the board only carries numbers. Behind it, on a thin wire, hangs a second chip, the CODEC, that turns them into sound (in the Dell it's a Realtek ALC3246), with the loudspeaker and the plug for headphones on it. We never talk to the codec directly: we put a letter for it into a row in memory, the sound chip fetches it, and puts the answer into a second row. All sound chips of this kind (0403, "HD Audio") work the same way, whoever made them, so this is one driver for every PC. Intel wrote it down openly.

INSIDE THE CODEC are small stations with numbers, joined by wires. A PIN leads outside (loudspeaker, plug). A CONVERTER turns numbers into sound. Between them there may be switches and mixers. Which is joined to which differs from PC to PC, so we ask: starting at the pin we follow the wires backwards until we come to a converter. On the way back every station is switched on and its loudness set to "as it is".

PLAYING: sound is a long row of numbers, 48000 for each second and each ear: how far the loudspeaker is pushed out at that moment. The row lies in memory, the sound chip is told where, and fetches it all by itself while we do something else.

WHAT CAN GO WRONG: the chip reads and writes memory by itself. So all its rows lie in one piece that belongs to it, and before it is given back the chip is put to sleep. While we try, a note lies on the pendrive (golem\sound-trying). If the PC freezes, the next try sees the note, and leaves it alone.

```
Typing it:   sound                how it is          sound parts     what hangs on the codec
             sound tone [PITCH]   a tone, one second     sound FILE.wav  play a file      sound loud 40    how loud, 0 to 100
```

- **In:** Golem
- **It uses:** `drivers/board/chip.c` (`chip_card`, `chip_get`, `chip_of_kind`, `chip_put`); `golem/tools.c` (`ask`, `fill`); `golem/screen.c` (`pause`)
- **Used by:** `drivers/sound/sound.c` (`s_get`, `s_put`, `s_wait`, `sound_sleep` and 1 more); `drivers/sound/codec.c` (`s_get`, `s_put`, `s_wait`); `drivers/sound/play.c` (`s_get`, `s_put`, `s_wait`)
- **It keeps:** `sound_chip`, `sound_memory`, `sound_pages`, `sound_way`; `sound_codec` (which codec on the wire (0 to 14)); `sound_answers` (the number of the last answer we read); `sound_awake` (had the firmware left it awake?); `sound_was` (could the chip read and write memory by itself before we came?); `sound_why` (what went wrong, in words)

| Piece | Line | What it does |
|---|---|---|
| `s_get` | 53 | read one of the sound chip's switches. |
| `s_put` | 55 | write to the sound chip. |
| `s_wait` | 57 | until these bits of a place are what we want, but not longer than so many thousandths of a second. 1 = they are. |
| `sound_wake` | 68 | "bytes" = how much room the sound needs. 1 = it's awake and we can talk. |
| `sound_sleep` | 99 | stop everything, and only then give the memory back. |

## `drivers/sound/codec.c`

the codec: which way leads to the loudspeaker

*It belongs to drivers/sound/chip.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/sound/chip.c` (`s_get`, `s_put`, `s_wait`); `golem/tools.c` (`get32`, `put32`); `golem/screen.c` (`pause`)
- **Used by:** `drivers/sound/sound.c` (`codec`, `codec_fact`, `plug_in`, `sound_look` and 2 more)
- **It keeps:** `codec_no` (1 = no answer came); `sound_group`, `station_first`, `station_many`; `pin_speaker`, `pin_plug`, `pin_other` (the station numbers. 0 = there is none); `sound_pin`

| Piece | Line | What it does |
|---|---|---|
| `codec_send` | 10 | put one letter into the ring of orders, and wait for the answer that belongs to it. |
| `codec` | 18 | an order to the part that makes sound out of numbers: to whom, what, and a small number. |
| `codec_long` | 20 | the same, with a bigger number. |
| `codec_fact` | 22 | ask it for something about itself. |
| `station_kind` | 30 | what a station is: a way out, a mixer, a chooser, a plug. |
| `station_wire` | 34 | station number i that leads into w. The list comes in fours (or in twos, if the numbers are long). A mark on a number means "all from the one before up to this one". That's rare, but it exists, so we walk along the list and count. |
| `station_loud` | 51 | "as it is" for the loudness at its way out (out_ = 1) or at way in number i, and not silent. The station says which step means "as it is". |
| `sound_route` | 63 | from station w backwards to a converter. The converter's number, or 0 = this way leads nowhere. "deep" keeps it from going round in circles. |
| `sound_look` | 82 | find the codec with a way out, its loudspeaker and its plug. (A second codec, for sound through a screen's cable, has none of these.) |
| `plug_in` | 105 | is something in the plug? Only asked if the plug can tell. |
| `sound_ready` | 110 | open the way to the loudspeaker, or to the plug if something is in it, and close the other one. 1 = the converter waits for numbers. |

## `drivers/sound/play.c`

playing: how loud, a tone, and a WAV file

*It belongs to drivers/sound/chip.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`get16`, `get32`, `give`, `is_number` and 4 more); `drivers/sound/chip.c` (`s_get`, `s_put`, `s_wait`); `golem/files.c` (`exists`, `read_file`); `golem/screen.c` (`key_now`, `pause`)
- **Used by:** `drivers/sound/sound.c` (`loud_note`, `number_in`, `sound_loud`, `sound_off_note` and 6 more); `drivers/blue/headset.c` (`sound_loud`, `tone_into`, `wav_into`, `wav_look` and 1 more); `drivers/usb/loud.c` (`sound_loud`, `tone_into`, `wav_into`, `wav_look` and 1 more); `drivers/keys/keys.c` (`loud_note`, `sound_loud`, `sound_off_note`)
- **On the pendrive:** `golem\loud`, `golem\sound-off`
- **It keeps:** `wav_at`, `wav_bytes`, `wav_ears`, `wav_each`

| Piece | Line | What it does |
|---|---|---|
| `loud_note` | 8 | the file in which the loudness is kept. |
| `number_in` | 10 | the number at the beginning of a text. |
| `sound_off_note` | 13 | the note that says: no sound at all (a setting). |
| `sound_loud` | 15 | the same; and 0 as long as SETTINGS says that there's no sound at all. |
| `sound_way_open` | 24 | tell the chip where the sound lies: "all" bytes from M_SOUND on, in two pieces of the same size (each a multiple of 128). After the end it begins again, until its switch goes off. |
| `sound_run` | 39 | play what lies in our memory from M_SOUND on ("bytes" long). It ends by itself, or with Esc. 1 = the chip really fetched it. |
| `tone_into` | 60 | a tone. "pitch" = how many times a second it goes up and down. Half a wave is a bow like a thrown ball: up quickly, slower, and down again (x times what is left of x). The first and last hundredth of a second get louder and softer, otherwise it clicks. |
| `wav_look` | 78 | the facts of a WAV file: where its sound begins, how long it is, how many ears, how many numbers a second. 0 = it isn't one we know. |
| `wav_moments` | 103 | how many moments of sound the file gives, at our speed. At most so many as fit. |
| `wav_into` | 109 | a WAV into our memory, at our speed, and as loud as you want it. |

## `drivers/sound/sound.c`

the command sound, and the hum of a room

*It belongs to drivers/sound/chip.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/sound/play.c` (`loud_note`, `number_in`, `sound_loud`, `sound_off_note` and 6 more); `golem/tools.c` (`add_number`, `give`, `is_number`, `length` and 3 more); `drivers/sound/codec.c` (`codec`, `codec_fact`, `plug_in`, `sound_look` and 2 more); `drivers/sound/chip.c` (`s_get`, `s_put`, `s_wait`, `sound_sleep` and 1 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `read_file` and 1 more); `golem/screen.c` (`pause`, `show`, `show_hex`, `show_line` and 1 more); `drivers/board/chip.c` (`chip_card`, `chip_line`, `chip_of_kind`); `drivers/usb/loud.c` (`sp_command`); `golem/ears.c` (`ear_part`)
- **Used by:** `golem/open/mantle.c` (`sound_hum`, `sound_hum_end`); `golem/commands/run.c` (`sound`)
- **On the pendrive:** `golem\sound-trying`
- **It keeps:** `hum_awake`, `hum_pitch`

| Piece | Line | What it does |
|---|---|---|
| `sound_note` | 7 | the file that says "trying". |
| `sound_begin` | 9 | the note, and waking up. "bytes" of sound. If it says 0, everything was put away again. |
| `sound_end` | 23 | let the chip sleep again. |
| `hum_into` | 34 | make the numbers for a tone of this pitch. |
| `hum_off` | 43 | stop the tone. |
| `sound_hum_end` | 45 | no more tone: let the chip sleep. |
| `sound_hum` | 47 | a tone that goes on until the next one, for a room's beeper. The same tone again changes nothing. |
| `sound_play` | 68 | open the way, play so many bytes, and say how it went. |
| `sound_parts` | 81 | every station that can be heard from outside, and the way to it. |
| `sound_state` | 112 | only a look, nothing is changed. |
| `sound` | 131 | what happens when you type it. |
