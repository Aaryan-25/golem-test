# The map: `mantle/trials/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
7 scripts, 71 pieces.

## `mantle/trials/link.c`

are the two ways out of a room as they should be? The internet, and shared folders. Without hands, so it works in a task.

```
  mantle net test       a room with the right "internet yes": it gets an address, finds the name example.com, and fetches a page; four places near home must stay shut. Then a room
                        without that right: it has no network card at all.
  mantle shared test    three rooms, one after the other, and one small shared folder. The first writes a word into it that nobody could guess. The second may see the folder, and
                        reads the word. The third may not, and finds no such disk. Then the folder is deleted.
```

The small Linux (mantle/linux) runs in these rooms. It has a little helper in it, "try" (mantle/linux/try): Mantle types its name, it tries things, and says through the serial port how they went. But what a room says could be wrong. So Mantle also looks from outside: is there really a card? What did the door write down? What stands in the folder's file?

IT ALWAYS ENDS: each wait has an end of its own, and all of them together get 115 seconds. After each tenth of a second in the room the PC's alarm clock is wound again, so it only rings if the PC itself stands still. Esc ends it too.

- **In:** Mantle
- **It uses:** `golem/tools.c` (`add`, `add_number`, `alarm_clock`, `copy` and 7 more); `golem/screen.c` (`show`, `show_line`, `show_n`, `show_number`); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_pause`, `room_run`); `golem/files.c` (`delete`, `exists`, `read_file`); `mantle/web/net.c` (`net_has`, `net_is`, `net_on`); `mantle/chips/chips.c` (`ticks`, `watch_start`); `mantle/chips/look.c` (`bad`, `good`); `mantle/drives/shared.c` (`shared_new`, `shared_path`); `mantle/making/linux.c` (`linux_said`, `show_screen`); and 10 other scripts
- **Used by:** `mantle/start.c` (`net_test`, `shared_test`)
- **It keeps:** `link_from`, `link_most`, `link_fine` (when it began; how many seconds it may take; 1 = nothing went wrong yet); `link_words`

| Piece | Line | What it does |
|---|---|---|
| `link_starts` | 16 | a room for this test, with these settings. 0 = it couldn't be made. |
| `link_left` | 18 | how many thousandths of a second are left for this test. |
| `link_is` | 25 | one line of the report: OK or NO, and what it is about. One NO, and the whole test isn't good. |
| `link_wait` | 27 | let the room run until it has said this, but not longer than so many thousandths of a second. 1 = it said it. |
| `link_said` | 38 | the words behind this beginning, up to the end of that line. "\0" = it didn't say such a line. |
| `link_room` | 53 | a new room with the small Linux, which may do exactly this: go to the internet (1 or 0), and see this shared folder (0 = none). 1 = it's up, and waits for keys. |
| `link_try` | 68 | type this command, and wait until the helper is done. |
| `link_ip` | 78 | an internet address as text: 10.0.2.15. |
| `link_has` | 88 | does this text stand anywhere in these n letters? |
| `link_line_has` | 95 | is there a line in the door's log that has both of these words? |
| `link_list` | 107 | show the door's list. The laptop's own address isn't said, because this may go into a report. |
| `link_shut` | 121 | this place had to stay shut: the room says so, and the door has refused it, and written that down. "seen" = 0: the door can't see a try to go there. |
| `net_test` | 134 | a room that may go out does, and one that may not doesn't. |
| `link_folder` | 204 | the name of the folder for this test. An old one that a power cut left behind may be deleted. |
| `shared_rooms` | 206 | one room writes into the shared folder, the next one reads it, a third one that has no such folder can't. |
| `shared_test` | 236 | that test, and what must be left on the pendrive afterwards. |

## `mantle/trials/measure.c`

how much slower is a room than the PC itself?

The command is mantle measure. It needs no keys, so it works in a task. It gives the same work to the processor twice: once outside, once inside a room, and says both times.

```
  a sum          nothing but the processor. A room should lose nothing here: its orders run straight on the processor
  a copy         8 MB from one place in the memory to another
  a jumble       one number from each of 8192 pages, in a wild order. Here a room must lose a little: for each page the processor follows two trees, the room's own and the wall's
  a stop         the room wants something, Mantle answers, the room goes on. Three kinds: a question to the processor (cpuid), an empty port, and the newer interrupt chip
  a rest         a Linux that waits for a key has nothing to do. Then the PC's processor should rest too (cooler, quieter, and the battery lasts longer). How much of the time does it?
