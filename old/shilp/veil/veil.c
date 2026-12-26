/*
 * shilp-veil: the living scene of Shilp's login/lock screen (and, later, wallpaper).
 *
 * A near-black void with pale motes of mist drifting at different depths.
 * Every so often most of the motes GATHER into a sigil, hold it while faint
 * tracker lines join them, then MELT back into mist. A thin scan line sweeps
 * down now and then, brightening the motes it passes.
 *
 * Light by design: plain Xlib, no GPU needed, ~30 frames per second.
 *
 * Where it draws:
 *   - inside xsecurelock: the window in $XSCREENSAVER_WINDOW
 *   - shilp-veil --root : on the desktop background
 *   - shilp-veil        : its own full-screen window (for trying it out)
 * Options: --particles N (default 3000), --fps N (default 30), --seed N,
 *          --negative (ink motes on pale paper instead of light on the void),
 *          --colors VOID,LIGHT (two #rrggbb colours: background and brightest mote),
 *          --speed P, --bright P (percent, 100 = normal), --cycle S (seconds from
 *          one sigil to the next, default 29), --no-sigil, --no-scan
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LEVELS 12
#define MAXP 6000

typedef struct {
  float x, y, z;        /* z = depth 0.3 (far) .. 1.0 (near) */
  float vx, vy;
  float base, phase, tw; /* brightness, twinkle phase and speed */
  float trail;          /* glow left by the scan line */
  float tx, ty;         /* sigil target */
  int gatherer;         /* 1 = joins the sigil */
} Mote;

static volatile sig_atomic_t running = 1;
static void on_signal(int s) { (void)s; running = 0; }

static unsigned long long rng = 88172645463325252ULL;
static float frand(void) {
  rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
  return (float)(rng >> 11) / (float)(1ULL << 53);
}

static double now(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec / 1e9;
}

static float smooth(float a) { if (a < 0) a = 0; if (a > 1) a = 1; return a * a * (3 - 2 * a); }

/* The sigil: an outer ring, an eclipsed inner crescent, seven spokes, a core. */
static void sigil_point(int i, int n, float cx, float cy, float R, float *px, float *py) {
  float u = (float)i / (float)n;
  float a, r;
  if (u < 0.38f) {                         /* outer ring */
    a = u / 0.38f * 6.2831853f; r = R;
  } else if (u < 0.62f) {                  /* crescent: 250 degrees of the inner ring */
    a = 2.2f + (u - 0.38f) / 0.24f * 4.36f; r = R * 0.6f;
  } else if (u < 0.94f) {                  /* seven spokes between the rings */
    float k = (u - 0.62f) / 0.32f * 7.0f; int s = (int)k; float f = k - s;
    a = -1.5708f + s * 6.2831853f / 7.0f; r = R * (0.68f + 0.32f * f);
  } else {                                  /* small core */
    a = frand() * 6.2831853f; r = R * 0.12f * frand();
  }
  *px = cx + cosf(a) * r;
  *py = cy + sinf(a) * r;
}

