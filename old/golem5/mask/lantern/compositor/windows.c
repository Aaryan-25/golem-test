/* windows.c: programs' windows. Like a game console: each one fills the screen, only the one in front is shown,
 * and a new one comes to the front. lantern-menu's window is the exception: it goes in the tree above (L.top)
 * and menu.c decides when it shows. Popups (menus inside programs) go with their window. */
/* HOW THIS FILE FITS: main.c calls windows_init(). wlroots then calls new_toplevel() for each new program window,
 * and the view_* functions as that window shows, changes, hides and closes. menu.c, keys.c and control.c use
 * front_app()/focus_app()/keyboard_to() to move programs and the keyboard around. screens.c calls fit_all().
 * L.views is a list kept in "front first" order: the first program in it is the one on screen. */
#include "lantern.h"
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ helpers */
/* the screen's box (the middle one) */
/* output_box(): the position and size of the middle screen (or 1280x800 if there's no screen yet). */
static void output_box(struct wlr_box *box) {
    struct wlr_output *o = wlr_output_layout_get_center_output(L.layout);
    if (o) wlr_output_layout_get_box(L.layout, o, box);
    else *box = (struct wlr_box){ 0, 0, 1280, 800 };
}

/* front_app(): the first visible program in the list that isn't the menu (= the one in front), or NULL. */
struct view *front_app(void) {
    struct view *v;
    wl_list_for_each(v, &L.views, link) if (v->mapped && !v->is_menu) return v;
    return NULL;
}

/* give the keyboard to SURFACE (NULL: to no one) */
/* keyboard_to(): tell wlroots which window gets typed keys. It also passes the keys already held down
 * and the modifier state (Shift, Ctrl...), so nothing gets "stuck". */
void keyboard_to(struct wlr_surface *surface) {
    struct wlr_keyboard *kb = wlr_seat_get_keyboard(L.seat);
    if (!surface) { wlr_seat_keyboard_notify_clear_focus(L.seat); return; }
    if (kb) wlr_seat_keyboard_notify_enter(L.seat, surface, kb->keycodes, kb->num_keycodes, &kb->modifiers);
    else wlr_seat_keyboard_notify_enter(L.seat, surface, NULL, 0, NULL);
}

/* ------------------------------------------------------------------ placing windows */
/* fill the screen (programs are always full screen) */
/* fit(): move the window to the screen's corner and ask it to be exactly the screen's size.
 * Programs are also told "you're full screen"; the menu isn't (it draws its own full-screen picture). */
static void fit(struct view *v) {
    struct wlr_box box; output_box(&box);
    wlr_scene_node_set_position(&v->tree->node, box.x, box.y);
    wlr_xdg_toplevel_set_size(v->toplevel, box.width, box.height);
    if (!v->is_menu) wlr_xdg_toplevel_set_fullscreen(v->toplevel, true);
}

/* fit_all(): fit every visible window again (e.g. when a screen is plugged in or its size changes). */
void fit_all(void) {
    struct view *v;
    wl_list_for_each(v, &L.views, link) if (v->mapped) fit(v);
}

/* V to the front: the only program shown, with the keyboard (unless the menu has it) */
/* focus_app(): bring program V to the front: tell the old front one it's no longer active, move V to the
 * start of the list, hide every other program (only one is ever shown, like a console), raise V, mark it active,
 * and give it the keyboard - unless the menu is up (then the menu keeps it). */
void focus_app(struct view *v) {
    if (!v || v->is_menu) return;
    struct view *old = front_app();
    if (old && old != v) wlr_xdg_toplevel_set_activated(old->toplevel, false);
    wl_list_remove(&v->link);
    wl_list_insert(&L.views, &v->link);
    struct view *o;                                      /* only the one in front is shown */
    wl_list_for_each(o, &L.views, link) if (!o->is_menu) wlr_scene_node_set_enabled(&o->tree->node, o == v);
    wlr_scene_node_raise_to_top(&v->tree->node);
    wlr_xdg_toplevel_set_activated(v->toplevel, true);
    if (!L.menu_up) keyboard_to(v->toplevel->base->surface);
}

/* ------------------------------------------------------------------ a window's life */
/* a window appeared: the menu shows; a program comes to the front */
/* view_map(): a window became visible. The menu: remember it and show it. A program: bring it to the front,
 * and if the menu was up, put the menu away so you see the program you just opened. */
static void view_map(struct wl_listener *l, void *data) {
    struct view *v = wl_container_of(l, v, map);
    v->mapped = true;
    fit(v);
    if (v->is_menu) { L.menu = v; menu_show(true); return; }
    focus_app(v);
    if (L.menu_up) menu_show(false);                     /* a program just opened: show it */
}

/* a window went away: the next one comes forward, or the menu with none left */
/* view_unmap(): a window was hidden or closed. The menu: forget it. A program: the next one comes to the front;
 * if none is left, the menu is called up (there must always be something on screen). */
static void view_unmap(struct wl_listener *l, void *data) {
    struct view *v = wl_container_of(l, v, unmap);
    v->mapped = false;
    if (v->is_menu) { if (L.menu == v) { L.menu = NULL; L.menu_up = false; } return; }
    struct view *next = front_app();
    if (next) focus_app(next);
    else menu_call("show");                              /* the last program closed: back to the menu */
}

