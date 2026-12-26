# The map: `drivers/wifi/`

True for: Golem 77, Lantern 64, Needle 48, Eye 29, Spider 22, Mantle 30

Made by `builder/guides.py` out of the code. Don't change it here.
13 scripts, 118 pieces.

## `drivers/wifi/air.c`

packets through the air, out and in

*It goes on in drivers/wifi/hands.c, drivers/wifi/join.c, drivers/wifi/kept.c, drivers/wifi/pick.c.*

Joining a Wi-Fi network, and packets over it (it stands on drivers/wifi/chip.c, networks.c and wpa.c)

THE WAY IN, always the same five steps:

```
  1. the chip is told: this channel, this network, this box ("it" from now on), and that we want to be left on its channel
  2. "may I talk to you?"  - "yes"              (an old habit from the time before locks: it always says yes)
  3. "I'd like to join, and I can do WPA2"  - "you're number 5"
  4. THE HANDSHAKE, four messages: it says a random number; we say ours, sealed with a key that only comes out right with the right password; it checks the seal, and gives us the key for messages
     to everybody, packed; we say "got it". The password itself never goes through the air, not even scrambled.
  5. from then on every packet is locked, and looks to golem/online/way.c just like one from the phone
```

WHAT IS KEPT on the pendrive, in golem\token-wifi.txt: the names of up to eight networks, each with its master key (drivers/wifi/wpa.c), never the password. The file begins with "token", so no task and no report may read it.

Without a phone, Golem joins the loudest kept network by itself (golem/online/way.c asks wifi_again), and again when it was lost.

```
Typing it:  wifi join    choose a network and type its password     wifi kept    which ones are kept     wifi on    join a kept
one now     wifi off    leave, until wifi on or a restart     wifi forget [NAME]
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get16`, `get32` and 4 more); `drivers/wifi/talk.c` (`wf_keep`, `wf_kind`, `wf_message`); `drivers/wifi/chip.c` (`wf_get`, `wf_put`); `drivers/wifi/hands.c` (`hand_heard`); `drivers/wifi/networks.c` (`network_loud`); `drivers/wifi/wpa.c` (`packet_lock`); `golem/online/way.c` (`big16`)
- **Used by:** `drivers/wifi/join.c` (`air_put`, `air_top`, `air_wait`, `wf_other`); `drivers/wifi/hands.c` (`air_send`); `drivers/wifi/stay.c` (`wf_other`); `drivers/wifi/talk.c` (`wf_other`); `golem/online/packets.c` (`air_send`)
- **It keeps:** `air_on` (1 = joined); `air_name`, `air_master` (the network, and its master key); `air_it` (the address of its box); `air_channel`, `air_number`, `air_can` (its channel; which number we are there; what it says it can do); `air_locks`; `air_sent`, `air_done` (packets given to the chip, and the ones it's finished with); `air_pile`, `pile_first`, `pile_many` (packets that came in: the size (2 bytes), then an Ethernet packet); `air_mail`, `air_mail_size`; `air_kind` (which kind of letter we're waiting for); `air_time`, `air_stamp`, `air_rest`, `air_beat`, `air_turn`; `key_seal`, `key_pack` (the keys for sealing the handshake and for unpacking); `air_keys`; `air_has` (which of those are there (one bit each)); `packs_out`, `packs_in` (the numbers of our last packet, and of its last one); and more

| Piece | Line | What it does |
|---|---|---|
| `air_put` | 53 | one packet by radio. h = its top part (24 bytes), and n bytes that follow. "quick" 1 = as fast as the table says (packets), 0 = slowly, so that it surely arrives (letters). |
| `air_top` | 78 | the top part: what it is, to its box, from us, and for whom in the end. |
| `air_send` | 83 | an Ethernet packet (14 bytes of head: to, from, kind), over the air. Once we have a key, it's locked. |
| `pile_put` | 102 | put a packet that came onto the pile, until Golem asks for the next one. |
| `air_packet` | 111 | one packet from its box: unlock it, and look whether it's a message of the handshake or something for golem/online/way.c. |
| `air_call` | 133 | its box calls (a beacon): keep its clock, and how often it calls. |
| `wf_other` | 143 | everything the chip says that isn't the answer to a letter (drivers/wifi/chip.c calls it too). |
| `air_wait` | 162 | until such a letter came. 1 = it's in air_mail. |

