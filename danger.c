// danger.c: the inner chip: danger mode. A program that starts INSTEAD of Golem, from a pendrive of its own, and only keeps dangerous rooms.
//
// It's made of the same scripts as Mantle (mantle.c), so its walls are the same walls, and every test of them counts here too.
// What isn't in this list isn't in the program: no internet, no Wi-Fi, no token, no updates, no editor, no tasks, no Lantern. An
// escaped program finds nothing of those here, because they aren't there.
//
// How it's used, and why it's a second pendrive: notes/MANTLE.md, "Danger mode". HOW TO READ IT: see golem.c.

typedef unsigned long long u64;
typedef unsigned char u8;

enum { VERSION = 7 };
enum { DANGER = 1 };                 // (0 in mantle.c. Where this is 1, no room has internet, sound or a shared folder)

#include "golem/tools.c"           // the small tools
#include "golem/play.c"            // pressing keys by itself, for tests
#include "golem/screen.c"          // the screen and the keys
#include "golem/ears.c"            // what talks to what, written down
#include "golem/files.c"           // files on the pendrive

#include "drivers/touch/finger.c"         // your finger on the touchpad
#include "mantle/chips/orders.c"          // the processor's own orders for rooms
#include "mantle/walls/hatch.c"           // the hatch in the second wall: what Mantle needs from outside
#include "mantle/chips/look.c"            // can this PC make rooms?
#include "mantle/walls/memory.c"          // the room's memory, and the wall around it
#include "mantle/keeping/notebook.c"      // the notebook where the processor reads how the room is
#include "mantle/keeping/fresh.c"         // nothing of one room, or of Golem, stays inside the processor for the next
#include "mantle/drives/disk.c"           // the room's disk, a file that is never changed
#include "mantle/drives/big.c"            // big disks, in pieces: where each piece lies
#include "mantle/drives/sweep.c"          // big disks, in pieces: putting them away, and their saves
#include "mantle/chips/extra.c"           // extra memory for the pretend parts
#include "mantle/walls/rights.c"          // a room's settings file: reading and changing it (Lantern has this one too)
#include "mantle/walls/may.c"             // what each room may do
#include "mantle/keeping/heard.c"         // rooms in Eye: what they do, and whom they talk to
#include "mantle/keeping/note.c"          // saves: what of a room is written down
#include "mantle/keeping/pipe.c"          // saves: a pipe onto the pendrive, and sweeping up
#include "mantle/keeping/last.c"          // the last moment of a room, written by itself: its table and its pages
#include "mantle/keeping/swap.c"          // the last moment: its files, and exchanging the old one for the new one
#include "mantle/keeping/source.c"        // reading a save, or a last moment, page by page
#include "mantle/keeping/saves.c"         // saves: making one, the list, another name, a copy
#include "mantle/keeping/load.c"          // saves: bringing a room back
#include "mantle/drives/was.c"            // a disk that stays: what was there before, so that older saves still fit
#include "mantle/drives/back.c"           // a disk that stays: what the room wrote goes into the disk's own files; new empty disks
#include "mantle/drives/shared.c"         // shared folders, the only way from one room to another
#include "mantle/chips/chips.c"           // the chips every room has: lines, beats, the serial door
#include "mantle/chips/numbers.c"         // the processor's own numbers, as the room sees them
#include "mantle/chips/parts.c"           // the pretend parts: what the room finds when it looks around
#include "mantle/chips/clock.c"           // the room's clock: what time it is, and what it plans
#include "mantle/chips/calendar.c"        // the room's clock: what the room reads and writes there
#include "mantle/chips/decode.c"          // reading the room's orders: finding them, and the place they mean
#include "mantle/chips/steps.c"           // reading the room's orders: which one it is, and doing it
#include "mantle/chips/row.c"             // rows of bytes to a port, or from one: which place is meant
#include "mantle/drives/ide.c"            // the room's disk chip: its doors, and what it answers
#include "mantle/drives/carry.c"          // the room's disk chip: carrying what was read and written
#include "mantle/drives/orders.c"         // the room's disk chip: its orders
#include "mantle/drives/cd.c"             // the room's CD drive, and the doors of both
#include "mantle/drives/given.c"          // a file of yours for the room: on a CD that is put in while it waits
#include "mantle/view/card.c"             // the room's picture card: its memory, and its doors
#include "mantle/view/modes.c"            // the room's picture card: its numbers, and which size it shows
#include "mantle/view/paint.c"            // the room's picture card: drawing what it shows
#include "mantle/view/stretch.c"          // the room's picture card: the picture over the whole screen
#include "mantle/view/show.c"             // the room's picture card: opening, closing, and each beat
#include "mantle/view/letters.c"          // letters inside pictures
#include "mantle/chips/mouse.c"           // the mouse
#include "mantle/web/net.c"               // the network card
#include "mantle/web/nodoor.c"            // where the door to the internet would be: a wall
#include "mantle/chips/speaker.c"         // the old loudspeaker: which tone, and Golem plays it
#include "mantle/chips/pci.c"             // the list of parts
#include "mantle/chips/voice.c"           // the sound card of a room: its doors
#include "mantle/chips/tune.c"            // the sound card of a room: playing
#include "mantle/web/e1000.c"             // the newer network card of a room: its numbers, and sending
#include "mantle/web/e1000in.c"           // the newer network card of a room: receiving, and its doors
#include "mantle/chips/apic.c"            // the newer chip for lines and beats (APIC)
#include "mantle/chips/power.c"           // the chip for power, and the tables that tell of both
#include "mantle/chips/plugs.c"           // the sockets where those six are plugged in
#include "mantle/making/room.c"           // a room: why it stopped, and what it wanted
#include "mantle/making/run.c"            // a room: running it, opening it, and closing it
#include "mantle/view/page.c"             // a room with letters: painted, over the whole screen
#include "mantle/view/screen.c"           // the room's screen on ours, and your keys into the room
#include "mantle/making/first.c"          // the first rooms: hello, the wall, the freeze guard
#include "mantle/view/shot.c"             // a picture of the room, taken from outside
#include "mantle/view/typing.c"           // a room to type in: screen, keys, clock, Esc, saves
#include "mantle/making/lie.c"            // the lie: does a program notice that it's in a pretend PC?
#include "mantle/making/linux.c"          // a small Linux in a room
#include "mantle/bios/tools.c"            // the BIOS of a room: its small tools
#include "mantle/bios/screen.c"           // the BIOS of a room: the screen
#include "mantle/bios/disks.c"            // the BIOS of a room: its disks, and starting from a CD
#include "mantle/bios/pc.c"               // the BIOS of a room: how much memory there is, and questions about the PC
#include "mantle/bios/keys.c"             // the BIOS of a room: keys, the mouse, and the time
#include "mantle/bios/bios.c"             // the BIOS of a room: switching on, and which call is which
#include "mantle/making/uefi.c"           // rooms with a UEFI: its flash, its tables, its window
#include "mantle/walls/porter.c"           // the second wall, half B: Mantle answers without the processor's rights
#include "mantle/walls/second.c"           // the second wall: the small room in which Mantle sits while it answers
#include "mantle/making/golem.c"          // rooms with a UEFI: Golem in a room, on a disk made for it
#include "mantle/making/name.c"           // another name for a room
#include "mantle/making/go.c"             // into a room by its name: go on, or start it; and a file for it
#include "mantle/walls/asked.c"           // the hatch in the second wall: Golem's side answers
#include "mantle/walls/tricks.c"          // attacking the walls: a program of random and nasty orders
#include "mantle/walls/wishes.c"          // attacking the walls: every wish a room can have, and broken saves
#include "mantle/walls/attack.c"          // attacking the walls: did anything get through?
#include "mantle/begin.c"          // small things for the start
#include "mantle/making/danger.c"         // the start, and the line where you type
