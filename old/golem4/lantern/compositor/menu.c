/* menu.c: lantern-menu's window, which floats above the programs. It shows when called (the Windows key, the
 * idle screen, the last program closing) and then gets the keyboard; when it hides, the program in front gets
 * the keyboard back. With nothing open, the menu is all there is, so it stays. lantern tells lantern-menu what
 * to open through lantern-menu.sock (the same words as `lantern-menu --send`). */
/* HOW THIS FILE FITS: windows.c calls menu_show() when the menu window appears or a program opens/closes;
 * keys.c, idle.c and control.c call menu_call()/menu_show(). tell_menu() is the desktop's side of
 * lantern-menu's daemon.c socket (the menu's own side is daemon_listen()). */
#include "lantern.h"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

/* send WORDS to lantern-menu.sock (it may not be running yet: then nothing happens) */
/* tell_menu(): connect to lantern-menu.sock and send WORDS. If lantern-menu isn't listening yet, nothing happens. */
void tell_menu(const char *words) {
    if (!runtime_dir()) return;
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    snprintf(a.sun_path, sizeof a.sun_path, "%s/lantern-menu.sock", runtime_dir());
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) return;
    if (connect(s, (struct sockaddr *) &a, sizeof a) == 0) { ssize_t w = write(s, words, strlen(words)); (void) w; }
    close(s);
}

/* up: the menu above everything, with the keyboard; down: the program in front gets it back */
/* menu_show(): UP = show the menu window on top and give it the keyboard.
 * Not up: hide it, give the keyboard back to the program in front - and if there is no program at all,
 * call the menu straight back up (an empty screen with no menu would leave you stuck).
 * The menu can only be "up" if its window exists (L.menu). */
void menu_show(bool up) {
    L.menu_up = up && L.menu;
    if (L.menu) {
        wlr_scene_node_set_enabled(&L.menu->tree->node, L.menu_up);
        if (L.menu_up) { wlr_scene_node_raise_to_top(&L.menu->tree->node); keyboard_to(L.menu->toplevel->base->surface); }
    }
    if (L.menu_up) return;
    struct view *v = front_app();
    keyboard_to(v ? v->toplevel->base->surface : NULL);
    if (!v && L.menu) menu_call("show");                 /* nothing open: the menu is all there is */
}

/* menu_call(): tell lantern-menu what to open (e.g. "show", "settings") and bring its window up. */
void menu_call(const char *words) { tell_menu(words); menu_show(true); }
