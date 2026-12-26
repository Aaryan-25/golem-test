# Settings: everything that can be one, in one place

His words, 25 Dec 2026, 13:09: "Everything that can be a setting must be one, and be there, make that as another must say rule." It's M1 in `MUST-STAY.md`.
**Built on 25 Dec (Golem 66, Lantern 50): the list in the code is `lantern/sets/list.c`, and that one counts.** What isn't in it yet: a key for the CRT (Needle's extension crt has one, for inside a text), and the 55 settings of Needle's extensions themselves (since Lantern 54 each group has a page there, and Enter on an extension opens its own page in Needle's menu). `usb beside` stands there, but locked. The layout: `audit-25dec/2-settings-as-a-game-menu.png` and `2b-settings-of-the-pc.png`.

- Tabs on top (Q, E), pages at the left, rows in the middle, at the right what the row means, how it is now, and how it came.
- The light is Lantern's own (`lantern/look/light.c`): the diamond hangs beside the page you're on, and lights the wall. The other words are dark shapes with a lit edge, and throw shadows.
- Type to find any setting. Delete puts one back as it came. A changed one has a *.

**(new)** = today a fixed number in the code. **(hidden)** = it can be changed today, but only by typing, or on a page nothing leads to.

| Tab | Page | Settings |
|---|---|---|
| PC | Wi-Fi | the networks, join, forget, on or off, join by itself (new), how many are shown (new, 8) |
| | Screen | brightness, the quick way to the screen (hidden), empty lines at the bottom (new, 4) |
| | Sound | how loud, on or off (new) |
| | Touchpad | on or off (hidden), the arrow goes away after (new, 3 s), swap the two buttons |
| | Keyboard | our own driver (hidden) |
| | Bluetooth | the page with all devices; pair, forget (hidden) |
| | USB | beside the firmware's driver (hidden; stays locked until the long test is done) |
| | Power | faster mode (hidden), slower above and fast again below (new, 85 and 70 C), finer clock (hidden), sleep now, sleep after (new), low battery at, and say it again every (new, 20 and 5 %) |
| LOOK | Face | black or white, always white when online (new) |
| | Lamp | how bright, how far it shines (new), the diamond (hidden) |
| | Shadows | on or off, how long (new) |
| | Sand | how much, drift, dust, flight, the ring when choosing (hidden), the floor (new) |
| | Movement | still, light, full, automatic |
| | Eye | which picture (or each word its own face), how quickly the pig dances, the ring around the pig, words inside the eye (new), names around the ring (new), fine lines (hidden) |
| | Matsya | his form, size, place, speed, the ring, does he feel by himself, and which feeling comes for each of ten things that happen (26 Dec, Lantern 62) |
| | CRT | one look, flat: on or off, where, glow, lines, fading, flicker, static, light on the glass, its key |
| | Rest | rests after, the words blow away (hidden), back to Lantern after (hidden, only on or off today) |
| ALERTS | Spider | comes for updates, no internet, failures, low battery: each on or off (new), how long it stays (new, 7.5 s) |
| | Small things | the leg on or off, its words (new) |
| BOX | List | how many rows (new, 5), explanation at the left on or off (new) |
| | Answer | at the right or as a page (new), how long it stays (new, 10 s) |
| | Typing | what the box may run (hidden: `bar` in `lantern.txt`), how many old lines it remembers (new, 16), the line of keys goes away after (new, 6 keys) |
| NEEDLE | a page for each group | the 38 extensions on or off, with their 55 settings and 50 keys, and Needle's own four |
| ROOMS | a page for each room | internet, read only, letters only, hide the date, sound, disk stays, old chip, plain CPU (both only for Windows XP), throw away, memory. Only in the room's own menu until LANTERN's page knows numbers above 9: sharing, true shape, the size of a new disk |
| UPDATES | By themselves | on or off, first look after, then every, later every (new, 10 s, 20 s, 2 min), restart by itself after an update (new), on again at every start (new, on: `AUTO_AT_START`, `carapace/updates/auto.c`) |
| | Record | how much Eye remembers (new, 512 KB), what LIVE may show on a photo (new) |

**Not settings,** unless he says so: what guards him. The token and passwords staying out of reports, the lock on the token (and that the password is asked for only when he wants something, and never again after a room), switching off when Golem's own pendrive is pulled out, asking before deleting, going back to the Golem before, the walls of the rooms, and the temperature where the processor protects itself. A number like "slower above" gets a highest value that can't be passed.

For who builds: a setting stands in one list with its name, its values, how it came, its page and its words. SETTINGS, the search and `lantern.txt` are all made from that list, so none can be forgotten.