int main(int argc, char **argv) {
  int nparticles = 3000, fps = 30, use_root = 0, negative = 0, sigil_on = 1, scan_on = 1;
  float speed = 1.0f, bright = 1.0f, cycle = 29.0f;
  const char *colors = NULL;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--root")) use_root = 1;
    else if (!strcmp(argv[i], "--negative")) negative = 1;
    else if (!strcmp(argv[i], "--particles") && i + 1 < argc) nparticles = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--fps") && i + 1 < argc) fps = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--seed") && i + 1 < argc) rng = strtoull(argv[++i], NULL, 10) | 1;
    else if (!strcmp(argv[i], "--colors") && i + 1 < argc) colors = argv[++i];
    else if (!strcmp(argv[i], "--speed") && i + 1 < argc) speed = atoi(argv[++i]) / 100.0f;
    else if (!strcmp(argv[i], "--bright") && i + 1 < argc) bright = atoi(argv[++i]) / 100.0f;
    else if (!strcmp(argv[i], "--cycle") && i + 1 < argc) cycle = (float)atoi(argv[++i]);
    else if (!strcmp(argv[i], "--no-sigil")) sigil_on = 0;
    else if (!strcmp(argv[i], "--no-scan")) scan_on = 0;
  }
  if (nparticles < 100) nparticles = 100;
  if (nparticles > MAXP) nparticles = MAXP;
  if (fps < 5) fps = 5;
  if (fps > 60) fps = 60;
  if (speed < 0.2f) speed = 0.2f;
  if (speed > 3.0f) speed = 3.0f;
  if (bright < 0.3f) bright = 0.3f;
  if (bright > 2.0f) bright = 2.0f;
  if (cycle < 15) cycle = 15;
  if (cycle > 120) cycle = 120;
  if (rng == 88172645463325252ULL) rng ^= (unsigned long long)time(NULL) * 2654435761ULL;

  signal(SIGTERM, on_signal);
  signal(SIGINT, on_signal);

  Display *d = XOpenDisplay(NULL);
  if (!d) { fprintf(stderr, "shilp-veil: cannot open display\n"); return 1; }
  int scr = DefaultScreen(d);
  Window win;
  const char *sw = getenv("XSCREENSAVER_WINDOW");
  if (sw && *sw) {
    win = (Window)strtoul(sw, NULL, 0);
  } else if (use_root) {
    win = RootWindow(d, scr);
  } else {
    win = XCreateSimpleWindow(d, RootWindow(d, scr), 0, 0,
                              DisplayWidth(d, scr), DisplayHeight(d, scr), 0, 0, 0);
    XStoreName(d, win, "shilp-veil");
    XSelectInput(d, win, KeyPressMask);
    XMapRaised(d, win);
  }

  /* Colours: Shadow = from the void (#050506) to a pale, cold silver (#d8dce8);
     Negative = from pale paper (#eceae4) to ink (#0b0b0d). */
  float c0[3] = { 0x05, 0x05, 0x06 }, c1[3] = { 0xd8, 0xdc, 0xe8 };
  if (negative) {
    c0[0] = 0xec; c0[1] = 0xea; c0[2] = 0xe4;
    c1[0] = 0x0b; c1[1] = 0x0b; c1[2] = 0x0d;
  }
  if (colors) {                    /* --colors #void,#light */
    unsigned a[3], b[3];
    if (sscanf(colors, "#%02x%02x%02x,#%02x%02x%02x", &a[0], &a[1], &a[2], &b[0], &b[1], &b[2]) == 6)
      for (int k = 0; k < 3; k++) { c0[k] = (float)a[k]; c1[k] = (float)b[k]; }
  }
  Colormap cm = DefaultColormap(d, scr);
  GC gc[LEVELS];
  unsigned long bgpix = 0;
  for (int l = 0; l < LEVELS; l++) {
    float f = powf((float)l / (LEVELS - 1), 1.15f);
    XColor c;
    c.red   = (unsigned short)((c0[0] + f * (c1[0] - c0[0])) * 257);
    c.green = (unsigned short)((c0[1] + f * (c1[1] - c0[1])) * 257);
    c.blue  = (unsigned short)((c0[2] + f * (c1[2] - c0[2])) * 257);
    c.flags = DoRed | DoGreen | DoBlue;
    XAllocColor(d, cm, &c);
    gc[l] = XCreateGC(d, win, 0, NULL);
    XSetForeground(d, gc[l], c.pixel);
    if (l == 0) bgpix = c.pixel;
  }

  XWindowAttributes wa;
  XGetWindowAttributes(d, win, &wa);
  int W = wa.width, H = wa.height;
  Pixmap buf = XCreatePixmap(d, win, W, H, DefaultDepth(d, scr));

  static Mote m[MAXP];
  for (int i = 0; i < nparticles; i++) {
    m[i].x = frand() * W; m[i].y = frand() * H;
    m[i].z = 0.3f + 0.7f * frand() * frand();
    m[i].vx = m[i].vy = 0;
    m[i].base = 0.22f + 0.42f * frand();
    m[i].phase = frand() * 6.2831853f;
    m[i].tw = 0.3f + 1.2f * frand();
    m[i].trail = 0;
    m[i].gatherer = frand() < 0.58f;
  }
  int ngather = 0;
  for (int i = 0; i < nparticles; i++) if (m[i].gatherer) ngather++;

  static XPoint pts[LEVELS][MAXP];
  static XRectangle rects[LEVELS][MAXP];
  static XSegment segs[MAXP];
  int npts[LEVELS], nrect[LEVELS];

  /* The cycle, in seconds: drift, gather, hold, melt. */
  const float T_GATHER = 5, T_HOLD = 6, T_MELT = 4, T_DRIFT = cycle - 15;
  const float CYCLE = T_DRIFT + T_GATHER + T_HOLD + T_MELT;
  const float SCAN_EVERY = 11, SCAN_TIME = 3.5f;

  double t0 = now(), frame = 1.0 / fps;
  int tick = 0;
  float last_cycle_start = -1;

  while (running) {
    double tf = now();
    float t = (float)(tf - t0);

    while (XPending(d)) {               /* own window: any key closes it */
      XEvent ev; XNextEvent(d, &ev);
      if (ev.type == KeyPress && !sw && !use_root) running = 0;
    }
    if (++tick % 30 == 0) {             /* follow screen size changes */
      XGetWindowAttributes(d, win, &wa);
      if (wa.width != W || wa.height != H) {
        W = wa.width; H = wa.height;
        XFreePixmap(d, buf);
        buf = XCreatePixmap(d, win, W, H, DefaultDepth(d, scr));
      }
    }

    float ct = fmodf(t, CYCLE);
    float cycle_start = t - ct;
    if (cycle_start != last_cycle_start) {   /* new sigil place and size each cycle */
      last_cycle_start = cycle_start;
      float R = (W < H ? W : H) * (0.18f + 0.06f * frand());
      float cx = W * (0.35f + 0.3f * frand()), cy = H * (0.38f + 0.24f * frand());
      int k = 0;
      for (int i = 0; i < nparticles; i++) if (m[i].gatherer) {
        sigil_point(k++, ngather, cx, cy, R, &m[i].tx, &m[i].ty);
        m[i].tx += (frand() - 0.5f) * 3.0f;
        m[i].ty += (frand() - 0.5f) * 3.0f;
      }
    }
    /* pull = how strongly gatherers are drawn to the sigil (0..1) */
    float pull = 0, hold = 0, melt = 0;
    if (!sigil_on) pull = 0;
    else if (ct < T_DRIFT) pull = 0;
    else if (ct < T_DRIFT + T_GATHER) pull = smooth((ct - T_DRIFT) / T_GATHER);
    else if (ct < T_DRIFT + T_GATHER + T_HOLD) { pull = 1; hold = smooth((ct - T_DRIFT - T_GATHER) / 1.5f); }
    else { melt = (ct - T_DRIFT - T_GATHER - T_HOLD) / T_MELT; pull = 1 - smooth(melt * 1.6f); }

    float st = fmodf(t, SCAN_EVERY);
    float scan_y = scan_on && st < SCAN_TIME ? (st / SCAN_TIME) * (H + 60) - 30 : -1000;

    memset(npts, 0, sizeof npts);
    memset(nrect, 0, sizeof nrect);
    int nseg = 0;
    float prevx = 0, prevy = 0; int have_prev = 0;

    for (int i = 0; i < nparticles; i++) {
      Mote *p = &m[i];
      /* drift: a slow flowing field, faster for near motes (parallax) */
      float fx = sinf(p->y * 0.0042f + t * 0.13f + p->phase * 0.2f) * 0.35f + 0.08f;
      float fy = cosf(p->x * 0.0031f - t * 0.11f) * 0.28f - 0.10f;
      float sp = (0.4f + p->z) * speed;
      if (p->gatherer && pull > 0) {
        float dx = p->tx - p->x, dy = p->ty - p->y;
        p->vx += dx * 0.012f * pull; p->vy += dy * 0.012f * pull;
        p->vx *= 0.86f; p->vy *= 0.86f;
        fx *= (1 - pull); fy *= (1 - pull);
      } else {
        p->vx *= 0.96f; p->vy *= 0.96f;
      }
      if (melt > 0 && melt < 0.08f && p->gatherer) {   /* release: a soft outward push */
        p->vx += (frand() - 0.5f) * 4.0f; p->vy += (frand() - 0.5f) * 4.0f - 0.6f;
      }
      p->x += fx * sp + p->vx;
      p->y += fy * sp + p->vy;
      if (p->x < -5) p->x += W + 10; else if (p->x > W + 5) p->x -= W + 10;
      if (p->y < -5) p->y += H + 10; else if (p->y > H + 5) p->y -= H + 10;

      float b = p->base * (0.55f + 0.45f * p->z) + 0.12f * sinf(p->phase + t * p->tw);
      if (p->gatherer) b += 0.30f * pull + 0.15f * hold * (0.5f + 0.5f * sinf(t * 3 + p->phase));
      float dy = fabsf(p->y - scan_y);
      if (dy < 28) { float s = 1 - dy / 28; if (s * 0.9f > p->trail) p->trail = s * 0.9f; }
      p->trail *= 0.95f;
      b += p->trail;
      b *= bright;
      if (b < 0) b = 0;
      if (b > 1) b = 1;
      int l = 1 + (int)(b * (LEVELS - 2) + 0.5f);
      if (l >= LEVELS) l = LEVELS - 1;
      short X = (short)p->x, Y = (short)p->y;
      if (p->z > 0.8f || b > 0.75f) {
        XRectangle *r = &rects[l][nrect[l]++]; r->x = X; r->y = Y; r->width = 2; r->height = 2;
      } else {
        XPoint *q = &pts[l][npts[l]++]; q->x = X; q->y = Y;
      }
      /* tracker lines between neighbouring sigil motes while the sigil holds */
      if (p->gatherer && hold > 0.2f) {
        if (have_prev) {
          float ddx = p->x - prevx, ddy = p->y - prevy;
          if (ddx * ddx + ddy * ddy < 34 * 34 && (i % 2 == 0)) {
            XSegment *s = &segs[nseg++];
            s->x1 = (short)prevx; s->y1 = (short)prevy; s->x2 = X; s->y2 = Y;
          }
        }
        prevx = p->x; prevy = p->y; have_prev = 1;
      }
    }

    XFillRectangle(d, buf, gc[0], 0, 0, W, H);
    if (nseg) XDrawSegments(d, buf, gc[hold > 0.6f ? 6 : 4], segs, nseg);
    if (scan_y > -30 && scan_y < H + 30)
      XDrawLine(d, buf, gc[2], 0, (int)scan_y, W, (int)scan_y);
    for (int l = 1; l < LEVELS; l++) {
      if (npts[l]) XDrawPoints(d, buf, gc[l], pts[l], npts[l], CoordModeOrigin);
      if (nrect[l]) XFillRectangles(d, buf, gc[l], rects[l], nrect[l]);
    }
    if (use_root) {                     /* desktop: the frame becomes the background */
      XSetWindowBackgroundPixmap(d, win, buf);
      XClearWindow(d, win);
    } else {
      XCopyArea(d, buf, win, gc[0], 0, 0, W, H, 0, 0);
    }
    XFlush(d);

    double el = now() - tf;
    if (el < frame) {
      double s = frame - el;
      struct timespec ts = { (time_t)s, (long)((s - (time_t)s) * 1e9) };
      nanosleep(&ts, NULL);
    }
  }
  (void)bgpix;
  XCloseDisplay(d);
  return 0;
}
