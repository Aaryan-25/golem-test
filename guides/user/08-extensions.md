# 8. Extensions, one by one

The notepad itself only types. Everything else is one of these. All of them came with Needle, and all are switched on. They stand here in the groups of Needle's menu.

- **On and off:** Ctrl+E, the tab EXTENSIONS, Enter on it. All about that menu: chapter 7.
- **Its settings:** Ctrl+E, EXTENSIONS, right on it.
- **Another key:** Ctrl+E, the tab KEYS, Enter on it, then press the new key. "none" means: it has no key until you give it one there. Until then you find what it does under DO, while a text is open.
- **Never lost:** one that you changed yourself isn't touched by an update.
- **If one hangs,** Golem notices after about ten seconds: your text is kept in the folder `mine`, the laptop restarts, and that one is off.

In the tables below, "as it came" is how a key or a setting is at the beginning.

**WRITE** (marking, changing, taking back)

| Extension | What it does | Keys |
|---|---|---|
| again | remembers keys while you press them, and presses them again | none yet |
| count | counts words, letters or lines, always there on the bottom line |  |
| indent | moves the marked lines to the right or to the left, all at once | none yet |
| lines | moves, doubles and deletes whole lines | F6, F7, Ctrl+D |
| pairs | closes brackets and quotes by itself, and keeps a new line as far to the right as the one before |  |
| redo | brings back what undo took away | Ctrl+Y |
| select | marks a piece of text, to copy, cut and paste it | Ctrl+B, Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V |
| sums | works out a sum in the text | F1 |
| todo | things to do, with a box to tick, and one text for your notes | none yet |
| undo | takes back what you changed | Ctrl+Z |

**FIND** (looking for something)

| Extension | What it does | Keys |
|---|---|---|
| find | looks for words in the text | Ctrl+F, F3, F5 |
| replace | finds words and puts others in their place | Ctrl+R |
| search | looks for words in all files | Ctrl+U |

**MOVE** (from place to place, and from text to text)

| Extension | What it does | Keys |
|---|---|---|
| beside | shows a second text next to this one | F10 |
| goto | goes to a line by its number | Ctrl+G |
| reopen | opens a text again where you left it, and remembers which texts you had open |  |
| start | a page to begin with: the texts you had open last |  |
| texts | goes from one text to another | Ctrl+N, F11 |
| tree | a list of folders and files on the left | Ctrl+T |
| words | moves by whole words, and deletes them | Ctrl+W, Ctrl+Q, Ctrl+K |

**LOOK** (how a text looks)

| Extension | What it does | Keys |
|---|---|---|
| bigspider | the big spider walks over your text, and hunts the pointer | none yet |
| brackets | shows which bracket belongs to the one you are on |  |
| colours | makes code easier to read, only with bright, normal and dim letters |  |
| crt | hides the CRT for a moment, and brings it back | none yet |
| line | marks the line you are on, and shows how far to the right you are |  |
| numbers | shows the number of each line on the left |  |
| view | shows a picture on the whole screen, in pure black and white |  |
| wrap | long lines go on in the next row, instead of running off the screen | none yet |
| writing | only your text, nothing else on the screen | F12 |

**CODE** (for code)

| Extension | What it does | Keys |
|---|---|---|
| builder | builds what you changed, without leaving the text | F9 |
| compare | shows what is different between two texts | none yet |
| fold | hides the inside of a function, and shows it again | F8 |
| functions | a list of all functions, and a jump to where one is written | Ctrl+L, Ctrl+P |
| live | runs the extension you are writing each time you save it, and shows what it says beside it | none yet |
| tidy | puts the lines of code neatly under each other | none yet |

**SAVE** (saving, and older versions)

| Extension | What it does | Keys |
|---|---|---|
| autosave | saves by itself when you stop typing for a moment |  |
| save | writes the text to the pendrive | Ctrl+S, F2 |
| versions | keeps older versions of every text, and shows them | Ctrl+O |

