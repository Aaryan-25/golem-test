/* screens/alert.c: the red alert and notifications.
 *   the red alert: the whole screen in the alert colour, the message in the middle; Enter or Space three times
 *                  clears it. Raised by `lantern-menu alert TEXT`, an event's `alert TEXT`, or $LANTERN_ALERT_FILE.
 *   a notification: a band at the top of any screen for a few seconds (effects.c's notify). */
/* HOW THIS FILE FITS: main.c's render() calls alert_picture() instead of the normal screen while S.alert
 * is set, and calls toast_paint() on top of every screen. keys.c counts the presses that clear the alert. */
#include "state.h"
#include <stdio.h>

/* alert_picture(): fill every pixel with the alert colour (S.red, set by the look), then the message
 * in big white letters in the middle, and how many more presses are needed below it. */
unsigned char *alert_picture(void) {
    drawn_reset();
    for (int i = 0; i < S.W * S.H; i++) { unsigned char *p = &S.crisp[i * 4]; p[0] = S.red.r; p[1] = S.red.g; p[2] = S.red.b; p[3] = 255; }
    draw_text(S.crisp, NULL, S.W, S.H, S.W / 2, S.H / 2, S.alert, (RGB){ 255, 255, 255 }, S.H * 0.05f, 'c', 1);
    char b[128]; snprintf(b, sizeof b, "press Enter or Space %d more time(s)", 3 - S.alert_presses);
    draw_text(S.crisp, NULL, S.W, S.H, S.W / 2, S.H * 0.62f, b, (RGB){ 255, 220, 220 }, S.H * 0.025f, 'c', 1);
    return S.crisp;
}

/* the notification band at the top, on the picture just painted */
/* toast_paint(): if a notification is waiting AND its timer has started (the menu is shown),
 * draw a band at the top, centred, at most 80% of the screen wide; long text slides (text_fit).
 * It draws straight onto S.crisp (rect/text_fit), which is the same picture as RGBA, so RGBA itself isn't used. */
void toast_paint(unsigned char *rgba) {
    if (!S.toast[0] || !S.toast_until) return;
    float px = ui_px() * 0.9f, w = text_width(S.toast, px), maxw = S.W * 0.8f;
    if (w > maxw) w = maxw;
    int x0 = (int) ((S.W - w) / 2) - 24, x1 = (int) ((S.W + w) / 2) + 24, y = (int) (S.H * 0.045f), h = (int) (px * 1.1f);
    rect(x0, y - h, x1, y + h, S.t_shade);
    text_fit((S.W - w) / 2, y, S.toast, S.t_pale, px, maxw, true);
    (void) rgba;
}
