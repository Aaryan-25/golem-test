// wrap: long lines go on in the next row, instead of running off the screen
// touches: view, open
// key: switch = none  Wrap long lines, or not (until you close the text)
// setting: where = words [words|letters]  Where a long line is cut
// setting: start = on [on|off]  Is it on when a text is opened?
// info: Nothing is put into the text: it only looks like more lines.

u64 on;
// do_it: tell Needle how to treat long lines.
void do_it() { if (!on) wrap(0); else if (setting_is((u8 *)"where", (u8 *)"words")) wrap(1); else wrap(2); }
// touch: begins as you set it. Its key switches it.
void touch(u64 when, u64 what)
{
    if (when == WHEN_OPEN) on = setting_is((u8 *)"start", (u8 *)"on");
    if (when == WHEN_ACTION && what) on = !on;
    do_it();
}