/* its first commit: is it the menu (app id lantern-menu)? size it */
/* view_commit(): runs every time the window updates; only the very first update matters here.
 * It checks the app id: the first window called "lantern-menu" becomes THE menu and moves to the top layer.
 * (Only one: a second lantern-menu window would be treated as a normal program.) */
static void view_commit(struct wl_listener *l, void *data) {
    struct view *v = wl_container_of(l, v, commit);
    if (!v->toplevel->base->initial_commit) return;
    const char *id = v->toplevel->app_id;
    struct view *o; bool taken = false;                  /* only one window can be the menu: the first to say so */
    wl_list_for_each(o, &L.views, link) if (o != v && o->is_menu) taken = true;
    v->is_menu = id && !strcmp(id, MENU_ID) && !taken;
    if (v->is_menu) wlr_scene_node_reparent(&v->tree->node, L.top);
    fit(v);
}

/* view_destroy(): the window is gone for good: unhook all its listeners, remove it from the list, free it.
 * Forgetting to unhook a listener would make wlroots call into freed memory later (a crash). */
static void view_destroy(struct wl_listener *l, void *data) {
    struct view *v = wl_container_of(l, v, destroy);
    if (L.menu == v) { L.menu = NULL; L.menu_up = false; }
    wl_list_remove(&v->map.link); wl_list_remove(&v->unmap.link); wl_list_remove(&v->commit.link);
    wl_list_remove(&v->destroy.link); wl_list_remove(&v->request_fullscreen.link);
    wl_list_remove(&v->link);
    free(v);
}

/* view_request_fullscreen(): a program asks to change full screen; we just re-send its current state (always full screen). */
static void view_request_fullscreen(struct wl_listener *l, void *data) {   /* it's always full screen here */
    struct view *v = wl_container_of(l, v, request_fullscreen);
    if (v->toplevel->base->initialized) wlr_xdg_surface_schedule_configure(v->toplevel->base);
}

/* a new window: track it */
/* new_toplevel(): a program opened a window. Give it a number (for lantern.sock's list), put it in the apps layer,
 * hook up all its listeners, and add it to the END of the list (it moves to the front once it maps). */
static void new_toplevel(struct wl_listener *l, void *data) {
    struct wlr_xdg_toplevel *t = data;
    struct view *v = calloc(1, sizeof *v);
    v->toplevel = t;
    v->id = ++L.next_id;
    v->tree = wlr_scene_xdg_surface_create(L.apps, t->base);
    v->tree->node.data = v;
    t->base->data = v->tree;
    v->map.notify = view_map; wl_signal_add(&t->base->surface->events.map, &v->map);
    v->unmap.notify = view_unmap; wl_signal_add(&t->base->surface->events.unmap, &v->unmap);
    v->commit.notify = view_commit; wl_signal_add(&t->base->surface->events.commit, &v->commit);
    v->destroy.notify = view_destroy; wl_signal_add(&t->events.destroy, &v->destroy);
    v->request_fullscreen.notify = view_request_fullscreen; wl_signal_add(&t->events.request_fullscreen, &v->request_fullscreen);
    wl_list_insert(L.views.prev, &v->link);
}

/* ------------------------------------------------------------------ popups */
/* Popups: menus and tooltips inside a program. Each is drawn inside its parent window's tree,
 * so it shows and hides together with the window. */
struct popup { struct wlr_xdg_popup *popup; struct wl_listener commit, destroy; };

/* popup_commit(): on its first update, tell it to go ahead and configure itself.
 * popup_destroy(): unhook and free. */
static void popup_commit(struct wl_listener *l, void *data) {
    struct popup *p = wl_container_of(l, p, commit);
    if (p->popup->base->initial_commit) wlr_xdg_surface_schedule_configure(p->popup->base);
}
static void popup_destroy(struct wl_listener *l, void *data) {
    struct popup *p = wl_container_of(l, p, destroy);
    wl_list_remove(&p->commit.link); wl_list_remove(&p->destroy.link);
    free(p);
}
/* a popup goes in its window's tree, so it shows (and hides) with it */
/* new_popup(): attach a new popup to its parent's tree (if the parent is known). */
static void new_popup(struct wl_listener *l, void *data) {
    struct wlr_xdg_popup *xp = data;
    struct popup *p = calloc(1, sizeof *p);
    p->popup = xp;
    struct wlr_xdg_surface *parent = wlr_xdg_surface_try_from_wlr_surface(xp->parent);
    if (parent && parent->data) xp->base->data = wlr_scene_xdg_surface_create(parent->data, xp->base);
    p->commit.notify = popup_commit; wl_signal_add(&xp->base->surface->events.commit, &p->commit);
    p->destroy.notify = popup_destroy; wl_signal_add(&xp->events.destroy, &p->destroy);
}

/* ------------------------------------------------------------------ start */
/* windows_init(): create the xdg-shell (the standard Wayland "windows" protocol) and listen for new windows and popups. */
void windows_init(void) {
    L.xdg_shell = wlr_xdg_shell_create(L.display, 3);
    L.new_toplevel.notify = new_toplevel; wl_signal_add(&L.xdg_shell->events.new_toplevel, &L.new_toplevel);
    L.new_popup.notify = new_popup; wl_signal_add(&L.xdg_shell->events.new_popup, &L.new_popup);
}
