# 5. Writing

Golem's notepad is bare: by itself it types, deletes and moves. Everything else, also saving, is an extension that is already switched on (chapter 8).

## Open a text

| You type | What happens |
|---|---|
| `edit letter.txt` | opens it, or begins a new one |
| `edit golem/screen.c 120` | opens it at line 120 |
| `edit` | shows your files, to choose one |
| `start` | shows your last texts, to choose one |

The file manager opens a text with Enter (chapter 6). In Lantern's text box you can type a piece of a name and choose it.

## Save and leave

1. Ctrl+S (or F2) saves.
2. Esc leaves.
3. Is something not saved yet? Then it asks: s saves and leaves, n leaves without saving, any other key stays.

It also saves by itself after ten seconds without a key. A power cut never leaves half a text: you get the old one or the new one.

**Example, a first letter:**

1. `edit letter.txt`, Enter.
2. Write. Enter begins a new line. Long lines go on in the next row by themselves.
3. Ctrl+S, Esc.
4. `pdf letter.txt`: beside it now lies `letter.pdf`.

## The keys

| Key | What it does |
|---|---|
| arrows, Home, End, Page up, Page down | move |
| Ctrl+W, Ctrl+Q | to the next word, the one before |
| Ctrl+K | delete the word before the cursor |
| Ctrl+S or F2 | save |
| Ctrl+Z, Ctrl+Y | take back, bring back |
| Ctrl+F, then F3 or F5 | find, the next one, the one before |
| Ctrl+R | replace |
| Ctrl+U | look in all files |
| Ctrl+B, then move | mark. Ctrl+A marks everything |
| Ctrl+C, Ctrl+X, Ctrl+V | copy, cut, paste |
| Ctrl+G | go to a line by its number |
| F6, F7, Ctrl+D | move the line up, down, double it |
| Ctrl+N, F11 | the text before, a list of your texts |
| Ctrl+O | older versions of this text |
| F12 | only the text, nothing else on the screen |
| Ctrl+E or F4 | Needle's menu (chapter 7) |
| Esc | leave |

On many laptops the F keys only work together with Fn.
Every key can be changed: Ctrl+E, the tab KEYS.

**With the pointer:** a click puts the cursor there. Press and pull marks. The wheel moves three lines. The right button never leaves a text.

## Get something back

| What happened | What to do |
|---|---|
| you typed something wrong | Ctrl+Z, again and again. It remembers 1000 steps, until you close the text |
| you took back too much | Ctrl+Y |
| you saved something wrong | Ctrl+O. Left and right go through the older versions, Enter takes one, Esc goes back |
| you deleted the file | `bin`, then `move bin\letter.txt letter.txt` |

It keeps the last ten versions of each text, at most one every five minutes.

## Copy into another text

1. Ctrl+B, move to the end of the piece, Ctrl+C.
2. Ctrl+N or F11 to the other text, or Esc and `edit`.
3. Ctrl+V.

What you copied stays, also after a restart.

## Make a PDF

`pdf letter.txt` makes `letter.pdf` beside it, on A4 pages with 60 lines of 87 letters. Read it on your phone or print it anywhere.

- **"is there already. Nothing is written over":** `delete letter.pdf` first.
- **"letters became a ?":** Hindi and the sign for rupees can't stand in this kind of PDF. English and the accents of Western Europe can.

## Look at a picture

`view photo.jpg`, or Enter on it in the file manager. It shows JPG, PNG and BMP in black and white.

| Key | What it does |
|---|---|
| +, - | bigger, smaller |
| arrows | move it |
| 1, 0 | its real size; fit it on the screen |
| i | black and white change places |
| Esc or q | leave |

**If a JPG doesn't open:** the kind called "progressive" doesn't work yet. Save it as PNG on another PC.

## What can go wrong

| What you see | What to do |
|---|---|
| Ctrl+S does nothing | the extension save is off: Ctrl+E, EXTENSIONS, type `save`, Enter |
| Shift and the arrows don't mark | the firmware doesn't tell Golem about Shift. Use Ctrl+B |
| a file "can't be opened" | it isn't a text. Pictures: `view` |
| it freezes for ten seconds, and restarts | an extension hung. Your text lies in the folder `mine`, and that extension is off |
