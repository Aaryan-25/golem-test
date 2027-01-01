# The map: `mantle/web/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
10 scripts, 143 pieces.

## `mantle/web/door.c`

the door to the internet: what the room and the world say, beat by beat

*It belongs to mantle/web/log.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `mantle/web/log.c` (`door_ms`, `door_sum`, `door_sum_end`, `log_size` and 5 more); `golem/tools.c` (`add`, `copy`, `fill`, `give` and 3 more); `mantle/web/names.c` (`ask_answers`, `ask_came`, `ask_heard`, `ask_line` and 3 more); `mantle/web/outer.c` (`arp_says`, `door_refuses`, `inner_sum`, `ip_good` and 3 more); `mantle/web/lines.c` (`door_ends`, `end_hears`, `end_looks`, `log_refused` and 1 more); `golem/files.c` (`close`, `next_in`, `open`, `read_file`); `mantle/web/loose.c` (`address_asked`, `loose_from_room`, `talk_ends`, `talk_tells`); `golem/screen.c` (`show`, `show_line`, `show_n`); `mantle/chips/chips.c` (`chip`, `ticks`); and 1 other scripts
- **Used by:** `mantle/trials/nasty.c` (`door_all_end`, `door_beat`, `door_hears`, `door_show` and 1 more); `mantle/trials/net.c` (`door_beat`, `door_start_memory`, `door_starts`, `door_stops`); `mantle/web/net.c` (`door_beat`, `door_hears`, `door_starts`); `mantle/making/run.c` (`door_nap`, `door_stops`); `mantle/web/e1000.c` (`door_hears`)
- **On the pendrive:** `mantle\net`, `mantle\net\`
- **It keeps:** `outer_last`, `outer_took`, `looks_last`, `log_last` (when the last visit ended, and how long it took (both in ticks))

| Piece | Line | What it does |
|---|---|---|
| `door_start_memory` | 6 | take the door's memory, once. 0 = there isn't enough. |
| `door_hears` | 16 | a packet came through the cable. Everything in it is looked at before it's believed; what isn't right is left out, as if it never came. |
| `outer_hears` | 57 | a packet came from the world. Which of the door's parts is it for? What nobody asked for is dropped. |
| `door_nap` | 101 | how many thousandths of a second may Mantle sleep at most, until the door has to look again? 0 = the door doesn't mind. (mantle/making/room.c) |
| `door_beat` | 109 | do what is due: listen at both sides, send again what got lost, end what is too old. |
| `door_all_end` | 142 | every connection ends, and gets its line. |
| `door_starts` | 151 | the room begins, goes on, or was switched on again. |
| `door_stops` | 157 | the room waits or ends: end all connections, and wipe the door's memory. |
| `door_show` | 169 | the last lines of the newest list on the pendrive. |

## `mantle/web/e1000.c`

the newer network card of a room: its numbers, and sending

*It goes on in mantle/web/e1000in.c.*

A network card that the systems of today know by themselves

The old card (mantle/web/net.c) is from 1988, and Windows has forgotten it. This one is Intel's 82540EM from 2002, sold as "PRO/1000 MT": Windows 10 and every Linux have its driver with them. It's written from how the chip works, not from anybody's script. What goes through its cable ends at the same door (mantle/web/log.c), and it's there only if the room may go to the internet.

HOW THE REAL ONE WORKS. It has 128 KB of switches, which the PC sees as if they were memory; each is 4 bytes long, and has a fixed place (the numbers below). It fetches and brings the packets by itself, straight from and into the PC's memory. For that the system makes two RINGS there, one for sending and one for receiving: lists of lines of 16 bytes. A line says where a piece of a packet lies, how long it is, and what to do with it. HEAD is the line the card works on next, TAIL is the first one that the system hasn't got ready yet. From head to tail the lines belong to the card. If head is tail, there's nothing to do. Behind the last line it goes on at the first one.

```
  SENDING: the system fills lines, and moves the tail. A packet may be made of several pieces; the last one says so. When a line is done, the card writes "done" into it.
  IT HELPS: it can put in the check sums, and it can cut: the system gives it up to 64 KB in one piece, and the card makes packets of it, each with its own copy of the head in front. How, stands
      in a line of its own before the packet, "the plan": where the heads of IP and TCP begin, where the sums belong, how long each piece shall be.
  RECEIVING: the lines are empty places. The card fills them, writes down how long, and "done", and moves the head.
  NEWS: a row of bits, one for each thing that happened (ICR); reading it wipes it. A second row (IMS) says for which news the line is held.
  Its settings, and its number, lie in a small chip beside it (EEPROM), which is read through four wires, bit by bit. And the part that looks after the cable (PHY) has 32 switches of its own.
