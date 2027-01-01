# The map: `drivers/blue/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
8 scripts, 77 pieces.

## `drivers/blue/agree.c`

headphones: agreeing on the sound, and what the chip says meanwhile

*It belongs to drivers/blue/pipes.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get16` and 3 more); `drivers/blue/pipes.c` (`hd_carry`, `hd_find`, `hd_keep`, `hd_news` and 1 more); `carapace/health/check.c` (`since`, `ticks`); `drivers/blue/talk.c` (`bl_send`, `bl_there`); `golem/online/way.c` (`put_big16`, `put_big32`)
- **Used by:** `drivers/blue/pair.c` (`hd_turn`, `hd_until`); `drivers/blue/headset.c` (`hd_turn`)
- **It keeps:** `hd_card`

| Piece | Line | What it does |
|---|---|---|
| `hd_card_ask` | 14 | the headset asks about our side's card (what can you do?). Write the answer: headset sound, or that we don't have it. |
| `hd_agreeing` | 37 | something came on the channel for agreeing. The first byte: its number (4 bits), in pieces or not (2), question or answer (2). The second byte: about what. |
| `hd_event` | 62 | the chip tells of something: a connection is there, a key is wanted, sending is allowed again. Do what belongs to it. |
| `hd_parcel` | 96 | a whole parcel: which channel is it for? |
| `hd_turn` | 104 | one round: what does the chip say, and what do the headphones say? Everything that waits goes through here. |
| `hd_until` | 124 | go round until this isn't 0 any more. 0 = it took too long, or the connection has gone. |

## `drivers/blue/blue.c`

who is around, and the command blue

*It belongs to drivers/blue/talk.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 6 more); `drivers/blue/talk.c` (`bl_ask`, `bl_begin`, `bl_do`, `bl_end` and 3 more); `drivers/blue/chip.c` (`bl_add_address`, `bl_start`, `bl_tell`, `bl_wake`); `golem/screen.c` (`show`, `show_line`, `show_number`); `drivers/blue/headset.c` (`hd_command`); `golem/files.c` (`delete`); `golem/online/way.c` (`alarm_set`)
- **Used by:** `drivers/blue/headset.c` (`bl_call_out`); `drivers/blue/talk.c` (`bl_heard`); `golem/commands/run.c` (`blue`)
- **It keeps:** `bl_all`, `bl_many`

| Piece | Line | What it does |
|---|---|---|
| `bl_one` | 11 | the place of the one with this address. New ones get a new place. 0 = the list is full. |
| `bl_loud` | 19 | how loud it is: a number below zero, which one byte holds as 256 less. We keep it without the minus. (127 means "not known".) |
| `bl_named` | 21 | keep a device's name. Signs that can't be shown become ?. |
| `bl_leaflet` | 27 | things tell about themselves in small notes: length, kind, content. Kind 9 is the whole name, 8 a shortened one. |
| `bl_heard` | 37 | is the news in bl_e about somebody? 2: an ordinary answer. 0x22: with the loudness. 0x2f: with a leaflet too. 0x3e: a call from a low-energy thing. |
| `bl_word` | 61 | what it is, in words. Things tell it with a number: five bits for the big group, six for what exactly. |
| `bl_wait` | 85 | wait for one kind of news. If "who" is given, it has to be about that one (its address stands behind the first byte). |
| `bl_call_out` | 92 | "who is there?", for ten seconds. Only things that want to be found answer: headphones while they're being paired, a phone while its Bluetooth page is open. |
| `bl_listen_low` | 113 | low-energy things (watches, tags, newer headphones) call out by themselves. Listen for five seconds, and ask each for its leaflet. |
| `bl_show_all` | 123 | the loudest first. In a report the names and the last half of the addresses stay out. Low-energy things without a name are only counted: there are often dozens. |
| `blue_list` | 147 | the command: which Bluetooth devices can be heard now? |
| `blue` | 164 | the command blue: which word was typed behind it? |

## `drivers/blue/chip.c`

who the chip is, and the file from its maker

*It belongs to drivers/blue/talk.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 7 more); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`); `drivers/blue/talk.c` (`bl_ask`, `bl_do`, `bl_failed`); `golem/files.c` (`make_folder`, `read_file`, `write_file`); `carapace/github/github.c` (`github`, `golem_repo`); `golem/seal/prints.c` (`sha256`)
- **Used by:** `drivers/blue/blue.c` (`bl_add_address`, `bl_start`, `bl_tell`, `bl_wake`); `drivers/blue/headset.c` (`bl_start`, `bl_wake`)
- **On the pendrive:** `drivers\`
- **It keeps:** `bl_prints`; `bl_file`, `bl_file_size`; `bl_loaded`, `bl_orders`

| Piece | Line | What it does |
|---|---|---|
| `bl_version` | 7 | Intel's own version bytes. Ten of them, the first is "it went well"; 37 is the family this script knows. |
| `bl_wake` | 15 | everything it was doing forgotten, then its version. The first order after the start sometimes gets no proper answer, so there are two tries. |
| `bl_add_address` | 20 | an address, behind a text. It comes last byte first. In a report the last half is left out: with it one could follow a person. On the screen it's whole, so then no photo is taken of it. |
| `bl_hex` | 34 | a number in hex without zeros in front, behind a text. The maker's files are named like that. |
| `bl_add_version` | 40 | add a version, with points between its numbers. |
| `bl_tell` | 46 | what it is, in three lines. |
| `bl_known` | 70 | the name of the file number k. |
| `bl_real` | 88 | is this file for the chip really the one we know? By its fingerprint. |
| `bl_need_file` | 92 | the file that fits this version into memory; from the pendrive, or the first time from GitHub, and then it stays on the pendrive. 1 = it's there, and it's the right one. |
| `bl_mode` | 113 | into the maker's mode (1, 0), or out of it: (0, 0) just out; (0, 1) out, start anew and forget the repairs; (0, 2) out, start anew with the repairs. |
| `bl_repair` | 119 | carry the file's orders to the chip, one by one. In the file a 1 stands before an order, a 2 before news that has to come back; if there are several news, the last one counts, and it has to be the same, byte for byte. 1 = all of it is in. bl_loaded: |
| `bl_start` | 139 | give it its repairs, if it needs any. 1 = the chip can be used, with or without them. Only when it can't be led out of the maker's mode, or doesn't answer any more, it's 0. |

## `drivers/blue/headset.c`

headphones: playing, and their commands

*It belongs to drivers/blue/pipes.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `copy`, `fill` and 9 more); `drivers/blue/pair.c` (`hd_channel`, `hd_choose`, `hd_connect`, `hd_leave` and 2 more); `drivers/blue/pipes.c` (`hd_carry`, `hd_file`, `hd_find`, `hd_pipes` and 2 more); `drivers/sound/play.c` (`sound_loud`, `tone_into`, `wav_into`, `wav_look` and 1 more); `golem/files.c` (`close`, `delete`, `exists`, `open_in` and 1 more); `drivers/blue/talk.c` (`bl_begin`, `bl_do`, `bl_end`, `bl_failed`); `golem/screen.c` (`key_now`, `pause`, `show`, `show_line`); `drivers/blue/squeeze.c` (`hd_begin_sound`, `hd_frame`, `hd_frame_size`); `carapace/health/check.c` (`since`, `ticks`); and 7 other scripts
- **Used by:** `drivers/blue/blue.c` (`hd_command`); `golem/start.c` (`hd_home`)

| Piece | Line | What it does |
|---|---|---|
| `hd_play` | 6 | "all" moments (4 bytes each) that lie at "from". 1 = all of it went out, or you pressed Esc. |
| `hd_wake` | 40 | the chip, its repairs, and what headphones need: simple pairing, and what we are (a laptop that sends sound). |
| `hd_name` | 53 | show a device's name. In a report it's left out, and no photo is taken while it stands on the screen. |
| `hd_join` | 61 | connection, secret, channels. If the kept secret doesn't fit any more (they were reset), it is forgotten, and you're told. |
| `hd_pair` | 72 | find a headset that waits to be found, and get to know it. |
| `hd_hear` | 107 | play what lies at "from", through the first of the kept ones that answers. |
| `hd_home` | 133 | at the start of a pendrive of Golem's own: it has no headphones yet, but the Golem on the PC's disk has some? Then they come along, once, so nobody has to pair them again (his words, 27 Dec 2026: "let it remember my bluetooth device"). |
| `hd_command` | 146 | the words of "blue" that belong here. 1 = it was one of them. |

## `drivers/blue/pair.c`

headphones: calling, pairing, opening

*It belongs to drivers/blue/pipes.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/blue/pipes.c` (`hd_carry`, `hd_free`, `hd_number`, `hd_ready` and 1 more); `drivers/blue/talk.c` (`bl_ask`, `bl_do`, `bl_send`); `carapace/health/check.c` (`since`, `ticks`); `drivers/blue/agree.c` (`hd_turn`, `hd_until`); `golem/tools.c` (`copy`, `put16`); `golem/ears.c` (`ear_part`)
- **Used by:** `drivers/blue/headset.c` (`hd_channel`, `hd_choose`, `hd_connect`, `hd_leave` and 2 more)

