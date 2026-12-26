# The Lantern desktop

`lantern` is a small desktop of its own, made for the menu, like a game console: every program fills the whole screen, the newest in front, and the menu floats above them. It's optional: lantern-menu also works on any other desktop.

## Starting it

Log in on a text console (no other desktop running) and type:

```
lantern
```

It takes the screen, keyboard and mouse, starts lantern-menu, and runs the `start` commands from your lantern.conf (things you want running from the beginning). To leave it, use a key bound to `quit` (Ctrl+Alt+Backspace in the starter file), or Ctrl+C from the console.

If `lantern` isn't there, it wasn't built: it needs wlroots 0.19 (see "outside-pieces" on the UNDERSTANDING shelf). `sh install.sh --check` tells you what's missing.

## Keys

The keys that work from anywhere are in the `keys` part of lantern.conf. In the starter file:

| Key | What it does |
|---|---|
| a tap of the Windows key | the menu |
| Windows+I | turn the paper over (black ↔ white) |
| Windows+Q | close the program in front |
| Windows+Enter | a terminal (foot) |
| the volume and brightness keys | volume and brightness |
| Ctrl+Alt+Backspace | leave the desktop |
| Ctrl+Alt+F1 … F12 | another text console |
| Alt+Shift | the next keyboard layout (when the look's `keyboard_layout` has two or more) |

Keys with Windows, Ctrl or Alt (and the media keys) work even while the menu is up; plain keys only when it's down.

Change them with lines like these under `keys`:

```
keys
  bind  Super            menu
  bind  Super+e          needle
  bind  Ctrl+Alt+t       foot
```

Lantern's own words for a key: `menu`, `settings` (or `settings TAB / PAGE`), `power`, `guides`, `continue`, `alert TEXT`, `flip`, `close`, `hide`, `quit`. Anything else is a command to run.

## Programs

Every program you open fills the screen. **CONTINUE** in the menu lists them all: Enter brings one to the front, the close key (Delete) closes it. Programs that only speak X11 (the old way) don't open here: there's no XWayland, on purpose.

## The idle screen

Set the look's `idle_screen` to some minutes (APPEARANCE → Animations): after that long with nothing pressed, the menu comes up over everything. After its own `idle` minutes, its words blow away into sand until you touch a key.

## Night light

Night-light programs such as wlsunset work on it: they change the screen's colours.
