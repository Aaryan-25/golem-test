/* shilp-caps: prints "on" if Caps Lock is locked, else "off" (asks X directly). */
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <stdio.h>
int main(void) {
  Display *d = XOpenDisplay(NULL);
  if (!d) { puts("off"); return 1; }
  XkbStateRec st;
  XkbGetState(d, XkbUseCoreKbd, &st);
  puts((st.locked_mods & LockMask) ? "on" : "off");
  XCloseDisplay(d);
  return 0;
}
