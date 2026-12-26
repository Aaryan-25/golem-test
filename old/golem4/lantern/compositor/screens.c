/* screens.c: screens (outputs). Each one is switched on at its best mode and drawn whenever it's ready for a
 * new frame; when a screen comes or goes, every window is fitted to it again. */
/* HOW THIS FILE FITS: main.c calls screens_init(); wlroots then calls new_output() for each screen it finds
 * (the laptop panel, or an HDMI monitor plugged in later). wlroots' "scene" does the actual drawing:
 * this file only tells it when. windows.c's fit_all() resizes programs when screens change. */
#include "lantern.h"
#include <stdlib.h>
#include <time.h>

/* a screen is ready for a frame: draw it */
/* output_frame(): the screen is ready for the next picture: let the scene draw everything onto it, then tell
 * programs "your last frame was shown" so they draw their next one (this keeps animation in step with the screen). */
static void output_frame(struct wl_listener *l, void *data) {
    struct output *o = wl_container_of(l, o, frame);
    struct wlr_scene_output *so = wlr_scene_get_scene_output(L.scene, o->wlr);
    wlr_scene_output_commit(so, NULL);
    struct timespec now; clock_gettime(CLOCK_MONOTONIC, &now);
    wlr_scene_output_send_frame_done(so, &now);
}

/* output_request_state(): the screen (e.g. a nested window in tests) asks to change size/mode: allow it. */
static void output_request_state(struct wl_listener *l, void *data) {
    struct output *o = wl_container_of(l, o, request_state);
    const struct wlr_output_event_request_state *ev = data;
    wlr_output_commit_state(o->wlr, ev->state);
}

/* a screen went away */
/* output_destroy(): the screen was unplugged: unhook, forget it, and refit the windows to what's left. */
static void output_destroy(struct wl_listener *l, void *data) {
    struct output *o = wl_container_of(l, o, destroy);
    wl_list_remove(&o->frame.link); wl_list_remove(&o->request_state.link); wl_list_remove(&o->destroy.link);
    wl_list_remove(&o->link);
    free(o);
    fit_all();
}

/* a new screen: switch it on at its best mode and put it in the layout */
/* new_output(): set the screen up for drawing, switch it on at its preferred (usually its best) resolution,
 * hook its listeners, place it in the layout automatically (side by side), attach it to the scene, refit windows. */
static void new_output(struct wl_listener *l, void *data) {
    struct wlr_output *wo = data;
    wlr_output_init_render(wo, L.allocator, L.renderer);
    struct wlr_output_state st; wlr_output_state_init(&st);
    wlr_output_state_set_enabled(&st, true);
    struct wlr_output_mode *mode = wlr_output_preferred_mode(wo);
    if (mode) wlr_output_state_set_mode(&st, mode);
    wlr_output_commit_state(wo, &st);
    wlr_output_state_finish(&st);
    struct output *o = calloc(1, sizeof *o);
    o->wlr = wo;
    o->frame.notify = output_frame; wl_signal_add(&wo->events.frame, &o->frame);
    o->request_state.notify = output_request_state; wl_signal_add(&wo->events.request_state, &o->request_state);
    o->destroy.notify = output_destroy; wl_signal_add(&wo->events.destroy, &o->destroy);
    wl_list_insert(&L.outputs, &o->link);
    struct wlr_output_layout_output *lo = wlr_output_layout_add_auto(L.layout, wo);
    struct wlr_scene_output *so = wlr_scene_output_create(L.scene, wo);
    wlr_scene_output_layout_add_output(L.scene_layout, lo, so);
    fit_all();
}

/* screens_init(): ask wlroots to call new_output() for each screen. */
void screens_init(void) {
    L.new_output.notify = new_output; wl_signal_add(&L.backend->events.new_output, &L.new_output);
}