| Piece | Line | What it does |
|---|---|---|
| `hd_connect` | 6 | call the one in hd_who. "b" is its line in the list of blue.c (it says how to call it quickly), or 0. |
| `hd_leave` | 22 | say goodbye, and wait at most two seconds for the answer. |
| `hd_trust` | 28 | prove that we have the secret (or make one), then seal the connection. |
| `hd_channel` | 38 | open one of this kind. The answer is its number + 1, 0 = no. |
| `hd_question` | 50 | on the channel for agreeing. Its content (n bytes) lies in hd_out from 10 on already. 1 = they said yes, and the answer is in hd_answer. |
| `hd_choose` | 60 | which of its ears takes SBC with 48000 a second and two sides? 1 = agreed and open. |

## `drivers/blue/pipes.c`

headphones: the secrets, the pipes, and opening channels

*It goes on in drivers/blue/agree.c, drivers/blue/pair.c, drivers/blue/squeeze.c, drivers/blue/headset.c.*

Bluetooth headphones: pairing, and sound

drivers/blue/talk.c wakes the chip and hears who is around. This script goes on from there. NOT TRIED YET, on no PC: written on 24 Dec 2026.

THE WAY TO THE EAR, from the bottom up:

```
  1. CALLING     the chip makes a connection to one address. It gets a number (the handle).
  2. PAIRING     both chips work out a secret together. We say "I have no screen and no keys", because headphones have none either, so nobody has to type a number. The secret (16 bytes) is kept in
                 golem\token-blue.txt. Its name begins with "token" on purpose: tasks and reports can't read such a file. With it, the next connection needs no pairing. Then everything is sealed.
  3. PARCELS     (L2CAP) over one connection go several CHANNELS. Each has a number on our side (from 64 up) and one on theirs. Channel 1 is for opening and closing the others.
  4. AGREEING    (AVDTP) on a channel of kind 25: "which ears do you have? what can they do? then this way. Open. Start." A second channel of the same kind carries the sound itself.
  5. SQUEEZING   (SBC) raw sound is 1.5 million bits a second, too much for Bluetooth. SBC cuts it into 8 bands, from low to high, and spends the bits where the sound is loud. All headphones know it.
  6. PACE        the headphones play what they get. We send as much as the clock says, and 150 thousandths of a second ahead, so a small delay is never heard.
```