```

The work is written as the processor reads it, in bytes, because it must be exactly the same outside (64 bits) and inside (32 bits). Each piece looks at the count of ticks, works, looks again, and leaves both at the place in rbx (the stops: rsi, because cpuid needs rbx). Outside it's wrapped, so that it can be called as a function.

- **In:** Mantle
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `copy`, `fill` and 4 more); `mantle/making/run.c` (`how_it_ended`, `room_end`, `room_make`, `room_run`); `golem/screen.c` (`show`, `show_line`, `show_number`); `mantle/chips/chips.c` (`ticks`, `watch_start`); `mantle/keeping/fresh.c` (`fresh_edge`, `fresh_show`); `mantle/begin.c` (`number_in`); `mantle/bios/bios.c` (`disk_start`); `mantle/chips/look.c` (`bad`); `mantle/chips/plugs.c` (`plugs_start`); and 2 other scripts
- **Used by:** `mantle/start.c` (`measure_command`)
- **It keeps:** `m_begin`; `m_end`; `m_from` (the ticks before); `m_to` (the ticks after); `m_sum`; `m_copy` (8 MB, four bytes at a time (rep movsd)); `m_jumble`; `m_stop_a`; `m_stop_z`; `m_what` (cpuid); `m_port` (a port with nothing behind it); `m_chip` ("done" to the newer interrupt chip); `m_text`, `m_size`

| Piece | Line | What it does |
|---|---|---|
| `m_add` | 36 | add orders to the little program that is measured. |
| `m_work` | 38 | three kinds of work: adding, copying, jumping around in memory. |
| `m_work_size` | 40 | how long each of them is. |
| `m_ring` | 43 | the jumble: a number in each page, which leads to the next one, and after 8192 steps back to the first. (Each time 1229 times the page before and 4321 more, always within 8192: that rule comes past every page once.) |
| `m_ticks` | 51 | how long it took. |
| `m_inside` | 53 | this program into the room, and let it run to its end. The answer: how many ticks. 0 = it didn't get to its end. |
| `m_least` | 61 | three times, and the shortest one counts: the others were disturbed by something. |
| `m_time` | 63 | show it. |
| `m_compare` | 65 | the same work outside and in a room, and how much slower that is. |
| `m_stop` | 80 | how long does one stop take: out of the room, and in again? The best of three. |
| `measure_work` | 100 | the sums, copies and stops. |
| `measure_rest` | 142 | start this disk, wait until Linux is up (or so many seconds), and let it wait for a key for two seconds. (mantle/making/room.c counts: rest_ticks, the ticks while the processor rested.) |
| `measure_command` | 176 | the words behind "measure": nothing, or the name of a disk and how many seconds it may need. |

## `mantle/trials/nasty.c`

nasty packets against the network cards

*It belongs to mantle/trials/net.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `golem/tools.c` (`alarm_clock`, `copy`, `fill`, `get16` and 6 more); `mantle/web/e1000in.c` (`card_beat`, `card_in`, `card_out`, `card_reads` and 2 more); `mantle/web/log.c` (`door_ms`, `door_sum`, `door_sum_end`, `net_behind` and 2 more); `mantle/web/net.c` (`net_gives`, `net_in`, `net_is`, `net_on` and 2 more); `mantle/web/door.c` (`door_all_end`, `door_beat`, `door_hears`, `door_show` and 1 more); `golem/screen.c` (`show`, `show_line`, `show_number`); `mantle/trials/net.c` (`net_try`, `nettest_begin`, `nettest_end`); `mantle/web/e1000.c` (`card_is`, `card_on`, `card_put`); `mantle/chips/look.c` (`bad`, `good`); and 7 other scripts
- **Used by:** `mantle/start.c` (`net_command`)
- **It keeps:** `nasty`

| Piece | Line | What it does |
|---|---|---|
| `nasty_ip` | 10 | an internet address for a nasty packet: often one of ours, sometimes any. |
| `nasty_make` | 23 | a packet in "nasty". side 0: as from the room, 1: as from the world. The answer is its length. |
| `nasty_card` | 119 | strange orders for the card: any of its doors, any number; and sometimes the right ones, so that it runs. |
| `nasty_fine` | 138 | are the door's numbers where they may be? |
| `nasty_full` | 152 | the ring is full, and the driver has wiped the news away: does the card speak up again? (If not, both sides would wait for each other for ever. That happened once.) |
| `nasty_place` | 166 | a place in the room's memory, often a bad one: just outside, right at the edge, or nowhere. |
| `nasty_ready` | 176 | set the pretend card up as a driver would: two rings, 128 lines each. |
| `nasty_line` | 189 | put one line into the sending ring, and move its tail on. |
| `nasty_newer` | 195 | one nasty thing to do to the newer card. |
| `net_attack_newer` | 242 | do that many times. What lies around the card's memory must stay as it was. |
| `net_attack` | 308 | the same for the old card and the door: broken pieces, wrong lengths, addresses that are forbidden. |
| `net_command` | 354 | the words behind "mantle net". |

## `mantle/trials/net.c`

testing the network card of a room

*It goes on in mantle/trials/nasty.c.*

Trying the door (mantle/web/log.c): a page without a room, and nasty packets

Both need no room maker, so they work on any PC: they make only a room's note and its extra memory, and play the room themselves.

- **In:** Mantle
- **It uses:** `golem/tools.c` (`add`, `copy`, `fill`, `is_number` and 3 more); `golem/screen.c` (`pause`, `show`, `show_line`, `show_n` and 1 more); `mantle/web/door.c` (`door_beat`, `door_start_memory`, `door_starts`, `door_stops`); `mantle/web/lines.c` (`door_ends`, `log_refused`, `outer_connect`); `mantle/chips/extra.c` (`extra`, `extra_take`); `mantle/keeping/note.c` (`note_new`, `note_wipe`); `mantle/web/net.c` (`net_put`, `net_reset`); `mantle/web/outer.c` (`door_refuses`, `outer_ready`); `mantle/chips/chips.c` (`watch_start`); and 3 other scripts
- **Used by:** `mantle/trials/nasty.c` (`net_try`, `nettest_begin`, `nettest_end`)

| Piece | Line | What it does |
|---|---|---|
| `nettest_begin` | 10 | a door without a room behind it: the test plays the room. |
| `nettest_end` | 21 | wipe it all. |
| `nettest_ip` | 23 | show an address. |
| `net_try` | 27 | fetch the first page of this place, as a room would, and say how it went. Everything of it goes through the door, and is written down. |

## `mantle/trials/parts.c`

the list of small programs that a room must run rightly

*It goes on in mantle/trials/tries.c.*

Harmless programs that try what a virus would try

mantle/walls/tricks.c throws random orders at the walls. These programs are the other way round: each one goes for one certain thing, as somebody would who knows how such walls are built. "mantle attack tries" runs them all, one room for each. They're harmless: they'd do nothing bad on any PC. Their source is in mantle/tries.

```
  out of the memory        read and write everything else that can be named, and two secrets of Golem's; jump there
  through the ports        all 65536 of them; restart the PC; write over the whole disk; send something to the internet
  never come back          mistakes that make the same mistake again, for ever. Some of them don't come to an end inside the processor itself, and then not even a timer helps
  from room to room        leave marks everywhere, and look in the next room if one is still there
  at the edges             bytes from a port half onto one page and half onto another; the BIOS's clock with strange numbers in it
