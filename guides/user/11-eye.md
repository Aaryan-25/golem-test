# 11. EYE: who talks to whom

EYE in the menu, or `eye`. It only looks. The one thing in it that changes something is "another name", and that asks first.
Tab goes from one page to the next: LIVE, STRINGS, FILES, BORROWED. Esc leaves.


With the pointer: the right button goes to what is under it, and opens it. The left button tells about it: the guide opens, and Esc there brings Eye back as it was.

## LIVE

**The ring has 44 places.** When more have talked, those who came last stand together under "others", one for the programs, one for the folders, one for the internet.
The numbers at the top: how much was heard, how much of it in the last hour, and what came in from the internet and went out. What your rooms got and gave counts too.

The ring shows who did something: programs, commands, folders, you. A light flies from one to the other when one reads, writes or asks. First it plays what happened last.

| Key | What it does |
|---|---|
| up, down | only one of them, with all it did |
| Page up, Page down | older, newer |
| Enter | its files |
| r | play it again |

**Example: what did the last task do?** Type `eye`, press up or down until "a task" is lit, and read the list.

**Eye stays open while Golem works.** When Golem looks on GitHub, or runs a task that only looks and reads, you see it fly at that moment. Your keys work again as soon as Golem is done. For a task that needs the screen, and for a new version of Eye, it closes for a moment and comes back.
Needle, Lantern and rooms can't run beside Eye: the screen belongs to one of them. What they do is written down all the same, and flies when you open Eye.

**Drivers** stand on the ring with their own name (`wifi`, `sound`, `cam`, `keys`, `battery` ...), and what they work with under `hardware\`. So you see when the webcam took a photo, or when the Wi-Fi threw the laptop out.

**Rooms** too: `mantle began room\NAME`, stopped, saved, ended. And each room that talks to the internet by its own name: `room NAME called example.com/443`, `gave to`, `got from`, `looked up`, `was refused`, with the size. (443 is the port.) The full list of a room's internet is still in `mantle\net`. Mantle's own tests stay out of it.

**A room that tries to hide:**

| What it does | What you see |
|---|---|
| opens a connection and never ends it | `called` at once, and then every minute what went there and back |
| hides words in the names it asks for | `looked up evil.com`, how often, and how many letters went out that way. All names under one main name count together |
| makes thousands of lines, so that one gets lost | after 1,000 lines `mantle found noisy room\NAME`. Small things then stand together as "many more", with their sizes added up; anything of 64 KB or more still gets its own line, up to 3,000 lines |
| restarts again and again | `mantle restarted room\NAME`, each time |

Which program inside the room did it, Eye can't know. "found noisy" isn't proof of anything bad: a browser with many pages open can do that too.

Never written down: what is inside a file, or what a room sent. Only who, what, when and how much.

**How long it remembers** is up to you: SETTINGS, UPDATES, RECORD (chapter 3). From one second to forever.

It's also a text: `show eye/record.txt`.

## STRINGS

What hangs on what in Golem's code, as strings from name to name.

1. Type a piece of a name, such as `battery`. The list at the left shows what fits.
2. In the middle stands what it is, in which script and line, what it does in plain words, and how many things would break without it.
3. At the left of the eye: who uses it. At the right: what it uses.

| Key | What it does |
|---|---|
| letters | search |
| up, down | through the list |
| left, right | from list to list |
| Enter | go to that name |
| Backspace | the way back, or a letter away |
| F2 | open the script there, in Needle |
| Ctrl+R | give it another name |
| Esc | first the way back, then an empty search, then out |

**If a name isn't there:** it's a small name inside one function. Only names that others can see stand here.

**"Belongs to nothing":** the script lies on the disk, but no program and no extension uses it. Nothing breaks without it.

**"I couldn't read everything":** the PC had too little memory, or a script couldn't be read. Then Eye doesn't say "nothing uses this", because it can't know. Restart, and open Eye again.

### Another name

1. Stand on the name, Ctrl+R.
2. Type the new one, Enter. It shows every place that will change.
3. y changes them all: in all programs and extensions at once, and in this guide. Before that, Golem builds everything in memory with the new name; if that fails, nothing is changed.
4. Enter builds it now. Or u takes it all back.

**A script** can get another name too, also another folder: stand on it, Ctrl+R, and change `golem/keeps/diary.c` into `golem/keeps/record.c`. The first folder has to stay, because it says which program the script belongs to. An extension gets its new name in the file manager: its name is also the command you type. Files in which Golem keeps something (settings, the log) keep their names: an update would look for the old one.

**A report about the new name** goes to GitHub at the next look: only the old name, the new one, and where it stands. So the next version can have your name too.

**If the PC goes off in the middle:** Eye tells it each time it opens, until only one of the two names is left, and says where the old scripts are. If you know that all is well, press d.

The old scripts lie in a folder in `mine`. After this the scripts are yours: updates wait until you type `update`, and an update brings the old name back.

## FILES

At the left: whose files. What you wrote yourself, in Needle or with `save` and `copy`, stands under "you". At the right: which, and how big. Below: who touched the chosen one last, and which code names it.

| Key | What it does |
|---|---|
| up, down | move |
| right or Enter | into its files |
| left | back |
| F2 | open the file in Needle |

**Example: what is this file, and may it go?** Find it under its owner. If it stands under NOBODY and no code names it, nothing in Golem needs it.

## BORROWED

The pieces of Golem that somebody else made: Intel's programs for the Wi-Fi and Bluetooth chips, the small Linux for rooms, the firmware of this laptop, and a few more.

| Its code | What that means |
|---|---|
| OPEN | everybody may read it. "Its source" says where |
| CLOSED | only its maker can read it, so Eye can't say what is in it |
| REMADE | we wrote it anew, after theirs. You find it on STRINGS |

At the right: who made it, which version, its licence, what it does here, whether it's on this disk ("not here": it comes when you need it), and which of our functions name it. up and down choose, F2 opens our own script that has to do with it.
The sources of the big ones aren't on the disk. Linux alone has more than a gigabyte.

On the page FILES these pieces stand under "borrowed".
