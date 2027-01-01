# 3. SETTINGS: every setting

One page for everything that can be set, like the menu of a game. Tabs stand on top, pages at the left, rows in the middle. At the right you read what the row means, how it is now, and how it came.

## How to open it, and get around

SIMPLE TRICK, SETTINGS. Or type `settings`, Enter. That works in Lantern and on the screen where you type.

| Key | What it does |
|---|---|
| q, e | the tab before, the next one |
| up, down | another row. After the last row comes the next page |
| Page up, Page down | another page |
| left, right | change the row. Enter is the same as right |
| Delete | as it came |
| any other letter | looks for a setting. Enter goes to it, Esc goes back |
| Esc | back to the menu. What you changed is kept |

- The value that counts stands in `[ ]`. A `*` in front means: it isn't as it came any more.
- A row with "Enter" does something, or shows something.
- With the pointer: the right button opens a tab, and changes a row. The left one tells about it. A page opens as soon as you point at it.
- To find one quickly without looking: open SETTINGS and type a piece of its name, such as `glow`.

**Where they're kept:** Lantern's in `lantern\lantern.txt`, Golem's in `golem\settings.txt`. A number that can't be is ignored, and that one stays as it came.
**To put one row back:** Delete. **To put all of Lantern's back:** `edit lantern/lantern.txt`, take away the lines that begin with `set`, save.

## The tab PC

### WI-FI

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Networks | Enter |  | The networks around: Enter on one, type its password, and that's all. There you can also forget one, or switch Wi-Fi off. |
| Join by itself | off, on | on | A network you joined once is joined again by itself, whenever the laptop is on. Off: only when you say so. |
| How many are shown | 4 to 20, in steps of 1 | 8 | So many of the loudest networks stand on the page WI-FI. The ones you joined before always do. |

**Example:** Enter on Networks opens the page WI-FI (chapter 9).  
**If it doesn't join by itself:** look whether "Join by itself" is on here, and whether auto is on (UPDATES).

### SCREEN

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Brightness | 10 to 100 %, in steps of 10 | 100 % | How bright the lamp behind the screen is. It's remembered. The first time it asks whether you can see it. |
| The quick way | off, on | on | Pictures go to the screen many times faster. If you switch it off, that counts from the next start on. |
| Empty lines below | 0 to 10, in steps of 1 | 4 | So many lines at the bottom of the screen stay empty: that's where your screen has its dent. It counts for each program when it opens next. |

**Example, a bit darker:** stand on Brightness, press left. The first time it asks: press y within ten seconds.  
**If the screen is too dark to read:** wait ten seconds without a key. If you had pressed y already: type `light 60`, Enter, y, blind. A restart sets what you kept, so it doesn't help.  
**The empty lines** are there because of the dent in your screen. Make them fewer only on another PC.

### SOUND

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Sound | off, on | on | Off: no tone at all, not from a room either. |
| How loud | 0 to 100, in steps of 10 | 30 | For tones and for sound files. The keys for louder and quieter change the same number. |
| The sound chip | Enter |  | Which chip it is, and where the sound comes out. It stays silent. |

**Example:** set How loud to 20, then type `sound tone`.  
**If you hear nothing:** the headphone plug of the Dell is broken, the loudspeaker works. Is Sound on, and How loud more than 0?

### TOUCHPAD

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Touchpad | off, on | on | Your finger moves the lantern, the spider or the arrow. Off: every key works as before. |
| The arrow goes after | 1 to 60 s, in steps of 1 | 3 s | Leave the touchpad alone for so long, and the arrow goes away. It counts for each program when it opens next. |
| Swap the buttons | off, on | off | Off: the left button tells about what you point at, the right one opens it. On: the other way round. Inside a text both stay as they are. |

**If the pointer jumps while you type:** switch the touchpad off. Every key works as before.  
**If it doesn't move at all:** type `touch`. It says why.

### KEYBOARD

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Our own driver | off, on | off | Golem reads the built-in keyboard itself, and then the keys for louder and quieter work too. |
| Try it | Enter |  | Shows which keys are down, for a moment. Then the firmware has the keyboard again. |

**(not tried for long)** Leave it off, unless you want to try it. First "Try it", then `keys on`. If everything types well: `keys keep`.  
**If nothing comes when you type:** hold the power button. The next start gives the keyboard back to the firmware.