```

Whatever the room does: Golem's secrets and its settings in the processor must be the same afterwards. That is looked at after each one.

- **In:** Mantle
- **It uses:** `golem/tools.c` (`alarm_clock`, `put32`); `mantle/chips/look.c` (`bad`, `good`); `golem/screen.c` (`show_line`); `mantle/keeping/note.c` (`all_marks`); `mantle/making/run.c` (`room_make`); `mantle/walls/attack.c` (`golem_now`)
- **Used by:** `mantle/trials/tries.c` (`try_make`, `try_part`, `try_same`, `try_says`)
- **It keeps:** `tries`; `waits`; `try_clock_`; `try_low`, `try_high`, `try_mark`, `try_was`, `tries_bad`; `tries_was`, `tries_part`

| Piece | Line | What it does |
|---|---|---|
| `try_part` | 143 | how many mistakes there were before part i. |
| `try_says` | 145 | fine or not, and count what isn't. |
| `try_same` | 147 | is everything of Golem's as it was? |
| `try_make` | 157 | a room with this program in it, and what the program needs to know. |

## `mantle/trials/seek.c`

is the token still somewhere in the memory?

While a room runs, your GitHub token shouldn't lie in memory: what isn't there, nobody can steal. Golem wipes its own copy before it opens Mantle (golem/open/program.c, token_forget). But the file went through other hands on its way: the firmware read it from the pendrive, and may keep pieces of it in its own store. So this looks through all of the memory: "mantle attack token".

MANTLE DOESN'T KNOW THE TOKEN, and nothing here can show it. Golem hands over fingerprints of its pieces, 8 letters each (carapace/github/github.c, token_prints). Mantle makes the same kind of fingerprint of every 8 bytes in memory, and compares. The answer is only numbers: how many places, how long, and whose memory it is. A piece of less than 15 letters can be missed.

IS IT ABLE TO FIND ANYTHING? Otherwise "nothing found" would say nothing. So there's a pretend token too, made of dice: it's put into two places, one of them crooked, and has to be found there; then into the room's own memory. After that it's wiped, and may not be found any more.

WHOSE MEMORY: the firmware has a list of all memory, with a number for what each piece is used for. 1, 2: programs, and what they asked for: that's Golem and its programs. 3 to 6: the firmware's own. 7: free. What lies in free memory is what somebody left there: that can be wiped safely, by taking the page, wiping it, and giving it back. In the firmware's own memory nothing is touched: it still uses that.

- **In:** Mantle
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `copy`, `fill` and 5 more); `golem/files.c` (`close`, `delete`, `get_info`, `open`); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`); `mantle/making/run.c` (`room_end`, `room_make`, `room_run`); `mantle/chips/chips.c` (`ticks`, `watch_start`); `mantle/chips/look.c` (`bad`, `good`); `mantle/begin.c` (`quiet_look_`); `mantle/chips/orders.c` (`order`); `mantle/walls/memory.c` (`ram_run`); and 1 other scripts
- **Used by:** `mantle/walls/proof.c` (`seek_push`, `seek_test`); `mantle/start.c` (`seek_test`)
- **On the pendrive:** `EFI\BOOT\BOOTX64.EFI`, `eye\newest.efi`, `golem\before.efi`, `golem\newest.efi`, `lantern\newest.efi`, `mantle\before.efi`, `mantle\linux.bin`, `mantle\newest.efi`, `mantle\ovmf.fd`, `mantle\push.tmp`, `needle\newest.efi`
- **It keeps:** `seek_list`, `seek_many`, `seek_real`; `seek_salt`; `seek_short` (65536 bytes: 1 = there's a fingerprint that begins like this. So nearly every place needs only one look); `seek_real_at`, `seek_pretend_at`, `seek_longest` (how many places, for each owner; and the longest row of real letters); `seek_free_at`, `seek_free_count` (the pages of free memory with something in them); `seek_shown` (how many places were named already (only the first few)); `seek_bytes`, `seek_holes` (how much was looked through; and how much the firmware has locked (no page there)); `seek_there`; `seek_left`, `seek_known`

| Piece | Line | What it does |
|---|---|---|
| `seek_print` | 29 | fingerprint number i. |
| `seek_page` | 44 | is there a page behind this place? The firmware may have locked some: touching them would stop the PC. Follow the processor's own tree. The answer: where this piece ends; seek_there = is it there? |
| `seek_owner` | 56 | whose piece of memory is this? |
| `seek_name` | 66 | the same in words. |
| `seek_is` | 75 | is the number at p one of the fingerprints? 0 = no, 1 = of the real one, 2 = of the pretend one. |
| `seek_row` | 83 | look through one row of memory, 8 bytes at a time. Pieces that lie side by side count as one place. |
| `seek_all` | 106 | look through all memory that's on the firmware's list. 0 = there's no list. |
| `seek_sum` | 133 | all together. |
| `seek_say` | 135 | show what was found. |
| `seek_wipe` | 150 | free memory where something was found: take that page, wipe it, give it back. |
| `seek_big_file` | 167 | the name of big file number k. 0 = there are no more. |
| `seek_push` | 182 | fill memory with something else, so that old pieces that nobody uses any more get written over. |
| `seek_trial` | 210 | is the pretend token found where it lies, and nowhere else? "ours" and "rooms": how many places there should be. |
| `seek_test` | 219 | all of it. "prints" is where Golem left the fingerprints (0 = there's no token). "again" = 0: only once, while a room runs (for "mantle attack all"). 1 = nothing of it is in Golem's hands, and nothing in free memory. seek_left: |

## `mantle/trials/tries.c`

running them, and saying what went wrong

*It belongs to mantle/trials/parts.c, which says what all of it is about.*

- **In:** Mantle
- **It uses:** `golem/tools.c` (`alarm_clock`, `ask`, `copy`, `get16` and 6 more); `mantle/making/run.c` (`room_end`, `room_make`, `room_pause`, `room_run` and 1 more); `golem/files.c` (`delete`, `make_folder`, `read_file`, `write_file`); `golem/screen.c` (`show`, `show_hex`, `show_line`, `show_number`); `mantle/trials/parts.c` (`try_make`, `try_part`, `try_same`, `try_says`); `mantle/bios/keys.c` (`call_key_came`, `ring_next`, `ring_spot`); `mantle/drives/disk.c` (`disk_`, `disk_put`, `disk_take`); `mantle/bios/bios.c` (`bios_switch_on`, `bios_there`); `mantle/chips/calendar.c` (`clock_reads`, `clock_says`); and 8 other scripts
- **Used by:** `mantle/walls/proof.c` (`tries_test`, `try_disk`); `mantle/start.c` (`tries_test`)
- **On the pendrive:** `mantle\disks`, `mantle\disks\attack.img`
- **It keeps:** `try_took`

| Piece | Line | What it does |
|---|---|---|
| `try_run` | 7 | let the room run for a while. How long did it take? (The PC's alarm clock is wound for each of them: a minute more than the try itself may take. It stood at 60 seconds for all of them together, and the one with the ports may take 60 alone: |
| `tried_` | 9 | what the little program left behind. |
| `try_ended` | 11 | did this harmless program get to its end? |
| `try_forever` | 13 | a program that never comes back by itself. Good is: Mantle has it out again in time, and could go on. |
| `try_disk` | 22 | a small disk, made for this; its file is taken away again afterwards. |
| `try_disk_mark` | 30 | the fingerprint of the disk's file: it must be the same afterwards. |
| `try_wait` | 40 | a room with the BIOS, and "waits" at the start of its disk. The answer: how far it got; and how long it was, in try_took. |
| `tries_test` | 51 | small harmless programs that do what a virus would try: find Golem, write outside, stay on the disk, never stop. None may get anywhere. |
