# How Lantern works inside

You don't need to read code to understand Lantern. This guide follows what happens, step by step, from the moment it starts to the moment you see sand move. The file names are there so you know where each part lives.

## The big picture

Lantern is a **reader of one text file** that turns it into screens:

- **lantern.conf** says what the menu's words are, what pages and rows SETTINGS has, how it looks, and which keys and events do what.
- **lantern-menu** reads that file, shows the screens, and when you choose something it **runs the commands** the file gave it. It never does the computer's work itself: the volume, Wi-Fi, brightness are all done by the system's own tools (pactl, nmcli, brightnessctl …), which Lantern only calls.

So Lantern is the face between you and the computer. The tools are its hands.

## 1. Starting

1. It first asks: is a Lantern already running in the background? If yes, it just tells that one to show itself, and ends. (That's `daemon.c`: a small socket in your runtime folder.)
2. It reads **lantern.conf** (`conf.c`). A line it doesn't understand never crashes it: it becomes a row called MISTAKES, saying which line and why. Then it reads the **look** (`look.c`) into colours, sizes and speeds.
3. It opens a window and checks the graphics chip. With OpenGL ES 3 it uses **sand** (`draw/sand.c`); without it, **plain** drawing (`draw/plain.c`). That choice is made once, at the start (`main.c`).

## 2. The loop

After that, Lantern goes round one loop, about 60 times a second while it's on screen (`main.c`):

1. **Keys and the mouse.** Only `keys.c` decides what a key does (and `mouse.c` what a click does). A key never draws anything; it only changes what Lantern remembers: which row is chosen, which page is open.
2. **Tick.** Lantern looks at what came back from commands that finished, reads rows again that asked to be read every so often, runs `details`, watches files, and checks whether lantern.conf was saved (then it reloads it at once).
3. **Draw.** The screen that's open (the menu, SETTINGS, GUIDES, an alert) paints a picture in memory (`screens/`). Then the drawing part turns that picture into sand, or shows it plain (`draw/`). Screens never touch the graphics chip; only `draw/sand.c` does.

When Lantern is hidden, the loop slows down to a few times a second and draws nothing.

## 3. Rows and commands

Every row in SETTINGS is a few commands from lantern.conf:

- `read` tells Lantern what to show ("40%").
- `set` (or `run`) changes it when you press Enter, with your choice put in as `{value}`.
- `details`, `help`, `every`, `watch` add to it.

Only one file runs commands: `commands.c`. Each command runs **in the background**, in its own thread, with a time limit (8 seconds to read, 60 to change), so a slow command can never freeze the screen. When it finishes, its answer waits in a queue, and the next tick puts it on the row. If it fails, the row shows the command's own error, in its own words.

Your choice always goes into a command **quoted**, so whatever you type stays words and never becomes a command.

**Live pages** (the Wi-Fi networks, Bluetooth devices, machines) work the same way, but a `rows` command makes the rows themselves, and `do` runs when you choose one.

## 4. Admin rows

A row marked `admin` changes something only the system may change (like the clock or a service). Lantern can't do that as you. Once you approve them (APPEARANCE → Startup), a tiny separate program, **lantern-admin**, is allowed by sudo to run exactly those approved commands and nothing else. Change an admin row and it stops working until you approve it again, so nothing can slip in unseen.

## 5. Screens

- **The menu** (`screens/menu.c`): the words down the left, the lamp beside the chosen one, the picture on the right (`screens/picture.c`), CONTINUE's list of open programs.
- **SETTINGS** (`screens/panel.c` for what it does, `screens/panel_draw.c` for how it looks): tabs on top, pages on the left, rows in the middle, the pane on the right (help and details, shown with ?).
- **GUIDES** (`screens/info.c`): reads the files in `info/`, each folder a shelf. This guide is one of them.
- **The red alert** (`screens/alert.c`): words that stay until you press Enter three times.

## 6. The sand

The sand is the screen's picture broken into grains. When something changes, the grains fly from where they were to where the new picture needs them. All of that is done by the graphics chip, in small programs called shaders at the top of `draw/sand.c`. How much sand there is depends on the screen size, the battery and how fast frames come (`look.c`). The drift, the dust, the lamp's glow and the transitions are all settings in the look.

## 7. Effects and events

`effects.c` makes things happen on their own: an **event** (Lantern opened, a page opened, a key bound to something), a timer (`every`), or a file that changes (`watch`). Each can flip the paper, ring the lamp, show a note or an alert, or run a command.

## 8. The Lantern desktop

`lantern` (in `compositor/`) is a separate, optional program: a whole small desktop. It takes the screen, keyboard and mouse, starts lantern-menu, and shows every other program full screen, one at a time. It reads the same lantern.conf for its keys, the idle screen and `start`. lantern-menu asks it, through a socket (`compositor/control.c`), for the list of open programs and to bring one to the front or close it. See "lantern-desktop" on the USING shelf.

## Three rules that keep it findable

1. Screens never touch the graphics chip.
2. Only `commands.c` runs programs.
3. Only `keys.c` reads keys (and `mouse.c` the mouse).

So when something goes wrong: a wrong value is the row's command; a key that does the wrong thing is `keys.c`; something that looks wrong is in `screens/` or `draw/`.