## `drivers/wifi/chip.c`

the Wi-Fi chip: waking it, putting it to sleep, and the file from its maker

*It goes on in drivers/wifi/program.c, drivers/wifi/talk.c, drivers/wifi/wifi.c.*

Wi-Fi, for Intel's chips; the one in the Dell is a 7265 (8086:095a). This script wakes it, gives it its maker's file, and talks to it. (drivers/wifi/networks.c, below it, lists the networks.)

THE CHIP IS A SMALL COMPUTER OF ITS OWN, with a processor, memory and two radios. When it wakes up it knows nothing: its program has to be put into its memory first. Only Intel has that program, and only as a finished file ("closed code": nobody outside can read what it does). It is drivers/iwlwifi-7265D-29.ucode, unchanged, with its licence beside it. Everything on our side is open, and here. The places and the letters are from Intel's own open driver for Linux (iwlwifi).

THE MAKER'S FILE is a row of pieces, each with a kind and a length. Two of the kinds are programs: 20 is the one that measures the radio, 19 is the one that works afterwards. Each program is three blocks, with the place in the chip's memory where they belong.

TALKING goes through our memory: we write a LETTER into it and tell the chip a new one is there; it fetches it by itself. Its answers, and everything it hears, it puts into 256 small boxes in our memory, one after another, and writes down which one was the last. So the chip reads and writes our memory by itself: all of that lies in one block that belongs to it, and before the block is given back the chip has to say that it has stopped. If it doesn't say so, the block stays its own until the next start.

WHAT CAN GO WRONG: while we try, a note lies on the pendrive (golem\wifi-trying), and the PC's alarm clock runs. If everything freezes, the PC restarts by itself, and the next try sees the note.

```
Typing it:  wifi         is the chip there, does it wake up?      wifi file    fetch the maker's file (once)
            wifi start   start its program, read its address      wifi list    the networks around      wifi again    after a freeze: it may be tried again
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `get32`, `give` and 2 more); `golem/files.c` (`make_folder`, `read_file`, `write_file`); `carapace/github/github.c` (`github`, `golem_repo`); `drivers/board/chip.c` (`chip_read`, `chip_write`); `golem/screen.c` (`pause`, `show_line`); `golem/seal/prints.c` (`sha256`)
- **Used by:** `drivers/wifi/program.c` (`wf_fresh`, `wf_get`, `wf_in_get`, `wf_in_put` and 6 more); `drivers/wifi/wifi.c` (`wf_get`, `wf_need_file`, `wf_off`, `wf_on` and 4 more); `drivers/wifi/talk.c` (`wf_get`, `wf_in_get`, `wf_in_put`, `wf_on` and 3 more); `drivers/wifi/air.c` (`wf_get`, `wf_put`); `drivers/wifi/join.c` (`wf_get`, `wf_put`); `drivers/wifi/kept.c` (`wf_stop`); `drivers/wifi/networks.c` (`wf_stop`); `drivers/wifi/pick.c` (`wf_need_file`); `drivers/wifi/stay.c` (`wf_get`)
- **On the pendrive:** `drivers\iwlwifi-7265D-29.ucode`
- **It keeps:** `wf_chip`, `wf_block`, `wf_was`, `wf_line_was` (the chip; our memory; what the firmware had allowed it); `wf_box`, `wf_in`, `wf_open` (which box we read next, how far we are in it, and whether it is open); `wf_letters`, `wf_size` (letters sent so far; how long the last message is); `wf_new` (what the chip said its version is); `wf_diary` (where in its memory its program notes why it stopped); `wf_why` (what went wrong, in words); `wf_address` (its own address: six numbers, no other chip on earth has the same); `wf_file`, `wf_file_size`; `wf_calib`, `wf_calib_size` (what it found out about its radio); `wf_print`; `wf_piece_size`

| Piece | Line | What it does |
|---|---|---|
| `wf_get` | 57 | read from the Wi-Fi chip. |
| `wf_put` | 59 | write to it. |
| `wf_on` | 61 | switch these bits on. |
| `wf_off` | 63 | switch them off. |
| `wf_rest` | 65 | wait so many millionths of a second. |
| `wf_wait` | 67 | until this bit is there, at most so many thousandths of a second. (All bits 1 = nobody is there any more.) |
| `wf_owned` | 76 | there's a second little computer in the PC that may be using the chip. We ask for it, and it's ours when the bit "ready" stays. |
| `wf_in_get` | 87 | read one of the chip's inner places. |
| `wf_in_put` | 89 | write to one of its inner places: first say which, then what. |
| `wf_wake` | 94 | from fast asleep to "its clock runs". 1 = it does. |
| `wf_fresh` | 107 | everything in it forgotten, as if the PC had just been switched on. |
| `wf_stop` | 113 | it may not touch our memory any more. 1 = it says it doesn't. |
| `wf_name` | 128 | the file with the chip's own program. It comes from Intel, and has to be given to the chip after each start. |
| `wf_real` | 133 | is this file exactly the one that Intel gave out? |
| `wf_need_file` | 137 | the maker's file into memory; from the pendrive, or the first time from GitHub, and then it stays on the pendrive. 1 = it's there, and it's the right one. |
| `wf_piece` | 155 | piece number i of this kind: where its content begins. 0 = there are no more. Its length is left in wf_piece_size. (The file's own top part is 88 bytes.) |

## `drivers/wifi/hands.c`

the handshake: proving that we know the password

*It belongs to drivers/wifi/air.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/wifi/wpa.c` (`aes_key`, `hmac1`, `hmac1_key`, `unwrap`); `golem/online/way.c` (`big16`, `big32`, `put_big16`, `put_big32`); `golem/tools.c` (`copy`, `fill`, `same_bytes`); `drivers/wifi/air.c` (`air_send`)
- **Used by:** `drivers/wifi/air.c` (`hand_heard`); `drivers/wifi/join.c` (`our_locks`)

