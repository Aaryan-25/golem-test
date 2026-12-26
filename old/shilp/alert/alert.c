/*
 * shilp-alert: the red alert. A full-screen crimson swarm with one message.
 * It takes the keyboard and only goes away when the dismiss key is pressed
 * enough times (default: Space, 3 times).
 *
 *   shilp-alert "Battery at 5%" [--key space] [--presses 3] [--sound 70]
 *
 * --sound V (0-100, 0 = silent): a low pulsing throb with a falling chime every
 * 1.2 s, played through aplay until the alert is dismissed.
 *
 * Plain Xlib + Xft; light enough for the Celeron.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xft/Xft.h>
#include <X11/keysym.h>
#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define N 2600
typedef struct { float x, y, a, r, s, b; } Mote;

static unsigned long long rng = 0x9E3779B97F4A7C15ULL;
static float frand(void) {
  rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
  return (float)(rng >> 11) / (float)(1ULL << 53);
}
static double now(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* ---- the alarm sound: made here as numbers, streamed to aplay ---- */
#define SR 22050
static int snd_fd = -1; static pid_t snd_pid = -1; static long snd_pos; static float snd_vol;
static double snd_t0;
static float alarm_sample(long i) {   /* also used by the Control Panel's preview (same formula) */
  float t = (float)i / SR, c = fmodf(t, 1.2f);
  float throb = (sinf(6.2832f * 110 * t) + 0.6f * sinf(6.2832f * 165 * t)) * (0.55f + 0.45f * sinf(6.2832f * 4 * t));
  float f = 880 - 220 * (c / 0.35f > 1 ? 1 : c / 0.35f);
  float chime = c < 0.6f ? sinf(6.2832f * f * t) * expf(-c * 7) : 0;
  return (throb * 0.35f + chime * 0.45f);
}
static void sound_start(int vol) {
  if (vol <= 0) return;
  int p[2]; if (pipe(p)) return;
  pid_t c = fork();
  if (c < 0) { close(p[0]); close(p[1]); return; }
  if (c == 0) {
    dup2(p[0], 0); close(p[0]); close(p[1]);
    int nul = open("/dev/null", O_WRONLY); if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); }
    execlp("aplay", "aplay", "-q", "-t", "raw", "-f", "S16_LE", "-r", "22050", "-c", "1", (char *)NULL);
    _exit(127);
  }
  close(p[0]);
  fcntl(p[1], F_SETFL, O_NONBLOCK);
  signal(SIGPIPE, SIG_IGN);
  snd_fd = p[1]; snd_pid = c; snd_vol = (vol > 100 ? 100 : vol) / 100.0f * 0.6f; snd_t0 = now();
}
static void sound_feed(void) {   /* keep aplay ~0.3 s ahead */
  if (snd_fd < 0) return;
  long want = (long)((now() - snd_t0 + 0.3) * SR);
  static int16_t b[4096];
  while (snd_pos < want) {
    int n = 0;
    for (; n < 4096 && snd_pos < want; n++, snd_pos++) {
      float fade = snd_pos < SR / 10 ? (float)snd_pos / (SR / 10) : 1;
      float v = alarm_sample(snd_pos) * snd_vol * fade;
      b[n] = (int16_t)((v > 1 ? 1 : v < -1 ? -1 : v) * 32000);
    }
    if (write(snd_fd, b, (size_t)n * 2) < 0) { snd_pos -= n; break; }   /* full: try next frame */
  }
}
static void sound_stop(void) {
  if (snd_fd >= 0) { close(snd_fd); snd_fd = -1; }
  if (snd_pid > 0) { kill(snd_pid, SIGTERM); waitpid(snd_pid, NULL, 0); snd_pid = -1; }
}

