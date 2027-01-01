// numbers: shows the number of each line on the left
// touches: line
// setting: width = 4 [2..7]  How many places there are for the number
// setting: every = 1 [1|5|10]  Show each number, or only every 5th or 10th
// setting: line = space [space|bar]  What stands between the number and your text
// info: The numbers aren't part of the text: they're never saved.
// info: edit FILE 120 opens a file at line 120.

// Needle asks before it draws each line: what goes to the left of it? "what" is the line's number.
// touch: before each line, put its number into the margin.
void touch(u64 when, u64 what)
{
    if (when != WHEN_LINE) return;
    u8 number[24]; u8 t[60]; number[0] = 0; t[0] = 0; u64 places = setting_number((u8 *)"width");
    if (what % setting_number((u8 *)"every") == 0) add_number(number, what, 0);
    for (u64 i = length(number); i < places; i++) add(t, (u8 *)" ");      // spaces in front, so the numbers stand in line
    add(t, number); if (setting_is((u8 *)"line", (u8 *)"bar")) add(t, (u8 *)" | "); else add(t, (u8 *)"  ");
    margin(t);
}
