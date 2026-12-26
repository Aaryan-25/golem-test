/* keys.c: keyboards, and the keys in lantern.conf that work from anywhere:
 *   keys
 *     bind  Super          menu        a tap of the Windows key alone
 *     bind  Super+i        flip        turn the paper over (lantern-menu's yin-yang)
 *     bind  Super+q        close       close the program in front
 *     bind  Ctrl+Alt+t     foot        anything else is a command to run
 * lantern's own words: menu, settings [TAB [/ PAGE]], power, guides, continue, alert TEXT, flip, close, hide, quit.
 * Keys with Super, Ctrl or Alt (and media keys) work even over the menu; plain keys only when it's down.
 * Ctrl+Alt+F1..F12 change the text screen. */
/* HOW THIS FILE FITS: main.c calls keys_init() (listen for new keyboards/mice) and load_conf() hands the
 * "keys" section here (keys_load). Every key press on every keyboard arrives in keyboard_key(), which decides:
 * is it one of Lantern's shortcuts (then do it here, via do_cmd), or does it go to the window that has the keyboard?
 * Words: a "keysym" is the meaning of a key after the layout (e.g. "q" or "Q"); a "keycode" is the physical key.
 * "Modifiers" are Shift, Ctrl, Alt, Super (the Windows key) and also lock keys like Caps Lock / Num Lock. */
#include "lantern.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wlr/backend/libinput.h>

/* ------------------------------------------------------------------ lantern.conf's keys */
/* Super+Ctrl+x into modifiers and a key (Super alone: a tap of the Windows key) */
/* parse_combo(): turns "Super+Ctrl+x" into a set of modifier flags plus the key "x".
 * Every part except the last must be a modifier name (otherwise the binding is refused).
 * "Super" on its own means "a tap of the Windows key alone" (tap_super). */
static bool parse_combo(const char *combo, struct bind *b) {
    char buf[128]; snprintf(buf, sizeof buf, "%s", combo);
    b->mods = 0; b->sym = XKB_KEY_NoSymbol; b->tap_super = false;
    char *save = NULL, *last = NULL;
    for (char *t = strtok_r(buf, "+", &save); t; t = strtok_r(NULL, "+", &save)) {
        if (last) {
            if (!strcasecmp(last, "super") || !strcasecmp(last, "win") || !strcasecmp(last, "logo")) b->mods |= WLR_MODIFIER_LOGO;
            else if (!strcasecmp(last, "ctrl") || !strcasecmp(last, "control")) b->mods |= WLR_MODIFIER_CTRL;
            else if (!strcasecmp(last, "alt")) b->mods |= WLR_MODIFIER_ALT;
            else if (!strcasecmp(last, "shift")) b->mods |= WLR_MODIFIER_SHIFT;
            else return false;
        }
        last = t;
    }
    if (!last) return false;
    if (!b->mods && (!strcasecmp(last, "super") || !strcasecmp(last, "win"))) { b->tap_super = true; return true; }
    b->sym = xkb_keysym_from_name(last, XKB_KEYSYM_CASE_INSENSITIVE);
    return b->sym != XKB_KEY_NoSymbol;
}

/* the keys section, ready to match */
/* keys_load(): rebuild the list of bindings from lantern.conf (unknown key names are logged and skipped). */
void keys_load(Conf *c) {
    free(L.binds); L.binds = NULL; L.nbinds = 0;
    for (int i = 0; i < c->nbinds; i++) {
        struct bind b;
        if (!parse_combo(c->binds[i].combo, &b)) { wlr_log(WLR_ERROR, "lantern.conf: unknown keys %s", c->binds[i].combo); continue; }
        snprintf(b.cmd, sizeof b.cmd, "%s", c->binds[i].cmd);
        L.binds = realloc(L.binds, sizeof *L.binds * (L.nbinds + 1));
        L.binds[L.nbinds++] = b;
    }
}

/* do_cmd(): what a key's WHAT means, in this order:
 *   menu -> call the menu up;  power/settings/guides/continue/alert/(old names) -> tell lantern-menu and bring it up
 *   flip -> tell lantern-menu to turn the paper over (the menu doesn't need to come up)
 *   close -> ask the program in front to close;  hide -> tell the menu to hide;  quit -> leave Lantern
 *   anything else -> run it as a command (e.g. a terminal) */
void do_cmd(const char *cmd) {
    if (!strcmp(cmd, "menu")) menu_call("show");
    else if (!strcmp(cmd, "power") || !strncmp(cmd, "settings", 8) || !strncmp(cmd, "guides", 6) || !strcmp(cmd, "continue")
             || !strcmp(cmd, "slumber") || !strncmp(cmd, "fate", 4) || !strncmp(cmd, "info", 4)
             || !strncmp(cmd, "alert", 5)) menu_call(cmd);
    else if (!strcmp(cmd, "flip")) tell_menu("flip");                    /* the paper turns over; nothing else moves */
    else if (!strcmp(cmd, "close")) { struct view *v = front_app(); if (v) wlr_xdg_toplevel_send_close(v->toplevel); }
    else if (!strcmp(cmd, "hide")) tell_menu("hide");
    else if (!strcmp(cmd, "quit")) wl_display_terminate(L.display);      /* leave Lantern */
    else run(cmd);
}

