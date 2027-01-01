# 10. Updates, tasks, reports

When nobody types, Golem looks on GitHub: ten seconds after your last key, then every twenty seconds, and when you're away longer, every two minutes. While Lantern is open, at least thirty seconds lie between two looks. Any key of yours comes first.
**On a pendrive of Golem's own** (chapter 17) nothing comes by itself: `update` and `task` ask for your password (chapter 16).

## Updates

**By themselves:** a new Lantern, Needle, Eye, Spider or Mantle is put in, and opens at once. A new Golem needs a restart: it waits ten seconds, and any key says "not now". Then it begins at your next start.

**By hand:** SIMPLE TRICK, UPDATE, or `update`.
1. It says what is new, and asks.
2. y (on the screen where you type: the word yes).
3. If Golem itself was new: `restart`.

**If you changed something yourself:** no update comes by itself, and the spider says NEW GOLEM. Type `update`, and say yes. Your scripts are kept in the folder `mine`, with the date.

**If a new one doesn't work:** it's set aside, and the one before comes back. You don't have to do anything (chapter 15).

| It says | What it means |
|---|---|
| you already have the newest | nothing to do |
| one of them didn't come, so all wait for the next time | the internet stopped halfway. It tries again |
| COULDN'T write it to the pendrive | no room: `bin empty` |
| LOCKED | the pendrive's switch is on (chapter 17) |
| is damaged or isn't one of ours, so it stays out | it came broken. It tries again |

**The guides come along.** Every update brings this guide, true for exactly the new versions. Golem looks before it puts anything in: if a script of the new version doesn't stand in the guides, nothing of that update goes in, and the line says "it isn't in the guides, so it stays out". The mistake is then Claude's, not yours: it's mended with the next update.

## Tasks

A task is a small list of commands that Claude leaves on GitHub, to look at something on your laptop. It runs by itself when nobody types. What came out goes back as a report, often with photos.

- A task runs only once. One that stops the PC doesn't run again.
- It can press keys, as you would. **Any key of yours stops that at once.**
- It never sees the token or a Wi-Fi password, and nothing dangerous works from a task: installing, emptying the bin, deleting a room's disk, sleeping.

**By hand:** `task` looks for one. If one waits, it shows what's in it, and asks before it runs. If it says "no tasks waiting", there's none.

## Reports

`report WORDS` writes to Claude. A photo of the screen goes along.

**Example:** something looks wrong. Leave it on the screen, and type `report the sand lies over the menu`.

- `report notes.txt` sends a text of yours.
- `photo` sends only the photo.
- Without internet a report waits in the folder `reports`, and goes out later by itself.

**"no photo goes along, because something of yours is on the screen":** you had just shown a private text. `clear`, and then `photo`.

## What happened?

`log` shows it, the newest at the end: tasks that ran, reports that went out, updates, and restarts.

## Switch it off

| Command | What it does |
|---|---|
| `auto` | is it on? |
| `auto off` | no tasks, no updates, and no joining of Wi-Fi by itself, until the next start |
| `auto on` | on again |
| `auto now` | look at once |

At every start it's on again. To change that: SETTINGS, UPDATES, "On at every start".
How often it looks stands there too.
