# The map: `golem/online/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 32

Made by `builder/guides.py` out of the code. Don't change it here.
6 scripts, 38 pieces.

## `golem/online/names.c`

an address for ourselves (DHCP), and the addresses of others (DNS)

*It belongs to golem/online/way.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/online/way.c` (`alarm_set`, `big16`, `big32`, `put_big16` and 2 more); `golem/tools.c` (`ask`, `copy`, `fill`, `get64` and 1 more); `golem/ears.c` (`ear`, `ear_text`); `golem/online/packets.c` (`next_ip`, `send_ip`)
- **Used by:** `golem/online/online.c` (`dhcp_step`, `find`); `carapace/health/check.c` (`find`); `carapace/health/hands.c` (`find`); `golem/online/tcp.c` (`some_number`); `golem/seal/talk.c` (`find`)
- **It keeps:** `offered`, `giver`; `random_state` (good enough for port numbers; NOT for encryption); `last_name`, `last_ip`

| Piece | Line | What it does |
|---|---|---|
| `send_udp` | 6 | put the small UDP header in front (from which door, to which door, how long), and send it. Doors are called ports. |
| `dhcp_step` | 18 | one question to whoever gives out addresses, and its answer. 1 = the answer came. |
| `some_number` | 57 | a number that looks random, made from the clock and the one before it. |
| `find` | 69 | a name (example.com) to an address. 0 = not found. The question has the name cut at its dots, each piece with its length in front: 7 example 3 com 0. |

## `golem/online/online.c`

going online, and the command net

*It belongs to golem/online/way.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/online/tcp.c` (`connect`, `tcp_close`, `tcp_read`, `tcp_write`); `golem/screen.c` (`show`, `show_line`, `show_n`, `show_number`); `golem/online/way.c` (`alarm_set`, `waited`, `way_out`); `golem/tools.c` (`add`, `length`, `put64`); `drivers/wifi/join.c` (`air_ready`, `air_stop`); `golem/online/names.c` (`dhcp_step`, `find`); `golem/online/packets.c` (`arp_send`, `next_ip`); `golem/online/usb.c` (`rndis_start`, `usb_look`); `drivers/wifi/kept.c` (`wifi_again`); and 1 other scripts
- **Used by:** `carapace/health/check.c` (`go_online`, `show_ip`); `carapace/github/github.c` (`go_online`); `carapace/health/hands.c` (`go_online`); `carapace/updates/auto.c` (`go_online`); `drivers/wifi/stay.c` (`net_tell`); `golem/commands/run.c` (`net`); `golem/open/mantle.c` (`go_online`); `golem/open/page.c` (`net_tell`)
- **It keeps:** `online`; `net_there`, `net_place`

| Piece | Line | What it does |
|---|---|---|
| `show_ip` | 6 | an address the way people write it: four numbers with dots. |
| `net_tell` | 12 | is there internet, yes or no? Lantern's desktop is white as long as there is, so it has to hear of it at that very moment, and not when the whole look on GitHub is over (that can take a minute). net_place: where on the desk it reads that. |
| `net_try` | 15 | all of the above, in order: find the phone, talk to it, ask it for an address, ask it for its card number. After that, "online" is 1. With "tell" it also shows every USB device. |
| `go_online` | 46 | the same, and Lantern hears how it went. (Stopped by a key: then nobody knows, and it stays as it was.) |
| `net` | 49 | go online and show every step. net NAME: also fetch the first lines of that website, unencrypted. |

## `golem/online/packets.c`

packets in and out, and who has which address (IP and ARP)

