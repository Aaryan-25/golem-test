# 12. Lantern: sand, light, shadows

**A picture has 33 thousandths of a second.** At rest there are half as many, and the processor sleeps between them. `draw` (`lantern/start/draw.c`) makes one: the sand moves (`sand_step`), the light falls (`wall_draw`), the eye, the box, the spider; last of all `keep_black` wipes the places where text stands, and `show_cells` brings it to the screen.

**The sand.** Every grain has a home: a place in a word, or in the picture. `form_start` begins a new list of homes, `form_grain` adds one, `form` sends the grains there. Which grain gets which home is chance. `sand_step` is one long function on purpose: it goes over 100000 grains thirty times a second, and a call for each would be too slow.
**The light.** The lamp is the only light. `wall_draw` works out for each piece of the wall how far the lamp is, and whether a word stands between (`shadows_cast`). Words you aren't on are dark; `is_edge` says which of their dots catch light. A shade is made of more or fewer dots, never of grey.
**The screen.** `cells` is the picture being made, one byte for each dot; `show_cells` hands over only what changed.
**Text and sand.** The firmware writes the letters. `keep_set(number, column, row, wide, lines)` reserves a place, and no sand and no light falls there. The numbers: 0 under the word, 1 at the right, 2 the list above the box, 3 the explanation, 4 and 5 the answer, 6 the row in SETTINGS.

Only pure black and white. The lowest 4 lines stay empty: there the screen has a dent.

## Script by script

How each one works, what it uses and who uses it, stands in the map: `../map/`.

| Script | What breaks if you change it | How to try it |
|---|---|---|
| `lantern/look/pixels.c` | Needle's menu has it too. If the strips are counted wrong, old dots stay on the screen | Open and close pages quickly; look at the edges of the screen |
| `lantern/look/sums.c` | Sand and light in Lantern and Needle | Look at it for a minute; `lantern\speed.txt` says how many pictures a second |
| `lantern/look/sand.c` | What stays in memory while Lantern is closed. Change the order, and raise its mark | Let a command close Lantern, and come back: is the sand where it was? |
| `lantern/look/drift.c` | The heart of the look (MUST-STAY C3, C4): no heap at the bottom | The same, and `test/look.py` pictures ten seconds apart |
| `lantern/look/blow.c` | The same drift for Matsya and the pig. It has the numbers of `drift.c`: change both | SETTINGS, LOOK, SAND, Drift: off and strong, beside MANTLE OF LIES and SIMPLE TRICK |
| `lantern/look/fly.c` | How words come together | Go up and down through the menu, quickly |
| `lantern/look/light.c, shadow.c` | The realm of shadows (C2). Needle's menu and SETTINGS use the same | Move the lamp with the pointer; compare a photo with `notes/audit-25dec/` |
| `lantern/look/letters.c, glyph.c` | Every big word, also in Eye, Needle and the file manager | One page with each letter: type a menu word in `lantern.txt` |
| `lantern/look/picture.c, marks.c, ground.c` | The moon or his own picture; the fine lines; what the spider walks on | SETTINGS, LOOK, Eye: picture own; `alert hello` |
| `lantern/start/clock.c` | How evenly it moves, and how well the laptop rests | `lantern\speed.txt`, the heat in `health` |
| `lantern/start/wake.c` | The first seconds after switching on: the eye alone, then the words (MUST-STAY A1). `words_move` takes the words out of the spare sand, so `wake_begin` must leave enough of it | `test/film.py IMAGE OUT.png 9`: the start as a row of pictures; also with `set start-with pig` and `set start-alone 0` |
| `lantern/start/draw.c` | The order of drawing: text places must come last | Any page with text over sand |
| `lantern/pages/words.c` | Text in the middle of the sand (C8): letters eaten by sand | Long explanations, a narrow screen |
| `lantern/pages/spider.c` | Alerts (D1, D2) | `alert hello world`, once awake and once at rest |
