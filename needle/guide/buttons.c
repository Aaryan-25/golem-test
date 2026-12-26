// needle/guide/buttons.c: the two buttons: left tells about it, right opens it
//
// His words, 26 Dec 2026: the left button tells about the thing you point at, the right one opens it. It's the same in Lantern,
// Needle (its files, its menu, the guide) and Eye, so all three have this script. Inside a text both stay as they always were.
// "Tells" means: the guide opens with a page about it, made at that moment (needle/guide/about.c). Esc goes back.
// SETTINGS, PC, TOUCHPAD, "Swap the buttons" turns the two round.

// button: what a button means here: P_CLICK = tell about it, P_RIGHT = open it. Anything else stays what it is.
u64 button(u64 k)
{
    if (k != P_CLICK && k != P_RIGHT) return k;
    ear_hush++; u8 *t = read_file(wish_file()); ear_hush--; u64 swapped = wish(t, (u8 *)"swap-buttons", 0, 0, 1); give(t);
    if (!swapped) return k;
    if (k == P_CLICK) return P_RIGHT;
    return P_CLICK;
}