| Piece | Line | What it does |
|---|---|---|
| `our_locks` | 7 | "I'd like: for everybody what you use, for us AES, and a password". |
| `hand_say` | 14 | one of our messages of the handshake. "what" = its flags, "more" = the rest behind it. The seal goes over all of it. |
| `hand_keys` | 25 | both random numbers and both addresses -> 48 bytes of keys: 16 for seals, 16 for unpacking, 16 for packets. |
| `hand_gifts` | 38 | what it packed for us: the key for messages to everybody. 1 = fine. In the third message it also has to say again how it's locked, or somebody in between lied to us. |
| `hand_heard` | 61 | the router's side of the handshake. Both prove that they know the password, without ever saying it, and agree on keys that are only good for this time. |

## `drivers/wifi/join.c`

joining a network, in five steps

*It belongs to drivers/wifi/air.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 8 more); `drivers/wifi/air.c` (`air_put`, `air_top`, `air_wait`, `wf_other`); `drivers/wifi/chip.c` (`wf_get`, `wf_put`); `drivers/wifi/talk.c` (`wf_message`, `wf_send`); `drivers/wifi/wifi.c` (`wf_end`, `wf_word`); `golem/seal/dice.c` (`random_start`, `secret_bytes`); `drivers/wifi/hands.c` (`our_locks`); `golem/online/way.c` (`way_out`); `golem/screen.c` (`pause`)
- **Used by:** `drivers/wifi/pick.c` (`air_join`, `air_ready`, `air_stop`, `locks_fit`); `drivers/wifi/shelf.c` (`air_join`, `air_ready`, `air_stop`, `locks_fit`); `drivers/wifi/kept.c` (`air_join`, `air_ready`, `air_stop`); `golem/online/packets.c` (`air_next`, `air_ready`, `air_stop`); `golem/online/online.c` (`air_ready`, `air_stop`); `drivers/power/nap.c` (`air_stop`); `drivers/wifi/wifi.c` (`wf_tell`); `golem/commands/look.c` (`air_stop`); `golem/open/mantle.c` (`air_full`)