```

NOTHING THE ROOM SAYS IS BELIEVED. Every place in the room's memory goes through ram_fits: all of it lies inside, or it isn't touched. Every ring is measured anew each time. A packet longer than a cable carries is thrown away. And at one go the card does at most 64 lines or 64 KB; the rest waits for the next beat. What lies in our own memory may come from a save written by

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get16`, `get32` and 3 more); `mantle/web/nodoor.c` (`door_hears`, `door_sum`, `door_sum_end`, `net_four` and 3 more); `mantle/web/log.c` (`door_sum`, `door_sum_end`, `net_four`, `net_four_put` and 2 more); `mantle/chips/pci.c` (`pci_byte`, `pci_page`, `pci_pulls`); `mantle/walls/memory.c` (`ram`, `ram_fits`, `ram_run`); `mantle/web/net.c` (`net_is`, `net_on`, `net_put`); `mantle/chips/extra.c` (`extra`); `mantle/web/door.c` (`door_hears`); `mantle/web/e1000in.c` (`card_gives`)
- **Used by:** `mantle/web/e1000in.c` (`card_asks_phy`, `card_counts`, `card_is`, `card_line` and 10 more); `mantle/trials/nasty.c` (`card_is`, `card_on`, `card_put`); `mantle/chips/plugs.c` (`card_on`)
- **It keeps:** `card_cuts` (how often a big piece was cut, for the tests); `ring_many`, `ring_head`, `ring_tail`

