// lantern/box/how.c: what every command and each of its choices does, in words
//
// While you type, the list above the box shows a few words about each line, and at the left of the box stands more about the one
// you're on. Both come from here. A line of it is: how WHAT YOU TYPE | A FEW WORDS | MORE
// They're kept in the same text as everything else that can be found (pool, lantern/box/pool.c).
// TO ADD ONE: a line here, with the command in small letters. Without one, the list shows the command's own explanation.

// how: put one such line into the pool.
void how(u8 *line) { pool_text((u8 *)"how "); pool_text(line); pool_text((u8 *)"\n"); }
// how_pc: the commands about the PC itself.
void how_pc()
{
    how((u8 *)"wifi | networks: choose one, join it | Opens the page WI-FI. Enter on a network, type its password, Enter. It's remembered, and joined by itself from then on.");
    how((u8 *)"wifi list | everyone Golem hears | Listens for about ten seconds, and shows every network it hears, the loudest first. Any key ends it.");
    how((u8 *)"wifi join | join one, with its password | Opens the page WI-FI, where you choose a network and type its password.");
    how((u8 *)"wifi kept | the ones it remembers | The networks that Golem joins by itself, whenever the laptop is on.");
    how((u8 *)"wifi on | join a remembered one | Joins the loudest remembered network that is here. That happens by itself too, a few seconds after every start.");
    how((u8 *)"wifi off | leave the network | Golem stays out of Wi-Fi until you join again, or until the next start.");
    how((u8 *)"wifi forget | forget all, or one: forget NAME | Forgets every network and its password. It asks first. With a name behind it, only that one goes.");
    how((u8 *)"light | how bright the screen is | Shows how bright the screen is. With a number from 10 to 100 behind it, it's set: light 60");
    how((u8 *)"light up | brighter | One step brighter. Press y within ten seconds to keep it, or it goes back.");
    how((u8 *)"light down | darker | One step darker. Press y within ten seconds to keep it, or it goes back.");
    how((u8 *)"sound | the sound chip, and how loud | Shows the sound chip and the loudness. With a file behind it, that one is played: sound song.wav");
    how((u8 *)"sound tone | play a tone | Plays one short tone through the loudspeaker.");
    how((u8 *)"sound loud | how loud, 0 to 100: loud 40 | Shows the loudness. With a number behind it, it's set and remembered: sound loud 40");
    how((u8 *)"battery | how full, how worn, charging or not | Asks the battery itself: how full it is, how much it can still hold, and whether the charger is in.");
    how((u8 *)"touch | is the touchpad on? | Wakes the touchpad, and says how it is.");
    how((u8 *)"touch on | switch the touchpad on | The touchpad works, also after the next start.");
    how((u8 *)"touch off | switch the touchpad off | The touchpad stays off, also after the next start. Every key works as before.");
    how((u8 *)"touch try | a pointer follows your finger | On an empty screen a pointer follows your finger. Any key ends it.");
    how((u8 *)"sleep | dark and at rest, until a key | The screen goes dark and the processor rests, until you press a key. The battery still goes down slowly.");
    how((u8 *)"sleep look | how deep this PC can rest | Only looks: which kinds of rest the firmware and the processor know.");
    how((u8 *)"sleep test | dark for a moment, by itself | Goes dark, comes back by itself, and says how well the processor rested.");
    how((u8 *)"sleep again | allow the full sleep | If the PC once didn't wake properly, it only sleeps lightly. This allows the full sleep again.");
    how((u8 *)"keys | who runs the keyboard | Says whether the firmware or Golem's own driver reads the keyboard.");
    how((u8 *)"keys try | see which keys are down | Golem's own driver reads the keyboard for a moment, and shows which keys are down. Then the firmware has it again.");
    how((u8 *)"clock | how often the PC's clock ticks | Shows how often the firmware's clock ticks. A finer clock lets the processor rest between Lantern's pictures.");
    how((u8 *)"clock on | the finer clock | Asks the firmware for 500 ticks a second, so the processor rests more while Lantern moves. It's kept for every start.");
    how((u8 *)"clock off | the usual clock | Back to the firmware's own clock.");
    how((u8 *)"speed | the processor's faster mode | Shows whether the faster mode is on, how fast the processor runs, and how warm it is.");
    how((u8 *)"speed on | faster, and it watches the heat | The processor may run faster. When it gets too warm, it slows down until it's cool again.");
    how((u8 *)"speed off | the usual speed | The processor keeps its usual speed, also after the next start.");
    how((u8 *)"picture | the quick way to the screen | Says whether pictures go to the screen the quick way.");
    how((u8 *)"picture on | use the quick way | Pictures go to the screen faster. If the PC once froze with it, this tries it again.");
    how((u8 *)"picture off | use the slow way | From the next start on, pictures go the firmware's slow way.");
    how((u8 *)"blue | the Bluetooth chip | Wakes the Bluetooth chip, and says who it is.");
    how((u8 *)"blue start | get the chip ready | Gives the Bluetooth chip the file it needs from its maker.");
    how((u8 *)"blue list | who is around? | Calls out and listens for about twenty seconds, and shows every Bluetooth device that answers.");
    how((u8 *)"blue pair | headphones, by name | Put the headphones into pairing mode first. Golem takes the ones it hears, or the one whose name you type behind it.");
    how((u8 *)"blue tone | a tone in the headphones | Plays a short tone in the headphones you paired.");
    how((u8 *)"blue forget | forget the headphones | Golem forgets the headphones you paired.");
    how((u8 *)"blue again | allow it after a freeze | If the PC stopped while it spoke to the chip, it isn't tried again by itself. This allows it.");
    how((u8 *)"chip | all chips in this PC | One line for every chip on the board. With its numbers behind it, more about that one.");
    how((u8 *)"tables | the firmware's tables | What the firmware wrote down about this PC. With a name behind it, that table.");
    how((u8 *)"measure | how fast this PC is | Measures the processor, the memory, the screen and the pendrive. About three seconds, and nothing is changed.");
    how((u8 *)"crt | the flat CRT over everything | Says whether it's on. How strong its glow, lines, fading and static are, stands in SETTINGS, LOOK, CRT.");
    how((u8 *)"crt on | an old screen over everything | A soft glow, dark lines, fading and static over everything that Golem shows. Nothing is bent.");
    how((u8 *)"crt off | the plain screen | Everything looks as Golem draws it.");
    how((u8 *)"crt try | how fast it is | Makes twenty pictures as quickly as it can, and says how long one takes.");
    how((u8 *)"disk | what is on the disk inside | Only looks: the parts of the disk inside, and what they are.");
    how((u8 *)"part | a second part on the pendrive | Only looks: is there a second part for the rooms' big disks?");
    how((u8 *)"part look | what is on the pendrive | Only looks: the parts on the pendrive, and whether a second one would fit.");
    how((u8 *)"part make | make the second part | Makes a second part behind Golem's own, for big disks and saves. It asks for the whole word yes first.");
    how((u8 *)"usb | the USB ports | Only looks: which ports there are, and what is plugged in.");
    how((u8 *)"cam | what the webcam can do | Only looks: which sizes of pictures the webcam knows. No picture is taken.");
}
// how_rest: files, the internet, tasks, and the other programs.
void how_rest()
{
    how((u8 *)"update | fetch what is new, now | Looks on GitHub for newer programs, and puts them in after your yes. A new Golem restarts the laptop.");
    how((u8 *)"task | run Claude's next task, now | Runs the next list of commands that Claude left on GitHub, and sends back what came out.");
    how((u8 *)"check | is everything fine with this PC? | Tests every part of the PC and every program, and says at the end whether something is wrong.");
    how((u8 *)"report | write to Claude | Your words go to golem-reports, where Claude reads them. Without internet they wait, and go out later.");
    how((u8 *)"photo | send a photo of this screen | Sends what you see now to golem-reports. Not if your token or a Wi-Fi name is on it.");
    how((u8 *)"log | what tasks and updates did, and when | The diary of tasks and updates. The newest is at the end.");
    how((u8 *)"net | try the internet, step by step | Goes online step by step, and says where it stops. With a name behind it, it tries that website.");
    how((u8 *)"traffic | what left this PC and what came in | Every place on the internet, the biggest first: who talked to it, how many bytes went out and came in. Only if \"Count the traffic\" is on in SETTINGS. EYE has it as a page.");
    how((u8 *)"auto | is it on? | Auto fetches tasks and updates while nobody types, and joins the Wi-Fi. It's on at every start.");
    how((u8 *)"auto on | switch it on | Tasks and updates come by themselves, ten seconds after your last key.");
    how((u8 *)"auto off | off, until the next start | Nothing comes by itself until you type auto on, or start the laptop again.");
    how((u8 *)"auto now | look on GitHub, now | Looks for tasks and updates at once, without waiting for a quiet moment.");
    how((u8 *)"list | what is in a folder | Shows files and folders with their sizes. With a name behind it, that folder.");
    how((u8 *)"show | read a file | Shows a text without opening it in the editor.");
    how((u8 *)"edit | write in a text, or a new one | Opens the text in Needle. With a number behind the name, at that line. Esc brings you back here.");
    how((u8 *)"files | the file manager | Go through your folders with the arrows. Open, copy, move, rename, or put things into the bin.");
    how((u8 *)"copy | a file, or a whole folder | copy FROM TO. It never writes over something that is there already.");
    how((u8 *)"move | to another place or name | move FROM TO. The old one goes, once the new one is there.");
    how((u8 *)"delete | into the bin | The file or folder goes into the bin. Type bin to see it, and move to bring it back.");
    how((u8 *)"bin | what you deleted | Shows what is in the bin. To bring something back: move bin\\NAME NAME");
    how((u8 *)"bin empty | delete it for good | Everything in the bin goes for good. That can't be undone.");
    how((u8 *)"folder | make a folder | Makes an empty folder with the name you type.");
    how((u8 *)"where | find a word in your files | Looks for the word in the names and in the texts of your files.");
    how((u8 *)"pdf | a text as a PDF | Makes a PDF of the text, to print or to send. It lies beside the text.");
    how((u8 *)"date | day and time | What the PC's own clock says.");
    how((u8 *)"info | versions, memory, screen, clock | What runs here, and in which version.");
    how((u8 *)"clear | the answer goes away | Takes away what the last command showed. After that a photo may be taken, also if something private stood there.");
    how((u8 *)"help | all commands | Every command in one list.");
    how((u8 *)"health | is every part of this PC fine? | One line for each part: is it fine, and who runs it?");
    how((u8 *)"health history | the tests before this one | One line for each test: the day, how worn the battery is, the heat, and the free room. So you see how it changes.");
    how((u8 *)"health test | test every part again | Tests all parts anew. It takes about half a minute.");
    how((u8 *)"eye | who talks to whom, what hangs on what | The big eye, with four pages: LIVE, STRINGS, FILES and BORROWED. Tab goes from one to the next.");
    how((u8 *)"spider | it hunts the pointer | The big spider made of letters. W A S D: run away from it.");
    how((u8 *)"mantle | rooms: pretend PCs | What the rooms can do. ROOMS in the menu starts them.");
    how((u8 *)"mantle room go | go on in your last room | Goes on in the room you were in last. With a name behind it, into that one.");
    how((u8 *)"mantle room keep | save the room that waits | Writes down the last moment of the room that waits. It does that by itself too, whenever Lantern comes.");
    how((u8 *)"mantle room give | a file for the room that waits | mantle room give FILE: the room finds it on its CD. Its permission SHARING must be on.");
    how((u8 *)"mantle watch | what the room that waits changed on its disk | Every file that is new, gone or changed, and what runs by itself when the PC starts. Only if \"Watch the rooms\" is on in SETTINGS. EYE has it as the page WATCH.");
    how((u8 *)"mantle disk new | an empty disk: its name, and how many GB | Type a name, a space, and how many GB it may get, 1 to 64: mine 20. Then it stands under NEW ROOM.");
    how((u8 *)"mantle room | a room to type in | A small pretend PC. Hold Esc for half a second, or press F12: Lantern comes, and the room waits.");
    how((u8 *)"restart | start again | Starts the laptop again. It asks first.");
    how((u8 *)"off | switch the laptop off | It asks first.");
    how((u8 *)"feel | Matsya feels this | Greeting, plea, happy, growing, warning, determined, angry, victory, teaching, sad, sleep, farewell, or idle.");
    how((u8 *)"alert | the spider brings your words | Type a word or two behind it, and the spider writes them.");
    how((u8 *)"needle | the screen where you type | Needle's own command screen. Esc there brings Lantern back.");
    how((u8 *)"build | your changed code runs | Turns the raw code into programs, here on this laptop. Without a name, all that you changed.");
    how((u8 *)"guide | everything explained, with links | Opens the guide at its first page. With words behind it, it shows every place where they stand: guide wifi");
    how((u8 *)"extensions | your extensions, on and off | Needle's page with all extensions. Enter switches one on or off.");
    how((u8 *)"menu | Needle's menu | Extensions, settings and keys of the editor. Ctrl+E opens it too, from anywhere.");
    how((u8 *)"install | how Golem would go onto the disk | Only looks. Nothing is written.");
    how((u8 *)"install pendrive | Golem onto a pendrive | EMPTIES a pendrive that you choose, and puts Golem there. It shows its name and size, and asks for a whole sentence first.");
    how((u8 *)"token | how your token is locked | Says whether your GitHub token is locked with a password, and whether it's open now.");
    how((u8 *)"token password | lock it with a password | From then on Golem asks for that password when you want something from GitHub.");
    how((u8 *)"token new | another token | Puts another GitHub token in the place of the one you have.");
    how((u8 *)"token close | lock it now | Golem forgets the password you typed, until you type it again.");
    how((u8 *)"install start | ERASES the disk inside | The whole disk inside is erased, and Golem is put there. It asks for a whole sentence first.");
    how((u8 *)"backup | your files onto a second pendrive | Copies your own files onto a second pendrive. Nothing else has a copy of them, so do it now and then.");
}
// how_find: the line for this row of the list. 1 = there is one, and its words are in how_few and how_more.
u8 how_few[100]; u8 how_more[300];
u64 how_find(u8 *line)
{
    u8 b[120]; how_few[0] = 0; how_more[0] = 0;
    for (u8 *p = pool; p && *p; p = line_after(p)) {
        u8 *w = word_here(p, (u8 *)"how"); if (!w) continue;
        w = piece_of(b, w, 100); if (!same(b, line)) continue;
        w = piece_of(how_few, w, 90); piece_of(how_more, w, 290); return 1;
    }
    return 0;
}
// how_short: the few words of the line that was found, for the list.
u8 *how_short() { return how_few; }
