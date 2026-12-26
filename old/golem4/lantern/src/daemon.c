/* daemon.c: staying in the background, and being told what to do.
 *   lantern-menu --daemon          start hidden and stay running (log-in starts it; see `Start with my computer`)
 *   lantern-menu                   if one is running, it just shows; otherwise it starts as a normal program
 *   lantern-menu fate DEVICE        the same, opening there
 *   lantern-menu --send WORDS      tell the running one: show | slumber | fate [TAB [/ PAGE]] | info | alert TEXT
 *                                  | reload | hide | quit
 * They talk through a small socket file, lantern-menu.sock, in runtime_dir() ($XDG_RUNTIME_DIR, or a private
 * /tmp/lantern-UID).
 * On the Lantern desktop (lantern, compositor/), the desktop decides when the menu's window shows: the menu asks it
 * (raise, hide) through lantern.sock, and CONTINUE's list comes from it too. */
/* HOW THIS FILE FITS: main.c calls daemon_send() first (is another copy running? then hand it our words and stop),
 * and daemon_listen() once the window is open. Words that arrive are queued by commands.c's post_command()
 * and done by effects.c's effect() on the next frame. menu.c and keys.c use ask_lantern() to talk to the desktop.
 * A "socket" here is a special file two programs on the same computer use to send each other text. */
#include "state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

/* ------------------------------------------------------------------ the socket files */
/* NAME in the private runtime folder; false when there's no safe one */
/* sock_path(): the full path of socket NAME in the private runtime folder (conf.c's runtime_dir()).
 * If there's no safe folder, false: then we simply don't talk to other copies (safer than a shared /tmp). */
static bool sock_path(struct sockaddr_un *a, const char *name) {
    const char *dir = runtime_dir();
    if (!dir) return false;                                   /* no safe place for it */
    memset(a, 0, sizeof *a); a->sun_family = AF_UNIX;
    snprintf(a->sun_path, sizeof a->sun_path, "%s/%s", dir, name);
    return true;
}

/* ------------------------------------------------------------------ talking to a lantern-menu that's already running */
/* hand WORDS to the running one; false if none is running */
/* daemon_send(): connect to lantern-menu.sock; if that works, someone is listening, so send the words.
 * If nothing is listening, connect fails and we return false (= no copy running). */
bool daemon_send(const char *words) {
    struct sockaddr_un a; if (!sock_path(&a, "lantern-menu.sock")) return false;
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) return false;
    if (connect(s, (struct sockaddr *) &a, sizeof a) < 0) { close(s); return false; }
    ssize_t w = write(s, words, strlen(words)); (void) w;
    close(s);
    return true;
}

/* the listening thread: each message becomes words for the next frame */
/* listen_main(): runs in its own thread forever: wait for a connection, read one message (up to 1023 letters),
 * keep only its first line, and queue it for the main loop. It never touches the screen itself. */
static void *listen_main(void *arg) {
    int s = *(int *) arg; free(arg);
    for (;;) {
        int c = accept(s, NULL, NULL); if (c < 0) continue;
        char buf[1024] = { 0 }; ssize_t n = read(c, buf, sizeof buf - 1); close(c);
        if (n > 0) { buf[n] = 0; buf[strcspn(buf, "\n")] = 0; post_command(strdup(buf)); }
    }
    return NULL;
}

/* listen for WORDS from others (each becomes a command() on the next frame) */
/* daemon_listen(): remove any stale socket file left by a crash, make a new one, allow only our own user (0600),
 * and start the listening thread. */
bool daemon_listen(void) {
    struct sockaddr_un a; if (!sock_path(&a, "lantern-menu.sock")) return false;
    unlink(a.sun_path);
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0 || bind(s, (struct sockaddr *) &a, sizeof a) < 0 || listen(s, 8) < 0) { if (s >= 0) close(s); return false; }
    chmod(a.sun_path, 0600);
    int *arg = malloc(sizeof *arg); *arg = s;
    pthread_t t; pthread_create(&t, NULL, listen_main, arg); pthread_detach(t);
    return true;
}

/* ------------------------------------------------------------------ the Lantern desktop */
/* under_lantern(): the Lantern desktop sets LANTERN_COMPOSITOR for the programs it starts. */
bool under_lantern(void) { const char *e = getenv("LANTERN_COMPOSITOR"); return e && *e; }

/* ask the Lantern desktop (lantern.sock); its answer, or NULL when it isn't there */
/* ask_lantern(): send WORDS to the desktop's socket, say "I'm done writing" (shutdown), then read its whole
 * answer (up to 8191 letters). The caller must free the answer. NULL if the desktop isn't there. */
char *ask_lantern(const char *words) {
    struct sockaddr_un a; if (!sock_path(&a, "lantern.sock")) return NULL;
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) return NULL;
    if (connect(s, (struct sockaddr *) &a, sizeof a) < 0) { close(s); return NULL; }
    ssize_t w = write(s, words, strlen(words)); (void) w;
    shutdown(s, SHUT_WR);
    char *buf = calloc(1, 8192); size_t len = 0; ssize_t n;
    while (len < 8191 && (n = read(s, buf + len, 8191 - len)) > 0) len += n;
    close(s);
    return buf;
}

/* ------------------------------------------------------------------ the window: show, hide, done */
/* bring the menu up (asks the desktop on Lantern) */
/* window_show(): on the Lantern desktop, ask the desktop to raise the menu; elsewhere, show and raise the window ourselves.
 * The "show" event fires only if it was hidden before. */
void window_show(void) {
    if (!S.shown) event("show");
    if (under_lantern()) { S.shown = true; free(ask_lantern("raise")); S.dirty = true; return; }
    if (!S.shown) { SDL_ShowWindow(S.win); S.shown = true; }
    SDL_RaiseWindow(S.win);
    S.dirty = true;
}

/* put it away (the desktop hides it on Lantern) */
/* window_hide(): the same idea, the other way round ("hide" event only if it was shown). */
void window_hide(void) {
    if (S.shown) event("hide");
    if (under_lantern()) { S.shown = false; free(ask_lantern("hide")); return; }   /* the desktop hides it */
    if (S.shown) { SDL_HideWindow(S.win); S.shown = false; }
}

/* after the words have scattered: in the background, hide; otherwise, close */
/* window_done(): after leaving: running in the background -> just hide; otherwise -> stop the program. */
void window_done(void) {
    if (S.daemon) window_hide(); else S.quit = true;
}
