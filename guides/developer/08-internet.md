# 8. The internet

From bottom to top, all in `golem/online/` and `golem/seal/`:

1. **The way out.** The phone over USB (RNDIS), or Wi-Fi (`drivers/wifi/chip.c` wakes the chip, `networks.c` listens, `wpa.c` has the locks, `join.c` joins, all in `drivers/wifi/`).
2. **An address** (DHCP), **names** (DNS), and **one connection at a time** (TCP). Pieces that get lost are asked for again.
3. **The seal** (TLS 1.3): X25519 for the shared key, ChaCha20-Poly1305 for sealing, SHA-256, and signatures on the curves P-256 and P-384.
4. **Is it really GitHub?** The certificates lead to one of the few roots that are written into the code, with name and date checked. A row that was checked today isn't checked again (`chain_seen`), but the proof that the server owns it is checked every time.

**Waiting:** every loop that waits asks `way_out()`. `way_begin()` allows a key to end it, `way_end()` forbids that. No loop may wait without a limit.
## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `golem/online/way.c` | Every wait in the system. A loop without `waited()` hangs the desktop | `test/unplug.py` pulls the phone out at every moment; press a key during `wifi list` |
| `golem/online/usb.c` | The way over a phone. Other phones may speak another language than RNDIS | `net`, on the Dell with the phone |
| `golem/online/packets.c` | Every packet, over the phone and over Wi-Fi | `test/internet.py` |
| `golem/online/names.c` | Getting an address, and finding names | `net example.com` |
| `golem/online/tcp.c` | Whole files that come in many pieces: an update is several MB | `test/internet.py` goes to the real internet |
| `golem/online/online.c` | `go_online`, which everything else calls first. `net_tell` turns Lantern white or black: only for a real change, never because a key stopped a look | `net`, without phone and without Wi-Fi too |
| `golem/seal/prints.c` | Fingerprints, so also the seal and the certificates | `test/maths.py` compares with Python's own |
| `golem/seal/dice.c` | Bad dice make every key easy to guess, and nothing looks wrong | Read it. A test can't show it |
| `golem/seal/halves.c, scramble.c, numbers.c, signature.c` | The sums behind the seal. One wrong bit, and GitHub hangs up | `test/maths.py`, thousands of random sums |
| `golem/seal/certificate.c, chain.c` | Whether it's really GitHub. Too kind is worse than too strict | `test/carapace.py` has a false GitHub: it must be refused |
| `golem/seal/line.c, talk.c` | Tasks, reports, updates: all go through here | `test/github.py` (it needs a token, GH_TOKEN) |