### BLUETOOTH

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Devices | Enter |  | Your headphones, and what else is around: Enter on one pairs it, Delete forgets yours. |
| Pair headphones | Enter |  | Put the headphones into pairing mode first. Golem takes the ones it hears. |
| Who is around | Enter |  | Listens for about twenty seconds, and shows every device that answers. |
| Forget them | Enter |  | Golem forgets the headphones you paired. |

**(not tried)** The steps stand in chapter 13.

### USB

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Our own driver | only to read |  | It would run beside the firmware's, for webcams and loudspeakers. It stays locked until its long test is done, because the pendrive hangs on USB too. |
| What is plugged in | Enter |  | The ports, and what is in them. It only looks. |

The first row is locked on purpose, and can't be changed here.

### POWER

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Faster mode | off, on | on | The processor may run at 2400 instead of 1100 MHz, as long as it stays cool. |
| Slower above | 60 to 90 C, in steps of 5 | 85 C | As hot as this, and it goes back to its usual speed. Never above 90: the processor needs room to protect itself. |
| Fast again below | 45 to 85 C, in steps of 5 | 70 C | As cool as this, and it may be fast again. It's always at least 5 degrees less than the line above. |
| Finer clock | off, on | off | The clock ticks 500 times a second instead of 18, so the processor can rest between two pictures. |
| Sleep after | 0 to 120 min, in steps of 5 | 0 min | Without a key for so long, the laptop goes dark and rests, until you press one. Updates and tasks wait meanwhile. |
| Low battery at | 5 to 50 %, in steps of 5 | 20 % | When the spider comes and says: put the charger in. |
| Say it again every | 1 to 20 %, in steps of 1 | 5 % | And again each time so much less is left. |
| Sleep now | Enter |  | Dark and at rest, until you press a key. |

**Example, a warning earlier:** type `settings`, Enter, then `low`, Enter. You stand on "Low battery at". Right makes it 25.  
**Example, dark after half an hour:** "Sleep after", press right until 30 min stands there. While it sleeps, no update and no task comes.  
**If the laptop gets loud or warm:** set "Slower above" lower, for example 75.

### HEALTH

| Row | It can be | As it came | What it means |
|---|---|---|---|
| The whole PC | Enter |  | Is every part fine, and who runs it? |
| Battery | Enter |  | How full it is, how much it can still hold, and whether the charger is in. |
| How fast it is | Enter |  | Processor, memory, screen and pendrive. Three seconds, and nothing is changed. |

All three rows only show something.

## The tab LOOK

### FACE

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Face | shadow, paper | shadow | Shadow: white on black. Paper: black on white. |
| White when online | off, on | on | As long as there's internet, Lantern is always white, whatever face you chose. |

**Example, always black:** switch "White when online" off, and leave Face at shadow. Then you no longer see by the colour whether you're online.

### START

| Setting | Can be | As it came | What it means |
|---|---|---|---|
| Who wakes up first | eye, pig, matsya | eye | When the PC is switched on, only this one comes, and then the words. Lantern begins on its word. If one face stands beside all words (EYE, Picture), it's that one. |
| How long alone | 0 to 10 s | 3 | So long until the words come. Any key: at once. 0: everything comes together. Golem joins the Wi-Fi when the words are there. |

### LAMP

| Row | It can be | As it came | What it means |
|---|---|---|---|
| The lamp | off, on, soft, bright | on | The lantern beside the word you're on. It's the only light there is. |
| How far it shines | near, normal, far | normal | How far from the lantern the wall is still lit. |
| The diamond | off, on | on | The small mark in front of the word you're on: the lantern itself. |

**If the screen looks too empty:** The lamp bright, How far it shines far. With the lamp off, no word is lit.

### SHADOWS

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Shadows | off, on | on | Every word throws one, away from the lantern. |
| How long | short, normal, long | normal | How far a shadow reaches along the wall. |

### SAND

| Row | It can be | As it came | What it means |
|---|---|---|---|
| How much | little, normal, lot | lot | 36000, 54000 or 72000 grains. Less sand is less work for the laptop. |
| Drift | off, gentle, normal, strong | normal | How far the sand blows past the line, and Matsya and the pig with it. Only when MOVEMENT is full. |
| Dust in the air | off, sparse, normal, dense | normal | A few grains on the wind. You see them where the light falls. |
| Flight | slow, normal, fast | normal | How quickly the sand comes together as the next screen. |
| Ring when choosing | off, on | on | A ring of light rolls out when you press Enter. |
| The floor | off, on | on | The flat sand with its ripples, under the wall. |