## WRITE: marking, changing, taking back

### again

It remembers keys while you press them, and presses them again.

**How:** Give both a key. 
1. remember. 
2. Do something. 
3. remember again to stop. 
4. press, as often as you want.

**Example:** Put a `-` in front of ten lines: remember, Home, `-`, down, remember, then press nine times.

Answers to questions aren't remembered: the question comes again, and waits.

| | As it came | What it is |
|---|---|---|
| key `remember` | none | Begin remembering keys, or stop |
| key `press` | none | Press them again |
| setting `times` | 1 | How often it presses them. It can be: 1 to 50 |

### count

It counts words, letters or lines, always there on the bottom line.

**How:** Nothing. The lowest line says how many words the text has.

**Example:** For an article with 3000 words at most: look at the lowest line.

Set `show` to all for words, letters and lines.

| | As it came | What it is |
|---|---|---|
| setting `show` | words | What it counts. It can be: words, letters, lines, all |

### indent

It moves the marked lines to the right or to the left, all at once.

**How:** First give both a key under KEYS. Then mark some lines (Ctrl+B, and move) and press it. Again right away: the same lines go further.

**Nothing happens:** it has no key yet. Under DO it works without one.

| | As it came | What it is |
|---|---|---|
| key `right` | none | Move the marked lines to the right |
| key `left` | none | Move them to the left |
| setting `step` | 4 | How far each time. It can be: 1 to 8 |

### lines

It moves, doubles and deletes whole lines.

**How:** F6 moves this line up, F7 down, Ctrl+D doubles it.

**Example:** Put a list in another order: stand on a line, press F6 until it's right.

Deleting a line has no key until you give it one. Until then: Ctrl+X with nothing marked.

| | As it came | What it is |
|---|---|---|
| key `up` | F6 | Move this line up |
| key `down` | F7 | Move this line down |
| key `double` | Ctrl+D | Double this line |
| key `delete` | none | Delete this line |

### pairs

It closes brackets and quotes by itself, and keeps a new line as far to the right as the one before.

**How:** Type `(`: the `)` comes too. Type the `)` yourself, and you only step over it. Backspace between the two takes both away.

**It disturbs you while writing letters:** switch `brackets` off.