Numbers below zero: our C has none, so they are written as "0 - n", and the highest bit says that they are below zero. Dividing such a number needs care: see hd_half.

```
Typing it:  blue pair [NAME]      headphones in pairing mode: find them, pair, keep them       blue tone         one second of
```

a tone

```
            blue play FILE.wav    play a file. Esc: stop                                      blue forget       forget all that were paired
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get16` and 5 more); `golem/files.c` (`make_folder`, `read_file`, `write_file`); `drivers/blue/talk.c` (`bl_there`)
- **Used by:** `drivers/blue/headset.c` (`hd_carry`, `hd_file`, `hd_find`, `hd_pipes` and 2 more); `drivers/blue/agree.c` (`hd_carry`, `hd_find`, `hd_keep`, `hd_news` and 1 more); `drivers/blue/pair.c` (`hd_carry`, `hd_free`, `hd_number`, `hd_ready` and 1 more); `carapace/disk/stick.c` (`hd_file`)
- **On the pendrive:** `golem\token-blue.txt`
- **It keeps:** `hd_kept`; `hd_who` (whom we talk to); `hd_handle`, `hd_on`, `hd_sealed` (the connection's number; is it there; is it sealed); `hd_proved`, `hd_told`, `hd_paired` (did the secret fit (1 yes, 2 no); what the chip said about it; was a new secret made); `hd_big`, `hd_many`, `hd_flying` (how big a parcel the chip takes, how many at once, and how many are on the way); `hd_pipe_in`, `hd_pipe_out`; `hd_raw`, `hd_raw_n` (what came over the pipe, not looked at yet); `hd_whole`, `hd_whole_n` (one parcel, put together again); `hd_out`; `hd_name_next` (every question has a number); `hd_far`, `hd_kind`, `hd_state`, `hd_most`; `hd_refused`; `hd_talk`, `hd_sound` (which channel is for agreeing, which one for the sound (number + 1; 0 = none)); `hd_answer`, `hd_answer_n`, `hd_answer_kind` (the last answer on the channel for agreeing. kind: 0 none, 2 yes, 3 no); and more

| Piece | Line | What it does |
|---|---|---|
| `hd_file` | 47 | where the headphones' address and key are kept. Its name begins with "token", so it's never shown or sent. |
| `hd_read` | 49 | read the headsets that Golem knows, with their keys. The copy in memory is wiped at once. |
| `hd_find` | 57 | do we know this one? |
| `hd_keep` | 66 | a new secret goes to the front, the oldest falls out. |
| `hd_write` | 74 | keep them. |
| `hd_pipes` | 78 | the face has two more pipes, for parcels, one each way. |
| `hd_news` | 88 | like bl_news, but it only looks for a thousandth of a second. 1 = a whole piece of news is in bl_e. |
| `hd_carry` | 104 | a parcel for their channel "far", its content (n bytes) lies in hd_out from 8 on. In front come: the connection's number with a mark "a parcel begins here" (2), the length, and once more length and channel. |
| `hd_say` | 116 | an order on channel 1: which one, its number, and n bytes that lie in hd_out from 12 on already. |
| `hd_number` | 122 | a number for the next question, 1 to 250 and round again. The answer carries the same. |
| `hd_free` | 124 | a free way for another connection inside the connection. |
| `hd_ready` | 126 | is this way open, with both sides agreed on how big pieces may be? |
| `hd_agree` | 128 | "on my side: parcels of at most 1000 bytes". |
| `hd_order` | 135 | something came on channel 1. Every question gets an answer, also "no". |

## `drivers/blue/squeeze.c`

headphones: squeezing the sound (SBC)

*It belongs to drivers/blue/pipes.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`get16`)
- **Used by:** `drivers/blue/headset.c` (`hd_begin_sound`, `hd_frame`, `hd_frame_size`)
- **It keeps:** `hd_shape`; `hd_wave` (a quarter of a cosine, in 8 steps, times 32768); `hd_past` (the last 80 moments of each side, the newest first); `hd_band` (side * 128 + moment * 8 + band: the numbers of this frame, times 32768); `hd_scale`, `hd_need`, `hd_bits`; `hd_box`, `hd_box_n`, `hd_to`, `hd_to_n` (bits that wait until 8 are there; where the frame goes); `hd_cosines`