**If Lantern is slow:** first How much: little, then Dust: off.  
**Drift does nothing?** Then Movement isn't full (the page MOVEMENT).

### MOVEMENT

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Movement | still, light, full, automatic | automatic | Still: nothing flies. Light: only when something changes. Automatic: full, if this laptop is quick enough. |

**Automatic** measures once how quick the laptop is, and then decides. **If the movement disturbs you:** light, or still.

### EYE

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Picture | none, moon, own, circle, matsya, pig, each its own | each its own | Each its own: the eye, the pig and Matsya, each beside its word. Or one for all. The circle is the eye with its ring. Your own: `lantern\picture.bmp` |
| The pig dances | slow, normal, fast | normal | Normal: twelve pictures a second, as you made it. |
| The ring around the pig | off, on | off | Who talks to whom, as around the eye. |
| Words inside it | off, on | on | Under the eye, inside the ring: the last thing that really happened. |
| Names around it | off, on | on | Who is who on the ring. |
| Fine lines | off, on | off | Brackets, hairlines and a ruler. Only over the moon, or your own picture. |

**Example, a picture of your own:** save it as a plain BMP named `picture.bmp`, copy it into the folder `lantern`, and choose own here.  
**If Lantern says that your picture isn't there:** the name is wrong, or it isn't a plain BMP. Until then you see the eye.

### MATSYA

How he looks, and which feeling comes when. What each feeling looks like: chapter 2.

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Form | as it fits, half man, horned fish, little fish, koi | as it fits | As it fits: half a man usually, and a fish when the feeling asks for it. Koi: a carp of ink, seen from above. |
| How big | small, normal, large | normal | How much room he takes beside the menu. |
| Where he stands | right, nearer, nearest | right | How close he comes to the menu. The ring goes along with him. |
| How quickly he moves | slow, normal, fast | normal | His breath, his tail, and how long a feeling lasts. |
| The ring around him | off, on | off | Who talks to whom, as around the eye. Off: he swims free. |
| He feels by himself | off, on | on | The rows below. Off: he only feels what your AI, or the word `feel`, tells him. |
| When Lantern opens | a feeling, or nothing | greeting | The first moment after the start. |
| While Golem works | a feeling, or nothing | determined | A command that takes longer than a second and a half. |
| Something new | a feeling, or nothing | growing | A new Golem, or a new version of one of the programs. |
| Something failed | a feeling, or nothing | sad | An update, a report or a look on GitHub went wrong. |
| The internet came | a feeling, or nothing | happy | The moment you get online. |
| The internet is gone | a feeling, or nothing | warning | The moment it's gone. |
| Low battery | a feeling, or nothing | plea | The charger has to go in. How low: PC, POWER. |
| An answer is there | a feeling, or nothing | teaching | Golem has answered what you typed in the box. |
| Before switching off | a feeling, or nothing | farewell | You chose SHUT DOWN or RESTART. |
| Left alone | a feeling, or nothing | sleep | Nobody touched the laptop for as long as REST says. |

The feelings: nothing, greeting, plea, happy, growing, warning, determined, angry, victory, teaching, sad, sleep, farewell.
**If he moves in jerks:** a smaller size is less work for the laptop. **If he disturbs you:** MOVEMENT still, or the picture none.

### KOI

The pond that Matsya swims in when his form is koi (MATSYA, Form). In any other form this page changes nothing.

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Where he swims | everywhere, corner | everywhere | Everywhere: the whole screen is his water, and he swims under your words. Corner: he stays at the right. |
| Friends | 0 to 6 | 3 | So many smaller koi swim with him. Fewer are less work for the laptop. |
| Leaves | none, few, many | few | Lotus leaves of ink, at the edges of the pond. |
| Ink in the water | automatic, fine, coarse, off | automatic | What their fins leave behind. Coarse is a quarter of the work. Automatic: fine, as long as this laptop is quick enough. |
| Rings | off, on | on | Press a key, and a ring runs over the water. |

**If Lantern gets slow with it:** first fewer friends (that helps most), then the leaves, then coarse ink.

### CRT