| Piece | Line | What it does |
|---|---|---|
| `card_is` | 45 | one of the card's places. (This is the newer card, an Intel 82540.) |
| `card_put` | 47 | write it. |
| `card_on` | 49 | has this room got the newer card? (A save from before this card has the other one in its list.) |
| `card_fetches` | 54 | may it reach into the memory by itself? The system says so in the list of parts |
| `card_line` | 56 | should its plug be pulled? |
| `card_news` | 58 | something happened: note it. |
| `card_counts` | 60 | one of its counters goes up. |
| `card_word` | 64 | one of the 64 words of the small chip. |
| `card_wires` | 75 | the room moved one of these four wires. |
| `card_wire_says` | 84 | the room reads one bit of the card's small memory. That goes bit by bit, over a wire. |
| `phy_is` | 97 | one of the numbers of the cable's part. |
| `phy_put` | 99 | write one of the numbers of the cable's chip. |
| `phy_start` | 101 | its numbers after switching on: a cable is plugged in. |
| `card_asks_phy` | 109 | the room asks that chip something through the card. |
| `card_reset` | 127 | as after switching on. (Its number, and whether it's there, stay.) |
| `card_sum` | 136 | put a check sum in: over the bytes from "from" to "end" (0 = to the end of the packet), into the two bytes at "at". |
| `card_sends` | 146 | the packet (or one of the pieces it's cut into) is whole: finish it, and out with it. |
| `card_adds` | 179 | this piece of the room's memory belongs to the packet. When it's to be cut, each time a piece is full it goes out, and the next one begins with the same head. |
| `card_ring` | 205 | where is this ring? The answer is its place in the ROOM's memory, and ring_many says how many lines it has. 0 = there's none, or it's nonsense. Each line is asked for with ram() on its own. (A line can't lie across two pieces: |
| `card_works` | 215 | send what the room has put on its list, at most so much at once. |

## `mantle/web/e1000in.c`

the newer network card of a room: receiving, and its doors

*It belongs to mantle/web/e1000.c, which says what all of it is about.*

- **In:** Mantle, Danger
- **It uses:** `mantle/web/e1000.c` (`card_asks_phy`, `card_counts`, `card_is`, `card_line` and 10 more); `golem/tools.c` (`copy`, `get64`, `put32`, `same_bytes`); `mantle/chips/pci.c` (`pci_page`, `pci_part`, `pci_place`, `pci_wants`); `mantle/chips/steps.c` (`decode`, `decode_got`, `decode_next`); `mantle/walls/memory.c` (`ram`, `ram_fits`, `ram_in`); `mantle/web/net.c` (`net_is`, `net_put`); `mantle/chips/extra.c` (`extra`)
- **Used by:** `mantle/trials/nasty.c` (`card_beat`, `card_in`, `card_out`, `card_reads` and 2 more); `mantle/chips/plugs.c` (`card_beat`, `card_has`, `card_in`, `card_out` and 1 more); `mantle/web/net.c` (`card_gives`, `card_listens`, `card_start`); `mantle/web/e1000.c` (`card_gives`)

| Piece | Line | What it does |
|---|---|---|
| `card_listens` | 6 | is the card switched on, and did the room allow it to receive? |
| `card_wants` | 9 | is this packet for us? For everybody (all ff), for a group (an odd first byte: a table of 4096 bits says which), or for one of the card's 16 numbers. |
| `card_gives` | 25 | the door has a packet for the room. 1 = it's in the room's memory (or nobody wants it), 0 = no empty place: try again later. |
| `card_reads` | 57 | the room reads one of the card's switches. |
| `card_writes` | 66 | the room writes to a place of the card. |
| `card_outside` | 87 | the room reached for a place outside its memory: is it this card's, and what did it want? |
| `card_has` | 107 | is this one of the card's two ports? They're a second way to the same switches: at the first one, which switch; at the second one, its value. (Linux restarts the card that way.) |
| `card_in` | 114 | the room reads through a door instead of a place in memory. |
| `card_out` | 123 | and writes through one. |
| `card_beat` | 132 | from time to time: do what was too much for one go; and look at the line, because the system may have said in the list of parts that it wants none. |
| `card_start` | 135 | it goes into the list of parts: made by Intel (8086), a network card; 128 KB of switches, and 64 ports. Its number: 00 1b 21 is one of Intel's; the rest is the same as the old card's, made from the clock. |

## `mantle/web/lines.c`

the door to the internet: connections (TCP)

*It belongs to mantle/web/log.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `mantle/web/log.c` (`door_ms`, `door_random`, `door_too_much`, `log_add` and 12 more); `mantle/web/outer.c` (`door_refuses`, `inner_sum`, `ip_sends`, `outer_ready`); `golem/tools.c` (`copy`, `fill`); `mantle/keeping/heard.c` (`heard_place`)
- **Used by:** `mantle/web/door.c` (`door_ends`, `end_hears`, `end_looks`, `log_refused` and 1 more); `mantle/trials/net.c` (`door_ends`, `log_refused`, `outer_connect`); `mantle/web/loose.c` (`log_refused`)
- **It keeps:** `door_memory` (all the rings, then the names); `e_is`, `e_ip`, `e_port` (how it stands; who is at the other side); `e_as_ip`, `e_as_port` (and as whom we talk to him); `e_first`, `e_have` (the ring: where it begins, how many bytes are in it); `e_done`, `e_next`, `e_top`; `e_heard`, `e_told` (the next one we expect; and up to which number we said we have room); `e_wide`, `e_owes`; `h_from`, `h_to`; `e_room`, `e_piece`, `e_speed`; `e_bye_in`, `e_bye_wish`, `e_bye_done`; `e_when`, `e_wait`, `e_tries`, `e_alive`, `e_same`; `c_out`, `c_back`, `c_since`, `c_many` (bytes there and back, since when, how many connections there are); `door_port` (our last own port number); `c_told_out`, `c_told_back`, `c_told_at`

| Piece | Line | What it does |
|---|---|---|
| `holds_none` | 44 | forget what came too early: nothing is there behind a gap. |
| `end_room` | 48 | how many bytes we can still take, as the other side must be told. |
| `end_says` | 51 | send something from one end of a connection. The door is a whole end of its own on both sides: nothing passes through as it came. |
| `tcp_no` | 74 | "there's no such connection", as an answer to this packet. |
| `end_new` | 87 | an end begins. |
| `door_tells` | 101 | for Eye: what went there and back since the last time it was told. Asked for every minute (end_looks), and at the end: so a connection that never ends can't stay unseen. |
| `door_ends` | 109 | this connection is over. "why" goes into the line; 0 = it ended as it should. Whoever still believes in it is told. |
| `end_pump` | 124 | send what can be sent: not more than the other side has room for, and not more than we dare. 1 = something went. |
| `end_learns` | 147 | what the first packet of the other side says about it: its biggest piece, and in which steps it counts its room |
| `end_holds` | 169 | these bytes begin "gap" bytes behind the next one we expect. Into the ring with them, there where they'll belong, and it's noted from where to where they go. What touches becomes one. |
| `end_takes` | 187 | so many bytes arrived, and in order. |
| `end_closes` | 193 | did that close a gap? Then what was kept behind it counts now too. The answer: 1 = there's still a gap. |
| `end_hears` | 203 | a packet for this end came: its flags, what it confirms, and the bytes in it. |
| `end_looks` | 291 | from time to time: does something have to be sent again, or is it over? |
| `log_refused` | 317 | write down what wasn't let through, and why. |
| `outer_connect` | 328 | begin a connection to this place. The answer is its number plus 1, 0 = all 32 are used. "room_ip", "room_port": who in the room wants it. |
| `tcp_from_room` | 342 | a TCP packet of the room's, whole and right. |

## `mantle/web/log.c`

the door to the internet: its small tools, and what is written down

*It goes on in mantle/web/outer.c, mantle/web/lines.c, mantle/web/names.c, mantle/web/loose.c, mantle/web/door.c.*

The one door to the internet, and it writes down everything

The cable of the room's network card (mantle/web/net.c) ends here. The room believes it's in a small network of its own, as at home: it is 10.0.2.20, and there's a box, 10.0.2.1, that gives it this address, knows names, and leads to the internet. That box is this script. There's nobody else in that network.

THE ROOM NEVER TOUCHES THE REAL NETWORK. Not one of its packets goes out as it is. When it asks for a connection, the door looks at it, makes a connection of its own to that place, and carries only the bytes in it from one to the other. So there are always two connections: room to door, and door to the world. When it asks for a name, the door asks for it.

WHAT IS REFUSED: every address that isn't out in the world: the home network, this laptop, the box at home that leads to the internet (door_may_go has the list). Only addresses of the internet as it always was (4 bytes; IPv6 isn't answered at all), and only connections (TCP), names, and loose messages (UDP). Nobody outside can open a connection to the room.

WHAT IS WRITTEN DOWN: one line for each connection, name, loose talk and refusal: when, name, address, port, how many bytes there and back. The lines lie in the room's extra memory while it runs, and go to the pendrive when it stands still, ends, or when there are many: mantle\net\DATE.txt, one file for each room. NOTHING GOES THROUGH THAT CAN'T BE WRITTEN DOWN. If the pendrive is full, or the room has filled four lists of a million letters, or it wants more than 200 things in ten seconds, the door stays shut for anything new (door_too_much).

THE OUTER SIDE. Golem owns the phone and the Wi-Fi. Mantle has no driver for them, and no copy of Golem's internet scripts: it asks Golem, which waits underneath, to carry a packet out, or to give it the next one that came (golem/open/mantle.c: carry_packets). So both ways work, there's never a second driver talking to the same chip, and nothing of Golem's own (the token, the Wi-Fi's key) comes along: It knows only four words: are we online, only look if we are, take this packet (it can say "not now"), is there a packet.

