// crt: hides the CRT for a moment, and brings it back
// touches: open
// key: switch = none  Hide the CRT, or show it again
// info: The CRT itself is Golem's now: it lies over everything, not only over a text. Its settings: in Lantern, SETTINGS, LOOK, CRT.
// info: To switch it on or off, also after a restart, type: crt on, or crt off

// HOW IT WORKS. Golem leaves a small note in memory (drivers/screen/glass.c), and its place stands in the firmware's list of
// things that everybody can find. A 1 in it means: hide the CRT. Golem looks at it many times a second.
// (Until Needle 37 this script drew the CRT itself, over the open text, in four looks: old/needle-crt.)
u8 name_glass[16] = { 'G', 'O', 'L', 'E', 'M', '-', 'G', 'L', 'A', 'S', 'S', '-', '0', '0', '0', '1' };

// glass: where the note is. 0 = there is none: the CRT was never on since the start.
u64 glass()
{
    u64 n = get64(system_table + 104); u64 list = get64(system_table + 112);
    for (u64 i = 0; i < n; i++) if (same_bytes((u8 *)(list + i * 24), name_glass, 16)) return get64(list + i * 24 + 16);
    return 0;
}
// touch: its key was pressed: turn the note round.
void touch(u64 when, u64 what)
{
    if (when != WHEN_ACTION || what != 1) return;
    u64 g = glass(); if (!g) { tell((u8 *)"The CRT is off. To switch it on, type: crt on"); return; }
    put64(g, !get64(g)); if (get64(g)) tell((u8 *)"CRT hidden"); else tell((u8 *)"CRT");
}
