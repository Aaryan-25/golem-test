/* pointer.c: the mouse and touchpads. The pointer goes to whatever window is under it; a laptop's touchpad gets
 * tap to click and goes quiet while you type. */
/* HOW THIS FILE FITS: main.c calls pointer_init(); keys.c's new_input() calls new_pointer() for each mouse/touchpad.
 * Movement, clicks and scrolling are passed to whichever window is under the pointer. Every movement also
 * counts as activity for idle.c. */
#include "lantern.h"
#include <libinput.h>
#include <time.h>
#include <wlr/backend/libinput.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_pointer.h>

/* ------------------------------------------------------------------ mice and touchpads */
/* new_pointer(): connect the device to the on-screen cursor. For touchpads (libinput devices with fingers):
 * turn on tap-to-click and tap-and-drag, and "disable while typing" (dwt) so a palm doesn't move the pointer. */
void new_pointer(struct wlr_input_device *dev) {
    wlr_cursor_attach_input_device(L.cursor, dev);
    if (!wlr_input_device_is_libinput(dev)) return;
    struct libinput_device *li = wlr_libinput_get_device_handle(dev);
    if (libinput_device_config_tap_get_finger_count(li) > 0) {
        libinput_device_config_tap_set_enabled(li, LIBINPUT_CONFIG_TAP_ENABLED);
        libinput_device_config_tap_set_drag_enabled(li, LIBINPUT_CONFIG_DRAG_ENABLED);
    }
    if (libinput_device_config_dwt_is_available(li)) libinput_device_config_dwt_set_enabled(li, LIBINPUT_CONFIG_DWT_ENABLED);
}

/* any input: for idle (programs, and the idle screen) */
/* activity(): someone is using the computer: tell programs (idle protocol) and restart our own idle timer. */
static void activity(void) { wlr_idle_notifier_v1_notify_activity(L.idle, L.seat); idle_poke(); }

/* ------------------------------------------------------------------ the pointer */
/* the window under the pointer gets it */
/* pointer_moved(): find what is under the pointer in the scene. If it's a window's surface, tell that window
 * where the pointer is (in its own coordinates sx, sy). If it's nothing, show the normal arrow and tell no one. */
static void pointer_moved(uint32_t time) {
    double sx, sy;
    struct wlr_scene_node *node = wlr_scene_node_at(&L.scene->tree.node, L.cursor->x, L.cursor->y, &sx, &sy);
    struct wlr_surface *surface = NULL;
    if (node && node->type == WLR_SCENE_NODE_BUFFER) {
        struct wlr_scene_surface *ss = wlr_scene_surface_try_from_buffer(wlr_scene_buffer_from_node(node));
        if (ss) surface = ss->surface;
    }
    if (!surface) { wlr_cursor_set_xcursor(L.cursor, L.cursor_mgr, "default"); wlr_seat_pointer_clear_focus(L.seat); return; }
    wlr_seat_pointer_notify_enter(L.seat, surface, sx, sy);
    wlr_seat_pointer_notify_motion(L.seat, time, sx, sy);
}

/* cursor_motion / cursor_motion_abs: the mouse moved by an amount (mouse) or to a position (tablets, nested tests);
 * move the cursor, note activity, and update which window has the pointer.
 * cursor_button / cursor_axis / cursor_frame: pass clicks, scrolling, and "end of this batch of events" to the window. */
static void cursor_motion(struct wl_listener *l, void *data) {
    struct wlr_pointer_motion_event *ev = data;
    wlr_cursor_move(L.cursor, &ev->pointer->base, ev->delta_x, ev->delta_y);
    activity(); pointer_moved(ev->time_msec);
}
static void cursor_motion_abs(struct wl_listener *l, void *data) {
    struct wlr_pointer_motion_absolute_event *ev = data;
    wlr_cursor_warp_absolute(L.cursor, &ev->pointer->base, ev->x, ev->y);
    activity(); pointer_moved(ev->time_msec);
}
static void cursor_button(struct wl_listener *l, void *data) {
    struct wlr_pointer_button_event *ev = data;
    activity();
    wlr_seat_pointer_notify_button(L.seat, ev->time_msec, ev->button, ev->state);
}
static void cursor_axis(struct wl_listener *l, void *data) {
    struct wlr_pointer_axis_event *ev = data;
    activity();
    wlr_seat_pointer_notify_axis(L.seat, ev->time_msec, ev->orientation, ev->delta, ev->delta_discrete, ev->source, ev->relative_direction);
}
static void cursor_frame(struct wl_listener *l, void *data) { wlr_seat_pointer_notify_frame(L.seat); }

/* ------------------------------------------------------------------ what programs ask */
/* a program sets its own pointer picture, or copies something (the clipboard) */
/* request_cursor(): a program wants its own pointer picture - allowed only for the program the pointer is over.
 * request_selection(): a program copied something: it becomes the clipboard's contents. */
static void request_cursor(struct wl_listener *l, void *data) {
    struct wlr_seat_pointer_request_set_cursor_event *ev = data;
    if (L.seat->pointer_state.focused_client == ev->seat_client) wlr_cursor_set_surface(L.cursor, ev->surface, ev->hotspot_x, ev->hotspot_y);
}
static void request_selection(struct wl_listener *l, void *data) {
    struct wlr_seat_request_set_selection_event *ev = data;
    wlr_seat_set_selection(L.seat, ev->source, ev->serial);
}

/* ------------------------------------------------------------------ start */
/* pointer_init(): create the cursor, tie it to the screen layout, load the standard cursor theme at 24 pixels,
 * and hook up every pointer event and the two program requests above. */
void pointer_init(void) {
    L.cursor = wlr_cursor_create();
    wlr_cursor_attach_output_layout(L.cursor, L.layout);
    L.cursor_mgr = wlr_xcursor_manager_create(NULL, 24);
    L.cursor_motion.notify = cursor_motion; wl_signal_add(&L.cursor->events.motion, &L.cursor_motion);
    L.cursor_motion_abs.notify = cursor_motion_abs; wl_signal_add(&L.cursor->events.motion_absolute, &L.cursor_motion_abs);
    L.cursor_button.notify = cursor_button; wl_signal_add(&L.cursor->events.button, &L.cursor_button);
    L.cursor_axis.notify = cursor_axis; wl_signal_add(&L.cursor->events.axis, &L.cursor_axis);
    L.cursor_frame.notify = cursor_frame; wl_signal_add(&L.cursor->events.frame, &L.cursor_frame);
    L.request_cursor.notify = request_cursor; wl_signal_add(&L.seat->events.request_set_cursor, &L.request_cursor);
    L.request_selection.notify = request_selection; wl_signal_add(&L.seat->events.request_set_selection, &L.request_selection);
}