/* ------------------------------------------------------------------ a key pressed */
/* is MODS+SYM one of the keys? then do it */
/* handle_bind(): is this exact modifier set + key a binding? The key is also compared in lowercase,
 * so Super+Shift+q (which produces "Q") still matches a binding written with q.
 * Caps Lock and Num Lock are left out first, so a shortcut works whether they're on or off. */
static bool handle_bind(uint32_t mods, xkb_keysym_t sym) {
    mods &= ~(uint32_t) (WLR_MODIFIER_CAPS | WLR_MODIFIER_MOD2);   /* Caps Lock and Num Lock don't change a shortcut */
    xkb_keysym_t lower = xkb_keysym_to_lower(sym);
    for (int i = 0; i < L.nbinds; i++) {
        struct bind *b = &L.binds[i];
        if (!b->tap_super && b->mods == mods && (b->sym == sym || b->sym == lower)) { do_cmd(b->cmd); return true; }
    }
    return false;
}

/* keys whose press lantern kept (a shortcut): their release is kept too, so programs never see half a key */
/* kept: keys whose PRESS was used as a shortcut (up to 16 at once). Their RELEASE is swallowed too,
 * so a program never sees a key being let go that it never saw pressed.
 * was_kept(): is this key in the list? (forget = also remove it) */
static uint32_t kept[16]; static int nkept;
static bool was_kept(uint32_t code, bool forget) {
    for (int i = 0; i < nkept; i++) if (kept[i] == code) { if (forget) kept[i] = kept[--nkept]; return true; }
    return false;
}

/* every key: shortcuts first (some only when the menu is down), the rest to the program in front */
/* keyboard_key(): every key press or release. Order:
 * 1. tell the idle timers someone is here
 * 2. turn the physical key into its keysym(s) with the current layout, and read the modifiers
 * 3. on PRESS: a Super key only notes "Super is down alone"; any other key cancels that.
 *    Ctrl+Alt+F1..F12 switch to a text console. Shortcuts are tried if a strong modifier (Super/Ctrl/Alt) is held,
 *    or it's a media key (brightness, volume...), or the menu is down (plain-key shortcuts must not steal typing in the menu)
 * 4. on RELEASE of Super with nothing pressed in between: that's the "tap" -> do the tap_super bindings
 * 5. remember / swallow kept keys, and pass everything not handled to the focused window */
static void keyboard_key(struct wl_listener *l, void *data) {
    struct keyboard *k = wl_container_of(l, k, key);
    struct wlr_keyboard_key_event *ev = data;
    wlr_idle_notifier_v1_notify_activity(L.idle, L.seat);
    idle_poke();
    uint32_t keycode = ev->keycode + 8;
    const xkb_keysym_t *syms;
    int n = xkb_state_key_get_syms(k->wlr->xkb_state, keycode, &syms);
    uint32_t mods = wlr_keyboard_get_modifiers(k->wlr);
    bool handled = false;
    for (int i = 0; i < n; i++) {
        bool is_super = syms[i] == XKB_KEY_Super_L || syms[i] == XKB_KEY_Super_R;
        if (ev->state == WL_KEYBOARD_KEY_STATE_PRESSED) {
            if (is_super) { L.super_alone = true; continue; }
            L.super_alone = false;
            if (syms[i] >= XKB_KEY_XF86Switch_VT_1 && syms[i] <= XKB_KEY_XF86Switch_VT_12) {    /* another text screen */
                if (L.session) wlr_session_change_vt(L.session, syms[i] - XKB_KEY_XF86Switch_VT_1 + 1);
                handled = true; continue;
            }
            bool strong = mods & (WLR_MODIFIER_LOGO | WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT);
            bool media = syms[i] >= XKB_KEY_XF86MonBrightnessUp && syms[i] <= 0x1008FFFF;
            if (strong || media || !L.menu_up) handled |= handle_bind(mods, syms[i]);
        } else if (is_super && L.super_alone) {          /* the Windows key, tapped alone */
            L.super_alone = false;
            for (int b = 0; b < L.nbinds; b++) if (L.binds[b].tap_super) { do_cmd(L.binds[b].cmd); handled = true; }
        }
    }
    if (ev->state == WL_KEYBOARD_KEY_STATE_PRESSED) { if (handled && nkept < 16 && !was_kept(ev->keycode, false)) kept[nkept++] = ev->keycode; }
    else if (was_kept(ev->keycode, true)) handled = true;
    if (!handled) {
        wlr_seat_set_keyboard(L.seat, k->wlr);
        wlr_seat_keyboard_notify_key(L.seat, ev->time_msec, ev->keycode, ev->state);
    }
}