int main(int argc, char **argv) {
  const char *msg = "ALERT", *keyname = "space";
  int need = 3, vol = 0;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--key") && i + 1 < argc) keyname = argv[++i];
    else if (!strcmp(argv[i], "--presses") && i + 1 < argc) need = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--sound") && i + 1 < argc) vol = atoi(argv[++i]);
    else msg = argv[i];
  }
  if (need < 1) need = 1;
  if (need > 20) need = 20;
  rng ^= (unsigned long long)time(NULL);

  Display *d = XOpenDisplay(NULL);
  if (!d) { fprintf(stderr, "shilp-alert: no display\n"); return 1; }
  KeySym want = XStringToKeysym(keyname);
  if (want == NoSymbol) want = XK_space;
  int scr = DefaultScreen(d);
  int W = DisplayWidth(d, scr), H = DisplayHeight(d, scr);
  Visual *vis = DefaultVisual(d, scr);
  Colormap cm = DefaultColormap(d, scr);

  XSetWindowAttributes wa;
  wa.override_redirect = True;
  wa.background_pixel = BlackPixel(d, scr);
  Window win = XCreateWindow(d, RootWindow(d, scr), 0, 0, W, H, 0, CopyFromParent,
                             InputOutput, CopyFromParent, CWOverrideRedirect | CWBackPixel, &wa);
  XSelectInput(d, win, KeyPressMask | ExposureMask);
  XMapRaised(d, win);
  for (int i = 0; i < 100; i++) {   /* take the keyboard: nothing else gets keys until dismissed */
    if (XGrabKeyboard(d, win, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess) break;
    usleep(20000);
  }
  XGrabPointer(d, win, True, 0, GrabModeAsync, GrabModeAsync, win, None, CurrentTime);

  Pixmap buf = XCreatePixmap(d, win, W, H, DefaultDepth(d, scr));
  XftDraw *xd = XftDrawCreate(d, buf, vis, cm);
  XftFont *big = XftFontOpenName(d, scr, "Inter:size=30:weight=medium");
  XftFont *small = XftFontOpenName(d, scr, "Inter:size=13");
  XftColor cText, cDim;
  XftColorAllocName(d, vis, cm, "#f2dcdc", &cText);
  XftColorAllocName(d, vis, cm, "#9a6a6a", &cDim);

  GC gc[8];
  for (int l = 0; l < 8; l++) {           /* from the void to a deep ember red */
    float f = (float)l / 7;
    XColor c;
    c.red = (unsigned short)((0x12 + f * (0xff - 0x12)) * 257);
    c.green = (unsigned short)((0x02 + f * (0x4a - 0x02)) * 257);
    c.blue = (unsigned short)((0x04 + f * (0x48 - 0x04)) * 257);
    c.flags = DoRed | DoGreen | DoBlue;
    XAllocColor(d, cm, &c);
    gc[l] = XCreateGC(d, win, 0, NULL);
    XSetForeground(d, gc[l], c.pixel);
  }

  static Mote m[N];
  float cx = W / 2.0f, cy = H / 2.0f, R = (W > H ? W : H) * 0.75f;
  for (int i = 0; i < N; i++) {           /* motes start at the edges and swarm inward */
    m[i].a = frand() * 6.2831853f; m[i].r = R * (0.8f + 0.4f * frand());
    m[i].s = 0.3f + 0.9f * frand(); m[i].b = frand();
    m[i].x = cx + cosf(m[i].a) * m[i].r; m[i].y = cy + sinf(m[i].a) * m[i].r;
  }
  static XRectangle pts[8][N];
  int np[8];

  int got = 0;
  double t0 = now();
  sound_start(vol);
  while (got < need) {
    sound_feed();
    while (XPending(d)) {
      XEvent ev; XNextEvent(d, &ev);
      if (ev.type == KeyPress && XLookupKeysym(&ev.xkey, 0) == want) got++;
    }
    float t = (float)(now() - t0);
    float settle = t < 1.2f ? t / 1.2f : 1.0f;          /* the flood: fast at first, then orbiting */
    float ring = (W < H ? W : H) * (0.26f + 0.04f * sinf(t * 1.3f)) * (1.0f + 0.35f * got);
    memset(np, 0, sizeof np);
    for (int i = 0; i < N; i++) {
      Mote *p = &m[i];
      float target = ring * (0.75f + 0.6f * p->b);
      p->r += (target - p->r) * (0.03f + 0.05f * settle);
      p->a += 0.004f * p->s * (1.0f + 2.0f * (1.0f - settle));
      p->x = cx + cosf(p->a) * p->r * 1.35f;
      p->y = cy + sinf(p->a) * p->r * 0.8f;
      int l = 2 + (int)(p->b * 4 + 1.5f * (0.5f + 0.5f * sinf(t * 4 + p->a * 3)));
      if (l > 7) l = 7;
      XRectangle *q = &pts[l][np[l]++]; q->x = (short)p->x; q->y = (short)p->y;
      q->width = q->height = (unsigned short)(p->b > 0.55f ? 3 : 2);
    }
    XFillRectangle(d, buf, gc[0], 0, 0, W, H);
    for (int l = 1; l < 8; l++) if (np[l]) XFillRectangles(d, buf, gc[l], pts[l], np[l]);

    XGlyphInfo gi;
    if (big) {
      XftTextExtentsUtf8(d, big, (const FcChar8 *)msg, strlen(msg), &gi);
      XftDrawStringUtf8(xd, &cText, big, (W - gi.xOff) / 2, H / 2, (const FcChar8 *)msg, strlen(msg));
    }
    if (small) {
      char hint[128], dots[64] = "";
      for (int i = 0; i < need && i < 20; i++) strcat(dots, i < got ? "\xe2\x97\x8f " : "\xe2\x97\x8b ");
      snprintf(hint, sizeof hint, "press %s %d times   %s", keyname, need, dots);
      for (char *c = hint; *c && (unsigned char)*c < 0x80; c++) if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 32);
      XftTextExtentsUtf8(d, small, (const FcChar8 *)hint, strlen(hint), &gi);
      XftDrawStringUtf8(xd, &cDim, small, (W - gi.xOff) / 2, H / 2 + 54, (const FcChar8 *)hint, strlen(hint));
    }
    XCopyArea(d, buf, win, gc[0], 0, 0, W, H, 0, 0);
    XFlush(d);
    usleep(33000);
  }
  sound_stop();
  XUngrabKeyboard(d, CurrentTime);
  XUngrabPointer(d, CurrentTime);
  XCloseDisplay(d);
  return 0;
}
