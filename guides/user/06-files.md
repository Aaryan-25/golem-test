# 6. Your files

FILES in Lantern, or `files`. `files box` opens that folder at once.

## The three parts

- **Left: the tree of folders.** Yours, Golem's own, the bin, and the second part if there is one. (A second pendrive doesn't stand there: type `files 3:`.)
- **Middle: the folder you're in,** with size and date. On the first page your own files stand there. Golem's are behind the last row, "Golem's own files".
- **Right: a look at the file you stand on,** and under it what hangs on it: which programs and scripts couldn't do without it. It comes a moment after you stop. The token and Wi-Fi keys are never shown there.

On a narrow screen the right part is left out, on a very narrow one the tree too.

## The keys

They stand on the lowest line too.

| Key | What it does |
|---|---|
| up, down | another row |
| Enter | open the file, or go into the folder |
| Backspace | one folder up |
| left | into the tree. There up and down choose, Enter shows that folder, right or Esc goes back to the files |
| / | search in this folder: type a part of the name. Enter takes the one you stand on, Esc shows all again. On the first page it finds Golem's files too |
| space | choose several. Then c, x or d is for all of them |
| n, f | a new file, a new folder |
| c, then v | copy: go somewhere else, and v puts it there |
| x, then v | move, in the same way |
| r | another name |
| d or Delete | into the bin. It asks first |
| p | pin it: it stands at the top of the first page. p again takes the pin off |
| Ctrl+E | Needle's menu |
| Esc | leave |

With the pointer: the right button opens the file or folder under it. The left button tells about it: what the guide says, and which pieces of the code read or write it.

## Examples

**Make a folder, and put a text into it**
1. `files`, f, `letters`, Enter.
2. Stand on `hello.txt`, x. At the top right stands what you hold.
3. Stand on `letters`, Enter, v. It's there.

**Tidy up:** `files`, space on each file that has to go, d, y. They lie in the bin.

**A copy to work on:** stand on it, c, v. It's called `copy-of-hello.txt`.

**A file you need every day:** stand on it, p. A pin is never the file itself: nothing can be deleted through it.

## The bin

What you delete goes into the folder `bin`, and stays there until you empty it.

| You type | What happens |
|---|---|
| `bin` | shows what's in it |
| `move bin\hello.txt hello.txt` | brings it back |
| `bin empty` | takes all of it away for good. It asks first |

**For good, at once,** goes only: `bin empty`, a room's disk, and d on something that lies in the bin already, on the second part or on a second pendrive. The question says "FOR GOOD" then.

## With commands

| Command | What it does |
|---|---|
| `list [FOLDER]` | what is in it |
| `copy FROM TO` | a file, or a whole folder |
| `move FROM TO` | the same, and the old one goes. Also: another name |
| `delete NAME` | into the bin, also a full folder |
| `folder NAME` | make one |
| `where WORD` | look for it in names and texts |

**Examples:** `copy letters letters2`, `move hello.txt letters`, `copy "my text.txt" notes.txt`.
A name with a space needs quotes when two names stand behind the command.

Copying never writes over something that's there. Every copy is read back and compared before the old one may go.

## A second pendrive

It's `3:`, and has to be FAT32.

1. `list 3:\` shows what's on it.
2. `copy 3:\photo.jpg photo.jpg` brings a file here, `copy notes.txt 3:\notes.txt` takes one there.

`move` and `delete` don't work there with commands. In the file manager you can delete on it: that goes for good.

## What can go wrong

| It says | What it means |
|---|---|
| Golem needs this one to start | it can't be deleted, moved or renamed. Copying works |
| that one belongs to Golem, so it can only be copied | the same, from a command |
| ... is there already. Nothing is written over | choose another name, or delete the other one first |
| this isn't text, so it can't be opened | a program, or something from another PC |
| this folder isn't empty | on another pendrive a folder must be empty first |
| there isn't enough room there | `bin empty` |
| this is only the pin | go to the file itself. p takes the pin off |
| the files with your token and your Wi-Fi keys stay where they are | so that nobody finds them under another name |
