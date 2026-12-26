# 12. HEALTH: is every part fine?

WHERE IS MY EYE, HEALTH, or `health`.

## The two pages

- **THIS PC:** nine parts, each with FINE, LOOK or CAN'T TELL, and a few sentences.
- **DRIVERS** (Tab): who runs each part: Golem, the firmware, or nobody yet.

| Key | What it does |
|---|---|
| up, down | another part |
| t | test everything again |
| Tab | the other page |
| Esc | back |

## The test

The first time, it tests by itself; after that it shows what was found last. `health test`, or t, tests again. It takes about half a minute.

All nine parts stand on the screen from the beginning. Each says "waiting", then "testing ...", then what was found.

| Part | What is tested |
|---|---|
| Processor | how fast it runs, how warm it is, whether it rests |
| Its other cores | each one gets a long sum, and must find the right answer |
| Memory | all that is free is written and read back. Takes longest |
| Golem's disk (or Pendrive) | room, speed, and whether all of Golem's programs are whole |
| All of Golem's disk (or Whole pendrive) | every place is read once |
| Battery | how full, and how much it can still hold |
| Disk inside | the disk's own record about its health |
| Internet | the whole way to GitHub |
| Golem itself | did the last starts and updates go well? |

- **Esc** ends the memory test, or the reading of the whole disk. The others go on.
- It changes nothing. It writes one file of 1 MB, and takes it away again.
- With internet, the result also goes to golem-reports.

## What the words mean

| Word | What to do |
|---|---|
| FINE | nothing |
| LOOK | read its sentence. It says what is wrong |
| CAN'T TELL | the part doesn't say anything about itself. That's no fault |

**On your Dell, Battery says LOOK:** it can hold only 2 percent of what it could when it was new. Keep the charger in.
**If Memory or a disk says LOOK:** make a `backup` first (chapter 17), then `report` it.

## More

| Command | What it does |
|---|---|
| `health history` | one line for each test: day, battery, heat, free room. So you see what gets worse |
| `health screen` | the whole screen in six colours. Look for a dot that never changes. Any key goes on |
| `health keys` | press every key once: what arrives is shown. Esc ends it. Shift, Ctrl, Alt and Fn alone never arrive |
| `check` | a quick look, a few seconds: programs, memory, pendrive, internet. LOOK in front means: look at it |
| `info` | which versions run here, memory, screen, clock |