*It belongs to golem/online/way.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get32` and 3 more); `golem/online/way.c` (`big16`, `big32`, `put_big16`, `put_big32`); `drivers/wifi/join.c` (`air_next`, `air_ready`, `air_stop`); `drivers/wifi/air.c` (`air_send`); `drivers/wifi/kept.c` (`wifi_again`); `golem/online/usb.c` (`phone_there`); `golem/screen.c` (`pause`)
- **Used by:** `golem/online/tcp.c` (`next_ip`, `send_ip`, `sum`, `sum_end`); `golem/online/names.c` (`next_ip`, `send_ip`); `golem/online/online.c` (`arp_send`, `next_ip`); `golem/open/mantle.c` (`next_packet`, `send_ethernet`); `carapace/health/whole.c` (`sum`); `drivers/board/measure.c` (`sum`)
- **It keeps:** `out` (the packet being made: 44 bytes RNDIS, 14 Ethernet, 20 IP, then the rest); `pile` (what came in over USB: often several packets at once); `pile_size`, `pile_at`; `packet`, `packet_size` (the packet being looked at); `air` (1 = the packets go over Wi-Fi, not to the phone (drivers/wifi/air.c)); `only_look` (1 = next_packet doesn't wait for a packet that may still come (golem/open/mantle.c, carry_packets)); `our_ip`, `gateway`, `name_server` (addresses, as numbers. The gateway is the phone: the way to everything else); `gateway_card`, `gateway_known`; `ip_count`; `body`, `body_size`, `body_from`

| Piece | Line | What it does |
|---|---|---|
| `send_ethernet` | 18 | send what lies ready in "out", over the Wi-Fi or the phone. size: from the Ethernet header on. |
| `next_packet` | 29 | 1 = there's a new one in "packet". Waits only a moment. |
| `sum` | 54 | add these bytes to a check sum. sum_end finishes it. |
| `sum_end` | 60 | the end of the internet's checksum: fold what ran over 16 bits back in, and turn all bits round. |
| `arp_send` | 63 | "who has this address?" goes to every card (that is card number 255:255:255:255:255:255). "I do" only to the asker. |
| `send_ip` | 75 | the content is already in out + 78; this puts the IP and Ethernet headers in front and sends it. The header: 0x45 = IP version 4, 20 bytes long. 64 = give up after 64 stops on the way. "kind" = what is inside (17 UDP, 6 TCP). |
| `next_ip` | 91 | the next packet for us of this kind (17 = UDP, 6 = TCP). Leaves its content in "body". Questions about our card number are answered on the way. Before a packet is believed: |

## `golem/online/tcp.c`

TCP: one connection, in which nothing gets lost

*It belongs to golem/online/way.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/online/way.c` (`alarm_set`, `big16`, `big32`, `put_big16` and 2 more); `golem/online/packets.c` (`next_ip`, `send_ip`, `sum`, `sum_end`); `golem/tools.c` (`copy`, `fill`); `golem/ears.c` (`ear`); `golem/online/names.c` (`some_number`)
- **Used by:** `golem/online/online.c` (`connect`, `tcp_close`, `tcp_read`, `tcp_write`); `golem/seal/line.c` (`tcp_read`, `tcp_write`); `golem/seal/talk.c` (`connect`, `tcp_close`)
- **It keeps:** `tcp_ip`, `tcp_port`, `tcp_our_port`; `sent`, `heard` (how far we are: the number of our next byte, and of the next one we expect); `tcp_open` (1 = open, 0 = closed); `got`, `got_size` (what arrived and wasn't read yet); `reached`

| Piece | Line | What it does |
|---|---|---|
| `tcp_send` | 13 | one TCP packet. Each one says: from which door to which, the number of our first byte in it, the number of the byte we expect next (so "I have everything before that"), what it is for (flags), and how much room we still have. |
| `tcp_listen` | 31 | handle one packet, if there is one. Returns its flags. "reached" is how much of ours the other side has. This is where the order is kept: every byte on a connection has a number. Only a packet that starts exactly at the number we expect ("heard") is taken. |
| `connect` | 54 | open a connection. Three steps: we say SYN with a number to start from, they say SYN and ACK with theirs, we say ACK. If nothing comes for 2 seconds, say it again; after five times, give up. |
| `tcp_write` | 73 | send so many bytes, piece by piece; each one is sent again until it's confirmed. |
| `tcp_read` | 88 | fetch some bytes, as many as there are, up to size. 0 = it ended. |
| `tcp_close` | 98 | say goodbye, if the other side has not done it already. |

## `golem/online/usb.c`

the phone at the USB port: talking to it, and RNDIS, its language

*It belongs to golem/online/way.c, which says what all of it is about.*

- **In:** Golem
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get16` and 5 more); `golem/screen.c` (`pause`, `show`, `show_hex`, `show_line` and 1 more); `golem/online/way.c` (`alarm_set`, `waited`, `way_out`)
- **Used by:** `golem/online/online.c` (`rndis_start`, `usb_look`); `carapace/disk/backup.c` (`usb_look`); `carapace/disk/inside.c` (`usb_look`); `carapace/disk/stick.c` (`usb_look`); `carapace/health/check.c` (`usb_look`); `carapace/health/hands.c` (`usb_look`); `carapace/health/health.c` (`usb_look`); `drivers/board/disk.c` (`usb_look`); `drivers/usb/own.c` (`usb_look`); and 3 other scripts
- **It keeps:** `name_usb`; `control`, `data` (the two faces of the phone (0 = none found)); `control_number` (the control face's own number); `control_handle`, `data_handle` (the firmware's names for the two); `pipe_in`, `pipe_out` (the data face's two pipes); `pipe_size` (how much fits in one piece of the way out); `usb_seen`, `usb_quiet` (how many things the firmware knew after the last look; how many looks ago); `our_card` (our card number (the phone gives it)); `question` (each question to the phone has a number); `rndis`

| Piece | Line | What it does |
|---|---|---|
| `phone_there` | 14 | is it still plugged in? When the cable is pulled out, the firmware forgets the two faces, and using them then would crash us. So this is asked before every single use. |
| `usb_say` | 26 | one question or order to a device, over its control pipe. way: 0 = it answers, 1 = we send. |
| `usb_look` | 37 | go through every face. Finds the phone; with "tell" it also shows them all (so a report says what your phone is). |
| `rndis_ask` | 87 | send what's in "rndis", then wait for the answer (it lands in "rndis" too). |
| `rndis_new` | 103 | start a new message to the phone: which kind it is, and how long. |
| `rndis_start` | 105 | the first talk with the phone, three questions one after the other. The numbers are fixed by the RNDIS language. |

## `golem/online/way.c`

the small tools of the internet: big numbers, waiting, and the way out with a key

*It goes on in golem/online/usb.c, golem/online/packets.c, golem/online/names.c, golem/online/tcp.c, golem/online/online.c.*

The internet

So far: a phone plugged in with "USB tethering" on, an address, names, and plain connections. encryption.c seals them.

THE LAYERS, from the wire up. Each one wraps the one above it in its own small header:

```
  USB        the firmware carries bytes to and from the phone
  RNDIS      the language most phones speak over USB for tethering: "here is one packet, this long"
  Ethernet   which card a packet is for (6-byte card numbers)
  ARP        asks "which card has this address?"
  IP         which computer it's for (4-byte addresses)
  UDP        one loose message: used by DHCP (asks for our address) and DNS (turns a name into an address)
  TCP        a connection: everything arrives, in order, or is sent again
```

Numbers on the internet have their BIGGEST part first, the other way round from the PC: big16/big32 do the turning.

- **In:** Golem
- **It uses:** `drivers/keys/keys.c` (`keys_waiting`); `golem/screen.c` (`key_now`); `golem/tools.c` (`ask`)
- **Used by:** `golem/online/names.c` (`alarm_set`, `big16`, `big32`, `put_big16` and 2 more); `golem/online/tcp.c` (`alarm_set`, `big16`, `big32`, `put_big16` and 2 more); `drivers/wifi/hands.c` (`big16`, `big32`, `put_big16`, `put_big32`); `golem/online/packets.c` (`big16`, `big32`, `put_big16`, `put_big32`); `carapace/updates/auto.c` (`way_begin`, `way_end`, `way_out`); `drivers/wifi/wpa.c` (`big32`, `put_big16`, `put_big32`); `golem/online/online.c` (`alarm_set`, `waited`, `way_out`); `golem/online/usb.c` (`alarm_set`, `waited`, `way_out`); `golem/seal/talk.c` (`big16`, `put_big16`, `way_out`); and 18 other scripts
- **It keeps:** `alarm`; `gives_way`, `gave_way`

| Piece | Line | What it does |
|---|---|---|
| `big16` | 19 | read a number that has its biggest part first. |
| `big32` | 21 | the internet writes numbers with the big end first, the PC with the small end. This reads four such bytes. |
| `put_big16` | 23 | write two bytes, big end first. |
| `put_big32` | 25 | write four bytes, big end first. |
| `alarm_set` | 30 | ring in so many thousandths of a second. |
| `alarm_rang` | 35 | is the time over that we set for waiting? It only looks. |
| `way_begin` | 49 | from here on it gives way. (If the firmware says "there's a key" although nobody pressed one, its word is worth nothing, and nothing gives way: else no update would ever come.) |
| `way_end` | 51 | from here on a key no longer ends the waiting: something is being done that has to be finished. |
| `way_out` | 54 | should the waiting end, because you pressed a key? Every loop that waits for a phone, for the air or for GitHub asks this, so Golem never keeps you waiting for something you didn't ask for. |
| `waited` | 61 | is the waiting over? The alarm rang, or you want something. |
