/* yinyang.c: turning the paper over. B (or I) swaps the two faces, shadow (light on black) and negative
 * (ink on white paper), from the old Golem's realm: the screen dims for a moment, black and white change
 * places in the dark, and it comes back the other way round. The new face is saved in lantern.conf
 * (look → face), the same as choosing it in APPEARANCE. */
/* HOW THIS FILE FITS: keys.c (B or I), effects.c ("flip") and main.c's command("flip") call yinyang_flip().
 * main.c's tick() calls yinyang_light() every frame; the drawers dim the screen by S.light.
 * The flip itself is just changing the "face" look setting (conf.c writes it, look.c applies it). */
#include "state.h"
#include <math.h>
#include <stdio.h>
/* FLIP_SECONDS: how long the whole dim-swap-brighten takes. */
#include <string.h>

/* flip_t0: when the current flip started (-99 = long ago). flip_due: a swap is waiting for the dark moment. */
#define FLIP_SECONDS 0.7

static double flip_t0 = -99;
static bool flip_due;

/* yinyang_flip(): start a flip. Ignored if one is already going. If the window is hidden, swap at once (no animation). */
static void swap(void);
/* start turning the paper over (hidden: just turn it) */
void yinyang_flip(void) {
    if (flip_due) return;                                  /* already turning */
    if (!S.shown) { swap(); return; }                      /* hidden: just turn it, nothing to see */
    flip_t0 = now(); flip_due = true;
    sound("choose");
}
/* swap(): pick the other face, write it into lantern.conf, put it into the current settings straight away,
 * and rebuild colours and the open screen. */

/* the other face, saved and put on, while the screen is dark */
static void swap(void) {
    const char *to = !strcmp(L("face"), "negative") ? "shadow" : "negative";
    conf_write_look(S.path, "face", to);                   /* saved; the file watch reads it in a moment */
    snprintf(S.conf->look[look_index("face")], 128, "%s", to);   /* and put on now (the rows stay as they are) */
    apply_look();
    restyle();
}
/* yinyang_light(): f goes from 0 to 1 over FLIP_SECONDS. Halfway (f = 0.5) the screen is darkest: that's when
 * the swap happens, so the change is hidden. Brightness = |1 - 2f| (1 -> 0 -> 1), curved a little (power 1.5).
 * After the flip (f >= 1) it is always 1. */

/* once a frame: how bright the screen is (1 normally; down to 0 halfway through a turn) */
float yinyang_light(void) {
    double f = (now() - flip_t0) / FLIP_SECONDS;
    if (flip_due && f >= 0.5) { flip_due = false; swap(); }
    return f >= 1 ? 1.0f : powf(fabsf(1 - 2 * (float) f), 1.5f);
}
