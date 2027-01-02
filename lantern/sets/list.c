// lantern/sets/list.c: the one list of all settings: the PC, the look, the alerts, the box
// (It goes on in lantern/sets/more.c.)
//
// THE LIST OF ALL SETTINGS. Everything that can be a setting stands here, each in one line
//
// The page SETTINGS (lantern/sets/board.c), the text box (lantern/box/pool.c) and the file lantern.txt (lantern/sets/file.c) are
// all made from this list. So a new setting needs one line here, and nobody can forget it anywhere. (His must rule M1, 25 Dec:
// "Everything that can be a setting must be one, and be there".)
//
// page T NAME      a page, on tab number T: 0 PC, 1 LOOK, 2 ALERTS, 3 BOX, 4 NEEDLE, 5 ROOMS, 6 UPDATES
// row NAME | KEY | KIND | VALUES | AS IT CAME | WHAT IT MEANS | WHERE | COMMAND
//   KEY     its short name: in lantern.txt, and what you can type to find it
//   KIND    l  Lantern's own: a line "set KEY VALUE" in lantern\lantern.txt
//           g  Golem's: the same kind of line in golem\settings.txt (golem/keeps/wishes.c reads it). COMMAND: then it counts at once
//           f  a small file on the pendrive: if it's there, it's "on". WHERE: which file. COMMAND: what does the change, if a file alone isn't enough
//           h  the other way round: if the file is there, it's "off"
//           n  a number that lies in a file of its own (WHERE)
//           d  something to do: COMMAND is written as in the menu (lantern/menu/menu.c)
//           i  nothing to change, only to read (WHERE: which line of set_about)
//           r  what a room may do (WHERE: the room and the number of the right)
//   VALUES  the words it can be, with a space between them (a - inside a word is shown as a space); or a number: # LEAST MOST STEP UNIT

u8 *sets; enum { SETS_ROOM = 60000 };
// row, page: one line of the list.
void row(u8 *t) { add(sets, (u8 *)"row "); add(sets, t); add(sets, (u8 *)"\n"); }
// page: a new page begins here: its tab, a space, and its name.
void page(u8 *t) { add(sets, (u8 *)"page "); add(sets, t); add(sets, (u8 *)"\n"); }
enum { TABS = 7, TAB_NEEDLE = 4, TAB_ROOMS = 5 };
// tab_name: the words on top.
u8 *tab_name(u64 t)
{
    if (t == 0) return (u8 *)"PC";
    if (t == 1) return (u8 *)"LOOK";
    if (t == 2) return (u8 *)"ALERTS";
    if (t == 3) return (u8 *)"BOX";
    if (t == 4) return (u8 *)"NEEDLE";
    if (t == 5) return (u8 *)"ROOMS";
    return (u8 *)"UPDATES";
}

