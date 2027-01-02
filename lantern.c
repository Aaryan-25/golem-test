// lantern.c: Lantern. The menu made of sand. This list says which scripts make it.
//
// Lantern is a program of its own, like Needle. Golem opens it (type lantern), and stays underneath. When you choose something,
// Lantern closes for a moment, Golem does it, and opens Lantern again. Its picture stays on the screen meanwhile, and what the
// command showed comes on a page.
//
// HOW TO READ IT, and the kind of C used here: see golem.c. The first scripts are Golem's: Lantern gets its own copy of them.

typedef unsigned long long u64;
typedef unsigned char u8;

enum { VERSION = 66 };

#include "golem/tools.c"           // the small tools
#include "golem/play.c"            // pressing keys by itself, for tests
#include "golem/screen.c"          // the screen and the keys
#include "golem/ears.c"            // what talks to what, written down
#include "golem/files.c"           // files on the pendrive
#include "golem/code/scripts.c"           // the scripts, all in one text
#include "golem/code/programs.c"          // golem.efi, needle.efi, lantern.efi, eye.efi, spider.efi and mantle.efi, the programs

#include "drivers/touch/finger.c"         // your finger on the touchpad
#include "drivers/pointer/arrow.c"          // the arrow: how it looks, and how it's put on the screen
#include "drivers/pointer/mouse.c"          // a USB mouse, asked by ourselves
#include "drivers/pointer/moves.c"          // what moved: the finger, the mouse and the firmware's pointers, together
#include "lantern/look/pixels.c"          // drawing straight onto the screen
#include "lantern/look/sums.c"            // the small sums behind sand and light
#include "lantern/look/sand.c"            // the sand: what a grain is, and where all of them are kept
#include "lantern/look/drift.c"           // one picture of the sand: how it drifts, and is drawn together
#include "lantern/look/blow.c"            // the same drift, for what is painted: Matsya and the pig
#include "lantern/look/fly.c"             // another screen: the grains fly to new places
#include "lantern/look/light.c"           // the light of the lantern
#include "lantern/look/shadow.c"          // the shadows, and the wall they fall on
#include "lantern/look/letters.c"         // the big letters, as dots
#include "lantern/look/glyph.c"           // ... and made of sand
#include "lantern/menu/menu.c"            // the menu: lantern.txt, and how it's read
#include "lantern/menu/place.c"           // where the words of the menu are, and their dots
#include "mantle/walls/rights.c"          // a room's settings file, the same as in mantle.c
#include "lantern/menu/rooms.c"           // the menu ROOMS: every room and disk, as words
#include "lantern/look/picture.c"         // the other pictures for the right: the moon, or your own
#include "lantern/sets/list.c"            // the one list of all settings: the PC, the look, the alerts, the box
#include "lantern/sets/more.c"            // the list goes on: Needle, updates, and the rooms
#include "lantern/sets/file.c"            // the settings in lantern.txt: reading one line of it
#include "lantern/sets/taken.c"           // the list of settings, taken apart: one row, one value, one page
#include "lantern/sets/use.c"             // making the settings real, and writing the two files
#include "lantern/sets/change.c"          // changing a setting; and the rows of the page WI-FI
#include "lantern/pages/words.c"          // lines of text
#include "lantern/pages/info.c"           // the info: pages about Golem itself
#include "lantern/menu/peek.c"            // what stands at the right: a look at the thing you're on
#include "lantern/pages/page.c"           // a page: what a command showed
#include "lantern/look/marks.c"           // the fine lines over the picture
#include "lantern/box/pool.c"             // all that can be found from the text box
#include "lantern/box/find.c"             // looking: the list above the text box, and the older lines
#include "lantern/box/box.c"              // the text box: where it stands, and how it's drawn
#include "lantern/box/how.c"              // what every command and each of its choices does, in words
#include "lantern/eye/strings.c"          // the page EYE: which script uses which
#include "lantern/eye/look.c"             // the page EYE: how it looks
#include "eye/letters.c"           // Eye's small letters, for the signs that the spider scratches
#include "lantern/look/ground.c"          // what the spider walks on: a few things it needs that Lantern hadn't
#include "lantern/eye/dial.c"             // the eye beside the menu: who talks to whom, and the lights
#include "lantern/eye/ring.c"             // the eye beside the menu: its ring, its names, and the words inside
#include "lantern/avatar/brush.c"         // Matsya, the face of your AI: the brush he's painted with
#include "lantern/avatar/moods.c"         // ... the thirteen things he can feel
#include "lantern/avatar/man.c"           // ... half a man, half a fish
#include "lantern/avatar/fish.c"          // ... the little fish
#include "lantern/avatar/horned.c"        // ... the horned fish
#include "lantern/avatar/water.c"         // ... the water of the pond, and the ink in it
#include "lantern/avatar/leaves.c"        // ... the lotus leaves at its edges
#include "lantern/avatar/koi.c"           // ... the koi, a carp of ink
#include "lantern/avatar/pond.c"          // ... where he and his friends swim, and the rings
#include "lantern/avatar/things.c"        // ... water, bubbles, the pot, the boat, the books
#include "lantern/avatar/matsya.c"        // ... what he does, and when
#include "lantern/avatar/pig.c"           // the dancing pig, the face of MANTLE OF LIES
#include "lantern/menu/face.c"            // which of the three stands beside the menu: each big word has its own
#include "lantern/eye/gaze.c"             // the eye beside the menu, the pig or Matsya: what the rest of Lantern asks for
#include "spider/maths.c"          // the spider itself, the same as in spider.c: numbers with a piece behind the point
#include "spider/marks.c"          // ... what its claws leave behind
#include "spider/body.c"           // ... how it walks
#include "spider/shape.c"          // ... where every joint is
#include "spider/picture.c"        // ... and how that becomes a picture made of letters
#include "lantern/box/answer.c"           // beside the text box: what a command does, and its answer
#include "lantern/pages/spider.c"         // the alert: the spider comes out of the dent, and writes the words
#include "lantern/desk.c"          // what Golem and Lantern share
#include "lantern/pages/air.c"            // the page WI-FI
#include "lantern/pages/blue.c"           // the page BLUETOOTH
#include "lantern/pages/saves.c"          // the page SAVED WITH F5
#include "lantern/sets/board.c"           // the page SETTINGS, as a game menu
#include "lantern/start/words.c"          // every text on the screen, and when it's written
#include "lantern/start/clock.c"          // the stopwatch, and waiting for the next picture or a key
#include "lantern/start/pages.c"          // going from one menu or page to another
#include "lantern/start/news.c"           // what is new: the spider's words, and white and black
#include "lantern/start/draw.c"           // one picture further
#include "lantern/start/close.c"          // closing for a moment, and drawing while Golem works
#include "lantern/start/act.c"            // doing what stands behind a word, a key or a line
#include "lantern/start/type.c"           // typing in the text box
#include "needle/guide/buttons.c"         // the two buttons: left tells about it, right opens it
#include "lantern/start/point.c"          // the pointer in Lantern
#include "lantern/start/wake.c"           // the PC was switched on: first the eye wakes up, then the words come
#include "lantern/start/start.c"          // the start of Lantern, and the keys