/* keyboard_modifiers(): Shift/Ctrl/... changed: pass the new state to the focused window. */
static void keyboard_modifiers(struct wl_listener *l, void *data) {
    struct keyboard *k = wl_container_of(l, k, modifiers);
    wlr_seat_set_keyboard(L.seat, k->wlr);
    wlr_seat_keyboard_notify_modifiers(L.seat, &k->wlr->modifiers);
}

/* ------------------------------------------------------------------ keyboards coming and going */
/* keyboard_destroy(): a keyboard was unplugged: unhook its listeners and forget it. */
static void keyboard_destroy(struct wl_listener *l, void *data) {
    struct keyboard *k = wl_container_of(l, k, destroy);
    wl_list_remove(&k->modifiers.link); wl_list_remove(&k->key.link); wl_list_remove(&k->destroy.link);
    wl_list_remove(&k->link);
    free(k);
}

/* KB gets the layout: the look's keyboard_layout, else $XKB_DEFAULT_LAYOUT, else us; two or more (us,ru) switch
   with Alt+Shift. A layout xkb doesn't know falls back to us. */
/* set_layout(): build a keymap for the layout (look setting, else $XKB_DEFAULT_LAYOUT, else xkb's default us).
 * With two or more layouts written like "us,ru", Alt+Shift switches between them.
 * If the name is unknown, fall back to "us" (so the keyboard always works). */
static void set_layout(struct wlr_keyboard *kb) {
    struct xkb_context *ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    struct xkb_rule_names names = { .layout = *L.kb_layout ? L.kb_layout : getenv("XKB_DEFAULT_LAYOUT"), .options = strchr(L.kb_layout, ',') ? "grp:alt_shift_toggle" : NULL };
    struct xkb_keymap *km = xkb_keymap_new_from_names(ctx, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (!km) { wlr_log(WLR_ERROR, "lantern: unknown keyboard layout %s", names.layout); struct xkb_rule_names us = { .layout = "us" }; km = xkb_keymap_new_from_names(ctx, &us, XKB_KEYMAP_COMPILE_NO_FLAGS); }
    if (km) wlr_keyboard_set_keymap(kb, km);
    xkb_keymap_unref(km); xkb_context_unref(ctx);
}

/* keyboards_relayout(): the layout setting changed: give every keyboard the new layout. */
void keyboards_relayout(void) {
    struct keyboard *k;
    wl_list_for_each(k, &L.keyboards, link) set_layout(k->wlr);
}

/* a keyboard: its layout (set_layout), repeat from $LANTERN_REPEAT_DELAY / _RATE */
/* new_keyboard(): a keyboard appeared: set its layout and key-repeat (30 a second after 300 ms, unless the
 * environment says otherwise), hook up its listeners, make it the seat's keyboard, and add it to the list. */
void new_keyboard(struct wlr_input_device *dev) {
    struct wlr_keyboard *wk = wlr_keyboard_from_input_device(dev);
    struct keyboard *k = calloc(1, sizeof *k);
    k->wlr = wk;
    set_layout(wk);
    const char *d = getenv("LANTERN_REPEAT_DELAY"), *r = getenv("LANTERN_REPEAT_RATE");
    wlr_keyboard_set_repeat_info(wk, r ? atoi(r) : 30, d ? atoi(d) : 300);
    k->modifiers.notify = keyboard_modifiers; wl_signal_add(&wk->events.modifiers, &k->modifiers);
    k->key.notify = keyboard_key; wl_signal_add(&wk->events.key, &k->key);
    k->destroy.notify = keyboard_destroy; wl_signal_add(&dev->events.destroy, &k->destroy);
    wlr_seat_set_keyboard(L.seat, wk);
    wl_list_insert(&L.keyboards, &k->link);
}

/* a new keyboard or mouse (or touchpad) */
/* new_input(): any new input device: keyboards and pointers go to their own setup. Then tell programs what the
 * seat can do (always a pointer; a keyboard once one exists). */
static void new_input(struct wl_listener *l, void *data) {
    struct wlr_input_device *dev = data;
    if (dev->type == WLR_INPUT_DEVICE_KEYBOARD) new_keyboard(dev);
    else if (dev->type == WLR_INPUT_DEVICE_POINTER) new_pointer(dev);
    uint32_t caps = WL_SEAT_CAPABILITY_POINTER;
    if (!wl_list_empty(&L.keyboards)) caps |= WL_SEAT_CAPABILITY_KEYBOARD;
    wlr_seat_set_capabilities(L.seat, caps);
}

/* keys_init(): ask wlroots to call new_input() for each device it finds (now and when plugged in later). */
void keys_init(void) {
    L.new_input.notify = new_input; wl_signal_add(&L.backend->events.new_input, &L.new_input);
}
