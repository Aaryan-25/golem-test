# 4. The screen where you type

You type a line, Enter runs it. The answer comes below. The same commands work in Lantern's text box; here there's more room for long answers, and you can type one after the other.

## Get there and back

- **In:** the word NEEDLE in Lantern, or type `needle`.
- **Out:** Esc brings Lantern back. After five minutes without a key it comes back by itself (a setting: LOOK, REST).
- **Ctrl+E** opens Needle's menu (chapter 7).

## Keys on this screen

| Key | What it does |
|---|---|
| Enter | runs the line |
| Backspace | takes the last letter away |
| up, down | the last 16 lines you typed |
| Esc | Lantern |
| Ctrl+E | Needle's menu |

## Help

`help` shows all commands, one on each line, in groups. Any key goes on to the next screen, q stops.
Chapter 19 has the same list, with the chapter where each one is explained.

## Names of files and folders

- Capitals don't matter in commands: `LIST` is `list`.
- Folders are written with `\` or `/`: `golem\open\program.c` and `golem/open/program.c` are the same.
- `copy` and `move` have two names behind them. If one has a space in it, put it in quotes: `copy "my text.txt" notes.txt`. The commands with only one name don't need quotes: `delete my text.txt`.

| It begins with | Where that is |
|---|---|
| nothing | Golem's own place |
| `2:` | the second part, for the rooms' big disks: `list 2:\` |
| `3:` | a second pendrive: `list 3:\` |

**If it says "no such folder" for `3:\`:** no second pendrive is plugged in, or it isn't FAT32. Golem can't read NTFS or exFAT. Windows can make it FAT32 (that empties it).

## Look at what's there

- `list` shows files with their size, and folders. `list golem` shows a folder.
- `show notes.txt` shows a text without opening it. A long one stops at each screen: any key goes on, q stops.
- `where WORD` looks for the word in the names and in the texts of your files. It says in which file and line. Golem's own scripts aren't searched; for those use the extension search (chapter 8).

**Example:**

    golem> where milk
    golem> show notes.txt

**If it says "found nowhere in your files":** try a shorter piece of the word.

## When it asks

On this screen a question wants the whole word: type `yes`, Enter. Anything else means no.
In Lantern the same question wants only y.

## A line above the prompt

Golem looks on GitHub while you don't type. One line says when it looked, and what it found. It's written over each time, so it doesn't fill the screen. What you have half typed stays.

## What can go wrong

| It says | What it means |
|---|---|
| `xyz? Type help.` | there's no such command. Look at the spelling |
| `edit: that is a part of Needle, and Needle isn't open now` | Needle couldn't open, and this is Golem's own small command line. `update` brings a new Needle |
| the PC stopped in the middle of it last time | that driver isn't tried again by itself. The same command with `again` behind it allows it: `sound again` |
| no pendrive | Golem can't read its files. Only `help`, `restart` and `off` work. Restart |
