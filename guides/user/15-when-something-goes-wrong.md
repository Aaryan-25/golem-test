# 15. When something goes wrong

## First of all

1. Wait a minute. If a program froze, the PC's own alarm clock restarts it.
2. Still nothing: hold the power button for ten seconds, then switch it on.
3. It works again, but you want it looked at: `report` and a few words.

## What you see, what to do

| What you see | What to do |
|---|---|
| it hangs | see above |
| text instead of the menu at the start | read it: it says what went wrong. Any key goes on |
| a new version doesn't start | nothing: after a minute the one before comes back |
| Needle doesn't open | Golem has a small command line of its own. `update` brings a new Needle |
| Lantern can't be opened | the same: `update` |
| no internet | `net` says where it stops (chapter 9) |
| no updates come | `auto`. Is it on? Did you change something? Then type `update` |
| the screen is too dark | wait ten seconds. Else `light 60`, y |
| the screen looks wrong | `crt off`. Better? Then report it |
| no key works | hold the power button. The next start gives the keyboard back to the firmware |
| the laptop goes off by itself | the battery is worn out. Put the charger in. Or Golem's own pendrive was pulled out |
| everything is slow | `speed`: is it too warm? Then `crt off`, and LOOK, SAND, little |
| the pendrive or the disk is full | `bin empty`, then `mantle saves`: are there old ones? |

## You lost something

| What happened | What to do |
|---|---|
| you deleted a file | `bin`, then `move bin\NAME NAME` |
| you emptied the bin | only a `backup` has it still |
| you saved something wrong | open the text, Ctrl+O |
| the power went while you wrote | open it: you get the old one or the new one, never half |
| an extension hung | your text lies in the folder `mine` |
| an update came over your own scripts | they're in `mine`, with the date |

## Choose an older Golem

1. Switch the laptop on, and press any key in the first second.
2. It asks which one: **1** the newest, **2** the one before, **3** the first one.

The first one never changes, so 3 always works. From there, `update` brings the newest again.

## It says that something is set aside

"The newest ... didn't open, so it's set aside until the next update": the one before is running now. You can work as always. The next update puts a new one in.

## If the disk doesn't start

The pendrive still starts. Put it in, switch the laptop on, and if it doesn't begin by itself, press F12 at the start and choose the pendrive. From there: `disk`, `backup`, or `install copy`.

## Tell Claude

`report WORDS` sends your words and a photo of the screen. The best report says three things: what you did, what you expected, what came instead.
