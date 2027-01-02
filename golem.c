// golem.c: Golem 6. This is where you start reading: it says which scripts make up the system, and in which order. (Needle, where you type,
// Lantern, the menu made of sand, and Eye have lists of their own: needle.c, lantern.c and eye.c.)
// Nothing is underneath them except the PC's own firmware (UEFI), which for now helps with the screen, the keys and the pendrive.
//
// HOW TO READ IT: open the scripts from top to bottom. Every script uses only what is above it (except where a line says
// "further down"). The first lines of each one say what it is for, and every piece in it has a few words above it.
//
// THE KIND OF C USED HERE, small on purpose, so that Golem's own compiler can stay small too:
//   - two kinds of numbers: u64 (a whole number, or a place in memory) and u8 (one letter / one byte)
//   - no structs, no macros, no libraries. Things the firmware gives us are read with get16/get32/get64 at a distance.
//
// WHAT IS ON THE PENDRIVE
//   golem.c, golem\ carapace\ drivers\      the raw code of Golem, to read and change. Then: build, and restart
//   needle.c, needle\  lantern.c, lantern\  eye.c, eye\     the raw code of Needle, Lantern and Eye. Then: build, and it's there
//   EFI\BOOT\BOOTX64.EFI    the Golem that the PC starts. It is never replaced: it's the fallback
//   golem\newest.efi        the Golem that update or build put in. If it's there, the first one hands over to it
//   golem\before.efi        the one before that
//   needle\newest.efi, before.efi  the same for Needle, and in lantern\ and eye\ for Lantern and Eye
//   spider.c, spider\  mantle.c, mantle\      the raw code of Spider and Mantle, in the same way
//   eye\record.txt          who talked to what (golem/keeps/diary.c)
//   golem\log.txt, done.txt, and other small notes      what Golem has to remember
//   tasks\  reports\  update\     Carapace's three folders
//   mine\                   scripts you changed, kept when an update brought new ones
//   2:\                     the pendrive's second part, if you made one (part make): 2:\mantle\disks and 2:\mantle\saves, for big disks and saves
//   guides\guides.txt       the guides and the map, in one text. Type guide to read them
//   token.txt               your GitHub token. It only ever goes to api.github.com, sealed

typedef unsigned long long u64;
typedef unsigned char u8;

enum { VERSION = 79 };

// golem: makes the PC work without you thinking about it (from Mask: Simple Trick)
#include "golem/tools.c"           // the small tools
#include "golem/play.c"            // pressing keys by itself, for tests
#include "golem/screen.c"          // the screen and the keys
#include "golem/ears.c"            // what talks to what, written down
#include "golem/files.c"           // files on the pendrive
#include "golem/traffic.c"         // the table of everything that goes out to the internet or comes in
#include "golem/keeps/wishes.c"           // the numbers that you can change in SETTINGS
#include "golem/keeps/diary.c"            // ... and kept on the pendrive
#include "golem/code/scripts.c"           // the scripts, all in one text
#include "golem/code/programs.c"          // golem.efi, needle.efi, lantern.efi, eye.efi, spider.efi and mantle.efi, the programs
#include "golem/keeps/beat.c"             // once a second: what is too old goes
#include "golem/code/guides.c"            // the guides in one text: is it whole, and what is in it?
#include "golem/online/way.c"             // the small tools of the internet: big numbers, waiting, and the way out with a key
#include "golem/online/usb.c"             // the phone at the USB port: talking to it, and RNDIS, its language
#include "golem/online/count.c"           // counting what really leaves, and what really comes
#include "golem/online/packets.c"         // packets in and out, and who has which address (IP and ARP)
#include "golem/online/names.c"           // an address for ourselves (DHCP), and the addresses of others (DNS)
#include "golem/online/tcp.c"             // TCP: one connection, in which nothing gets lost
#include "golem/online/online.c"          // going online, and the command net
#include "golem/online/told.c"            // the command traffic: the table as text
#include "golem/seal/prints.c"            // fingerprints: SHA-256 and SHA-384
#include "golem/seal/dice.c"              // numbers nobody can guess
#include "golem/seal/halves.c"            // X25519: two half-keys make one key
#include "golem/seal/scramble.c"          // ChaCha20 and Poly1305: scramble and seal
#include "golem/seal/password.c"          // locking a small secret with a password
#include "golem/seal/numbers.c"           // sums with very big numbers
#include "golem/seal/signature.c"         // ECDSA: is this signature real?
#include "golem/seal/certificate.c"       // certificates: who is this computer, and who says so?
#include "golem/seal/chain.c"             // the chain of certificates, up to a name we trust
#include "golem/seal/line.c"              // TLS 1.3: the sealed connection: its keys, and its pieces
#include "golem/seal/talk.c"              // the first talk of a sealed connection, and then reading and writing