| Piece | Line | What it does |
|---|---|---|
| `turn_over` | 7 | which share of the whole is one of n. (For even chances.) |
| `air_plan` | 9 | the chip's note about this network. "again" 1 = change it, and "in_" 1 = we're a member now. |
| `air_member` | 30 | the chip's note about its box. |
| `air_prepare` | 39 | step 1. |
| `air_settle` | 64 | after step 3: we're a member. From now on the chip looks after the network's clock itself. |
| `air_ask` | 80 | "I'd like to join": what we can, the network's name, how fast we can talk, and our locks. |
| `locks_fit` | 92 | can we do what it wants? It has to offer AES and a password. |
| `air_join` | 107 | all five steps, for the network in air_it, air_channel, air_locks, air_name, air_master. The chip's second program is running. 1 = we're in. |
| `air_stop` | 148 | leave the network properly, and stop the chip. |
| `wf_tell` | 158 | how far it came, for wf_failed. |
| `air_ready` | 166 | are we in, and still welcome? For golem/online/way.c, before it asks for an address. |
| `air_full` | 175 | does the chip still have so much to send that air_put would have to wait? It may have finished some: what it says is read, as long as there's a place for the packets among it. |
| `air_next` | 181 | the next packet that came in, for golem/online/way.c. It waits a moment at most, and not at all with only_look. |

## `drivers/wifi/kept.c`

the networks it remembers, and joining by itself

