// writing: only your text, nothing else on the screen
// touches: view, open
// key: switch = F12  Only the text, or everything again
// setting: wide = 70 [30..160]  How many letters wide the text is, in the middle of the screen
// info: The bar, the line numbers and the panels go away. All keys still work.

u64 on;
// touch: its key: only the text, narrow, in the middle, and nothing else on the screen.
void touch(u64 when, u64 what)
{
    if (when == WHEN_OPEN) on = 0;
    if (when == WHEN_ACTION && what) on = !on;
    only_text(on); if (on) narrow(setting_number((u8 *)"wide")); else narrow(0);
}
