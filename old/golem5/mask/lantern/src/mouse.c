/* mouse.c: the only place that reads the mouse.
 * While a screen paints its picture it notes where each clickable thing is (hit_add: a menu word, a tab, a page,
 * a row, one choice of a row, a slider). The mouse is then just a matter of finding which spot it's over:
 *   move     the lamp follows the pointer; over a menu word (or a row, when in the rows) that one is chosen
 *   left     click it: a menu word is chosen, a tab or page opens, a choice is picked and applied,
 *            a slider is set where you clicked, a row does what Enter does
 *   right    back (the same as the back key)
 *   wheel    up and down, like the arrow keys */
/* HOW THIS FILE FITS: main.c's loop calls mouse_move/mouse_click/mouse_wheel for mouse events.
 * The screens (menu.c, panel_draw.c, info.c) call hit_add() while painting; this file only looks the pointer up
 * in that list, then acts by calling the same functions keys use (or key() itself). */
#include "state.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* ------------------------------------------------------------------ clickable spots (screens note them while painting) */
/* hit_reset(): forget all clickable spots (done before a screen repaints).
 * hit_add(): remember one clickable spot: what kind, which one (a, and b for a choice), and its rectangle.
 * At most MAX_HITS (512) spots; more are ignored. */
void hit_reset(void) { S.nhits = 0; }

void hit_add(int kind, int a, int b, float x0, float y0, float x1, float y1) {
    if (S.nhits >= MAX_HITS) return;
    S.hits[S.nhits++] = (Hit){ kind, a, b, x0, y0, x1, y1 };
}

/* the spot under X,Y (the last painted wins: a choice inside its row) */
/* hit_at(): which spot is under the point? Searched from the LAST added, because things painted later sit
 * on top (a choice is inside its row's spot, and must win). NULL if none. */
static Hit *hit_at(float x, float y) {
    for (int i = S.nhits - 1; i >= 0; i--) {                  /* the last painted is on top (a choice inside its row) */
        Hit *h = &S.hits[i];
        if (x >= h->x0 && x < h->x1 && y >= h->y0 && y < h->y1) return h;
    }
    return NULL;
}

/* the pointer in the picture's pixels (the window can be scaled, e.g. on a HiDPI screen) */
/* to_picture(): the window may be a different size from the picture (e.g. HiDPI scaling),
 * so scale the pointer's position to picture pixels. */
static void to_picture(float wx, float wy, float *x, float *y) {
    int ww = S.W, wh = S.H; SDL_GetWindowSize(S.win, &ww, &wh);
    *x = wx * S.W / (ww > 0 ? ww : S.W); *y = wy * S.H / (wh > 0 ? wh : S.H);
}

/* ------------------------------------------------------------------ the mouse */
/* any mouse use counts as activity; from idle, it only wakes the words */
/* wake(): any mouse use counts as activity. If the words had blown away, it only brings them back (true). */
static bool wake(void) {
    S.last_key = now();
    if (S.idle) { S.erase_goal = 0; S.idle = false; return true; }
    return false;
}

/* the lamp follows; hovering a menu word or a row chooses it */
/* mouse_move(): the first position is only remembered (the window may open under a still pointer);
 * nothing happens until the pointer really moves 6 pixels. Then: record where it is (the lamp follows),
 * and hovering a menu word chooses it; hovering a row (when the cursor is in the rows) stands on it. */
void mouse_move(float wx, float wy) {
    static float first[2] = { -1, -1 }; static bool moved;   /* the window opening under the pointer isn't a move */
    if (first[0] < 0) { first[0] = wx; first[1] = wy; return; }
    if (!moved && fabsf(wx - first[0]) + fabsf(wy - first[1]) < 6) return;
    moved = true;
    float x, y; to_picture(wx, wy, &x, &y);
    S.mouse[0] = x / S.W; S.mouse[1] = y / S.H; S.mouse_t = now();
    if (wake() || S.alert || S.leaving) return;
    Hit *h = hit_at(x, y); if (!h) return;
    if (h->kind == H_MENU && h->a != S.sel) { S.sel = h->a; menu_load_sand(0.45, 0.25f, false); sound("move"); S.dirty = true; }
    else if ((h->kind == H_ROW || h->kind == H_CHOICE || h->kind == H_SLIDER) && S.focus_rows && h->a != S.row) { S.row = h->a; S.dirty = true; }
}

