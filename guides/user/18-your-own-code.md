# 18. Changing Golem yourself

The whole system lies here as raw code, and you can change it on the laptop itself. How it's made inside stands in `guides/DEVELOPER.md`.

## Build

1. `show golem.c` says which scripts make Golem. `needle.c`, `lantern.c`, `eye.c`, `spider.c` and `mantle.c` do the same for the others.
2. `edit lantern/pages/info.c`. Change a word between two quotes. Ctrl+S, Esc.
3. `build`. It builds only what you changed.
4. A new Golem needs `restart`. The others are there at once.

| You type | What it builds |
|---|---|
| `build` | what you changed |
| `build golem` (or needle, lantern, eye, spider, mantle) | that one, in any case |

In a text, F9 does the same, and takes you to the line if there's a mistake.

**There's a mistake:** it says in which script and line, and nothing changes.
**It builds, but doesn't work:** the one before comes back by itself after a minute.
**You want all as it was:** `update`, and yes. Your scripts are kept in `mine`.

From your first change on, updates of that program wait until you type `update`.

**The first line** of every script says what it's for: `// NAME: what it does`. The guide shows it, so you find it again (`guide`, "Yours"). Without it, `build` refuses the script and says which one, and an extension stays off.

## Where the scripts lie

Since Golem 72 each script does one job and lies in a folder with its neighbours: `lantern\look` has the sand and the light, `drivers\wifi` the Wi-Fi, `golem\online` the internet. The first line of each says what it's for.

**At the first start of a Golem with other scripts,** the old ones go into the bin, into `bin\old-scripts`. You see one line for some seconds. If you had changed one of them, yours goes into the folder `mine` instead, and Lantern's first page says so. To have your change again, write it into the new script: the name in `mine` says which one it was. Scripts of your own are never touched.

## Find your way

`eye`, page STRINGS: type a name, and see who uses it (chapter 11). Ctrl+R there gives it another name, everywhere at once.

## An extension of your own

That's the easiest way to change something, and no update touches it.

1. Ctrl+E, the tab EXTENSIONS, the page MINE, "New extension", and a name.
2. Choose what it should start as. You get a small script that works.
3. Change it, Ctrl+S, Esc.
4. Enter on it, on the page MINE, switches it on. After a change it's built again by itself.

Right on it opens its own page: run it, change its script, put it into the bin.

What it can do stands in `needle/extend.c`. Good ones to learn from: `extensions/numbers.c`, then `extensions/save.c`.