| Piece | Line | What it does |
|---|---|---|
| `hd_half` | 29 | divide by 2 so many times, also a number below zero. |
| `hd_cos` | 31 | the cosine of n sixteenths of half a round. |
| `hd_begin_sound` | 34 | start packing sound: forget what came before, and work out the waves once. |
| `hd_split` | 41 | 8 moments at "from" (4 bytes each: left, right) become 8 bands, from low tones to high ones. |
| `hd_put` | 57 | put some bits into the piece that is being made. |
| `hd_check` | 66 | the checksum of a sound piece, for one more byte. |
| `hd_share` | 78 | who gets how many bits? A water line sinks from the loudest band down, until hd_pool bits are given away. (Everything is 64 more than in the standard, so nothing falls below zero.) |
| `hd_frame_size` | 114 | how many bytes one packed piece has. |
| `hd_frame` | 116 | 128 moments (512 bytes) into one frame. |

## `drivers/blue/talk.c`

talking to the Bluetooth chip

*It goes on in drivers/blue/chip.c, drivers/blue/blue.c.*

Bluetooth, for the chip in the Dell: 8087:0a2a, the Bluetooth half of Intel's 7265. This script talks to it, gives it its maker's repairs, and asks who is around.

THE CHIP hangs on USB, inside the PC, and the firmware's own USB already reaches it (golem/online/way.c talks to the phone in the same way). So no USB driver of our own is needed. We only ever talk to its first face; nothing is reset or plugged in anew, because the pendrive and the phone hang on the same USB.