| Row | It can be | As it came | What it means |
|---|---|---|---|
| The CRT | off, on | on | A flat old screen over everything. Nothing is bent, and every letter can still be read. |
| Where | needle, all but rooms, everywhere | all but rooms | Only where you type and write, everywhere but in rooms, or everywhere. |
| Glow | off, soft, strong | soft | The light around everything bright. |
| Lines | off, fine, strong | strong | The dark lines between the rows of light, as in an old tube. |
| Fading | off, short, long | short | What goes away still shines for a moment. |
| Flicker | off, on | off | The light trembles a little. |
| Static | off, on | on | The dark is never quite still. It keeps the processor a little busy. |
| Light on the glass | off, on | on | A weak light at the top left, as if a window were behind you. |
| How fast it is | Enter |  | Makes twenty pictures as quickly as it can, and says how long one takes. |

What you change here you see at once. `crt on` and `crt off` do the same as the first row.  
**If it's too slow:** "How fast it is" says how long one picture takes. On the Dell it was 17000 millionths of a second. Above 33000 it gets slower than Lantern: switch off Static first, then Glow.  
**If the PC ever froze with it,** the next start leaves it off, until you type `crt on`.  
**Photos in reports** show the plain picture, without it. A photo with it comes from `crt try` in a task.

### REST

| Row | It can be | As it came | What it means |
|---|---|---|---|
| It rests after | 20 seconds, 1 minute, 3 minutes, 5 minutes | 1 minute | Without a key for so long, the sand lies still, and the laptop can rest too. The eye stays awake. |
| Then the words | stay, leave | leave | Leave: the wind takes them, until you press a key. |
| Come back by itself | off, on | on | Nobody types in Needle for a while? Then Lantern comes back. |
| After how long | 1 to 60 min, in steps of 1 | 5 min | How long that while is. |
| The file for all this | Enter |  | lantern\lantern.txt: the menu's words, what they do, and how it looks. |

**If Lantern comes back while you still want the screen where you type:** switch "Come back by itself" off, or give it more minutes.

## The tab ALERTS

### SPIDER

| Row | It can be | As it came | What it means |
|---|---|---|---|
| For updates | off, on | on | It writes NEW GOLEM when there's one that waits for you. |
| For no internet | off, on | on | It comes when the internet was there, and is gone. |
| For what failed | off, on | on | It names what went wrong. |
| For low battery | off, on | on | It says that the charger has to go in. (How low: PC, POWER) |
| How long it stays | 3 to 30 s, in steps of 1 | 8 s | So long it waits under its words. Any key sends it away. |
| See it now | Enter |  | It comes once, for nothing. |

**Example, no spider for updates:** switch the first row off. Updates still come.

### SMALL THINGS

| Row | It can be | As it came | What it means |
|---|---|---|---|
| The leg | off, on | on | For small things only one leg comes, and taps on the text box. |
| Its words | off, on | on | What it's about, in the text box. |
| See it now | Enter |  | It comes once, for nothing. |

## The tab BOX

### LIST

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Rows you see | 3 to 10, in steps of 1 | 6 | The list above the box shows so many at once. The others are there too: it scrolls. |
| Explanation | off, on | on | At the left of the box: what the chosen command does. |

### ANSWER

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Where it stands | page, beside | beside | Beside the box, and Lantern stays as it is. Or on a page of its own. |
| How long it stays | 3 to 60 s, in steps of 1 | 10 s | A short answer goes by itself. A long one stays until Esc. |

**Example:** Where it stands: page. Then every answer gets the whole right side, and Esc brings you back.  
On a screen narrower than 160 letters, answers always get a page.

### TYPING

| Row | It can be | As it came | What it means |
|---|---|---|---|
| What it may run | nothing, golem, everything | everything | Everything: Golem's commands and Needle's. Nothing: it only finds. |
| Lines remembered | 1 to 16, in steps of 1 | 16 | In an empty box, up brings back what you typed before. |
| The line of keys | 1 to 50 keys, in steps of 1 | 6 keys | It goes away once you've used so many keys. Esc brings it back. |

**If a command isn't found in the box:** "What it may run" isn't at everything.

## The tab NEEDLE

A page for each group of extensions: **WRITE, FIND, MOVE, LOOK, CODE, SAVE**. Each row is one extension, and says whether it's on. Enter on it opens Needle's menu at that one: there you switch it, and there its own settings and keys stand (chapter 7). What each one does: chapter 8.

### MINE

| Row | It can be | What it means |
|---|---|---|
| Your own | Enter | The extensions you made yourself, making a new one, and looking whether all of them work. |