// carapace: goes out to GitHub and brings things back (Simple Trick too)
#include "carapace/health/check.c"        // is everything fine with this PC?
#include "golem/speed.c"           // the processor's faster mode, and its heat
#include "golem/keeps/home.c"             // Golem on a pendrive of its own: where your things are on this PC
#include "carapace/github/photo.c"        // a picture of the screen
#include "carapace/github/github.c"       // talking to GitHub
#include "carapace/github/key.c"        // the token, locked with your password
#include "carapace/github/report.c"       // report: say what happened
#include "carapace/github/task.c"         // task: run what Claude wrote, and send back what happened
#include "carapace/health/found.c"        // health: what was found, and the page while it tests
#include "carapace/health/parts.c"        // the processor, the memory, the pendrive, the battery and the disk inside
#include "carapace/health/whole.c"        // all the processor's cores, and every place on the pendrive
#include "carapace/health/hands.c"        // the screen and the keys, which only you can judge; the internet, and Golem itself
#include "carapace/health/drivers.c"      // who runs what: every chip, and its driver
#include "carapace/health/health.c"       // the command health: all of it, one part after the other
#include "carapace/updates/guides.c"        // the guides come along, and what isn't in them stays out
#include "carapace/updates/update.c"      // update: put in what is newer
#include "carapace/updates/old.c"         // scripts that no program has any more
#include "carapace/github/get.c"          // mantle get: big disks for the rooms
#include "carapace/updates/auto.c"        // auto: tasks and updates by themselves

