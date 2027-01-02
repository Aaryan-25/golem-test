// needle.c: Needle. Where you type, a bare notepad, the compiler, the file manager, the menu, the settings,
// the guide and the extensions (from Mask: Where is my eye). This list says which scripts make it.
//
// Needle is a program of its own. Golem opens it, and stays underneath. When you type something Needle doesn't know (task, check,
// net ...), Needle closes for a moment, Golem does it, and opens Needle again. The same happens when you don't type for a while:
// then Golem looks for tasks and updates. You don't notice, because what's on the screen stays there.
//
// HOW TO READ IT, and the kind of C used here: see golem.c. The first scripts are Golem's: Needle gets its own copy of them.

typedef unsigned long long u64;
typedef unsigned char u8;

enum { VERSION = 49 };

#include "golem/tools.c"           // the small tools
#include "golem/play.c"            // pressing keys by itself, for tests
#include "golem/screen.c"          // the screen and the keys
#include "golem/ears.c"            // what talks to what, written down
#include "golem/files.c"           // files on the pendrive
#include "golem/code/scripts.c"           // the scripts, all in one text
#include "golem/code/programs.c"          // golem.efi, needle.efi, lantern.efi, eye.efi, spider.efi and mantle.efi, the programs
#include "golem/code/guides.c"            // the guides in one text: is it whole, and what is in it?

#include "drivers/touch/finger.c"         // your finger on the touchpad
#include "drivers/pointer/arrow.c"          // the arrow: how it looks, and how it's put on the screen
#include "drivers/pointer/mouse.c"          // a USB mouse, asked by ourselves
#include "drivers/pointer/moves.c"          // what moved: the finger, the mouse and the firmware's pointers, together
#include "needle/extend.c"         // what Needle and its extensions have in common
#include "needle/guide/buttons.c"         // the two buttons: left tells about it, right opens it
#include "needle/menu/pick.c"             // a list on the whole screen, to choose from
#include "needle/extensions/keys.c"       // the names of extensions, their settings on the pendrive, and keys by name
#include "needle/extensions/heads.c"      // reading what an extension says about itself in its first lines
#include "needle/extensions/moments.c"    // when an extension gets its turn, their order, and what clashes
#include "needle/compiler/words.c"        // the compiler, 1 and 2: words, and what they mean
#include "needle/compiler/orders.c"       // the compiler, 3: orders for the processor
#include "needle/compiler/sums.c"         // the compiler, 3: sums
#include "needle/compiler/lines.c"        // the compiler, 3: whole lines: if, while, for, return
#include "needle/compiler/outer.c"        // the compiler, 4 and 5: functions, shared variables, and the finished file
#include "needle/compiler/build.c"        // the command build
#include "needle/extensions/build.c"      // building an extension
#include "needle/extensions/run.c"        // running an extension that is a command
#include "needle/extensions/switch.c"     // switching extensions on and off
#include "needle/extensions/given.c"      // the extensions that Needle brings along, and making a new one
#include "needle/extensions/live.c"       // extensions that stay while a text is open: opening, closing, marks
#include "needle/extensions/try.c"        // building and trying an extension while its script is open
#include "needle/extensions/turns.c"      // the turns: every moment that extensions are told about
#include "needle/editor/lines.c"          // the notepad: lines and rows
#include "needle/editor/draw.c"           // the notepad: how it looks, and waiting for a key
#include "needle/editor/edit.c"           // the notepad: the pointer, the keys, and the command edit
#include "eye/code/room.c"                // Eye's memory, and its map of the code: what uses what
#include "eye/code/words.c"               // reading the code: its words, and the lists of names and strings
#include "eye/code/scripts.c"             // getting the scripts from the pendrive
#include "eye/code/names.c"               // reading them the first time: everything that gets a name
#include "eye/code/strings.c"             // reading them the second time: what uses what
#include "eye/code/ask.c"                 // asking: what is this, who uses it, and what is written above it?
#include "needle/files/hangs.c"           // what hangs on a file, before it goes
#include "lantern/look/letters.c"         // the big letters, as dots
#include "needle/files/pins.c"            // pins: what stands on top of the first page
#include "needle/files/open.c"            // the file manager: opening a file, the bin, and which files are Golem's
#include "needle/files/shelf.c"           // ... the rows of a folder, and the tree of folders
#include "needle/files/paint.c"           // ... lines, big words, and white bars
#include "needle/files/panes.c"           // how the file manager looks: the head, the tree and the list
#include "needle/files/look.c"            // the look at a file, at the right, and what hangs on it
#include "needle/files/orders.c"          // ... and what each key does
#include "needle/guide/words.c"           // the guide on the screen: its words, its links, and where a line is broken
#include "needle/guide/rows.c"            // ... a page of the text becomes rows
#include "needle/guide/draw.c"            // ... how it looks
#include "needle/guide/find.c"            // ... finding a page, searching in all of them, and what is yours
#include "needle/guide/about.c"           // ... a page about one thing, made when you ask for it
#include "needle/guide/guide.c"           // ... opening pages, following links, and the command guide
#include "lantern/look/pixels.c"          // the menu's picture: dots on the screen
#include "lantern/look/sums.c"            // ... the small sums behind the light
#include "needle/menu/lamp.c"             // ... the words of the menu, as dots
#include "lantern/look/light.c"           // the light of the lantern
#include "lantern/look/shadow.c"          // the shadows, and the wall they fall on
#include "needle/menu/board.c"            // ... all of it together, and texts to read beside it
#include "needle/menu/groups.c"           // Needle's menu: its pages, and the rows on each
#include "needle/menu/about.c"            // Needle's menu: what a row means, at the right
#include "needle/menu/does.c"             // Needle's menu: what its rows do
#include "needle/menu/draw.c"             // Needle's menu: drawing the page, and waiting for a key
#include "needle/menu/place.c"            // Needle's menu: opening it, and its keys
#include "needle/commands.c"       // the screen where you type, and the start of Needle