### NEEDLE

| Row | It can be | What it means |
|---|---|---|
| Needle's own | Enter | How wide a Tab is, the bottom line, and what Ctrl+E shows first. |
| All keys | Enter | Every key of every extension, and choosing another one. |
| Needle's menu | Enter | Everything about Needle in one place. Ctrl+E opens it everywhere. |

## The tab ROOMS

### ALL ROOMS

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Every room | Enter |  | Start one, go on with the one that waits, look at the saves. |
| A new room | Enter |  | Choose a disk. The room gets settings of its own, with everything off, and a page here. |

Every room with settings of its own gets one more page here, with its name. Its rows are the same as in chapter 14: internet, disk read only, letters only, hide the date, throw away after, sound, disk stays, old chip, plain CPU (both only for Windows XP), memory, sharing, true shape. As long as its own disk isn't made yet, there's its size too.  
**Example:** the page of your room, Internet, right: yes. The room gets it when it's started the next time.  
**If your room isn't here:** there's room for eight. Or its text says `virus room yes`: that one is locked.

## The tab UPDATES

### BY THEMSELVES

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Updates and tasks | off, on | on | They come by themselves when nobody types. Off: only when you choose UPDATE. |
| On at every start | off, on | on | Even if you switched it off, it's on again after a restart. |
| First look after | 5 to 600 s, in steps of 5 | 10 s | So long after your last key it looks on GitHub. |
| Then every | 10 to 600 s, in steps of 10 | 20 s | And again so often. While Lantern is open: at least 30 seconds. |
| Later every | 30 to 3600 s, in steps of 30 | 120 s | When it has looked 30 times and you're still away. |
| Restart by itself | off, on | on | A new Golem needs a restart. It waits ten seconds for a key that says no. |
| Look now | Enter |  | Fetch what is new, now. |

**Example, no surprise restarts:** switch "Restart by itself" off. A new Golem then waits until you restart.  
**If you want no updates at all, also after a restart:** switch off both "Updates and tasks" and "On at every start". Then the laptop doesn't join its Wi-Fi by itself either: use the page WI-FI.

### RECORD

| Row | It can be | As it came | What it means |
|---|---|---|---|
| How much | 64 to 4096 KB, in steps of 64 | 512 KB | Eye's record of who talked to whom may get so big. Then it begins a new one, and keeps the one before. With a time limit all are kept until they are too old. |
| Keep it for | 1 to 999 | 1 | So many of what the next line says, such as 30 minutes. It only counts if the next line has a unit. Older things are wiped, from Eye and from the disk. |
| Counted in | by size, seconds, minutes, hours, days, weeks, months, years, forever | by size | By size: no time limit, only the size above counts. Forever: nothing is ever thrown away. Ten minutes or less: nothing is written to the disk. |
| On photos | off, on | on | On a photo that a task takes, the words inside the eye name what was touched. Off: they don't. |

The record is a text you can read: `show eye/record.txt`. With a time limit, or with "forever", a full file becomes `eye\record-DATE.txt`, and Eye itself shows the newest eight files.

**Example, only the last half hour:** "Keep it for" 30, "Counted in" minutes. In Eye and on Lantern's ring what is older goes within a second (the ring: within a minute), on the disk within about ten minutes.
**Example, nothing on the disk:** 10 minutes or less.
**Forever** takes room: every full file stays. Go back to "by size", and the old ones go when the next file is full.
A month counts as 30 days, a year as 365. The limit goes by the laptop's clock: if that is set far ahead by mistake, everything looks old, and is wiped.

### ABOUT

| Row | It can be | As it came | What it means |
|---|---|---|---|
| Golem | only to read |  | The one on this disk or pendrive now. |
| Needle | only to read |  | The one on this disk or pendrive now. |
| Lantern | only to read |  | The one on this disk or pendrive now. |
| Eye | only to read |  | The one on this disk or pendrive now. |
| Spider | only to read |  | The one on this disk or pendrive now. |
| Mantle | only to read |  | The one on this disk or pendrive now. |
| Firmware | only to read |  | The maker of the small program inside the laptop that starts Golem. |
| Screen | only to read |  | The sand's part of it. The lowest lines stay empty. |
| Speed | only to read |  | Measured when Lantern was opened for the first time. |
| Clock | only to read |  | The laptop's own clock. |

These rows can't be changed. They only tell.