// drivers: our own, for parts the firmware does nothing with (Simple Trick too)
#include "drivers/board/chip.c"           // finding a chip, and talking to it
#include "drivers/board/tables.c"         // what the firmware wrote down about this PC
#include "drivers/tongue/things.c"        // the firmware's own language (AML): its memory, and what a thing is
#include "drivers/tongue/names.c"         // reading names and lengths
#include "drivers/tongue/hardware.c"      // the hardware behind the names: ports, memory, the small chip for keys and battery
#include "drivers/tongue/values.c"        // what is in a place, and one sort of thing as another
#include "drivers/tongue/run.c"           // running it: names, numbers and places
#include "drivers/tongue/words.c"         // every word of the language that gives a value
#include "drivers/tongue/orders.c"        // every order: if, while, a new name
#include "drivers/tongue/tongue.c"        // beginning and end, and asking for one thing by its name
#include "drivers/power/battery.c"        // how full the battery is
#include "drivers/screen/glass.c"         // the flat CRT: making a picture
#include "drivers/screen/crt.c"           // the flat CRT: on and off, and the command crt
#include "drivers/touch/finger.c"         // your finger on the touchpad, for every program
#include "drivers/touch/pad.c"            // the touchpad: finding it, waking it, and reading it
#include "drivers/touch/touch.c"          // a pointer that follows your finger, and the command touch
#include "drivers/screen/light.c"         // how bright the screen is
#include "drivers/screen/picture.c"       // the way to the screen, many times quicker
#include "drivers/board/measure.c"        // how fast this PC is
#include "drivers/blue/talk.c"            // talking to the Bluetooth chip
#include "drivers/blue/chip.c"            // who the chip is, and the file from its maker
#include "drivers/blue/blue.c"            // who is around, and the command blue
#include "drivers/board/disk.c"           // the disk inside, only looking
#include "carapace/disk/sectors.c"        // reading and writing a disk by its numbers, and the checks on it
#include "carapace/disk/parts.c"          // the list of parts on the pendrive
#include "carapace/disk/look.c"           // what part look says
#include "carapace/disk/fat.c"            // an empty FAT32, the way files are kept
#include "carapace/disk/part.c"           // part make: a second part on the pendrive
#include "drivers/usb/look.c"             // the USB ports: looking, and the command usb
#include "drivers/usb/rows.c"             // our own USB driver: its rows of orders
#include "drivers/usb/own.c"              // our own USB driver: one device in our hand, from taking it to giving it back
#include "drivers/usb/cam.c"              // the webcam: what it could do
#include "drivers/wifi/chip.c"            // the Wi-Fi chip: waking it, putting it to sleep, and the file from its maker
#include "drivers/wifi/program.c"         // giving the chip its program
#include "drivers/wifi/talk.c"            // talking to the chip's program
#include "drivers/wifi/wifi.c"            // beginning and ending, and looking who is there
#include "drivers/wifi/networks.c"        // ... the networks around
#include "drivers/wifi/wpa.c"             // ... the locks of Wi-Fi
#include "drivers/wifi/air.c"             // packets through the air, out and in
#include "drivers/wifi/hands.c"           // the handshake: proving that we know the password
#include "drivers/wifi/join.c"            // joining a network, in five steps
#include "drivers/wifi/kept.c"            // the networks it remembers, and joining by itself
#include "drivers/wifi/stay.c"            // staying joined while another program is open
#include "drivers/wifi/pick.c"            // choosing a network from a list, and the command wifi
#include "drivers/wifi/shelf.c"           // ... from the page WI-FI in Lantern
#include "drivers/power/clock.c"          // a finer clock, so Lantern can rest between its pictures
#include "drivers/power/nap.c"            // sleep: dark and at rest, until a key
#include "drivers/power/sleep.c"          // what the tables say about true sleep, and the command sleep
#include "drivers/sound/chip.c"           // the sound chip: waking it, and putting it to sleep
#include "drivers/sound/codec.c"          // the codec: which way leads to the loudspeaker
#include "drivers/sound/play.c"           // playing: how loud, a tone, and a WAV file
#include "drivers/sound/sound.c"          // the command sound, and the hum of a room
#include "drivers/sound/stream.c"         // a room's sound card: sound that goes on and on, a little at a time
#include "drivers/blue/pipes.c"           // headphones: the secrets, the pipes, and opening channels
#include "drivers/blue/agree.c"           // headphones: agreeing on the sound, and what the chip says meanwhile
#include "drivers/blue/pair.c"            // headphones: calling, pairing, opening
#include "drivers/blue/squeeze.c"         // headphones: squeezing the sound (SBC)
#include "drivers/blue/headset.c"         // headphones: playing, and their commands
#include "drivers/keys/bytes.c"           // our own keyboard driver: understanding the bytes
#include "drivers/keys/doors.c"           // the two doors of the keyboard's chip, and taking it and giving it back
#include "drivers/keys/try.c"             // the command keys, and keys try
#include "drivers/keys/keys.c"            // keys on: our driver reads the keyboard for everybody
#include "drivers/usb/beside.c"           // beside the firmware's driver: one device, and a borrowed row of orders
#include "drivers/usb/pipe.c"             // a pipe for pictures and sound, beside the firmware's driver
#include "drivers/usb/faces.c"            // the safety note, the command usb beside, and finding a face of a device
#include "drivers/usb/loud.c"             // USB loudspeakers
#include "drivers/usb/photo.c"            // a picture from the webcam

// The commands Golem understands, and the start
#include "golem/filing/paths.c"           // the names of files and folders, and where they lead
#include "golem/filing/copy.c"            // copy and move
#include "golem/filing/bin.c"             // the bin: what you deleted
#include "golem/filing/find.c"            // where: finding a word in your files; the date; and which command is which
#include "carapace/disk/inside.c"         // the disk inside: finding it, and making it new
#include "carapace/disk/files.c"          // files, from one top folder to another
#include "carapace/disk/firmware.c"       // the firmware's list of what can be started
#include "carapace/disk/install.c"        // install: Golem onto the disk inside
#include "carapace/disk/stick.c"          // install pendrive: Golem onto a pendrive of its own
#include "carapace/disk/backup.c"         // backup: your own files onto a second pendrive
#include "golem/filing/pdf.c"             // a text as a PDF
#include "golem/commands/help.c"          // the command help: every command, in groups
#include "golem/commands/look.c"          // list, info, restart and off
#include "golem/commands/run.c"           // one line that you typed: which command is it?
#include "golem/open/program.c"           // the desk, and opening a program
#include "golem/keeps/pulled.c"            // the pendrive is pulled out: save, and switch off
#include "golem/open/page.c"              // what a command shows, on a page of Lantern
#include "golem/open/lantern.c"           // Lantern is open: what it asks for
#include "golem/open/others.c"            // Eye and Spider are open
#include "golem/open/mantle.c"            // Mantle: what it needs, and what Golem carries for it
#include "golem/open/round.c"             // round and round: open a program, do what it wants; and pressing keys in a task
#include "golem/start.c"           // start-up, and the fallback
