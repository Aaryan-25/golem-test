# The map: `drivers/pointer/`

True for: Golem 78, Lantern 65, Needle 48, Eye 29, Spider 22, Mantle 31

Made by `builder/guides.py` out of the code. Don't change it here.
3 scripts, 21 pieces.

## `drivers/pointer/arrow.c`

the arrow: how it looks, and how it's put on the screen

*It goes on in drivers/pointer/mouse.c, drivers/pointer/moves.c.*

The pointer: a small sign that follows the touchpad or a mouse

Lantern and Needle use it. They wait for a key with pointer_wait (or ask pointer_look between two pictures), and get one more kind of "key" back:

```
  P_CLICK   the left button went down      P_DRAG   it moved with the button held      P_MOVE   it only moved (just for who asks for it)
  P_UP, P_DOWN   the wheel               P_RIGHT  the right button: back, like Esc (but in a text it does nothing, so nobody leaves one by mistake)
```

Where it is then stands in pointer_x and pointer_y, in dots of the screen.

WHERE THE MOVES COME FROM, the first one that is there:

```
  1. the touchpad, through our own driver (drivers/touch/finger.c)
  2. the firmware's own mouse, if this PC's firmware has one
  3. a USB mouse, asked by ourselves: the firmware only carries the question ("any news?") and the answer. Every mouse knows one simple language
     for that (the "boot" way): one byte for the buttons, one for how far to the side, one for how far down, and often one for the wheel
```

The touchpad and one mouse work at the same time.