| | As it came | What it is |
|---|---|---|
| setting `brackets` | on | ( gives ( ), and the same for [ and {. It can be: on, off |
| setting `quotes` | off | " gives " ". It can be: on, off |
| setting `indent` | on | Enter: the new line starts under the one before. It can be: on, off |
| setting `step` | 4 | After a { the new line goes so many further to the right. It can be: 1 to 8 |

### redo

It brings back what undo took away. It needs undo.

**How:** Ctrl+Y, right after Ctrl+Z.

As soon as you change anything else, there's nothing to bring back any more.

| | As it came | What it is |
|---|---|---|
| key `redo` | Ctrl+Y | Bring back what was just taken back |

### select

It marks a piece of text, to copy, cut and paste it.

**How:** 1. Ctrl+B where the piece begins. 
2. Move. 
3. Ctrl+C copies, Ctrl+X cuts. 
4. Go somewhere else, Ctrl+V. Esc stops marking.

**Example:** Double a line: stand on it, Ctrl+C with nothing marked (it takes the whole line), Ctrl+V. The copy stands above it, as a line of its own, and the cursor stays where it was.

**What you type takes the place of what is marked.** Ctrl+Z brings it back. What you copied lies in `extensions\copied.txt`; a copy out of a token file never goes there.

| | As it came | What it is |
|---|---|---|
| key `begin` | Ctrl+B | Begin marking here, then move |
| key `all` | Ctrl+A | Mark everything |
| key `copy` | Ctrl+C | Copy |
| key `cut` | Ctrl+X | Cut |
| key `paste` | Ctrl+V | Paste |
| setting `nothing` | line | Copy or cut with nothing marked: take the whole line. It can be: line, off |
| setting `keep` | on | Keep what you copied on the pendrive, for other texts and after a restart. It can be: on, off |

### sums

It works out a sum in the text.

**How:** Write a sum on a line, press F1: the answer stands behind it. As a command: `sums 3*7`.

**Example:** `12*(3+4.5)` becomes `12*(3+4.5) = 90`.

It knows + - * / and brackets, up to a hundred million million.

| | As it came | What it is |
|---|---|---|
| key `work` | F1 | Work out the sum on this line, and write the answer behind it |
| setting `places` | 2 | How many digits behind the point. It can be: 0 to 4 |

### todo

It things to do, with a box to tick, and one text for your notes.

**How:** Give `tick` a key. It puts `[ ]` in front of a line, and `[x]` at the next press. `todo` as a command shows what is still open in your notes.

**Example:** `edit notes.txt`, write three lines, tick each once. Then `todo`: three things.

**`todo` shows nothing:** your notes have another name than `notes.txt`. Change the setting `file`.

| | As it came | What it is |
|---|---|---|
| key `tick` | none | Put a box in front of this line, tick it, or take the tick away |
| key `all` | none | All open boxes in this text |
| key `notes` | none | Open your notes (or go back) |
| setting `file` | notes.txt | The name of your notes. It can be: notes.txt, todo.txt |

### undo

It takes back what you changed.

**How:** Ctrl+Z, once for each step. Letters typed one after another count as one step.

**Example:** Type `one two three`, press Ctrl+Z: a word goes. Again: the next one.

**It takes back too much at once:** set `step` to letter. **"nothing to take back" after opening:** it forgets when you close the text. Then use versions.

| | As it came | What it is |
|---|---|---|
| key `undo` | Ctrl+Z | Take back the last change |
| setting `step` | word | How much you typed is taken back at once. It can be: letter, word, line |
| setting `most` | 1000 | How many steps it remembers. It can be: 10 to 5000 |

## FIND: looking for something

### find

It looks for words in the text.

**How:** Ctrl+F, type the words, Enter. F3 goes on, F5 goes back.

**Example:** The words from last time are still there: Ctrl+F, Enter.

**It finds nothing, though the word is there:** is `letters` on differ? Then big and small letters count.

| | As it came | What it is |
|---|---|---|
| key `find` | Ctrl+F | Look for words |
| key `next` | F3 | The next place |
| key `before` | F5 | The place before |
| setting `letters` | same | Are big and small letters the same?. It can be: same, differ |
| setting `around` | on | At the end of the text, go on at its start. It can be: on, off |

### replace

It finds words and puts others in their place.

**How:** 1. Ctrl+R. 
2. The words to look for, Enter. 
3. The new words, Enter (just Enter: nothing comes in their place). 
4. At each place: y yes, n no, a for all that are left.

**Example:** Ctrl+R, `colour`, Enter, `color`, Enter, a.

**It changed too much:** Ctrl+Z takes "a" back in one go. Set `whole` to on, so that `art` isn't found in `start`.

| | As it came | What it is |
|---|---|---|
| key `replace` | Ctrl+R | Find words, and replace them |
| setting `letters` | same | Are big and small letters the same?. It can be: same, differ |
| setting `whole` | off | Only whole words, not pieces of longer ones. It can be: off, on |
| setting `from` | top | Where it starts. It can be: top, cursor |

### search

It looks for words in all files.

**How:** Ctrl+U, type the words, Enter. Every line that has them is shown. Enter opens that text at that line, Ctrl+N brings you back. As a command: `search WORDS`.

**Example:** `search lines_free` shows every script that uses it.

Files over 2 MB, programs, pictures and the token are left out.

| | As it came | What it is |
|---|---|---|
| key `search` | Ctrl+U | Look in all files |
| setting `letters` | same | Are big and small letters the same?. It can be: same, differ |
| setting `old` | off | Also look in versions and mine (older copies). It can be: off, on |

## MOVE: from place to place, and from text to text

### beside

It shows a second text next to this one.

**How:** F10, and choose a text. It stands at the right, only to read. F10 again puts it away.

**Example:** Write a summary, with the long text beside it.

**You want to go down in it:** give `down` and `up` a key. **You want to write in it:** give `swap` a key, or Ctrl+N.

| | As it came | What it is |
|---|---|---|
| key `show` | F10 | Show another text beside this one, or put it away |
| key `down` | none | Move the other text down |
| key `up` | none | Move the other text up |
| key `swap` | none | Write in the other one, and show this one's place in the list |
| setting `wide` | 60 | How many letters wide it is. It can be: 20 to 100 |

### goto

It goes to a line by its number.

**How:** Ctrl+G, then a number. `end` goes to the last line, `+20` and `-20` go on or back.

**Example:** Ctrl+G, `120`, Enter.

| | As it came | What it is |
|---|---|---|
| key `go` | Ctrl+G | Go to a line |

### reopen

It opens a text again where you left it, and remembers which texts you had open.

**How:** Nothing. A text opens where you left it.

The list of your last texts is `extensions\places.txt`.

| | As it came | What it is |
|---|---|---|
| setting `most` | 30 | How many texts it remembers. It can be: 5 to 100 |

### start

It a page to begin with: the texts you had open last. It needs reopen.

**How:** Type `start`. Up, down and Enter, or the text's number.

**Example:** `start`, then 1: the text you had last.

**The list is empty:** you haven't opened a text yet, or reopen is off.

| | As it came | What it is |
|---|---|---|
| setting `most` | 9 | How many texts it shows. It can be: 3 to 20 |

### texts

It goes from one text to another. It needs reopen.

**How:** Ctrl+N goes to the text before this one, and Ctrl+N again brings you back. F11 shows a list.

**Example:** Copy from one text into another: Ctrl+C, Ctrl+N, Ctrl+V, Ctrl+N.

It asks if the text you leave isn't saved.

| | As it came | What it is |
|---|---|---|
| key `last` | Ctrl+N | To the text you had open before this one |
| key `list` | F11 | Choose from the texts you had open |

### tree

It a list of folders and files on the left.

**How:** Ctrl+T shows folders and files at the left. Up and down move, Enter opens, left goes up a folder, Esc goes back to the text.

Opening another file leaves this text. It asks if that isn't saved.

| | As it came | What it is |
|---|---|---|
| key `show` | Ctrl+T | Show the folders, or put them away |
| setting `wide` | 28 | How many letters wide it is. It can be: 15 to 60 |

### words

It moves by whole words, and deletes them.

**How:** Ctrl+W to the next word, Ctrl+Q to the one before, Ctrl+K deletes the one before the cursor.

Ctrl with the arrows doesn't work: the firmware doesn't tell Golem about it.

| | As it came | What it is |
|---|---|---|
| key `next` | Ctrl+W | To the next word |
| key `before` | Ctrl+Q | To the word before |
| key `delete` | Ctrl+K | Delete the word before the cursor |

## LOOK: how a text looks

### bigspider

It the big spider walks over your text, and hunts the pointer.

**How:** Move the pointer in a text: the big spider comes running, and stops just behind it. Start to type, and it's gone.

**You don't like it:** switch it off. Then the pointer is a small spider. It never touches your text.

| | As it came | What it is |
|---|---|---|
| key `switch` | none | The spider on or off |
| setting `size` | big | How big it is. It can be: small, big, huge |
| setting `stays` | 6 | How many seconds it waits for you to move the pointer again, before it runs off. It can be: 1 to 60 |

### brackets

It shows which bracket belongs to the one you are on.

**How:** Stand on a bracket, or right behind it: the one that belongs to it is turned round.

**None is turned round:** one is missing, or it's more than 2000 lines away.

| | As it came | What it is |
|---|---|---|
| setting `far` | 2000 | How many lines it looks up or down. It can be: 100 to 20000 |

### colours

It makes code easier to read, only with bright, normal and dim letters.

**How:** Nothing. In code, the language's own words are bright, notes normal or dim.

There are no real colours: Golem is black and white. It knows C, JavaScript, Python, Nix, Lua and shell scripts by the end of the name.

| | As it came | What it is |
|---|---|---|
| setting `words` | bright | The language's own words: if, while, return .... It can be: bright, normal |
| setting `notes` | normal | Notes: what stands behind // or #. It can be: normal, dim, bright |
| setting `texts` | normal | Texts between quotes. It can be: normal, bright, dim |
| setting `where` | code | Only in code (by the end of the file's name), or in every text. It can be: code, all |

### crt

It hides the CRT for a moment, and brings it back.

**How:** Give `switch` a key. It hides Golem's CRT for a moment, and brings it back.

The CRT itself is Golem's: SETTINGS, LOOK, CRT, or `crt on` and `crt off`.

| | As it came | What it is |
|---|---|---|
| key `switch` | none | Hide the CRT, or show it again |

### line

It marks the line you are on, and shows how far to the right you are.

**How:** Nothing. An arrow stands in front of the line you're on, and the lowest line says how far to the right you are.

| | As it came | What it is |
|---|---|---|
| setting `sign` | arrow | What stands in front of your line. It can be: arrow, bar, none |
| setting `column` | on | How far to the right you are, on the bottom line. It can be: on, off |

### numbers

It shows the number of each line on the left.

**How:** Nothing. The number of each line stands at the left. It isn't part of the text.

| | As it came | What it is |
|---|---|---|
| setting `width` | 4 | How many places there are for the number. It can be: 2 to 7 |
| setting `every` | 1 | Show each number, or only every 5th or 10th. It can be: 1, 5, 10 |
| setting `line` | space | What stands between the number and your text. It can be: space, bar |

### view

It shows a picture on the whole screen, in pure black and white.

**How:** `view photo.jpg`, or Enter on a picture in the file manager. The keys stand in chapter 5.

**Example:** `view reports/` and the name of a photo shows what a report sent.

JPGs of the kind "progressive" don't work yet.

| | As it came | What it is |
|---|---|---|
| setting `turned` | off | Black and white change places. It can be: off, on |

### wrap

It long lines go on in the next row, instead of running off the screen.

**How:** Nothing. Long lines go on in the next row. Nothing is put into the text.

**You want to see where lines really end:** give `switch` a key, or set `start` to off.

| | As it came | What it is |
|---|---|---|
| key `switch` | none | Wrap long lines, or not (until you close the text) |
| setting `where` | words | Where a long line is cut. It can be: words, letters |
| setting `start` | on | Is it on when a text is opened?. It can be: on, off |

### writing

It only your text, nothing else on the screen.

**How:** F12: only your text, narrow, in the middle. F12 again: everything is back.

All other keys still work, though the line that names them is gone.

| | As it came | What it is |
|---|---|---|
| key `switch` | F12 | Only the text, or everything again |
| setting `wide` | 70 | How many letters wide the text is, in the middle of the screen. It can be: 30 to 160 |

## CODE: for code

### builder

It builds what you changed, without leaving the text. It needs save.

**How:** F9 saves and builds what you changed. If there's a mistake, it takes you to the line.

Chapter 18 says what building is.

| | As it came | What it is |
|---|---|---|
| key `build` | F9 | Save, and build what was changed |

### compare

It shows what is different between two texts.

**How:** Give it a key, or choose it under DO. Just Enter compares with the file as it was saved last. Or type another file's name.

**Example:** `-` is only in the other one, `+` only in yours. Enter on a row goes there.

`original` compares an extension with how it came.

| | As it came | What it is |
|---|---|---|
| key `compare` | none | Compare this text with another one |
| setting `ahead` | 200 | After a difference: how many lines on it looks for where they are the same again. It can be: 20 to 1000 |

### fold

It hides the inside of a function, and shows it again.

**How:** F8 on a line that ends with `{`: the inside goes away, and a + stands in front. F8 again opens it.

Nothing is deleted: it's only hidden. When you find something in it, it opens by itself.

| | As it came | What it is |
|---|---|---|
| key `fold` | F8 | Fold this piece away, or open it again |
| key `all` | none | Fold all functions away, or open all |

### functions

It a list of all functions, and a jump to where one is written.

**How:** Ctrl+L lists all functions of this text, Enter goes there. Ctrl+P goes to where the function under the cursor is written, also in another script.

**Example:** `edit golem/open/program.c`, put the cursor on `show_line`, Ctrl+P: you're in golem/screen.c. Ctrl+N brings you back.

It knows C, and functions that begin with `def` or `function`.

| | As it came | What it is |
|---|---|---|
| key `list` | Ctrl+L | All functions in this text |
| key `jump` | Ctrl+P | To where the function under the cursor is written |

### live

It runs the extension you are writing each time you save it, and shows what it says beside it.

**How:** For an extension you're writing. Switch it on: each time you save, it's built and run, and what it says stands at the right.

It really runs. If it never comes back, switch the laptop off: it's off at the next start.

| | As it came | What it is |
|---|---|---|
| key `switch` | none | Run it beside this text, or put that away |
| setting `wide` | 50 | How many letters wide it is. It can be: 20 to 90 |

### tidy

It puts the lines of code neatly under each other.

**How:** Give it a key, or choose it under DO. It puts the lines of code under each other by their `{` and `}`.

It only changes empty space. Ctrl+Z takes it back. Not for letters or lists.

| | As it came | What it is |
|---|---|---|
| key `tidy` | none | Tidy this text |
| setting `step` | 4 | How far each { moves the lines to the right. It can be: 2 to 8 |
| setting `empty` | 1 | At most so many empty lines behind each other. It can be: 0 to 5 |
| setting `saving` | off | Tidy code by itself, each time you save it. It can be: off, on |

## SAVE: saving, and older versions

### autosave

It saves by itself when you stop typing for a moment. It needs save.

**How:** Nothing: stop typing, and after ten seconds it's saved.

**You wanted the old text back, and "leave without saving" doesn't help:** it was saved already. Ctrl+Z, or Ctrl+O (versions).

| | As it came | What it is |
|---|---|---|
| setting `after` | 10 | After how many seconds without a key. It can be: 2 to 300 |

### save

It writes the text to the pendrive.

**How:** Press Ctrl+S.

**"Without this extension nothing can be saved":** so leave it on.  
**Somebody opens your text in an old Windows Notepad, and it's all one line:** set `ends` to windows, and save again.

| | As it came | What it is |
|---|---|---|
| key `save` | Ctrl+S | Save the text |
| key `too` | F2 | Save the text (a second key for it) |
| setting `leaving` | ask | When the text isn't saved: ask, or just save. It can be: ask, save |
| setting `ends` | unix | How lines end in the file. It can be: unix, windows |
| setting `spaces` | keep | Spaces at the end of a line. It can be: keep, remove |

### versions

It keeps older versions of every text, and shows them. It needs save.

**How:** Ctrl+O. Left goes to an older version, right to a newer one, up and down move through it. Enter takes it, Esc goes back to yours.

**Example:** You saved a page you had emptied by mistake: Ctrl+O, left once, Enter, Ctrl+S.

**An older one isn't there:** it keeps at most one every five minutes, and ten in all. Set `keep` higher. The copies lie in the folder `versions`.

| | As it came | What it is |
|---|---|---|
| key `look` | Ctrl+O | Look at the older versions of this text |
| setting `keep` | 10 | How many it keeps of each text. It can be: 1 to 50 |
| setting `every` | 5 | At most one new version in so many minutes. It can be: 0 to 60 |