WHEN THE ROOM STANDS STILL (Esc, a save), its connections end: the world doesn't wait. The room notices that as when somebody pulls the cable for a moment.

Numbers on the internet have their biggest part first (golem/online/way.c explains that, and what ARP, IP, UDP, DHCP, DNS and TCP are).

- **In:** Mantle
- **It uses:** `golem/tools.c` (`add`, `add_date`, `add_number`, `copy` and 4 more); `golem/files.c` (`make_folder`, `read_file`, `write_file`); `mantle/web/net.c` (`net_is`, `net_put`); `golem/ears.c` (`ear_text`); `mantle/chips/chips.c` (`ticks`); `mantle/chips/extra.c` (`extra`); `mantle/keeping/heard.c` (`heard_noise`)
- **Used by:** `mantle/web/lines.c` (`door_ms`, `door_random`, `door_too_much`, `log_add` and 12 more); `mantle/web/names.c` (`door_ms`, `door_random`, `door_too_much`, `log_add` and 9 more); `mantle/web/loose.c` (`door_ms`, `door_random`, `door_too_much`, `log_add` and 8 more); `mantle/web/door.c` (`door_ms`, `door_sum`, `door_sum_end`, `log_size` and 5 more); `mantle/web/outer.c` (`door_ms`, `door_sum`, `door_sum_end`, `net_four` and 3 more); `mantle/trials/nasty.c` (`door_ms`, `door_sum`, `door_sum_end`, `net_behind` and 2 more); `mantle/web/e1000.c` (`door_sum`, `door_sum_end`, `net_four`, `net_four_put` and 2 more); `mantle/trials/link.c` (`door_random`, `log_size`); `mantle/trials/net.c` (`door_ms`); and 1 other scripts
- **On the pendrive:** `mantle\net`, `mantle\net\`
- **It keeps:** `door_mix`; `door_card` (the number of the box's own card, as the room sees it); `door_room` (the room's: from the last packet it sent); `door_cut` (1 = the cable to the world is cut, and nothing is written: for mantle/trials/net.c); `log_line`, `log_long` (the line being made); `pace_from`, `pace_many`, `pace_left` (not more than 200 lines in ten seconds, or a room could fill the pendrive with them); `log_known_ip`, `log_known_next`, `log_known_names` ((in door_memory)); `log_place_`

| Piece | Line | What it does |
|---|---|---|
| `net_two` | 38 | two bytes, big end first, as the internet writes them. |
| `net_four` | 40 | four bytes. |
| `net_two_put` | 42 | write two. |
| `net_four_put` | 44 | write four. |
| `net_behind` | 47 | how far is number a behind number b? The numbers of bytes begin again at 0 after 4 billion, so more than half of that means: it's before it. |
| `door_sum` | 50 | add up a piece for the internet's checksum. |
| `door_sum_end` | 60 | fold the sum and turn it round. |
| `door_ms` | 62 | the time, in thousandths of a second |
| `door_random` | 65 | a number by chance. Hard to guess is enough here; it locks nothing. |
| `log_add` | 82 | add a text to the line that is being written. |
| `log_number` | 84 | a number into the door's log. |
| `log_ip` | 86 | an internet address into the log. |
| `log_size` | 88 | how long the list of the internet is. (It may come from a save, so it's looked at every time.) |
| `log_name_good` | 92 | may a log file have this name? Only a date and a time. |
| `log_writes` | 99 | the log goes to its file. That file only ever gets longer. |
| `log_new` | 129 | begin a line, with the time in front. |
| `log_end` | 131 | the line is finished. If the place in memory gets full, its older half is written away. |
| `pace_ends` | 145 | ten seconds are over: say how many things were too many to write down. |
| `log_begin` | 155 | begin a line. 0 = there were too many already, it's only counted. |
| `log_must` | 166 | begin a line that has to be written, however many there were. |
| `door_too_much` | 169 | may one more thing go through? The answer is why not, or 0. If it may, it's counted: it will get its line when it's over. |
| `log_known_put` | 182 | remember which address belongs to this name. |
| `log_place` | 190 | the name of this address, or the address itself, for Eye (mantle/keeping/heard.c). |
| `log_who` | 199 | which name belongs to this address? The room asked for it before. |

## `mantle/web/loose.c`

the door to the internet: loose messages (UDP), and "who am I?" (DHCP)

*It belongs to mantle/web/log.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `mantle/web/log.c` (`door_ms`, `door_random`, `door_too_much`, `log_add` and 8 more); `mantle/web/outer.c` (`door_refuses`, `outer_ready`, `udp_sends`); `golem/tools.c` (`copy`, `fill`); `mantle/keeping/heard.c` (`heard_place`); `mantle/web/lines.c` (`log_refused`)
- **Used by:** `mantle/web/door.c` (`address_asked`, `loose_from_room`, `talk_ends`, `talk_tells`)
- **It keeps:** `u_on`, `u_port`, `u_from`, `u_ip`, `u_to`, `u_our`; `u_last`, `u_out`, `u_back`, `u_many`; `u_told_out`, `u_told_back`, `u_told_at`

| Piece | Line | What it does |
|---|---|---|
| `talk_tells` | 12 | for Eye: what went there and back since the last time. (As door_tells, mantle/web/lines.c) |
| `talk_ends` | 20 | this pair is over: forget it. |
| `loose_from_room` | 28 | a single piece of the room without a connection (UDP): let it out, or say why not. |
| `address_asked` | 55 | answer that shout. |

## `mantle/web/names.c`

the door to the internet: names (DNS)

*It belongs to mantle/web/log.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `mantle/web/log.c` (`door_ms`, `door_random`, `door_too_much`, `log_add` and 9 more); `golem/tools.c` (`copy`, `fill`, `is_number`, `lower` and 1 more); `mantle/web/outer.c` (`door_refuses`, `outer_ready`, `udp_sends`); `mantle/keeping/heard.c` (`heard_question`)
- **Used by:** `mantle/web/door.c` (`ask_answers`, `ask_came`, `ask_heard`, `ask_line` and 3 more); `mantle/trials/net.c` (`ask_heard`); `mantle/web/outer.c` (`names_forgotten`)
- **It keeps:** `q_on`, `q_its`, `q_port`, `q_from`, `q_as`, `q_our`; `q_our_port`, `q_when`, `q_tries`, `q_long`; `q_what` (the questions, as they were asked, 300 bytes for each); `q_many`, `ask_name_`; `k_long`, `k_until`, `k_many`, `k_ips`, `k_next`; `ask_life` (how many seconds the room may keep the next answer)

| Piece | Line | What it does |
|---|---|---|
| `ask_read` | 14 | the question's name, from its pieces, as people write it. The answer: how long the question is (0 = it isn't a decent name). Letters, digits, - and _: nothing else is a name. |
| `names_forgotten` | 35 | forget all answers that were kept. |
| `k_what` | 37 | the question to a name that we still remember. |
| `name_keeps` | 39 | remember an answer for at most a minute, so that the room needn't wait each time. |
| `name_kept` | 49 | which one is about this question, and still good? KEEPS = none. (What may not be told is looked at anew: the laptop may be in another network by now) |
| `ask_answers` | 57 | the answer for the room: its question again, and these addresses. how: 0 fine, 1 "I don't understand", 2 "I can't now", 3 "there's no such name". |
| `outer_ask_name` | 69 | send question i on to the one who knows names. |
| `ask_line` | 78 | a line in the log about a name. |
| `ask_heard` | 84 | an answer about a name came in. Is it one that was really asked for? |
| `ask_came` | 123 | the answer to question i. Its addresses are picked out; names in it are skipped (golem/online/way.c explains how they are written). |

## `mantle/web/net.c`

a network card for the room

Which card? An NE2000. It's from 1988, very simple, and nearly every system ever made has a driver for it: DOS, Windows, Linux. A room finds it at the ports 300 to 31f (hex), and it pulls line 10 of the interrupt chip.

HOW THE REAL ONE WORKS. It has 16 KB of memory of its own, which the PC can't see: it lies at 4000 to 7fff in the card's own counting, cut into pages of 256 bytes.

```
  SENDING: the system puts a packet into the card's memory, says at which page it begins and how long it is, and says "send".
  RECEIVING: some of the pages are a ring. The card puts each packet that comes in behind the one before, with 4 bytes in front: how it went, at which page the next one
      will begin, and the length. Behind the last page it goes on at the first one. The system reads the packets out, and tells the card up to where it has read.
  GETTING AT THAT MEMORY: the system says from where and how many bytes, and then takes them out of one single port (310), one after the other. Or puts them in.
  THE ROW OF NEWS (its handbook calls it ISR) has a bit for each thing that happened: 1 a packet came, 2 one was sent, 64 the bytes are all through, 128 I'm switched off.
      The system wipes a bit away by writing a 1 to it. A second row says for which news it wants the line pulled.