/* stand on row I (into the rows if needed) */
/* set_row(): put the cursor on row I (and into the rows if it was on the page list). */
static void set_row(int i) { if (!S.focus_rows || S.row != i) { S.focus_rows = true; S.row = i; S.dirty = true; } }

/* left: do what's under the pointer; right: back */
/* mouse_click(): right button = back. Left button: on an alert, counts as Enter; otherwise act on the spot under it:
 *   menu word -> choose it;  tab -> open it;  page -> open it (clicking the open one goes into its rows)
 *   row -> stand on it and press Enter;  choice -> pick it and apply;  slider -> set where clicked
 *   (rounded to the slider's step) and apply;  shelf/guide -> open it in the reader. */
void mouse_click(float wx, float wy, int button) {
    if (wake()) return;
    if (button == SDL_BUTTON_RIGHT) { key_back(); return; }
    if (button != SDL_BUTTON_LEFT) return;
    if (S.alert) { key(SDLK_RETURN); return; }
    float x, y; to_picture(wx, wy, &x, &y);
    Hit *h = hit_at(x, y); if (!h) return;
    S.last_key = now();
    switch (h->kind) {
    case H_MENU: S.sel = h->a; menu_choose(); break;
    case H_TAB:
        if (h->a == S.tab % S.ntabs) break;
        S.tab = h->a; S.page = 0; S.row = 0; S.focus_rows = false; sound("move"); page_change(false, true); break;
    case H_PAGE:
        if (h->a == S.page && !S.focus_rows) { key(SDLK_RIGHT); break; }   /* the open page again: into its rows */
        S.page = h->a; S.row = 0; S.focus_rows = false; sound("move"); page_change(false, false); break;   /* (a sub-page's root too) */
    case H_ROW: set_row(h->a); key(SDLK_RETURN); break;
    case H_CHOICE: {
        set_row(h->a);
        Page *p = cur_page(); if (!p || h->a >= p->nrows) break;
        Row *r = &p->rows[h->a];
        if (h->b < r->nch) { setstr(&live(r)->pick, r->choices[h->b]); apply_row(r); }
        break; }
    case H_SLIDER: {
        set_row(h->a);
        Page *p = cur_page(); if (!p || h->a >= p->nrows) break;
        Row *r = &p->rows[h->a];
        double f = fmin(1, fmax(0, (x - h->x0) / (h->x1 - h->x0)));
        double v = r->lo + f * (r->hi - r->lo);
        if (r->step > 0) v = r->lo + round((v - r->lo) / r->step) * r->step;
        char s[64]; snprintf(s, sizeof s, "%g", v); setstr(&live(r)->pick, s); apply_row(r);
        break; }
    case H_SHELF: S.shelf = h->a; S.guide = 0; S.reading_text = false; info_list(); info_load(); sound("move"); S.dirty = true; break;
    case H_GUIDE: S.guide = h->a; S.reading_text = true; info_load(); sound("choose"); S.dirty = true; break;
    }
}

/* up and down, like the arrow keys (at most 3 steps a turn) */
/* mouse_wheel(): each wheel notch is one Up or Down key (at most 3 per turn, so a fast spin can't run away). */
void mouse_wheel(float dy) {
    if (wake() || S.alert) return;
    int n = (int) fabsf(dy) > 0 ? (int) fabsf(dy) : 1; if (n > 3) n = 3;
    for (int i = 0; i < n; i++) key(dy > 0 ? SDLK_UP : SDLK_DOWN);
}
