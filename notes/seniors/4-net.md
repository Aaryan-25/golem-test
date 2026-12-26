# Stage 4: the internet side

What a room says to its network card, what the card says to the door, and what the internet sends back.

## Lessons (from QEMU's network cards)
1. Measure the ring anew each time (a ring: a list in the room's memory whose end leads back to its beginning). QEMU can meet a head outside the ring, and then stops when it comes past its starting point (hw/net/e1000.c:785). Mantle refuses such a ring at once, and does at most 64 lines at a go.
2. A length that grows piece by piece must be looked at where it is USED, not only where it grows. A piece of 0 bytes grows nothing, so the look was skipped. That was I4.
3. The plan for cutting a big packet and the packet itself come from the room one after the other. The room can change the plan in the middle; so "is it full already?" comes before "how much still fits?" (e1000.c, process_tx_desc). Mantle has the same order.
4. While a card is sending, an answer can come back into the same card. QEMU has a mark "I'm busy" (s->tx.busy; net/net.c:871). Mantle keeps copies of the ring's numbers, and the door has a packet place of its own.
5. In IP there are three lengths: what really came, what the packet says, and what its head says. Each must fit into the one before (net/checksum.c). Mantle: outer.c, ip_good.
6. A queue needs an end (net/queue.c: 10000 packets, then they are dropped). Mantle has no queue: a full card says "later", and the ring of the connection waits.
7. An old card's page numbers can lie anywhere: beginning, end and place must fit together before a byte is written (hw/net/ne2000.c). Mantle: net.c:136.
8. "No" must sound the same each time. If a refusal sounds different from "doesn't exist", it tells something. That was I1.
9. From knowledge, not read (libslirp, QEMU's own small internet, isn't in this copy): its known mistakes were pieces of packets put together again (CVE-2019-14378, 2019-15890), messages rewritten for old programs (CVE-2020-7039), and too short UDP messages for DHCP and its neighbours (CVE-2021-3592 to 3595). Mantle takes no pieces, rewrites nothing, and asks for the length first (loose.c:57).

## Faults
| | what | status |
|---|---|---|
| I4 | A save written by hand could give the newer card's half made packet any length. With a piece of 0 bytes the check sum was then counted over all memory behind the card: Mantle stands still or crashes. Nothing got out, nothing was written on. | PROVED, mended in 9f250ae |
| I1 | The known leak: a name at home was answered with code 0, one that doesn't exist with 3. Now each name with nothing to tell gets 3; the list on the pendrive still says what it was. pieces.sh counts attack 3 now. | PROVED, mended in 42b2463 |
| I2 | Address 0.0.0.0 finds the empty places of the known names. | NOT A FAULT: that memory comes emptied (golem/tools.c, take) |
| I3 | door_stops does nothing once the right to the internet is gone. | NOT A FAULT: rights are read anew only while the room stands still, and door_stops ran before |
| I5 | What is left of I1: how long the answer takes, and a box at home that says "I can't now" (code 2) for names it doesn't know. | READ ONLY, open |
| I6 | Of the laptop's own network only the nearest 256 addresses are known (outer.c:77). In a university or firm whose inside has public addresses, a room could reach other PCs of the house. Golem doesn't tell Mantle how big the network is. Nor can the outer address of the box at home be known. | READ ONLY, open |
| I7 | Somebody outside who guesses both addresses and ports can cut a connection with a number that is only nearly right (128 KB wide, lines.c:219); own ports count up by one (lines.c:334). He only disturbs. Newer rules ask for the exact number. | READ ONLY, small |

## What Mantle does right already
- No packet of the room goes out as it is: the door makes its own. So lies in heads, old options and false senders end there.
- All 23 tried places at home, on the laptop, groups and "nowhere" are refused, by connection and by loose message; 8 real ones go through (test 4). It asks by address when the room goes there, so a name that points home doesn't help either. (Only by reading: other kinds of question than "which address?" are never sent on.)
- 700000 bytes in a wild order, twice, too early, too far away, over the end of the numbers and of the ring: exact (test 3).
- Names: a pointer inside a name is only stepped over, never followed, so it can't go round for ever. Only letters, digits, - and _ get into the list, so no line end can.
- An answer about a name must come from the right place, to a port and with a number made by chance (door_random mixes in the clock).
- 32 connections, 16 talks, 16 questions; a full table says no, nobody is thrown out. Silent ones end by themselves. (A partner who keeps saying "no room" can hold a place for ever; the room chose him.)
- One go of the card: about 1000 packets, 0.4 ms on the building computer (attack 4).

## Files
- Mantle, whole: web/{net,names,lines,outer,log,loose,door,nodoor,e1000,e1000in}.c, chips/pci.c, trials/{net,link}.c. trials/nasty.c: nearly whole (not some of nasty_newer).
- QEMU, only searched, no file whole: hw/net/{e1000,ne2000,e1000x_common}.c (sending, receiving, their doors), net/{queue,checksum}.c (most), net/{net,eth}.c and hw/net/net_tx_pkt.c (a few places), tests/qtest/fuzz-e1000e-test.c (its beginning).
- Not tried: anything on the real internet or on the Dell.

NEXT: stage 4 is done. If somebody goes on: I6 (Golem would have to tell Mantle the size of the laptop's network), then I5; and once "mantle net test" on the Dell before this goes to main.