*It belongs to drivers/wifi/air.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get16`, `give` and 3 more); `drivers/wifi/wifi.c` (`wf_begin`, `wf_end`, `wf_failed`, `wf_safe` and 1 more); `golem/files.c` (`delete`, `make_folder`, `read_file`, `write_file`); `drivers/wifi/join.c` (`air_join`, `air_ready`, `air_stop`); `golem/screen.c` (`show`, `show_line`, `show_number`); `drivers/wifi/networks.c` (`networks_listen`, `networks_prepare`); `drivers/wifi/chip.c` (`wf_stop`); `drivers/wifi/talk.c` (`wf_measure`); `golem/ears.c` (`ear_part`); and 1 other scripts
- **Used by:** `drivers/wifi/pick.c` (`air_choose`, `air_listen`, `air_welcome`, `kept_drop` and 5 more); `drivers/wifi/shelf.c` (`air_choose`, `air_listen`, `kept_drop`, `kept_find` and 2 more); `carapace/disk/stick.c` (`kept_file`); `golem/online/online.c` (`wifi_again`); `golem/online/packets.c` (`wifi_again`); `golem/start.c` (`kept_read`)
- **On the pendrive:** `golem\token-wifi.txt`
- **It keeps:** `kept`, `kept_there` (kept_there: how many); `wifi_left`; `again_wait`, `again_long`

| Piece | Line | What it does |
|---|---|---|
| `kept_file` | 10 | where the remembered networks are kept. |
| `kept_find` | 13 | which one has this name? KEPT_MOST = none. |
| `kept_drop` | 19 | forget network number i. |
| `kept_first` | 25 | this one comes to the front; if there are eight already, the oldest goes |
| `kept_read` | 32 | once, at the start: a task may not read that file. (Golem 32 to 34 kept only one: the master key, then the name.) |
| `kept_write` | 45 | write the networks we know. They stay on this pendrive or disk, and never go into a report. |
| `kept_show` | 54 | which networks are kept. |
| `air_choose` | 65 | network number i of the list becomes "it". |
| `air_listen` | 72 | wake the chip, let it measure, listen on all channels. 1 = the list is there and the chip is waiting. Afterwards air_join, or wf_end. |
| `air_welcome` | 86 | it worked: say so. |
| `wifi_on` | 96 | join the loudest kept network. If its box doesn't let us in, the next one is tried. |
| `wifi_again` | 121 | for golem/online/way.c, when there is no phone: join the kept network, but not all the time: after a try that failed it waits three calls, and from then on six. (Once it went up to twenty-four, and that could be three quarters of an hour: |

## `drivers/wifi/networks.c`

the Wi-Fi networks around (it stands on drivers/wifi/chip.c)

Every Wi-Fi box calls out its name about ten times a second: a BEACON. We only listen: the radio goes from channel to channel, stays a tenth of a second on each, and writes down who calls. Nothing is sent. ("Passive" listening is allowed on every channel in every country; calling out first isn't.)

A beacon is: what kind it is (2 bytes), 22 bytes of addresses, 12 bytes about the network, and then a row of small facts, each with its kind and length: 0 = the name, 3 = the channel, 48 = how it's locked.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `copy`, `fill` and 8 more); `drivers/wifi/talk.c` (`wf_alive`, `wf_kind`, `wf_measure`, `wf_message` and 3 more); `drivers/wifi/wifi.c` (`wf_begin`, `wf_end`, `wf_failed`); `golem/screen.c` (`show`, `show_line`, `show_number`); `drivers/wifi/chip.c` (`wf_stop`); `drivers/wifi/program.c` (`wf_load`)
- **Used by:** `drivers/wifi/kept.c` (`networks_listen`, `networks_prepare`); `drivers/wifi/air.c` (`network_loud`); `drivers/wifi/pick.c` (`wifi_list`)
- **It keeps:** `networks`, `networks_many`, `beacons`, `networks_order` (the order: which number of the list is which network); `n_channel`, `n_loud`

| Piece | Line | What it does |
|---|---|---|
| `network_heard` | 18 | one beacon. Is it a new network? Then write it down. If it's known, keep the loudest. |
| `network_loud` | 47 | the note that comes before every packet: the channel, and how loud on the better aerial. |
| `network_channel` | 53 | which channels to listen on: 1 to 13, and the ones of the faster band. |
| `networks_prepare` | 62 | the second program, and the letters it wants before it listens. |
| `networks_listen` | 81 | the letter that starts the listening (its form is Intel's "scan request" for this kind of chip), and then collecting. 1 = it went through all channels. |
| `networks_show` | 107 | the loudest first. In a report the names stay out: with the names around, one can find out where this laptop is. |
| `wifi_list` | 132 | wifi list: listen on every channel, and show who calls. We say nothing. |

## `drivers/wifi/pick.c`

choosing a network from a list, and the command wifi

*It belongs to drivers/wifi/air.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 6 more); `drivers/wifi/kept.c` (`air_choose`, `air_listen`, `air_welcome`, `kept_drop` and 5 more); `golem/screen.c` (`clear`, `color`, `cursor`, `key` and 3 more); `drivers/wifi/wifi.c` (`wf_end`, `wf_failed`, `wf_note`, `wifi_look` and 1 more); `drivers/wifi/join.c` (`air_join`, `air_ready`, `air_stop`, `locks_fit`); `drivers/board/chip.c` (`chip_card`, `chip_of_kind`); `golem/online/way.c` (`way_begin`, `way_end`); `drivers/wifi/chip.c` (`wf_need_file`); `drivers/wifi/networks.c` (`wifi_list`); and 4 other scripts
- **Used by:** `carapace/health/check.c` (`wifi_fits_kept`); `carapace/health/drivers.c` (`wifi_fits`); `carapace/health/hands.c` (`wifi_fits_kept`); `golem/commands/run.c` (`wifi`); `golem/open/lantern.c` (`wifi_fits_kept`)

| Piece | Line | What it does |
|---|---|---|
| `pick_name` | 11 | the name of network number i, so that it can be read. 0 = it hides its name. |
| `pick_has` | 22 | is this in the name? Big and small letters are the same |
| `wifi_pick` | 33 | the list of networks to go through and search, on the plain screen. |
| `wifi_join` | 120 | the list, a number, the password. Only stars are shown, and it isn't kept anywhere. |
| `wifi_fits` | 166 | is there a chip that this driver knows? (For the page DRIVERS.) |
| `wifi_fits_kept` | 171 | could Golem get online over Wi-Fi? (For the check.) |
| `wifi` | 174 | what happens when you type it. |

## `drivers/wifi/program.c`

giving the chip its program

*It belongs to drivers/wifi/chip.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/wifi/chip.c` (`wf_fresh`, `wf_get`, `wf_in_get`, `wf_in_put` and 6 more); `golem/tools.c` (`copy`, `fill`, `get32`, `put32`); `drivers/board/chip.c` (`chip_put`)
- **Used by:** `drivers/wifi/networks.c` (`wf_load`); `drivers/wifi/talk.c` (`wf_load`)