// sets_pc: the tab PC: what belongs to the laptop itself.
void sets_pc()
{
    page((u8 *)"0 WI-FI");
    row((u8 *)"Networks | wifi | d | | | The networks around: Enter on one, type its password, and that's all. There you can also forget one, or switch Wi-Fi off. | | %wifi");
    row((u8 *)"Join by itself | wifi-by-itself | g | off on | on | A network you joined once is joined again by itself, whenever the laptop is on. Off: only when you say so. |");
    row((u8 *)"How many are shown | networks | l | # 4 20 1 | 8 | So many of the loudest networks stand on the page WI-FI. The ones you joined before always do. |");
    page((u8 *)"0 SCREEN");
    row((u8 *)"Brightness | brightness | n | # 10 100 10 % | 100 | How bright the lamp behind the screen is. It's remembered. The first time it asks whether you can see it. | golem\\light | light set");
    row((u8 *)"The quick way | picture-way | h | off on | on | Pictures go to the screen many times faster. If you switch it off, that counts from the next start on. | golem\\picture-off | picture");
    row((u8 *)"Empty lines below | empty-lines | g | # 0 10 1 | 4 | So many lines at the bottom of the screen stay empty: that's where your screen has its dent. It counts for each program when it opens next. |");
    page((u8 *)"0 SOUND");
    row((u8 *)"Sound | sound | h | off on | on | Off: no tone at all, not from a room either. | golem\\sound-off");
    row((u8 *)"How loud | loudness | n | # 0 100 10 | 30 | For tones and for sound files. The keys for louder and quieter change the same number. | golem\\loud");
    row((u8 *)"The sound chip | sound-chip | d | | | Which chip it is, and where the sound comes out. It stays silent. | | sound");
    page((u8 *)"0 TOUCHPAD");
    row((u8 *)"Touchpad | touchpad | h | off on | on | Your finger moves the lantern, the spider or the arrow. Off: every key works as before. | golem\\touch-off | touch");
    row((u8 *)"The arrow goes after | arrow | g | # 1 60 1 s | 3 | Leave the touchpad alone for so long, and the arrow goes away. It counts for each program when it opens next. |");
    row((u8 *)"Swap the buttons | swap-buttons | g | off on | off | Off: the left button tells about what you point at, the right one opens it. On: the other way round. Inside a text both stay as they are. |");
    page((u8 *)"0 KEYBOARD");
    row((u8 *)"Our own driver | keyboard | f | off on | off | Golem reads the built-in keyboard itself, and then the keys for louder and quieter work too. | golem\\keys-ours | ?keys ");
    row((u8 *)"Try it | keys-try | d | | | Shows which keys are down, for a moment. Then the firmware has the keyboard again. | | keys try");
    page((u8 *)"0 BLUETOOTH");
    row((u8 *)"Devices | blue | d | | | Your headphones, and what else is around: Enter on one pairs it, Delete forgets yours. | | %blue");
    row((u8 *)"Pair headphones | blue-pair | d | | | Put the headphones into pairing mode first. Golem takes the ones it hears. | | ?blue pair ");
    row((u8 *)"Who is around | blue-list | d | | | Listens for about twenty seconds, and shows every device that answers. | | blue list");
    row((u8 *)"Forget them | blue-forget | d | | | Golem forgets the headphones you paired. | | ?blue forget ");
    page((u8 *)"0 USB");
    row((u8 *)"Our own driver | usb-beside | i | | | It would run beside the firmware's, for webcams and loudspeakers. It stays locked until its long test is done, because the pendrive hangs on USB too. | 20");
    row((u8 *)"What is plugged in | usb | d | | | The ports, and what is in them. It only looks. | | usb");
    page((u8 *)"0 POWER");
    row((u8 *)"Faster mode | faster | h | off on | on | The processor may run at 2400 instead of 1100 MHz, as long as it stays cool. | golem\\speed-off | speed");
    row((u8 *)"Slower above | slower-above | g | # 60 90 5 C | 85 | As hot as this, and it goes back to its usual speed. Never above 90: the processor needs room to protect itself. |");
    row((u8 *)"Fast again below | fast-below | g | # 45 85 5 C | 70 | As cool as this, and it may be fast again. It's always at least 5 degrees less than the line above. |");
    row((u8 *)"Finer clock | clock | f | off on | off | The clock ticks 500 times a second instead of 18, so the processor can rest between two pictures. | golem\\clock-fine | clock");
    row((u8 *)"Sleep after | sleep-after | l | # 0 120 5 min | 0 | Without a key for so long, the laptop goes dark and rests, until you press one. Updates and tasks wait meanwhile. |");
    row((u8 *)"Low battery at | low-battery | g | # 5 50 5 % | 20 | When the spider comes and says: put the charger in. |");
    row((u8 *)"Say it again every | battery-again | g | # 1 20 1 % | 5 | And again each time so much less is left. |");
    row((u8 *)"Sleep now | sleep-now | d | | | Dark and at rest, until you press a key. | | sleep");
    page((u8 *)"0 HEALTH");
    row((u8 *)"The whole PC | health-page | d | | | Is every part fine, and who runs it? | | health");
    row((u8 *)"Battery | battery | d | | | How full it is, how much it can still hold, and whether the charger is in. | | battery");
    row((u8 *)"How fast it is | measure | d | | | Processor, memory, screen and pendrive. Three seconds, and nothing is changed. | | measure");
}
// sets_him: the page MATSYA: how he looks, and what he feels when something happens (lantern/avatar/matsya.c).
void sets_him()
{
    page((u8 *)"1 MATSYA");
    row((u8 *)"Form | him-form | l | as-it-fits half-man horned-fish little-fish koi | as-it-fits | As it fits: half a man usually, and a fish when the feeling asks for it. Koi: a carp of ink, seen from above. |");
    row((u8 *)"How big | him-size | l | small normal large | normal | How much room he takes beside the menu. |");
    row((u8 *)"Where he stands | him-place | l | right nearer nearest | right | How close he comes to the menu. The ring goes along with him. |");
    row((u8 *)"How quickly he moves | him-speed | l | slow normal fast | normal | His breath, his tail, and how long a feeling lasts. |");
    row((u8 *)"The ring around him | him-ring | l | off on | off | Who talks to whom, as around the eye. Off: he swims free. |");
    row((u8 *)"He feels by himself | him-feels | l | off on | on | The rows below. Off: he only feels what your AI, or the word feel, tells him. |");
    row((u8 *)"When Lantern opens | him-open | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | greeting | The first moment after the start. |");
    row((u8 *)"While Golem works | him-work | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | determined | A command that takes longer than a second and a half. |");
    row((u8 *)"Something new | him-new | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | growing | A new Golem, or a new version of one of the programs. |");
    row((u8 *)"Something failed | him-failed | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | sad | An update, a report or a look on GitHub went wrong. |");
    row((u8 *)"The internet came | him-online | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | happy | The moment you get online. |");
    row((u8 *)"The internet is gone | him-offline | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | warning | The moment it's gone. |");
    row((u8 *)"Low battery | him-battery | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | plea | The charger has to go in. (How low: PC, POWER) |");
    row((u8 *)"An answer is there | him-answer | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | teaching | Golem has answered what you typed in the box. |");
    row((u8 *)"Before switching off | him-off | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | farewell | You chose SHUT DOWN or RESTART, and it asks whether you're sure. |");
    row((u8 *)"Left alone | him-alone | l | nothing greeting plea happy growing warning determined angry victory teaching sad sleep farewell | sleep | Nobody touched the laptop for as long as REST says. |");
}
// sets_koi: the page KOI: the pond he swims in when his form is koi (lantern/avatar/pond.c).
void sets_koi()
{
    page((u8 *)"1 KOI");
    row((u8 *)"Where he swims | koi-where | l | everywhere corner | everywhere | Everywhere: the whole screen is his water, and he swims under your words. All of this page counts when MATSYA, Form is koi. |");
    row((u8 *)"Friends | koi-friends | l | # 0 6 1 | 3 | So many smaller koi swim with him. Fewer are less work for the laptop. |");
    row((u8 *)"Belly | koi-belly | l | slim fat round | fat | How well fed they are, Matsya and his friends. |");
    row((u8 *)"Leaves | koi-leaves | l | none few many | few | Lotus leaves of ink, at the edges of the pond. The fish swim under them. |");
    row((u8 *)"Ink in the water | koi-ink | l | automatic fine coarse off | automatic | What their fins leave behind. Coarse is a quarter of the work. Automatic: fine, as long as this laptop is quick enough. |");
    row((u8 *)"Rings | koi-rings | l | off on | on | Press a key, and a ring runs over the water: ink and leaves move, his friends scatter, and he comes to look. |");
}
// sets_look: the tab LOOK: how Lantern looks and moves.
void sets_look()
{
    page((u8 *)"1 FACE");
    row((u8 *)"Face | face | l | shadow paper | shadow | Shadow: white on black. Paper: black on white. |");
    row((u8 *)"White when online | online-white | l | off on | on | As long as there's internet, Lantern is always white, whatever face you chose. |");
    page((u8 *)"1 START");
    row((u8 *)"Who wakes up first | start-with | l | eye pig matsya | eye | When the PC is switched on, only this one comes, and then the words. Lantern begins on its word. If one face stands beside all words (EYE, Picture), it's that one. |");
    row((u8 *)"How long alone | start-alone | l | # 0 10 1 s | 3 | So long until the words come. Any key: at once. 0: everything comes together. Golem joins the Wi-Fi when the words are there. |");
    page((u8 *)"1 LAMP");
    row((u8 *)"The lamp | lamp | l | off on soft bright | on | The lantern beside the word you're on. It's the only light there is. |");
    row((u8 *)"How far it shines | light-far | l | near normal far | normal | How far from the lantern the wall is still lit. |");
    row((u8 *)"The diamond | diamond | l | off on | on | The small mark in front of the word you're on: the lantern itself. |");
    page((u8 *)"1 SHADOWS");
    row((u8 *)"Shadows | shadows | l | off on | on | Every word throws one, away from the lantern. |");
    row((u8 *)"How long | shadow-long | l | short normal long | normal | How far a shadow reaches along the wall. |");
    page((u8 *)"1 SAND");
    row((u8 *)"How much | sand | l | little normal lot | lot | 36000, 54000 or 72000 grains. Less sand is less work for the laptop. |");
    row((u8 *)"Drift | drift | l | off gentle normal strong | normal | How far the sand blows past the line, and Matsya and the pig with it. Only when MOVEMENT is full. |");
    row((u8 *)"Dust in the air | dust | l | off sparse normal dense | normal | A few grains on the wind. You see them where the light falls. |");
    row((u8 *)"Flight | flight | l | slow normal fast | normal | How quickly the sand comes together as the next screen. |");
    row((u8 *)"Ring when choosing | ring | l | off on | on | A ring of light rolls out when you press Enter. |");
    row((u8 *)"The floor | floor | l | off on | on | The flat sand with its ripples, under the wall. |");
    page((u8 *)"1 MOVEMENT");
    row((u8 *)"Movement | movement | l | still light full automatic | automatic | Still: nothing flies. Light: only when something changes. Automatic: full, if this laptop is quick enough. |");
    page((u8 *)"1 EYE");
    row((u8 *)"Picture | picture | l | none moon own circle matsya pig each-its-own | each-its-own | Each its own: the eye, the pig and Matsya, each beside its word. Or one for all. The circle is the eye with its ring. Your own: lantern\\picture.bmp |");
    row((u8 *)"The pig dances | pig-speed | l | slow normal fast | normal | Normal: twelve pictures a second, as you made it. |");
    row((u8 *)"The ring around the pig | pig-ring | l | off on | off | Who talks to whom, as around the eye. |");
    row((u8 *)"Words inside it | eye-words | l | off on | on | Under the eye, inside the ring: the last thing that really happened. |");
    row((u8 *)"Names around it | eye-names | l | off on | on | Who is who on the ring. |");
    row((u8 *)"Fine lines | fine-lines | l | off on | off | Brackets, hairlines and a ruler. Only over the moon, or your own picture. |");
    sets_him();
    sets_koi();
    page((u8 *)"1 CRT");
    row((u8 *)"The CRT | crt | g | off on | on | A flat old screen over everything. Nothing is bent, and every letter can still be read. | | crt look");
    row((u8 *)"Where | crt-where | g | needle all-but-rooms everywhere | all-but-rooms | Only where you type and write, everywhere but in rooms, or everywhere. | | crt look");
    row((u8 *)"Glow | crt-glow | g | off soft strong | soft | The light around everything bright. | | crt look");
    row((u8 *)"Lines | crt-lines | g | off fine strong | strong | The dark lines between the rows of light, as in an old tube. | | crt look");
    row((u8 *)"Fading | crt-fading | g | off short long | short | What goes away still shines for a moment. | | crt look");
    row((u8 *)"Flicker | crt-flicker | g | off on | off | The light trembles a little. | | crt look");
    row((u8 *)"Static | crt-static | g | off on | on | The dark is never quite still. It keeps the processor a little busy. | | crt look");
    row((u8 *)"Light on the glass | crt-light | g | off on | on | A weak light at the top left, as if a window were behind you. | | crt look");
    row((u8 *)"How fast it is | crt-try | d | | | Makes twenty pictures as quickly as it can, and says how long one takes. | | crt try");
    page((u8 *)"1 REST");
    row((u8 *)"It rests after | rests-after | l | 20-seconds 1-minute 3-minutes 5-minutes | 1-minute | Without a key for so long, the sand lies still, and the laptop can rest too. The eye stays awake. |");
    row((u8 *)"Then the words | then-words | l | stay leave | leave | Leave: the wind takes them, until you press a key. |");
    row((u8 *)"Come back by itself | back-to-lantern | h | off on | on | Nobody types in Needle for a while? Then Lantern comes back. | golem\\stay");
    row((u8 *)"After how long | lantern-after | g | # 1 60 1 min | 5 | How long that while is. |");
    row((u8 *)"The file for all this | lantern-file | d | | | lantern\\lantern.txt: the menu's words, what they do, and how it looks. | | %edit");
}
// sets_alerts: the tab ALERTS: when the spider comes.   sets_box: the tab BOX: the text box in Lantern.
void sets_alerts()
{
    page((u8 *)"2 SPIDER");
    row((u8 *)"For updates | spider-updates | l | off on | on | It writes NEW GOLEM when there's one that waits for you. |");
    row((u8 *)"For no internet | spider-internet | l | off on | on | It comes when the internet was there, and is gone. |");
    row((u8 *)"For what failed | spider-failures | l | off on | on | It names what went wrong. |");
    row((u8 *)"For low battery | spider-battery | l | off on | on | It says that the charger has to go in. (How low: PC, POWER) |");
    row((u8 *)"How long it stays | spider-stays | l | # 3 30 1 s | 8 | So long it waits under its words. Any key sends it away. |");
    row((u8 *)"See it now | spider-now | d | | | It comes once, for nothing. | | @alert HELLO");
    page((u8 *)"2 SMALL THINGS");
    row((u8 *)"The leg | leg | l | off on | on | For small things only one leg comes, and taps on the text box. |");
    row((u8 *)"Its words | leg-words | l | off on | on | What it's about, in the text box. |");
    row((u8 *)"See it now | leg-now | d | | | It comes once, for nothing. | | @notice");
}
// sets_box: the tab BOX: the text box.
void sets_box()
{
    page((u8 *)"3 LIST");
    row((u8 *)"Rows you see | list-rows | l | # 3 10 1 | 6 | The list above the box shows so many at once. The others are there too: it scrolls. |");
    row((u8 *)"Explanation | list-explains | l | off on | on | At the left of the box: what the chosen command does. |");
    page((u8 *)"3 ANSWER");
    row((u8 *)"Where it stands | answer | l | page beside | beside | Beside the box, and Lantern stays as it is. Or on a page of its own. |");
    row((u8 *)"How long it stays | answer-stays | l | # 3 60 1 s | 10 | A short answer goes by itself. A long one stays until Esc. |");
    page((u8 *)"3 TYPING");
    row((u8 *)"What it may run | box-runs | l | nothing golem everything | everything | Everything: Golem's commands and Needle's. Nothing: it only finds. |");
    row((u8 *)"Lines remembered | old-lines | l | # 1 16 1 | 16 | In an empty box, up brings back what you typed before. |");
    row((u8 *)"The line of keys | keys-line | l | # 1 50 1 keys | 6 | It goes away once you've used so many keys. Esc brings it back. |");
}
