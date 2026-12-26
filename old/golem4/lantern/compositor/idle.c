/* idle.c: the idle screen. With the look's `idle_screen` set to some minutes, after that long with no key, click
 * or mouse movement the menu comes up over everything (and, after its own `idle` minutes, its words blow away). */
/* HOW THIS FILE FITS: main.c calls idle_init(); keys.c and pointer.c call idle_poke() on every input;
 * main.c's load_conf() sets L.idle_minutes and pokes. When the timer runs out, menu.c's menu_call() brings the menu up. */
#include "lantern.h"

/* nothing pressed for that long: the menu comes up */
/* idle_fired(): the timer ran out with no input: bring the menu up (unless it already is). */
static int idle_fired(void *data) {
    if (!L.menu_up) menu_call("show");
    return 0;
}

/* idle_poke(): restart the countdown from the full time. A time of 0 switches the timer off ("off" in the look). */
void idle_poke(void) {
    if (!L.idle_timer) return;
    wl_event_source_timer_update(L.idle_timer, L.idle_minutes > 0 ? L.idle_minutes * 60 * 1000 : 0);   /* 0: off */
}

/* idle_init(): create the timer in the event loop (it starts switched off until idle_poke sets it). */
void idle_init(void) {
    L.idle_timer = wl_event_loop_add_timer(wl_display_get_event_loop(L.display), idle_fired, NULL);
}