```

The card's number (6 bytes, every network card in the world has its own) stands at the beginning of its memory, each byte twice, and behind it 57 57: that's how a driver sees that it is one.

THE SAME CARD ONCE MORE, NEWER. A system of today doesn't look for a card at the ports 300 any more: it goes through the list of parts (mantle/chips/pci.c). In 1995 a firm called Realtek built the NE2000 for that list (its name: RTL8029). It's the same card in every way, but it says by itself where its ports are, and it holds line 11 instead of pulling line 10. So the room finds one card, which it can reach in two ways, and the way it used last says which line is the right one.

THE NEWER ONE. Windows 7 to 10 don't know this Realtek any more. With "newer network card yes" in the room's settings (mantle/walls/may.c) Intel's card (mantle/web/e1000.c) stands in the list of parts instead. Without that line it's this one, because our own Linuxes (the small one, and the browser's) only have a driver for it. The one at the ports 300 is always there.

IS IT THERE AT ALL? Only if this room may go to the internet. Otherwise nothing answers at these ports, as in a PC without a card. The rule is: it may not, unless somebody said so (its settings, or the words "mantle net": mantle/walls/may.c, which is asked each time).

What goes through its cable ends at the door (mantle/web/log.c), and only there. The card has no other way out.

- **In:** Mantle, Danger
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get64`, `put64` and 1 more); `mantle/chips/pci.c` (`pci_part`, `pci_place`, `pci_pulls`, `pci_wants`); `mantle/web/nodoor.c` (`door_beat`, `door_hears`, `door_starts`, `outer_ready`); `mantle/web/door.c` (`door_beat`, `door_hears`, `door_starts`); `mantle/web/e1000in.c` (`card_gives`, `card_listens`, `card_start`); `mantle/chips/chips.c` (`pull`, `ticks`); `mantle/making/room.c` (`room_place`, `step_over`); `mantle/walls/may.c` (`may_internet`, `may_new_card`); `mantle/chips/extra.c` (`extra`); and 3 other scripts
- **Used by:** `mantle/chips/plugs.c` (`net_beat`, `net_has`, `net_in`, `net_out` and 3 more); `mantle/trials/nasty.c` (`net_gives`, `net_in`, `net_is`, `net_on` and 2 more); `mantle/trials/link.c` (`net_has`, `net_is`, `net_on`); `mantle/web/e1000.c` (`net_is`, `net_on`, `net_put`); `mantle/trials/net.c` (`net_put`, `net_reset`); `mantle/web/e1000in.c` (`net_is`, `net_put`); `mantle/web/log.c` (`net_is`, `net_put`); `mantle/making/room.c` (`net_many`); `mantle/web/door.c` (`net_on`); and 1 other scripts
- **It keeps:** `net_frame`

