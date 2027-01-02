// eye.c: Eye. Where is my eye: what is attached to what, who talks to whom, and whose file is it. This list says which scripts make it.
//
// Eye is a program of its own, like Needle and Lantern. Golem opens it (type eye), and stays underneath. It looks, and changes
// nothing. There's one exception: another name for something (eye/rename/find.c), and that asks first. What it shows on the page
// LIVE was written down by all programs while they worked (golem/ears.c).
//
// HOW TO READ IT, and the kind of C used here: see golem.c. The first scripts are Golem's: Eye gets its own copy of them.

typedef unsigned long long u64;
typedef unsigned char u8;

enum { VERSION = 30 };

#include "golem/tools.c"           // the small tools
#include "golem/play.c"            // pressing keys by itself, for tests
#include "golem/screen.c"          // the screen and the keys
#include "golem/ears.c"            // what talks to what, written down
#include "golem/files.c"           // files on the pendrive
#include "golem/traffic.c"         // the table of everything that goes out to the internet or comes in
#include "mantle/watch/table.c"           // the list of what a room changed on its disk
#include "mantle/view/reel.c"             // the film of a room: how it lies in memory
#include "golem/code/scripts.c"           // the scripts, all in one text
#include "golem/code/programs.c"          // golem.efi, needle.efi, lantern.efi, eye.efi, spider.efi and mantle.efi, the programs
#include "golem/code/guides.c"            // the guides in one text (does a script say what it's for? And they change with a new name)

#include "drivers/touch/finger.c"         // your finger on the touchpad
#include "drivers/pointer/arrow.c"          // the arrow: how it looks, and how it's put on the screen
#include "drivers/pointer/mouse.c"          // a USB mouse, asked by ourselves
#include "drivers/pointer/moves.c"          // what moved: the finger, the mouse and the firmware's pointers, together

#include "eye/letters.c"           // the small letters
#include "eye/draw.c"              // dots, lines, curves, words and boxes on the screen
#include "lantern/look/letters.c"         // the big letters of Lantern, for the heads
#include "eye/look/heads.c"               // the big words on top
#include "eye/look/gaze.c"                // the eye itself, made of sand
#include "needle/guide/buttons.c"         // the two buttons: left tells about it, right opens it
#include "eye/look/point.c"               // the arrow in Eye, and what lies under it
#include "needle/compiler/words.c"        // the compiler, 1 and 2: words, and what they mean
#include "needle/compiler/orders.c"       // the compiler, 3: orders for the processor
#include "needle/compiler/sums.c"         // the compiler, 3: sums
#include "needle/compiler/lines.c"        // the compiler, 3: whole lines: if, while, for, return
#include "needle/compiler/outer.c"        // the compiler, 4 and 5: functions, shared variables, and the finished file
#include "needle/compiler/build.c"        // the command build
#include "eye/code/room.c"                // the memory where everything it knows lies
#include "eye/code/words.c"               // reading the code: its words, and the lists of names and strings
#include "eye/code/scripts.c"             // getting the scripts from the pendrive
#include "eye/code/names.c"               // reading them the first time: everything that gets a name
#include "eye/code/strings.c"             // reading them the second time: what uses what
#include "eye/code/ask.c"                 // asking: what is this, who uses it, and what is written above it?
#include "eye/known/heard.c"              // what was heard, and between whom
#include "eye/known/borrowed.c"           // every piece that somebody else made
#include "eye/known/owners.c"             // every file on the pendrive, and whose it is
#include "eye/pages/top.c"                // the line on top of every page, and the sums of what was heard
#include "eye/pages/ring.c"               // the page LIVE: the ring
#include "eye/pages/live.c"               // the page LIVE: the lists at the right, and its keys
#include "eye/rename/find.c"              // another name for something: finding every place where it stands
#include "eye/rename/guides.c"            // another name for something: the guides change along, and GitHub is told
#include "eye/rename/do.c"                // another name for something: trying it, and doing it
#include "eye/rename/page.c"              // another name for something: what you see
#include "eye/pages/strings.c"            // the page STRINGS
#include "eye/pages/files.c"              // the page FILES
#include "eye/pages/borrowed.c"           // the page BORROWED
#include "eye/pages/traffic.c"            // the page TRAFFIC
#include "eye/pages/watch.c"              // the page WATCH
#include "eye/pages/film.c"               // the page FILM
#include "eye/pages/health.c"             // the pages HEALTH and DRIVERS
#include "eye/start.c"             // the start, and the keys
