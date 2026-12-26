// spider.c: Spider. A spider made of letters, that hunts the pointer. This list says which scripts make it.
//
// Spider is a program of its own, like Needle, Lantern and Eye. Golem opens it (type spider), and stays underneath. (The one made
// of sand, that brought alerts before, is in old/lantern-sand-spider.) In Lantern the same spider brings the alerts: Lantern has
// its own copy of maths, marks, body, shape and picture, and lantern/pages/spider.c says there what it does.
//
// WHERE IT COMES FROM: it is a copy, in our own C and in whole numbers, of Crimson ASCII Spider
// (https://github.com/Deathmetal-1/crimson-ascii-spider), which is Python and runs on Windows. The same legs, steps, hunting and
// letters, with the same numbers. Other than there: only black and white, a pointer that can be moved with keys too, no
// sound, and a screen of its own.
// Its licence asks that this stays here:
//
//   MIT License. Copyright (c) 2026 larp.archive
//   Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the
//   "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish,
//   distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the
//   following conditions: The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
//   Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
//   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
//   CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE
//   OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
// HOW TO READ IT, and the kind of C used here: see golem.c. The first scripts are Golem's, the next two are Eye's: Spider gets
// its own copy of them.

typedef unsigned long long u64;
typedef unsigned char u8;

enum { VERSION = 22 };

#include "golem/tools.c"           // the small tools
#include "golem/play.c"            // pressing keys by itself, for tests
#include "golem/screen.c"          // the screen and the keys
#include "golem/ears.c"            // what talks to what, written down
#include "golem/files.c"           // files on the pendrive

#include "drivers/touch/finger.c"         // your finger on the touchpad
#include "drivers/pointer/arrow.c"          // the arrow: how it looks, and how it's put on the screen
#include "drivers/pointer/mouse.c"          // a USB mouse, asked by ourselves
#include "drivers/pointer/moves.c"          // what moved: the finger, the mouse and the firmware's pointers, together

#include "eye/letters.c"           // the small letters
#include "eye/draw.c"              // dots, lines and words on the screen

#include "spider/maths.c"          // numbers with a piece behind the point, angles, chance
#include "spider/marks.c"          // scratches and sparks: what the claws leave behind
#include "spider/body.c"           // what the spider is, and how it walks
#include "spider/shape.c"          // where every joint is at this moment
#include "spider/picture.c"        // from the joints to a picture made of letters
#include "spider/hunt.c"           // what it wants: stalk, crouch, pounce, grab
#include "spider/start.c"          // the start, the keys and the messages