| Piece | Line | What it does |
|---|---|---|
| `wf_carry` | 8 | a block of at most 128 KB, which lies at the beginning of our memory, to its place "to". The chip fetches it. 1 = it says it has it. |
| `wf_boxes_start` | 23 | where our boxes are. The list has their addresses, without the last two hex digits (they're always 00). The chip may fill all but the last eight. |
| `wf_letters_start` | 35 | where our letters will be. The chip has 31 rows for them; we use the first, all others are led to an empty one. |
| `wf_load` | 48 | wake it and give it one of its two programs. 1 = the program is in, and was told to run. |

## `drivers/wifi/shelf.c`

Wi-Fi the simple way: what Lantern's page WI-FI asks Golem to do (it stands on drivers/wifi/air.c)

Golem and that page share a small piece of memory, the SHELF. Golem puts the networks on it; the page puts the name you chose there, and the password, and calls:

```
  wifi state   what is joined and what is remembered (nothing is listened to, so it's there at once)
  wifi look    listen for ten seconds, and put all networks there. If one was joined, it's joined again afterwards
  wifi go      join the chosen one, and remember it          wifi drop   forget the chosen one
```

THE PASSWORD: it lies on the shelf only until Golem has read it, which is the first thing "wifi go" does. Then its place is full of zeros. Names are never shown here, so no report can have them.

The shelf: 0 how many networks (8 bytes)   8 how the last order went: 1 good, 2 the password is wrong, 3 something else (8) 16 the chosen name (40)   56 the password (70)   128 what went wrong, in words (120)

```
  256 the networks, 48 bytes each: what it is (1), how loud (1; a smaller number is louder), its name (32, and a 0 behind it)
```

- **In:** Golem
- **It uses:** `golem/tools.c` (`alarm_clock`, `copy`, `fill`, `get64` and 5 more); `drivers/wifi/kept.c` (`air_choose`, `air_listen`, `kept_drop`, `kept_find` and 2 more); `drivers/wifi/join.c` (`air_join`, `air_ready`, `air_stop`, `locks_fit`); `drivers/wifi/wifi.c` (`wf_end`, `wf_failed`, `wf_safe`); `golem/screen.c` (`show`, `show_line`, `show_number`); `drivers/wifi/wpa.c` (`master_key`); `golem/online/way.c` (`way_begin`)
- **Used by:** `drivers/wifi/pick.c` (`shelf_does`)
- **It keeps:** `shelf`

| Piece | Line | What it does |
|---|---|---|
| `shelf_row` | 19 | where line i of the shelf lies. |
| `shelf_there` | 21 | the shelf lies between Golem, which joins, and Lantern, which draws the page. Take it once. |
| `shelf_says` | 30 | how it's going, and why if it didn't work. |
| `shelf_rank` | 39 | the joined one stands first, then the remembered ones that are here, then the others, the loudest first; last what can't be joined now. |
| `shelf_put` | 48 | one network. The same name again (a box with two bands, or several boxes) is one line: the better one counts. |
| `shelf_fill` | 64 | everything Golem knows now. "heard": take the list of the networks around too. |
| `shelf_best` | 80 | the loudest box with this name that Golem can join. networks_many = there's none. |
| `shelf_look` | 91 | listen. The radio can't listen everywhere and stay joined, so a network that was joined is left for a moment, and joined again from the fresh list. |
| `shelf_go` | 112 | join the chosen one. With a password on the shelf that one counts, else the remembered one. |
| `shelf_does` | 156 | one of the four orders. 0 = it's none of them. |

## `drivers/wifi/stay.c`

staying joined: Golem answers the network's box also while another program is open

The box (the router) speaks to everybody who is joined, whenever it likes: every few minutes it hands out a new key, and whoever doesn't say "got it" within a second or a few is thrown out. Golem used to listen only while it looked on GitHub: every 30 seconds, later every two minutes. So the Dell was thrown out again and again, and nobody noticed before the next look. (His words, 25 Dec 2026: "it is just leaving wifi or not remembering it".) Now the firmware's timer rings four times a second. While Golem itself works it does nothing, because then Golem listens. Else it reads what came, and answers. If the network is gone, Lantern hears it at once, and the next look joins again.

- **In:** Golem
- **It uses:** `golem/tools.c` (`add_number`, `ask`); `carapace/github/task.c` (`write_log`); `drivers/wifi/air.c` (`wf_other`); `drivers/wifi/chip.c` (`wf_get`); `drivers/wifi/talk.c` (`wf_message`); `golem/code/programs.c` (`my_entry`); `golem/ears.c` (`ear_part`); `golem/online/online.c` (`net_tell`)
- **Used by:** `golem/start.c` (`stay_begin`, `stay_tick`); `carapace/updates/auto.c` (`stay_say`)
- **It keeps:** `stay_timer`; `stay_free` (1 = another program is open, and Golem itself isn't using the chip); `stay_why`

| Piece | Line | What it does |
|---|---|---|
| `stay_begin` | 13 | set the timer, once. Without it everything goes as before. |
| `stay_say` | 22 | why the network was lost, into the log: the box's own reason (a number; 16 = our answer about the new key didn't come), or that the chip stopped. Never the network's name. Called at the next look, because a timer may not write files. |
| `stay_tick` | 31 | the timer rang. |

## `drivers/wifi/talk.c`

talking to the chip's program

*It belongs to drivers/wifi/chip.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `drivers/wifi/chip.c` (`wf_get`, `wf_in_get`, `wf_in_put`, `wf_on` and 3 more); `golem/tools.c` (`copy`, `fill`, `get16`, `get32` and 3 more); `drivers/wifi/air.c` (`wf_other`); `drivers/wifi/program.c` (`wf_load`); `golem/online/way.c` (`way_out`)
- **Used by:** `drivers/wifi/networks.c` (`wf_alive`, `wf_kind`, `wf_measure`, `wf_message` and 3 more); `drivers/wifi/air.c` (`wf_keep`, `wf_kind`, `wf_message`); `drivers/wifi/join.c` (`wf_message`, `wf_send`); `drivers/wifi/kept.c` (`wf_measure`); `drivers/wifi/stay.c` (`wf_message`); `drivers/wifi/wifi.c` (`wf_measure`)

| Piece | Line | What it does |
|---|---|---|
| `wf_message` | 9 | the next message from the chip. It waits at most so many thousandths of a second; 0 = nothing came. A message is: its length (4 bytes), its kind (1), its group (1), a number (2), and then the content, wf_size bytes of it. Several can be in one box. |
| `wf_kind` | 30 | what kind of message this is. |
| `wf_keep` | 33 | what it measures about its radio comes in pieces, by itself. The first program finds it out, the second wants it back: kept in a row, each with its size in front. |
| `wf_send` | 43 | a letter, and wait for its answer. "kind": the lower two hex digits are the letter, the upper two its group (0 = the old, short envelope). The answer is a message like above, or 0. |
| `wf_send_numbers` | 68 | the same, for letters that are only two or three numbers. |
| `wf_alive` | 74 | wait until its program says "I'm alive", then open the row for our letters. |
| `wf_read_address` | 95 | the chip's own address is in its small permanent memory, two bytes at a time, each pair turned round. |
| `wf_radio_letters` | 106 | the letters both programs want before they use the radio: which aerials there are (3 = both), and which measurements to make. "which" = 0 the program that works, 1 the one that measures. |
| `wf_measure` | 121 | the first program: is it alive, what's the address, and (if "radio") let it measure. |

## `drivers/wifi/wifi.c`

beginning and ending, and looking who is there

*It belongs to drivers/wifi/chip.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `ask` and 5 more); `drivers/wifi/chip.c` (`wf_get`, `wf_need_file`, `wf_off`, `wf_on` and 4 more); `golem/files.c` (`delete`, `make_folder`, `read_file`, `write_file`); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`); `drivers/board/chip.c` (`chip_card`, `chip_line`, `chip_of_kind`); `drivers/wifi/join.c` (`wf_tell`); `drivers/wifi/talk.c` (`wf_measure`)
- **Used by:** `drivers/wifi/kept.c` (`wf_begin`, `wf_end`, `wf_failed`, `wf_safe` and 1 more); `drivers/wifi/pick.c` (`wf_end`, `wf_failed`, `wf_note`, `wifi_look` and 1 more); `drivers/wifi/networks.c` (`wf_begin`, `wf_end`, `wf_failed`); `drivers/wifi/shelf.c` (`wf_end`, `wf_failed`, `wf_safe`); `drivers/wifi/join.c` (`wf_end`, `wf_word`)
- **On the pendrive:** `golem\wifi-last.txt`, `golem\wifi-trying`

| Piece | Line | What it does |
|---|---|---|
| `wf_note` | 7 | the file that says "trying". |
| `wf_stuck` | 13 | how often in a row did the PC stop in the middle of it? The note counts. Mostly that's somebody who switched the laptop off just then (joining by itself takes ten seconds). Three times or more may mean that something really hangs. |
| `wf_find` | 18 | the chip, or a word about why not. |
| `wf_begin` | 27 | note, alarm clock, memory. 1 = the chip may be used. Afterwards always wf_end. |
| `wf_safe` | 56 | it went well: the note away, and the alarm clock back to what it was. (Inside a task the alarm clock goes on. And while auto looks, or puts an update in, alarm_clock(0) goes back to auto's own: golem/tools.c, alarm_under.) |
| `wf_end` | 58 | stop the chip, and put its card back as the firmware had it. |
| `wf_word` | 70 | a few words and a number, for the lines below. |
| `wf_failed` | 80 | what went wrong, on the screen, and in golem\wifi-last.txt, so that a task can fetch it. (Never a name or a password.) |
| `wifi_look` | 96 | only wake it, read three numbers, and let it sleep again. Needs no file. |
| `wifi_start` | 114 | give it its program and see whether it lives. In a report the last half of the address is left out: with it one could follow this laptop. |

## `drivers/wifi/wpa.c`

the locks of Wi-Fi (WPA2)

Three old, public recipes that everybody's Wi-Fi uses, and that Golem's internet part doesn't need: SHA-1 (a fingerprint), AES (scrambling 16 bytes with a key of 16), and how WPA2 puts them together.

```
  the password  -> 4096 rounds of fingerprints with the network's name -> the MASTER KEY. It never goes through the air.
  both sides say a random number; master key + both numbers + both addresses -> the KEYS for this one connection
  every packet: scrambled with AES, with a number that goes up by one each time, and a seal of 8 bytes that only fits if nobody changed anything (this recipe is called CCM)