- **In:** Lantern, Needle, Eye, Spider
- **It uses:** `golem/tools.c` (`copy`, `fill`, `get64`, `put32`)
- **Used by:** `drivers/pointer/moves.c` (`p_hot_x`, `p_hot_y`, `pointer_hide`, `pointer_show`); `eye/look/point.c` (`p_hot_x`, `p_hot_y`, `p_make`); `lantern/start/draw.c` (`pointer_hide`, `pointer_show`); `needle/editor/draw.c` (`pointer_hide`, `pointer_show`); `lantern/start/clock.c` (`pointer_hide`); `lantern/start/close.c` (`pointer_hide`); `lantern/start/words.c` (`pointer_hide`)
- **It keeps:** `p_goes` (the arrow goes away after so many thousandths of a second (a setting)); `name_dots`; `p_screen`, `p_ready` (the firmware's picture part; 0 = not begun, 1 = it works, 2 = it can't); `pointer_x`, `pointer_y`, `p_most_x`, `p_most_y` (where it points; the last place at the right and at the bottom); `p_screen_w`, `p_screen_h`; `p_under`, `p_dots`, `p_shown`, `p_at_x`, `p_at_y`; `p_own` (1 = somebody else draws it now (needle/own/bigspider.c)); `p_buttons` (which buttons are down (1 left, 2 right)); `p_still` (how long it has been lying still, in thousandths of a second); `p_looks`, `p_walk` (which of them; and how far it has walked, for the spider's legs); `p_mask` (P_WIDE times P_HIGH)

| Piece | Line | What it does |
|---|---|---|
| `p_hot_x` | 43 | which dot of the picture is the one that points, from left to right. |
| `p_hot_y` | 45 | how far below the top edge of the little picture the pointer really points. |
| `p_dot` | 47 | one white dot of the pointer's picture. (1 is its black edge, 2 is white.) |
| `p_line` | 49 | a line of white dots, in 16 steps. |
| `p_make` | 55 | draw the pointer: a lantern, a spider or an arrow, as white dots, and then a black edge round them, so that it can be seen on white too. |
| `p_carry` | 113 | copy the little square under the pointer: 1 = from the screen into "dots", 2 = the other way. |
| `pointer_hide` | 119 | put back what lay under the pointer. Has to happen before anything else is drawn there. |
| `pointer_show` | 121 | draw the pointer where it is now: keep what lies there, and put the picture on it. |

## `drivers/pointer/mouse.c`

a USB mouse, asked by ourselves

*It belongs to drivers/pointer/arrow.c, which says what all of it is about.*

- **In:** Lantern, Needle, Eye, Spider
- **It uses:** `golem/tools.c` (`ask`, `copy`, `fill`, `get16` and 4 more)
- **Used by:** `drivers/pointer/moves.c` (`mouse_deaf`, `mouse_find`)
- **It keeps:** `name_usb_face`; `mouse_face`, `mouse_handle`, `mouse_pipe`, `mouse_long_`; `mouse_wait_` (how long until we look again whether one was plugged in); `o_mouse`; `mouse_ear`, `mouse_hears` (where the listener is (its numbers lie 128 bytes behind it); 1 = it's at work)

| Piece | Line | What it does |
|---|---|---|
| `mouse_listen` | 26 | put the little listener into memory that may be run, and let the firmware call it whenever the mouse says something. |
| `mouse_deaf` | 35 | stop listening: before the program closes |
| `mouse_find` | 44 | look through everything on USB for a mouse, and take the first one that speaks the simple mouse language. |

## `drivers/pointer/moves.c`

what moved: the finger, the mouse and the firmware's pointers, together

*It belongs to drivers/pointer/arrow.c, which says what all of it is about.*

- **In:** Lantern, Needle, Eye, Spider
- **It uses:** `golem/tools.c` (`ask`, `fill`, `get32`, `get64` and 3 more); `drivers/pointer/arrow.c` (`p_hot_x`, `p_hot_y`, `pointer_hide`, `pointer_show`); `golem/screen.c` (`key`, `key_now`, `key_within`, `pause`); `golem/files.c` (`read_file`, `wish`, `wish_file`); `drivers/pointer/mouse.c` (`mouse_deaf`, `mouse_find`); `drivers/touch/finger.c` (`finger_moved`)
- **Used by:** `needle/editor/draw.c` (`pointer_begin`, `pointer_here`, `pointer_look`, `pointer_wait`); `eye/start.c` (`pointer_end`, `pointer_here`, `pointer_look`); `needle/files/look.c` (`pointer_column`, `pointer_row`, `pointer_wait`); `needle/guide/guide.c` (`pointer_column`, `pointer_row`, `pointer_wait`); `needle/menu/draw.c` (`pointer_column`, `pointer_row`, `pointer_wait`); `spider/start.c` (`pointer_end`, `pointer_here`, `pointer_look`); `lantern/sets/board.c` (`pointer_column`, `pointer_row`); `lantern/start/point.c` (`pointer_column`, `pointer_row`); `needle/editor/edit.c` (`pointer_column`, `pointer_row`); and 9 other scripts
- **It keeps:** `p_side`, `p_down_`, `p_wheel`, `p_news` (how far (numbers below zero: back), the wheel, and was there anything); `name_pointer`; `p_firm`, `p_firm_looked`, `p_pad`, `p_other` (the firmware's mouse; and the buttons of the touchpad and of the mouse)

| Piece | Line | What it does |
|---|---|---|
| `quick_` | 9 | a quick move goes further than a slow one, so you can cross the screen and still hit a small place. |
| `signed_` | 20 | a number of so many bits that may be below 0, as our C counts it (it has only numbers from 0 up). |
| `news_all` | 23 | collect all that touchpad, mouse and the firmware's own pointer have to say since the last time: how far, which buttons, how far the wheel. |
| `pointer_begin` | 84 | get ready once: how big is the screen, where is its middle, is there a mouse or touchpad? 1 = there is a pointer. |
| `pointer_here` | 97 | is the pointer to be seen just now? |
| `pointer_end` | 99 | the program closes. |
| `pointer_look` | 109 | did something happen? "ms": so long since we looked last. The arrow is moved here; what it means is for who asked. |
| `pointer_wait` | 147 | wait for a key or the pointer, at most so many thousandths of a second (0 = for ever). A move alone doesn't come back. While the arrow is there we look every few thousandths; else a dozen times a second, and sleep in between, so the laptop stays cool. |
| `pointer_column` | 164 | over which letter of the firmware's text is it? |
| `pointer_row` | 172 | on which line of text the pointer stands. |