// These come along with Needle, but aren't part of it: they're extensions, each a program of its own. The compiler stops before
// the first one.
// Needle puts a copy of each into the folder "extensions", and that is the one to change.
#include "needle/own/save.c"       // saving
#include "needle/own/undo.c"       // taking back
#include "needle/own/find.c"       // looking for words
#include "needle/own/numbers.c"    // the numbers of the lines
#include "needle/own/redo.c"       // bringing back what was taken back
#include "needle/own/replace.c"    // putting other words in their place
#include "needle/own/select.c"     // marking, copy, cut, paste
#include "needle/own/autosave.c"   // saving by itself
#include "needle/own/versions.c"   // older versions of every text
#include "needle/own/words.c"      // moving by words
#include "needle/own/lines.c"      // moving and doubling lines
#include "needle/own/goto.c"       // to a line by its number
#include "needle/own/wrap.c"       // long lines in more rows
#include "needle/own/count.c"      // how many words
#include "needle/own/reopen.c"     // where you left off
#include "needle/own/pairs.c"      // closing brackets, and new lines under the old ones
#include "needle/own/brackets.c"   // which bracket belongs to which
#include "needle/own/colours.c"    // code in bright, normal and dim
#include "needle/own/tidy.c"       // code neatly under each other
#include "needle/own/builder.c"    // build from inside a text
#include "needle/own/functions.c"  // a list of functions, and where one is written
#include "needle/own/fold.c"       // hiding the inside of functions
#include "needle/own/beside.c"     // a second text on the right
#include "needle/own/tree.c"       // folders on the left
#include "needle/own/texts.c"      // from one text to another
#include "needle/own/start.c"      // a page with your last texts
#include "needle/own/writing.c"    // only the text
#include "needle/own/search.c"     // in all files
#include "needle/own/compare.c"    // what is different
#include "needle/own/again.c"      // pressing keys again
#include "needle/own/todo.c"       // boxes to tick, and notes
#include "needle/own/sums.c"       // sums in the text
#include "needle/own/line.c"       // the line you are on
#include "needle/own/indent.c"     // moving marked lines to the right or left
#include "needle/own/live.c"       // your extension runs beside its script
#include "needle/own/view.c"       // pictures
#include "needle/own/crt.c"        // the key that hides Golem's CRT
#include "needle/own/bigspider.c"  // the big spider, over your text
