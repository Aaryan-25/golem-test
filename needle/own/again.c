// again: remembers keys while you press them, and presses them again
// touches: key before
// key: remember = none  Begin remembering keys, or stop
// key: press = none  Press them again
// setting: times = 1 [1..50]  How often it presses them
// info: First give both a key in Settings. Then: remember, do something, remember again to stop, and press as often as you want.
// info: Answers to questions (find, replace) aren't remembered: the question comes again, and waits for you.

u64 keys_[300]; u64 count; u64 on; u64 out[2000];
// touch: a key is remembered while it listens. The first action begins or stops that, the second presses all of them again.
void touch(u64 when, u64 what)
{
    if (when == WHEN_KEY && on) {
        if (count < 300) { keys_[count] = what; count++; }
        else { on = 0; tell((u8 *)"that's the most I can remember: 300 keys"); }
    }
    if (when == WHEN_ACTION && what == 1) {
        if (!on) { on = 1; count = 0; tell((u8 *)"remembering ..."); return; }
        on = 0; if (count) count--;                        // the last one was the key to stop
        u8 t[60]; t[0] = 0; add_number(t, count, 0); add(t, (u8 *)" keys remembered"); tell(t);
    }
    if (when == WHEN_ACTION && what == 2) {
        if (on) { if (count) count--; tell((u8 *)"first stop remembering"); return; }
        if (!count) { tell((u8 *)"no keys remembered yet"); return; }
        u64 n = 0;
        for (u64 k = setting_number((u8 *)"times"); k > 0 && n + count <= 2000; k--) {
            for (u64 i = 0; i < count; i++) { out[n] = keys_[i]; n++; }
        }
        press(out, n);
    }
}