TALKING: we send an ORDER (two bytes with its number, one with the length, then the content) over the control pipe. What the chip has to say comes back as NEWS over a small pipe of its own: one byte with the kind, one with the length, then the content. Long news come in pieces of 64 bytes. News nobody asked for may come in between. This language (HCI) is the same for every Bluetooth chip.

THE MAKER'S FILE: the chip has its program built in, but with mistakes. Intel gives out a file with repairs for each version of it (drivers/ibt-hw-..., unchanged, closed code, with its licence beside it). It is a row of orders, each with the news that has to come back. The orders are only taken while the chip is in the MAKER'S MODE, so whatever happens, we lead it out of there again. The repairs last until the PC is switched off. How it goes, and which file fits, is from Linux's open driver (btintel.c, btusb.c).

HEADPHONES (calling, pairing, sound): drivers/blue/pipes.c goes on from here. A Bluetooth mouse would need the same beginning, and then its own small language (HID): that isn't there yet.

WHAT CAN GO WRONG: as with Wi-Fi, a note lies on the pendrive while we try (golem\blue-trying), and the PC's alarm clock runs. If everything freezes, the PC restarts by itself, and the next try sees the note.

```
Typing it:  blue         is the chip there, what is it?          blue start   give it its maker's repairs
            blue list    who is around? (about half a minute)    blue again   after a freeze: it may be tried again
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `copy`, `fill` and 6 more); `golem/files.c` (`delete`, `exists`, `make_folder`, `write_file`); `golem/screen.c` (`pause`, `show`, `show_hex`, `show_line`); `golem/online/way.c` (`alarm_rang`, `alarm_set`); `drivers/blue/blue.c` (`bl_heard`)
- **Used by:** `drivers/blue/blue.c` (`bl_ask`, `bl_begin`, `bl_do`, `bl_end` and 3 more); `drivers/blue/headset.c` (`bl_begin`, `bl_do`, `bl_end`, `bl_failed`); `drivers/blue/chip.c` (`bl_ask`, `bl_do`, `bl_failed`); `drivers/blue/pair.c` (`bl_ask`, `bl_do`, `bl_send`); `drivers/blue/agree.c` (`bl_send`, `bl_there`); `drivers/blue/pipes.c` (`bl_there`)
- **On the pendrive:** `golem\blue-trying`
- **It keeps:** `bl_face`, `bl_handle`, `bl_pipe`, `bl_piece`; `bl_in`, `bl_have` (the pieces that came, and how many bytes of them wait); `bl_e` (the news we're looking at); `bl_why`, `bl_order`, `bl_code`, `bl_said`; `bl_v`; `bl_address` (its own address, last byte first)

| Piece | Line | What it does |
|---|---|---|
| `bl_there` | 48 | is the face still there? (If the firmware lost the chip, using it would crash us.) |
| `bl_find` | 56 | look for the chip among the USB faces the firmware knows. It has two faces of the same kind: the second is only for telephone sound; ours is number 0, with the pipe for news. |
| `bl_send` | 81 | one order to the chip. (0x20: "for this kind of device, from us". It gets a second for it.) |
| `bl_news` | 93 | the next news, whole, into bl_e. 0 = the alarm rang first (alarm_set comes before this). Pieces are put behind each other until as much is there as the second byte says. |
| `bl_ask` | 111 | an order, and wait for the news that belongs to it (it's in bl_e then). kind: which kind; for Intel's own news "first" is the first byte of the right one. Everything else that comes in between is only looked at for who is around. |
| `bl_do` | 126 | an ordinary order: done or not done, within two seconds. |
| `bl_failed` | 128 | say what went wrong, with the numbers for whoever looks for the mistake. |
| `bl_note` | 137 | the file that says "trying". |
| `bl_begin` | 139 | find it, then note and alarm clock. 1 = the chip may be used. Afterwards always bl_end. |
| `bl_end` | 154 | it went well, or at least nothing froze: the note away, the alarm clock back to what it was. (Inside a task it goes on: carapace/updates/auto.c) |