| Piece | Line | What it does |
|---|---|---|
| `net_is` | 44 | one of the network's numbers. |
| `net_put` | 46 | write it. |
| `net_on` | 48 | has this room got a card? |
| `net_line` | 57 | is there news that the system wants to hear of? Then pull the line. (Only when that begins: |
| `net_news` | 64 | something happened: note it, and pull the plug if the room wants to know. |
| `net_byte` | 68 | one byte of the card's own memory, for reading. The first 32 are its number, and the mark of an NE2000. Where there's no memory: ff. |
| `net_step` | 76 | one byte is through: the next place, and one less to go. Behind the last page of the ring it goes on at the first one. |
| `net_takes_out` | 86 | the room reads from the card's memory, byte by byte. |
| `net_puts_in` | 94 | the room writes into it. |
| `net_sends` | 109 | "send": from this page, so many bytes. It's copied first, so nobody can change it while the door reads it. Something that doesn't fit is thrown away, as a cable would. |
| `net_wants` | 121 | is this packet for us? Each one begins with the number of the card it's for. All ff: for everybody. An odd first byte: for a group. |
| `net_gives` | 129 | the door has a packet for the room: into the ring with it. 1 = done (or nobody wants it), 0 = the ring is full: try again later. |
| `net_told` | 157 | the system writes to one of the first 16 doors. They have three sheets, one over the other; bits 64 and 128 of the first door say which one is on top. |
| `net_says` | 202 | the same for reading. What a door says isn't always what was written to it. |
| `net_reset` | 239 | as after switching on: it stands still, and knows nothing. (Its memory, its number, and whether it's there at all, stay.) |
| `net_has` | 249 | is this door one of mine? At 300 the old card, and the newer one wherever the list of parts says. |
| `net_in` | 257 | the room reads one of the card's doors. (This is the old card, an NE2000.) |
| `net_out` | 267 | the room writes to one. |
| `net_many` | 275 | "take all of these bytes to the card" (or fetch them) with one order: a whole packet, up to the end of a page of the room's memory. Without this, the room would stop 750 times for one packet. 0 = nothing for me (then mantle/making/room.c does it one by one). |
| `net_outside` | 298 | the room reached for a place outside its memory. (The card has nothing there: only ports.) |
| `net_start` | 301 | a new room, or it's switched on again. A new one: may it at all? Then the card gets a number, made from the clock. (00 e0 4c: a maker of millions of cheap cards.) |
| `net_wake` | 318 | a room goes on (after waiting or loading) |
| `net_beat` | 320 | about a thousand times a second, and before the room rests: has the door something to say? |

## `mantle/web/nodoor.c`

danger mode has this in place of mantle/web/log.c: no way out

The pretend network cards are the same scripts as in Mantle, and they call the door by these names. But no room gets a card here (mantle/walls/may.c), and if a mistake gave it one all the same, its packets would come here, and nothing happens with them. There is nobody to give them to.

- **In:** Danger
- **Used by:** `mantle/web/e1000.c` (`door_hears`, `door_sum`, `door_sum_end`, `net_four` and 3 more); `mantle/web/net.c` (`door_beat`, `door_hears`, `door_starts`, `outer_ready`); `mantle/making/run.c` (`door_nap`, `door_stops`); `mantle/chips/speaker.c` (`carry_do`)
- **It keeps:** `carry_note`

| Piece | Line | What it does |
|---|---|---|
| `door_hears` | 8 | a packet of the room: it's thrown away. |
| `door_beat` | 10 | danger mode has no internet at all. This script stands in place of door.c, and all it does is nothing. |
| `door_starts` | 12 | nothing. |
| `door_stops` | 14 | nothing. |
| `door_nap` | 16 | nothing. |
| `outer_ready` | 18 | never online. |
| `carry_do` | 21 | "Golem, do this for me" (a tone, a packet). There's no Golem. |
| `net_two` | 24 | a number of two bytes with its big end first. |
| `net_four` | 26 | four bytes, big end first. |
| `net_two_put` | 28 | write two. |
| `net_four_put` | 30 | write four. |
| `door_sum` | 32 | add up a piece for the internet's checksum. |
| `door_sum_end` | 42 | fold the sum and turn it round. |

## `mantle/web/outer.c`

the door to the internet: the outer side, and packets on both

*It belongs to mantle/web/log.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `mantle/web/log.c` (`door_ms`, `door_sum`, `door_sum_end`, `net_four` and 3 more); `golem/tools.c` (`alarm_clock`, `copy`, `fill`, `get64` and 1 more); `mantle/web/names.c` (`names_forgotten`); `mantle/web/net.c` (`net_gives`)
- **Used by:** `mantle/web/door.c` (`arp_says`, `door_refuses`, `inner_sum`, `ip_good` and 3 more); `mantle/web/lines.c` (`door_refuses`, `inner_sum`, `ip_sends`, `outer_ready`); `mantle/web/loose.c` (`door_refuses`, `outer_ready`, `udp_sends`); `mantle/web/names.c` (`door_refuses`, `outer_ready`, `udp_sends`); `mantle/trials/link.c` (`outer_next`, `outer_ready`); `mantle/trials/net.c` (`door_refuses`, `outer_ready`); `mantle/chips/speaker.c` (`carry_do`); `mantle/trials/nasty.c` (`inner_sum`); `mantle/web/net.c` (`outer_ready`)
- **It keeps:** `door_golem` (where Golem can be called (0 = an older Golem, which can't carry)); `outer_on`, `outer_asked` (are we online; and when did we ask last); `our_ip_`, `way_ip`, `names_ip`, `our_card_`, `way_card`; `carry_note`; `outer_looked`, `outer_wait` (when Golem looked last; how long to wait before it tries again); `outer_heard` (when something went out or came in last); `outer_frame`; `door_f`; `door_ip_count`; `in_kind`, `in_from`, `in_to`, `in_size`, `in_at`

| Piece | Line | What it does |
|---|---|---|
| `carry_do` | 14 | ask Golem for one of these things, through the note that both know. |
| `outer_ready` | 26 | are we online? First Golem only looks (6): that costs nothing. If it isn't, it tries (1); that can take many seconds, and the room stands still meanwhile. So it doesn't try often: |
| `outer_sends` | 48 | 0 = "not now": the Wi-Fi chip still has a lot to send. Then whoever wanted it tries again at the next beat, so nothing is lost. |
| `outer_next` | 58 | the next piece that came in from the real internet. 0 = nothing. |
| `door_refuses` | 68 | why the room may not go to this address. 0 = it may. The names in the list: what these addresses are for, by the rules of the internet. |
| `side_sends` | 88 | send the packet that lies ready to this side. |
| `side_top` | 90 | the first 14 bytes of a piece: to whom and from whom, on either side of the door. |
| `ip_sends` | 101 | what is in door_f from 34 on (n bytes), as a packet of this kind (1 ping, 6 TCP, 17 UDP). 0 = the room's card is full. |
| `inner_sum` | 110 | the check sum of TCP and UDP. It covers the addresses too. |
| `udp_sends` | 115 | send a small message (UDP) from here to there. Its n bytes are in door_f already. |
| `arp_says` | 123 | "that address is me". |
| `ip_good` | 134 | is this a whole IP packet, with a right check sum, and not a piece of a bigger one? Then in_kind, in_from, in_to, in_at and in_size say what is in it. |