```

Tried against the examples in the official papers: test/drivers/wpa.py.

- **In:** Golem
- **It uses:** `golem/online/way.c` (`big32`, `put_big16`, `put_big32`); `golem/tools.c` (`copy`, `fill`, `length`); `golem/seal/scramble.c` (`left32`)
- **Used by:** `drivers/wifi/hands.c` (`aes_key`, `hmac1`, `hmac1_key`, `unwrap`); `drivers/wifi/air.c` (`packet_lock`); `drivers/wifi/pick.c` (`master_key`); `drivers/wifi/shelf.c` (`master_key`)
- **It keeps:** `sha1_now`; `half_in`, `half_out`; `box_`, `box_back`, `twice_`, `box_there`

| Piece | Line | What it does |
|---|---|---|
| `sha1_block` | 15 | one step of SHA-1: mix 64 more bytes in. |
| `sha1_new` | 32 | SHA-1 begins with these five numbers. |
| `sha1_rest` | 38 | the last n bytes, when "before_" bytes went in already (always whole blocks of 64), and the answer: 20 bytes. |
| `hmac1_key` | 50 | get ready to sign with this key of n bytes, at most 64. (HMAC with SHA-1) |
| `hmac1` | 58 | a seal made with a key. The key's half of the work is done once, before: a Wi-Fi password needs this 8192 times. |
| `master_key` | 65 | the password and the network's name -> 32 bytes. It takes long on purpose: so nobody can try millions of passwords. |
| `aes_times` | 82 | multiply two bytes the way AES does it. |
| `box_make` | 87 | the table with which AES swaps bytes, worked out once. |
| `aes_key` | 99 | 16 bytes of key -> the 11 keys for the rounds (176 bytes). |
| `aes` | 111 | scramble the 16 bytes at b |
| `aes_back` | 126 | unscramble the 16 bytes at b. |
| `unwrap` | 143 | a key that was packed with another key (RFC 3394). n: the packed size. 1 = it was packed with this one; the 8 bytes at the front say so. |
| `ccm` | 158 | "once" are 13 bytes that never come twice; "head" is read by everybody, but nobody may change it (at most 30 bytes); p: n bytes, scrambled in place. "way" 1 = scramble, 0 = unscramble. The seal (8 bytes) lands in "seal_". |
| `packet_lock` | 176 | a Wi-Fi packet: h = its top part (24 bytes, 26 if it has a "quality" part), p = what is in it. "number_" goes up with every packet. way as above. |
