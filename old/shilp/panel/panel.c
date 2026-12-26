/*
 * shilp-control: the graphical Control Panel. A full-screen pause menu over the
 * drifting veil. Keyboard only.
 *
 *   ZONES    every app's zone and limits          RUNNING  apps running now (close them)
 *   STATUS   battery, Wi-Fi, RAM, pendrive, CPU, heat (a game HUD)
 *   KEYS     what every key does                  ALERT    when the red alert appears
 *   LOOK     colours, palettes, veil, wallpaper, lock screen, effects, fonts, focus line
 *   TRUTH    the truth log: filters, search, a day, live
 *   SERVICES what runs in the background; start/stop after your password
 *
 * It only draws. Every read and change goes through shilp-panel-ctl, with the same rules
 * the text panels use. Changes wait until you press A and type your password. LOOK
 * changes show in the panel at once (a preview); the rest of Shilp follows after Apply.
 *
 * Game effects (each can be turned off on the LOOK page): pages dissolve into motes that
 * gather into the next page, a sigil drifts behind every page, zone icons, soft sounds.
 *
 *   shilp-control [--tab status|zones|running|keys|alert|look|truth|services] [--negative] [--ctl PATH]
 *
 * Plain Xlib + Xft, ~20 frames per second; light enough for the Celeron.
 */
#define _GNU_SOURCE   /* strcasestr */
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/Xft/Xft.h>
#include <X11/keysym.h>
#include <X11/XF86keysym.h>
#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAXI 160
#define NM 900       /* motes behind the menu */
#define NS 520       /* motes of the sigil */
#define NK 700       /* sparks of a page change */
#define LV 10

/* ====================================================================== helpers */
static unsigned long long rng = 0x2545F4914F6CDD1DULL;
static float frand(void) {
  rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
  return (float)(rng >> 11) / (float)(1ULL << 53);
}
static double now(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec / 1e9;
}
static void cpy(char *d, const char *s, size_t n) {   /* copy, always ends the string */
  size_t i = 0; if (s) for (; i + 1 < n && s[i]; i++) d[i] = s[i];
  if (n) d[i] = 0;
}
static void upper(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float smooth(float a) { a = clampf(a, 0, 1); return a * a * (3 - 2 * a); }
static float lerp(float a, float b, float k) { return a + (b - a) * k; }

/* ====================================================================== talking to shilp-panel-ctl */
static const char *CTL = "shilp-panel-ctl";
static char out[65536];

/* run ctl with args (NULL-terminated); input goes to its stdin; output lands in `out` */
static int ctl(const char *input, ...) {
  const char *argv[12]; int n = 0; argv[n++] = CTL;
  va_list ap; va_start(ap, input);
  const char *a;
  while (n < 11 && (a = va_arg(ap, const char *))) argv[n++] = a;
  va_end(ap); argv[n] = NULL;
  int pin[2], pout[2];
  out[0] = 0;
  if (pipe(pin)) return -1;
  if (pipe(pout)) { close(pin[0]); close(pin[1]); return -1; }
  pid_t p = fork();
  if (p < 0) return -1;
  if (p == 0) {
    dup2(pin[0], 0); dup2(pout[1], 1);
    close(pin[0]); close(pin[1]); close(pout[0]); close(pout[1]);
    execvp(CTL, (char *const *)argv);
    _exit(127);
  }
  close(pin[0]); close(pout[1]);
  if (input) { ssize_t w = write(pin[1], input, strlen(input)); (void)w; }
  close(pin[1]);
  size_t got = 0; ssize_t r;
  while ((r = read(pout[0], out + got, sizeof out - 1 - got)) > 0) got += (size_t)r;
  out[got] = 0; close(pout[0]);
  int st; if (waitpid(p, &st, 0) < 0) return -1;
  return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

static int fields(char *line, char **f, int n) {   /* split by tabs */
  int k = 0; f[k++] = line;
  for (char *c = line; *c && k < n; c++) if (*c == '\t') { *c = 0; f[k++] = c + 1; }
  return k;
}

/* ====================================================================== data */
typedef struct { char name[64], zone[12], ram[12], cpu[8], net[10], cam[10], snd[6], usb[10], folder[200]; } App;
typedef struct { char unit[128], desc[200], mb[12]; } Run;
typedef struct { char combo[48], desc[120], cmd[200]; } Key;
typedef struct { char k[32], v[64]; } KV;
typedef struct { char name[32], label[40], col[10][8]; } Pal;
static App apps[MAXI]; static int napps;
static Run runs[MAXI]; static int nruns;
static Key keys[MAXI]; static int nkeys;
static KV alertc[16]; static int nalert;
static KV lookc[64]; static int nlook;
static Pal pals[12]; static int npals;
static char changes[MAXI][160]; static int nchanges;

static char msg[200]; static double msg_t; static int msg_bad;
static void sound(int kind);
enum { S_MOVE, S_OK, S_BACK, S_TAB, S_ERR, S_APPLY, S_ALARM };
static void say(int bad, const char *m) {
  cpy(msg, m, sizeof msg); msg_t = now(); msg_bad = bad;
  if (bad) sound(S_ERR);
}

static int ok_or_say(int rc) {   /* shows ctl's error, if any; 1 = all went well */
  if (rc == 0) return 1;
  char *t = strchr(out, '\t');
  char *e = t ? t + 1 : out; char *nl = strchr(e, '\n'); if (nl) *nl = 0;
  say(1, *e ? e : "That did not work.");
  return 0;
}

static void load_apps(void) {
  napps = 0; ctl(NULL, "apps", NULL);
  for (char *l = strtok(out, "\n"); l && napps < MAXI; l = strtok(NULL, "\n")) {
    char *f[9]; if (fields(l, f, 9) < 9) continue;
    App *a = &apps[napps++];
    cpy(a->name, f[0], 64); cpy(a->zone, f[1], 12); cpy(a->ram, f[2], 12); cpy(a->cpu, f[3], 8);
    cpy(a->net, f[4], 10); cpy(a->cam, f[5], 10); cpy(a->snd, f[6], 6); cpy(a->usb, f[7], 10);
    cpy(a->folder, f[8], 200);
  }
}
static void load_runs(void) {
  nruns = 0; ctl(NULL, "running", NULL);
  for (char *l = strtok(out, "\n"); l && nruns < MAXI; l = strtok(NULL, "\n")) {
    char *f[3]; if (fields(l, f, 3) < 3) continue;
    Run *r = &runs[nruns++];
    cpy(r->unit, f[0], 128); cpy(r->desc, f[1], 200); cpy(r->mb, f[2], 12);
  }
}
static void load_keys(void) {
  nkeys = 0; ctl(NULL, "keys", NULL);
  for (char *l = strtok(out, "\n"); l && nkeys < MAXI; l = strtok(NULL, "\n")) {
    char *f[4]; if (fields(l, f, 4) < 4) continue;
    Key *k = &keys[nkeys++];
    cpy(k->combo, f[1], 48); cpy(k->desc, f[2], 120); cpy(k->cmd, f[3], 200);
  }
}
static int load_conf(const char *name, KV *kv, int max) {
  int n = 0; ctl(NULL, "conf", name, NULL);
  for (char *l = strtok(out, "\n"); l && n < max; l = strtok(NULL, "\n")) {
    char *f[2]; if (fields(l, f, 2) < 2) continue;
    cpy(kv[n].k, f[0], 32); cpy(kv[n].v, f[1], 64); n++;
  }
  return n;
}
static void load_pals(void) {
  npals = 0; ctl(NULL, "palettes", NULL);
  for (char *l = strtok(out, "\n"); l && npals < 12; l = strtok(NULL, "\n")) {
    char *f[3]; if (fields(l, f, 3) < 3) continue;
    Pal *p = &pals[npals++];
    cpy(p->name, f[0], 32); cpy(p->label, f[1], 40);
    char *c = f[2];
    for (int i = 0; i < 10; i++) {
      cpy(p->col[i], c, 8);
      while (*c && *c != ' ') c++;
      while (*c == ' ') c++;
    }
  }
}
static void load_changes(void) {
  nchanges = 0; ctl(NULL, "changes", NULL);
  for (char *l = strtok(out, "\n"); l && nchanges < MAXI; l = strtok(NULL, "\n"))
    cpy(changes[nchanges++], l, 160);
}
static const char *kvget(KV *kv, int n, const char *k) {
  for (int i = 0; i < n; i++) if (!strcmp(kv[i].k, k)) return kv[i].v;
  return "";
}
static const char *look(const char *k) { return kvget(lookc, nlook, k); }

/* ---- STATUS */
static KV statc[40]; static int nstat; static double last_stat_load;
static const char *st_get(const char *k) { return kvget(statc, nstat, k); }
static void load_status(void) {
  nstat = 0; ctl(NULL, "status", NULL);
  for (char *l = strtok(out, "\n"); l && nstat < 40; l = strtok(NULL, "\n")) {
    char *f[2]; int n = fields(l, f, 2);
    cpy(statc[nstat].k, f[0], 32); cpy(statc[nstat].v, n > 1 ? f[1] : "", 64); nstat++;
  }
  last_stat_load = now();
}

/* ---- TRUTH: one day of the truth log, sorted into kinds */
#define MAXT 6000
enum { K_ALL, K_APPS, K_NET, K_FILES, K_LOCK, K_SET, K_USB, K_WIFI, K_SVC, K_OTHER, NKIND };
static const char *KINDS[NKIND] = { "EVERYTHING", "APPS", "INTERNET", "FILES", "LOCK + PASSWORDS",
                                    "SETTINGS + KEYS", "USB + ADMIN", "WI-FI + FACE", "SERVICES + PANEL", "OTHER" };
typedef struct { char t[6]; char s[300]; unsigned char kind; } TL;
static TL tl[MAXT]; static int ntl, kcount[NKIND];
static int tvis[MAXT], ntvis, ttop, tfollow = 1;
static char tsearch[80]; static int tday;   /* 0 = today, 1 = yesterday ... 29 */
static double last_truth_load;
static int kind_of(const char *x) {
  if (!strncmp(x, "Opened ", 7) || !strncmp(x, "Closed ", 7) || !strncmp(x, "You closed an app", 17)) return K_APPS;
  if (!strncmp(x, "Internet connection", 19)) return K_NET;
  if (!strncmp(x, "File ", 5) || !strncmp(x, "Folder ", 7)) return K_FILES;
  if (strstr(x, "password") || strstr(x, "Unlocked") || strstr(x, "locked") || !strncmp(x, "Lid ", 4) ||
      !strncmp(x, "Login", 5)) return K_LOCK;
  if (!strncmp(x, "Settings", 8) || !strncmp(x, "Keys", 4)) return K_SET;
  if (!strncmp(x, "USB", 3) || !strncmp(x, "Admin", 5)) return K_USB;
  if (!strncmp(x, "Wi-Fi", 5) || !strncmp(x, "Switched to", 11)) return K_WIFI;
  if (!strncmp(x, "Service", 7) || !strncmp(x, "Control Panel", 13)) return K_SVC;
  return K_OTHER;
}
static void day_str(int back, char *o, size_t n, int label) {
  time_t t = time(NULL) - (time_t)back * 86400; struct tm tm; localtime_r(&t, &tm);
  if (!label) { strftime(o, n, "%Y-%m-%d", &tm); return; }
  char d2[40]; strftime(d2, sizeof d2, "%a %d %b", &tm);
  snprintf(o, n, "%s%s", back == 0 ? "TODAY  \xc2\xb7  " : back == 1 ? "YESTERDAY  \xc2\xb7  " : "", d2);
}
static void truth_filter(int kind) {
  ntvis = 0;
  for (int i = 0; i < ntl; i++) {
    if (kind != K_ALL && tl[i].kind != kind) continue;
    if (tsearch[0] && !strcasestr(tl[i].s, tsearch) && !strstr(tl[i].t, tsearch)) continue;
    tvis[ntvis++] = i;
  }
}
static void load_truth(void) {
  char day[16]; day_str(tday, day, sizeof day, 0);
  ntl = 0; memset(kcount, 0, sizeof kcount);
  ctl(NULL, "truth", day, NULL);
  for (char *l = strtok(out, "\n"); l && ntl < MAXT; l = strtok(NULL, "\n")) {
    char *f[2]; if (fields(l, f, 2) < 2) continue;
    TL *e = &tl[ntl++]; cpy(e->t, f[0], 6); cpy(e->s, f[1], 300);
    e->kind = (unsigned char)kind_of(e->s); kcount[e->kind]++; kcount[K_ALL]++;
  }
  last_truth_load = now();
}

/* ---- SERVICES */
#define MAXS 400
typedef struct { char scope[8], unit[96], state[40], desc[160]; } Svc;
static Svc svc[MAXS]; static int nsvc, svis[MAXS], nsvis, show_sys;
static void svc_filter(void) {
  nsvis = 0;
  for (int i = 0; i < nsvc; i++) if (show_sys || strcmp(svc[i].scope, "system")) svis[nsvis++] = i;
}
static void load_services(void) {
  nsvc = 0; ctl(NULL, "services", NULL);
  for (char *l = strtok(out, "\n"); l && nsvc < MAXS; l = strtok(NULL, "\n")) {
    char *f[4]; if (fields(l, f, 4) < 4) continue;
    Svc *v = &svc[nsvc++];
    cpy(v->scope, f[0], 8); cpy(v->unit, f[1], 96); cpy(v->state, f[2], 40); cpy(v->desc, f[3], 160);
  }
  svc_filter();
}
/* services that keep the session alive: stopping one may end it */
static int core_unit(const char *u) {
  const char *core[] = { "systemd-logind", "dbus", "dbus-broker", "systemd-journald", "polkit", "user@",
                         "getty@", "autovt@", "display-manager", "shilp-auth", "systemd-udevd", "NetworkManager", NULL };
  for (int i = 0; core[i]; i++) if (!strncmp(u, core[i], strlen(core[i]))) return 1;
  return 0;
}
static int look_on(const char *k) { return !strcmp(look(k), "on"); }
static int look_num(const char *k, int dflt) { const char *v = look(k); return *v ? atoi(v) : dflt; }

/* ====================================================================== X, colours, fonts */
static Display *d; static int scr, W, H;
static Window win; static Pixmap buf; static XftDraw *xd;
static Visual *vis; static Colormap cm;
static XftFont *fTab, *fBody, *fSmall, *fMono, *fTerm, *fBig;
static char font_now[64]; static int fsize_now; static char tfont_now[64]; static int tsize_now;
static int face_neg;                     /* the face being shown (preview) */

enum { C_VOID, C_SHADE, C_MIST, C_TEXT, C_PALE, C_BAD, NC };
static unsigned base_rgb[NC][3];         /* the theme */
static XftColor cVoid, cShade, cMist, cText, cPale, cBad;   /* what is drawn now (may be fading) */
static GC gVoid, gShade, gMist, gPale, gLv[LV], gTmp;
static float fade = 1;                   /* 0 = page invisible, 1 = fully shown */

static void parse_hex(const char *h, unsigned *rgb) {
  rgb[0] = rgb[1] = rgb[2] = 0;
  if (h && h[0] == '#') sscanf(h + 1, "%02x%02x%02x", &rgb[0], &rgb[1], &rgb[2]);
}
static int mask_shift(unsigned long m) { int s = 0; while (m && !(m & 1)) { m >>= 1; s++; } return s; }
static int mask_bits(unsigned long m) { int b = 0; m >>= mask_shift(m); while (m & 1) { m >>= 1; b++; } return b; }
/* a pixel value for r,g,b without asking the X server (TrueColor screens) */
static unsigned long pix(unsigned r, unsigned g, unsigned b) {
  unsigned long rm = vis->red_mask, gm = vis->green_mask, bm = vis->blue_mask;
  return (((unsigned long)r >> (8 - mask_bits(rm))) << mask_shift(rm)) |
         (((unsigned long)g >> (8 - mask_bits(gm))) << mask_shift(gm)) |
         (((unsigned long)b >> (8 - mask_bits(bm))) << mask_shift(bm));
}
static unsigned long mix(const unsigned *a, const unsigned *b, float k) {
  return pix((unsigned)lerp((float)a[0], (float)b[0], k), (unsigned)lerp((float)a[1], (float)b[1], k),
             (unsigned)lerp((float)a[2], (float)b[2], k));
}
static void xcol(XftColor *c, const unsigned *rgb, float k) {   /* k: 0 = void, 1 = the colour */
  XRenderColor rc;
  rc.red = (unsigned short)(lerp((float)base_rgb[C_VOID][0], (float)rgb[0], k) * 257);
  rc.green = (unsigned short)(lerp((float)base_rgb[C_VOID][1], (float)rgb[1], k) * 257);
  rc.blue = (unsigned short)(lerp((float)base_rgb[C_VOID][2], (float)rgb[2], k) * 257);
  rc.alpha = 0xffff;
  XftColorAllocValue(d, vis, cm, &rc, c);
}
/* colours for this frame: the page fades with k */
static void paint_colors(float k) {
  xcol(&cVoid, base_rgb[C_VOID], 1); xcol(&cShade, base_rgb[C_SHADE], k);
  xcol(&cMist, base_rgb[C_MIST], k); xcol(&cText, base_rgb[C_TEXT], k);
  xcol(&cPale, base_rgb[C_PALE], k); xcol(&cBad, base_rgb[C_BAD], k);
  XSetForeground(d, gVoid, mix(base_rgb[C_VOID], base_rgb[C_VOID], 1));
  XSetForeground(d, gShade, mix(base_rgb[C_VOID], base_rgb[C_SHADE], k));
  XSetForeground(d, gMist, mix(base_rgb[C_VOID], base_rgb[C_MIST], k));
  XSetForeground(d, gPale, mix(base_rgb[C_VOID], base_rgb[C_PALE], k));
}
static void set_theme(void) {
  const char *f = face_neg ? "negative" : "shadow";
  const char *names[5] = { "void", "shade", "mist", "text", "pale" };
  for (int i = 0; i < 5; i++) {
    char k[32]; snprintf(k, sizeof k, "%s_%s", f, names[i]);
    parse_hex(look(k), base_rgb[i]);
  }
  parse_hex(face_neg ? "#9a2f2f" : "#c46a6a", base_rgb[C_BAD]);
  for (int l = 0; l < LV; l++)      /* motes: from the void towards the pale light, never full */
    XSetForeground(d, gLv[l], mix(base_rgb[C_VOID], base_rgb[C_PALE], 0.78f * powf((float)l / (LV - 1), 1.2f)));
  paint_colors(fade);
}

static XftFont *open_font(const char *fam, int size, const char *weight) {
  char spec[160];
  snprintf(spec, sizeof spec, "%s:size=%d%s%s", fam, size, weight ? ":weight=" : "", weight ? weight : "");
  return XftFontOpenName(d, scr, spec);
}
static void set_fonts(void) {   /* the panel previews the menu font and size from LOOK */
  const char *fam = *look("font") ? look("font") : "Inter";
  int fs = look_num("font_size", 12);
  if (strcmp(fam, font_now) || fs != fsize_now || !fBody) {
    if (fBody) { XftFontClose(d, fBody); XftFontClose(d, fSmall); XftFontClose(d, fTab); XftFontClose(d, fMono); XftFontClose(d, fBig); }
    fBody = open_font(fam, fs, NULL);
    fSmall = open_font(fam, fs > 9 ? fs - 2 : 8, "medium");
    fTab = open_font(fam, fs + 5, "medium");
    fMono = open_font("DejaVu Sans Mono", fs > 9 ? fs - 1 : 8, NULL);
    fBig = open_font(fam, fs * 3, "light");
    cpy(font_now, fam, sizeof font_now); fsize_now = fs;
  }
  const char *tf = *look("term_font") ? look("term_font") : "DejaVu Sans Mono";
  int ts = look_num("term_size", 11);
  if (strcmp(tf, tfont_now) || ts != tsize_now || !fTerm) {
    if (fTerm) XftFontClose(d, fTerm);
    fTerm = open_font(tf, ts, NULL);
    cpy(tfont_now, tf, sizeof tfont_now); tsize_now = ts;
  }
}

static int text_w(XftFont *f, const char *s) {
  XGlyphInfo g; XftTextExtentsUtf8(d, f, (const FcChar8 *)s, (int)strlen(s), &g); return g.xOff;
}
/* draw s at x,y (baseline), cut with an ellipsis to fit maxw (0 = no limit); returns width */
static int text(XftFont *f, XftColor *c, int x, int y, const char *s, int maxw) {
  char t[512]; cpy(t, s, sizeof t);
  if (maxw > 0 && text_w(f, t) > maxw) {
    size_t n = strlen(t);
    while (n > 0) {
      do n--; while (n > 0 && (t[n] & 0xC0) == 0x80);   /* never cut a letter in half */
      memcpy(t + n, "\xe2\x80\xa6", 4);
      if (text_w(f, t) <= maxw) break;
    }
  }
  XftDrawStringUtf8(xd, c, f, x, y, (const FcChar8 *)t, (int)strlen(t));
  return text_w(f, t);
}
static void text_r(XftFont *f, XftColor *c, int xr, int y, const char *s) { text(f, c, xr - text_w(f, s), y, s, 0); }
static void text_c(XftFont *f, XftColor *c, int y, const char *s) { text(f, c, (W - text_w(f, s)) / 2, y, s, 0); }
static GC mkgc(void) { return XCreateGC(d, win, 0, NULL); }

/* ====================================================================== sound */
/* Short soft sounds, made here as numbers and played with aplay. Off on the LOOK page. */
#define SR 22050
static double last_move_sound;
static int16_t snd_buf[SR * 2];   /* up to 2 seconds */
static int make_sound(int kind, float vol) {   /* fills snd_buf; returns the number of samples */
  int n = 0; float lp = 0;
  switch (kind) {
    case S_MOVE: n = SR * 35 / 1000; break;
    case S_OK: n = SR * 160 / 1000; break;
    case S_BACK: n = SR * 110 / 1000; break;
    case S_TAB: n = SR * 260 / 1000; break;
    case S_ERR: n = SR * 180 / 1000; break;
    case S_APPLY: n = SR * 900 / 1000; break;
    case S_ALARM: n = SR * 2; break;
  }
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR, u = (float)i / n, v = 0;
    float att = clampf(t / 0.004f, 0, 1) * clampf((1 - u) / 0.05f, 0, 1);   /* no clicks */
    switch (kind) {
      case S_MOVE: v = sinf(6.2832f * (1320 - 300 * u) * t) * expf(-u * 5) * 0.35f; break;
      case S_OK: {
        float f = u < 0.45f ? 660 : 990, e = u < 0.45f ? expf(-u * 8) : expf(-(u - 0.45f) * 6);
        v = (sinf(6.2832f * f * t) + 0.3f * sinf(6.2832f * f * 2 * t)) * e * 0.4f; break; }
      case S_BACK: v = sinf(6.2832f * (880 - 380 * u) * t) * expf(-u * 4) * 0.4f; break;
      case S_TAB: {                                          /* a breath of wind with a faint bell */
        float nz = frand() * 2 - 1, cut = 0.05f + 0.35f * sinf(3.1416f * u);
        lp += cut * (nz - lp);
        v = lp * sinf(3.1416f * u) * 0.9f + sinf(6.2832f * 1760 * t) * expf(-u * 9) * 0.08f; break; }
      case S_ERR: v = (sinf(6.2832f * 180 * t) + sinf(6.2832f * 191 * t)) * expf(-u * 3) * 0.3f; break;
      case S_APPLY: {
        float e = expf(-u * 3.5f);
        v = (sinf(6.2832f * 523.3f * t) + 0.8f * sinf(6.2832f * 659.3f * t + 0.5f) +
             0.7f * sinf(6.2832f * 784 * t + 1.1f) + 0.25f * sinf(6.2832f * 1568 * t)) * e * 0.22f; break; }
      case S_ALARM: {                                        /* the red alert's sound (same as alert.c) */
        float c = fmodf(t, 1.2f);
        float throb = (sinf(6.2832f * 110 * t) + 0.6f * sinf(6.2832f * 165 * t)) * (0.55f + 0.45f * sinf(6.2832f * 4 * t));
        float f = 880 - 220 * (c / 0.35f > 1 ? 1 : c / 0.35f);
        float chime = c < 0.6f ? sinf(6.2832f * f * t) * expf(-c * 7) : 0;
        v = (throb * 0.35f + chime * 0.45f) * 1.2f; break; }
    }
    snd_buf[i] = (int16_t)(clampf(v * att * vol, -1, 1) * 32000);
  }
  return n;
}
static void play(int kind, float vol) {
  int n = make_sound(kind, vol);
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
  /* up to 88 KB: write it from a helper so the panel never waits on a full pipe */
  if (n * 2 > 60000) {
    pid_t h = fork();
    if (h == 0) { ssize_t w2 = write(p[1], snd_buf, (size_t)n * 2); (void)w2; _exit(0); }
    close(p[1]); return;
  }
  ssize_t w = write(p[1], snd_buf, (size_t)n * 2); (void)w;
  close(p[1]);
}
static void sound(int kind) {
  if (!look_on("fx_sound") || !d) return;
  double tn = now();
  if (kind == S_MOVE) { if (tn - last_move_sound < 0.05) return; last_move_sound = tn; }
  float vol = clampf(look_num("fx_volume", 60) / 100.0f, 0, 1) * 0.5f;
  if (vol > 0) play(kind, vol);
}

/* ====================================================================== the realm behind the menu */
typedef struct { float x, y, z, ph, b; } Mote;
static Mote mo[NM];
static float flare;
typedef struct { float x, y, tx, ty, ph; } SMote;
static SMote sg[NS];
static double sigil_t0;                  /* when the sigil last began to gather */
typedef struct { float x0, y0, x1, y1, mx, my, b; } Spark;
static Spark sp[NK]; static int nsp;
static double trans_t0 = -10;            /* when the last page change began */
static const float T_TRANS = 0.62f;

static void motes_init(void) {
  for (int i = 0; i < NM; i++) {
    mo[i].x = frand() * W; mo[i].y = frand() * H; mo[i].z = 0.3f + 0.7f * frand() * frand();
    mo[i].ph = frand() * 6.283f; mo[i].b = 0.2f + 0.6f * frand();
  }
}

static XPoint pp[LV][NM + NS + NK]; static XRectangle rr[LV][NM + NS + NK]; static int np[LV], nr[LV];
static void dot(float x, float y, float b, int big) {
  int l = 1 + (int)(clampf(b, 0, 1) * (LV - 2) + 0.5f); if (l >= LV) l = LV - 1;
  if (big) { XRectangle *q = &rr[l][nr[l]++]; q->x = (short)x; q->y = (short)y; q->width = q->height = 2; }
  else { XPoint *q = &pp[l][np[l]++]; q->x = (short)x; q->y = (short)y; }
}
static void dots_flush(void) {
  for (int l = 1; l < LV; l++) {
    if (np[l]) XDrawPoints(d, buf, gLv[l], pp[l], np[l], CoordModeOrigin);
    if (nr[l]) XFillRectangles(d, buf, gLv[l], rr[l], nr[l]);
  }
  memset(np, 0, sizeof np); memset(nr, 0, sizeof nr);
}

static void motes_draw(float t, int dim) {
  float spd = clampf(look_num("veil_speed", 100) / 100.0f, 0.2f, 3);
  float bri = clampf(look_num("veil_bright", 100) / 100.0f, 0.3f, 2);
  for (int i = 0; i < NM; i++) {
    Mote *m = &mo[i];
    float s = (0.25f + 0.6f * m->z) * spd;
    m->x += (sinf(m->y * 0.004f + t * 0.10f + m->ph * 0.2f) * 0.35f + 0.06f) * s;
    m->y += (cosf(m->x * 0.003f - t * 0.08f) * 0.25f - 0.12f) * s;
    if (m->x < -4) m->x += W + 8; else if (m->x > W + 4) m->x -= W + 8;
    if (m->y < -4) m->y += H + 8; else if (m->y > H + 4) m->y -= H + 8;
    float b = (m->b * (0.4f + 0.6f * m->z) + 0.15f * sinf(m->ph + t * 0.9f)) * bri * 0.62f + flare * m->z;
    if (dim) b *= 0.45f;
    dot(m->x, m->y, b, m->z > 0.85f);
  }
  flare *= 0.88f;
}

/* The sigil behind the page: an outer ring, an eclipsed crescent and spokes (a count per page). */
static const int SPOKES[18] = { 8, 6, 3, 5, 9, 4, 4, 7, 3, 6, 5, 6, 8, 7, 5, 9, 9, 7 };
static float sig_cx, sig_cy;
static void sigil_place(int page) {
  float R = (W < H ? W : H) * 0.30f;
  sig_cx = W * 0.72f; sig_cy = H * 0.52f;
  int spokes = SPOKES[page];
  for (int i = 0; i < NS; i++) {
    float u = (float)i / NS, a, r;
    if (u < 0.40f) { a = u / 0.40f * 6.2832f; r = R; }
    else if (u < 0.62f) { a = 2.2f + (u - 0.40f) / 0.22f * 4.36f; r = R * 0.62f; }
    else if (u < 0.95f) {
      float k = (u - 0.62f) / 0.33f * spokes; int s = (int)k; float f = k - s;
      a = -1.5708f + s * 6.2832f / spokes; r = R * (0.70f + 0.30f * f);
    } else { a = frand() * 6.2832f; r = R * 0.1f * frand(); }
    sg[i].tx = sig_cx + cosf(a) * r; sg[i].ty = sig_cy + sinf(a) * r;
  }
  sigil_t0 = now();
}
static void sigil_init(int page) {
  for (int i = 0; i < NS; i++) { sg[i].x = frand() * W; sg[i].y = frand() * H; sg[i].ph = frand() * 6.283f; }
  sigil_place(page);
}
static void sigil_draw(float t, int dim) {
  float since = (float)(now() - sigil_t0), pull = 0.02f + 0.05f * smooth(since / 1.2f);
  float rot = t * 0.04f, cr = cosf(rot), sr = sinf(rot);
  for (int i = 0; i < NS; i++) {
    SMote *m = &sg[i];
    float dx = m->tx - sig_cx, dy = m->ty - sig_cy;     /* the whole sigil turns slowly */
    float tx = sig_cx + dx * cr - dy * sr, ty = sig_cy + dx * sr + dy * cr;
    m->x += (tx - m->x) * pull + sinf(t * 0.7f + m->ph) * 0.25f;
    m->y += (ty - m->y) * pull + cosf(t * 0.6f + m->ph) * 0.25f;
    float b = 0.26f + 0.10f * sinf(t * 1.3f + m->ph) + 0.15f * smooth(1 - since / 2.0f);
    if (dim) b *= 0.5f;
    dot(m->x, m->y, b, 0);
  }
}

/* Sparks: the old page's letters fly apart and gather into the new page's letters. */
static int bright_spots(XImage *im, int oy, float *xs, float *ys, int max) {
  unsigned long rm = vis->red_mask, gm = vis->green_mask, bm = vis->blue_mask;
  int rs = mask_shift(rm), gs = mask_shift(gm), bs = mask_shift(bm);
  int n = 0, seen = 0;
  for (int y = 0; y < im->height; y += 2)
    for (int x = (y / 2) & 1; x < im->width; x += 2) {
      unsigned long p = XGetPixel(im, x, y);
      int r = (int)((p & rm) >> rs), g = (int)((p & gm) >> gs), b = (int)((p & bm) >> bs);
      /* only clear letter pixels: far from the void, not faint motes */
      int dd = abs(r - (int)base_rgb[C_VOID][0]) + abs(g - (int)base_rgb[C_VOID][1]) + abs(b - (int)base_rgb[C_VOID][2]);
      if (dd < 200) continue;
      seen++;
      if (n < max) { xs[n] = (float)x; ys[n] = (float)(y + oy); n++; }
      else { int j = (int)(frand() * seen); if (j < max) { xs[j] = (float)x; ys[j] = (float)(y + oy); } }
    }
  return n;
}
static void sparks_from_to(float *ax, float *ay, int na, float *bx, float *by, int nb) {
  nsp = NK;
  for (int i = 0; i < nsp; i++) {
    Spark *s = &sp[i];
    if (na) { int j = (int)(frand() * na); s->x0 = ax[j]; s->y0 = ay[j]; } else { s->x0 = frand() * W; s->y0 = frand() * H; }
    if (nb) { int j = (int)(frand() * nb); s->x1 = bx[j]; s->y1 = by[j]; } else { s->x1 = frand() * W; s->y1 = frand() * H; }
    float a = frand() * 6.2832f, r = 60 + 160 * frand();
    s->mx = (s->x0 + s->x1) / 2 + cosf(a) * r; s->my = (s->y0 + s->y1) / 2 + sinf(a) * r - 40;
    s->b = 0.6f + 0.4f * frand();
  }
}
static void sparks_draw(float k) {   /* k: 0..1 through the change */
  if (k >= 1) { nsp = 0; return; }
  float e = smooth(k), u = 1 - e;
  float glow = k < 0.75f ? 1 : 1 - (k - 0.75f) / 0.25f;
  for (int i = 0; i < nsp; i++) {
    Spark *s = &sp[i];
    float x = u * u * s->x0 + 2 * u * e * s->mx + e * e * s->x1;
    float y = u * u * s->y0 + 2 * u * e * s->my + e * e * s->y1;
    dot(x, y, s->b * glow, s->b > 0.85f);
  }
}

/* ====================================================================== zone icons */
static void zone_rgb(const char *z, unsigned *rgb) {
  const char *h = !strcmp(z, "red") ? (face_neg ? "#a33a3a" : "#c46a6a") :
                  !strcmp(z, "yellow") ? (face_neg ? "#8a7420" : "#c9b26b") :
                  !strcmp(z, "green") ? (face_neg ? "#2f6e48" : "#7fb08a") : NULL;
  if (h) parse_hex(h, rgb); else memcpy(rgb, base_rgb[C_MIST], sizeof base_rgb[0]);
}
/* RED: a broken ring with a cross (nothing allowed). OFFLINE: a ring cut by a slash (no
   internet). YELLOW: a ring holding a small light (internet, own folder). GREEN: a full light. */
static void zone_icon(int x, int cy, const char *z, float k) {
  if (!look_on("fx_icons")) return;
  unsigned rgb[3]; zone_rgb(z, rgb);
  XSetForeground(d, gTmp, mix(base_rgb[C_VOID], rgb, k));
  XSetLineAttributes(d, gTmp, 2, LineSolid, CapRound, JoinRound);
  int r = 6;
  if (!strcmp(z, "red")) {
    XDrawArc(d, buf, gTmp, x - r, cy - r, 2 * r, 2 * r, 30 * 64, 120 * 64);
    XDrawArc(d, buf, gTmp, x - r, cy - r, 2 * r, 2 * r, 210 * 64, 120 * 64);
    XDrawLine(d, buf, gTmp, x - 3, cy - 3, x + 3, cy + 3); XDrawLine(d, buf, gTmp, x + 3, cy - 3, x - 3, cy + 3);
  } else if (!strcmp(z, "offline")) {
    XDrawArc(d, buf, gTmp, x - r, cy - r, 2 * r, 2 * r, 0, 360 * 64);
    XDrawLine(d, buf, gTmp, x - r - 1, cy + r + 1, x + r + 1, cy - r - 1);
  } else if (!strcmp(z, "yellow")) {
    XDrawArc(d, buf, gTmp, x - r, cy - r, 2 * r, 2 * r, 0, 360 * 64);
    XFillArc(d, buf, gTmp, x - 2, cy - 2, 5, 5, 0, 360 * 64);
  } else {
    XFillArc(d, buf, gTmp, x - r, cy - r, 2 * r + 1, 2 * r + 1, 0, 360 * 64);
  }
  XSetLineAttributes(d, gTmp, 1, LineSolid, CapButt, JoinMiter);
}

/* ====================================================================== pages and fields */
enum { T_STATUS, T_PERF, T_RUNNING, T_SERVICES, T_SLOTS,
       T_QUICK, T_ZONES, T_KEYS, T_VOLUME, T_DISPLAY, T_ALERT,
       T_LOOK, T_LOADOUTS, T_CHAR, T_STATS, T_QUESTS, T_TRUTH, T_CODEX, NTABS };
static const char *TABS[NTABS] = { "STATUS", "PERFORMANCE", "RUNNING", "SERVICES", "SAVE SLOTS",
  "QUICK", "ZONES", "KEYS", "VOLUME", "DISPLAY", "ALERT", "LOOK", "LOADOUTS",
  "CHARACTER", "STATS", "QUESTS", "TRUTH", "CODEX" };
/* the menu's groups, like a game's: each has its own row of pages (Q / E move between them) */
typedef struct { const char *name; int first, n; } Group;
static const Group GROUPS[] = { { "SYSTEM", T_STATUS, 5 }, { "CONTROLS", T_QUICK, 6 }, { "LOOK", T_LOOK, 2 },
                                { "YOU", T_CHAR, 4 }, { "CODEX", T_CODEX, 1 } };
#define NGROUPS 5
static int group_of(int t) { for (int g = 0; g < NGROUPS; g++) if (t >= GROUPS[g].first && t < GROUPS[g].first + GROUPS[g].n) return g; return 0; }
static int is_settings(int t) { return t == T_ALERT || t == T_LOOK; }
/* a newer page (pages.c): what it draws and does */
typedef struct {
  void (*load)(void); int (*len)(void); void (*row)(int, int, int); void (*detail)(float);
  int (*dlen)(void); void (*enter)(void); int (*key)(KeySym); double refresh;
} PageOps;
static const PageOps *page_ops(int t);
enum { M_NORMAL, M_EDIT, M_CAPTURE, M_PICK, M_CONFIRM, M_PASSWORD, M_LEAVE, M_FIND };
enum { E_NEWAPP, E_RAM, E_CPU, E_FOLDER, E_KEYDESC, E_KEYCMD, E_KEYAPP, E_NEWKEYDESC, E_FIELD, E_SEARCH,
       E_LOADOUT, E_QUEST_NEW, E_QUEST_STEP, E_QUEST_RENAME };
enum { P_ZONE_NEWAPP, P_ACTION, P_DAY, P_GOV };
enum { C_DELAPP, C_STOP, C_DELKEY, C_RESETKEYS, C_DISCARD, C_RESETLOOK, C_ALERTTEST,
       C_QUICK, C_KEEPDISP, C_PERFSTOP, C_QUESTDEL };

/* settings fields of the ALERT and LOOK pages */
enum { F_CHOICE, F_NUM, F_HEX, F_FONT, F_ACT, F_PAL };
typedef struct { const char *label, *key; int type; const char *opts; int lo, hi, step; } Field;
typedef struct { const char *name, *about; const Field *f; int n; } Section;
#define NF(a) ((int)(sizeof a / sizeof a[0]))

static const Field AF_DISMISS[] = {
  { "DISMISS KEY", "key", F_CHOICE, "space|Return|Escape|x|q", 0, 0, 0 },
  { "PRESSES TO DISMISS", "presses", F_NUM, NULL, 1, 20, 1 } };
static const Field AF_BATT[] = {
  { "BATTERY ALERT", "battery", F_CHOICE, "off|on", 0, 0, 0 },
  { "AT OR BELOW (%)", "battery_at", F_NUM, NULL, 1, 99, 1 } };
static const Field AF_DISK[] = {
  { "PENDRIVE-FULL ALERT", "disk", F_CHOICE, "off|on", 0, 0, 0 },
  { "AT OR ABOVE (%)", "disk_at", F_NUM, NULL, 1, 99, 1 } };
static const Field AF_SOUND[] = {
  { "ALARM SOUND", "sound", F_CHOICE, "on|off", 0, 0, 0 },
  { "VOLUME (%)", "sound_volume", F_NUM, NULL, 0, 100, 10 },
  { "HEAR IT (2 seconds)", "hear-alarm", F_ACT, NULL, 0, 0, 0 } };
static const Field AF_TEST[] = { { "SHOW A TEST ALERT NOW", "test", F_ACT, NULL, 0, 0, 0 } };
static const Section ALERT_S[] = {
  { "DISMISSING", "How the red alert is sent away: this key, pressed this many times.", AF_DISMISS, NF(AF_DISMISS) },
  { "BATTERY", "On battery and running low. Fires once each time it runs down.", AF_BATT, NF(AF_BATT) },
  { "PENDRIVE FULL", "When the pendrive is nearly full. Fires once per start.", AF_DISK, NF(AF_DISK) },
  { "SOUND", "A low throb with a falling chime, until the alert is dismissed.", AF_SOUND, NF(AF_SOUND) },
  { "TEST", "Shows the real red alert, with the settings that are applied now.", AF_TEST, NF(AF_TEST) },
};

static const Field LF_FACE[] = {
  { "SHILP STARTS IN", "face", F_CHOICE, "shadow|negative", 0, 0, 0 },
  { "PREVIEW THE OTHER FACE HERE", "preview-face", F_ACT, NULL, 0, 0, 0 } };
static const Field LF_SHADOW[] = {
  { "VOID  (background)", "shadow_void", F_HEX, NULL, 0, 0, 0 }, { "SHADE  (selection)", "shadow_shade", F_HEX, NULL, 0, 0, 0 },
  { "MIST  (dim text)", "shadow_mist", F_HEX, NULL, 0, 0, 0 }, { "TEXT", "shadow_text", F_HEX, NULL, 0, 0, 0 },
  { "PALE  (bright, focus)", "shadow_pale", F_HEX, NULL, 0, 0, 0 } };
static const Field LF_NEG[] = {
  { "VOID  (background)", "negative_void", F_HEX, NULL, 0, 0, 0 }, { "SHADE  (selection)", "negative_shade", F_HEX, NULL, 0, 0, 0 },
  { "MIST  (dim text)", "negative_mist", F_HEX, NULL, 0, 0, 0 }, { "TEXT", "negative_text", F_HEX, NULL, 0, 0, 0 },
  { "PALE  (ink, focus)", "negative_pale", F_HEX, NULL, 0, 0, 0 } };
static const Field LF_VEIL[] = {
  { "MOTES", "veil_motes", F_NUM, NULL, 300, 6000, 300 }, { "SPEED (%)", "veil_speed", F_NUM, NULL, 20, 300, 10 },
  { "BRIGHTNESS (%)", "veil_bright", F_NUM, NULL, 30, 200, 10 }, { "THE SIGIL", "veil_sigil", F_CHOICE, "on|off", 0, 0, 0 },
  { "A SIGIL EVERY (seconds)", "veil_sigil_every", F_NUM, NULL, 15, 120, 5 }, { "SCAN LINE", "veil_scan", F_CHOICE, "on|off", 0, 0, 0 } };
static const Field LF_WALL[] = {
  { "LIVING WALLPAPER", "wall", F_CHOICE, "on|off", 0, 0, 0 }, { "MOTES", "wall_motes", F_NUM, NULL, 300, 6000, 300 },
  { "SMOOTHNESS (frames/s)", "wall_fps", F_NUM, NULL, 5, 30, 1 },
  { "PAUSE WHEN COVERED", "wall_pause_covered", F_CHOICE, "on|off", 0, 0, 0 },
  { "PAUSE ON BATTERY BELOW (%)", "wall_pause_battery", F_NUM, NULL, 0, 100, 5 } };
static const Field LF_LOCK[] = { { "LOCK SCREEN", "lock", F_CHOICE, "veil|plain", 0, 0, 0 } };
static const Field LF_FX[] = {
  { "PAGE TRANSITIONS", "fx_transitions", F_CHOICE, "on|off", 0, 0, 0 },
  { "SIGIL BEHIND THE PAGE", "fx_sigil", F_CHOICE, "on|off", 0, 0, 0 },
  { "ZONE ICONS", "fx_icons", F_CHOICE, "on|off", 0, 0, 0 }, { "SOUNDS", "fx_sound", F_CHOICE, "on|off", 0, 0, 0 },
  { "VOLUME (%)", "fx_volume", F_NUM, NULL, 0, 100, 10 }, { "PLAY A TEST SOUND", "test-sound", F_ACT, NULL, 0, 0, 0 } };
static const Field LF_FONTS[] = {
  { "MENUS AND PANEL", "font", F_FONT, "Inter|DejaVu Sans|DejaVu Serif|DejaVu Sans Mono", 0, 0, 0 },
  { "SIZE", "font_size", F_NUM, NULL, 8, 24, 1 },
  { "TERMINAL", "term_font", F_FONT, "DejaVu Sans Mono|Inter|DejaVu Sans|DejaVu Serif", 0, 0, 0 },
  { "TERMINAL SIZE", "term_size", F_NUM, NULL, 8, 24, 1 } };
static const Field LF_FOCUS[] = {
  { "WIDTH (pixels, 0 = none)", "focus_width", F_NUM, NULL, 0, 4, 1 },
  { "COLOUR", "focus_color", F_CHOICE, "pale|text|mist|shade", 0, 0, 0 } };
static const Field LF_RESET[] = { { "PUT BACK THE STARTING LOOK", "reset", F_ACT, NULL, 0, 0, 0 } };
static const Field LF_PAL[] = { { "", "", F_PAL, NULL, 0, 0, 0 } };
static const Section LOOK_S[] = {
  { "PALETTES", "Realm palettes: both faces at once. You can change any colour after.", LF_PAL, 1 },
  { "FACE", "Shadow is light on the void; Negative is ink on pale paper. Super+I switches.", LF_FACE, NF(LF_FACE) },
  { "SHADOW COLOURS", "Enter to type a colour as #rrggbb.", LF_SHADOW, NF(LF_SHADOW) },
  { "NEGATIVE COLOURS", "Enter to type a colour as #rrggbb.", LF_NEG, NF(LF_NEG) },
  { "VEIL", "The lock screen's living scene. The motes behind this panel follow its speed and brightness.", LF_VEIL, NF(LF_VEIL) },
  { "WALLPAPER", "The veil on an empty workspace. It uses no CPU while paused.", LF_WALL, NF(LF_WALL) },
  { "LOCK SCREEN", "The veil, or a plain dark screen (lightest).", LF_LOCK, NF(LF_LOCK) },
  { "EFFECTS", "The game effects of this panel.", LF_FX, NF(LF_FX) },
  { "FONTS", "Left/Right picks a font, Enter types any installed font's name.", LF_FONTS, NF(LF_FONTS) },
  { "FOCUS LINE", "The line around the window you are working in.", LF_FOCUS, NF(LF_FOCUS) },
  { "RESET", "Every look setting back to how Shilp came. Apply to keep it.", LF_RESET, NF(LF_RESET) },
};
static const Section *sections(int t, int *n) {
  if (t == T_ALERT) { *n = NF(ALERT_S); return ALERT_S; }
  *n = NF(LOOK_S); return LOOK_S;
}

typedef struct { const char *cmd, *label; } Action;
static const Action ACTIONS[] = {
  { "@app", "OPEN AN APP (IN ITS ZONE)\xe2\x80\xa6" }, { "@type", "TYPE ANY COMMAND\xe2\x80\xa6" },
  { "shilp-launch", "Open: apps, sums, files, commands" }, { "shilp-term", "Terminal" },
  { "shilp-panel", "Control Panel" }, { "shilp-roster", "Window switcher" },
  { "shilp-truth", "Truth log" }, { "shilp-status", "Status" }, { "shilp-keys", "Key list" },
  { "shilp-lock", "Lock" }, { "shilp-power", "Power menu" }, { "shilp-wifi", "Wi-Fi on/off" },
  { "shilp-usb", "USB permissions" }, { "shilp-mode toggle", "Shadow / Negative" },
  { "shilp-volume up", "Volume up" }, { "shilp-volume down", "Volume down" }, { "shilp-volume mute", "Mute" },
  { "shilp-brightness up", "Brighter" }, { "shilp-brightness down", "Dimmer" },
  { "shilp-win close", "Close window (asks first)" }, { "shilp-win next", "Next window" },
  { "shilp-win prev", "Previous window" }, { "shilp-win left", "Focus left" },
  { "shilp-win right", "Focus right" }, { "shilp-win up", "Focus up" }, { "shilp-win down", "Focus down" },
  { "shilp-win swap-left", "Swap left" }, { "shilp-win swap-right", "Swap right" },
  { "shilp-win swap-up", "Swap up" }, { "shilp-win swap-down", "Swap down" },
  { "shilp-win grow", "Bigger" }, { "shilp-win shrink", "Smaller" },
  { "shilp-win fullscreen", "Fullscreen on/off" }, { "shilp-win focus-mode", "One window at a time" },
  { "shilp-win float", "Float on/off" }, { "shilp-win rotate", "Rotate the layout" },
  { "shilp-win preset even", "Preset: even" }, { "shilp-win preset main", "Preset: one big + stack" },
  { "shilp-win preset focus", "Preset: one at a time" },
  { "shilp-win desktop 1", "Workspace 1" }, { "shilp-win desktop 2", "Workspace 2" },
  { "shilp-win desktop 3", "Workspace 3" }, { "shilp-win desktop 4", "Workspace 4" },
  { "shilp-win send 1", "Send window to 1" }, { "shilp-win send 2", "Send window to 2" },
  { "shilp-win send 3", "Send window to 3" }, { "shilp-win send 4", "Send window to 4" },
  { "shilp-win reload", "Reload keys and desktop" }, { "shilp-win logout", "Log out (asks first)" },
};
#define NACT NF(ACTIONS)
static const char *ZONES[4] = { "red", "offline", "yellow", "green" };
static const char *ZONE_SAY[4] = { "nothing allowed, wiped on close", "no internet, one folder",
                                   "internet if allowed, own folder", "trusted, sees your files" };

static int tab, focus, sel[NTABS], top[NTABS], dsel, dtop, mode = M_NORMAL;
static int edit_kind, pick_kind, confirm_kind, psel, ptop;
static char ebuf[200], eprompt[120], ehint[200];
static const Field *efield;
static char pw[256]; static int pwlen;
static int cap_target;
static char newkey_combo[48], newkey_cmd[200], newapp[64], capmods[64];
static double last_run_load, overlay_t0;
static float ul_x, ul_w, sel_y[NTABS];
static int grabbed, leaving, running_flag = 1;
static int pw_svc, svc_sel; static const char *svc_act;   /* the password is for a service action */
static const char *SVC_ACTS[3] = { "start", "stop", "restart" };

static int pending(void) { return nchanges > 0; }
static int extra_rows(int t) { return t == T_ZONES ? 1 : t == T_KEYS ? 2 : 0; }
static int list_len(int t) {
  const PageOps *o = page_ops(t); if (o) return o->len ? o->len() : 0;
  int n; if (is_settings(t)) { sections(t, &n); return n; }
  if (t == T_STATUS) return 0;
  if (t == T_TRUTH) return NKIND;
  if (t == T_SERVICES) return nsvis;
  return extra_rows(t) + (t == T_ZONES ? napps : t == T_RUNNING ? nruns : nkeys);
}
static int item(int t) { return sel[t] - extra_rows(t); }
static const Section *cur_section(void) { int n; return sections(tab, &n) + sel[tab]; }
static int detail_len(void) {
  const PageOps *o = page_ops(tab); if (o) return o->dlen ? o->dlen() : 0;
  if (tab == T_ZONES) return 9;
  if (tab == T_KEYS) return 4;
  if (tab == T_SERVICES) return 3;
  if (is_settings(tab)) {
    const Section *s = cur_section();
    return s->f[0].type == F_PAL ? npals : s->n;
  }
  return 0;
}
static const char *conf_get(const char *k) { return tab == T_ALERT ? kvget(alertc, nalert, k) : look(k); }

static void after_change(void) { load_changes(); }
static void reload_look(void) { nlook = load_conf("look", lookc, 64); set_fonts(); set_theme(); }

static void open_overlay(int m) { mode = m; overlay_t0 = now(); }
static void begin_edit(int kind, const char *prompt, const char *init, const char *hint) {
  open_overlay(M_EDIT); edit_kind = kind; cpy(eprompt, prompt, sizeof eprompt);
  cpy(ebuf, init, sizeof ebuf); cpy(ehint, hint, sizeof ehint);
}
static void grab(int on) {
  if (on && !grabbed) {
    for (int i = 0; i < 50; i++) {
      if (XGrabKeyboard(d, win, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess) { grabbed = 1; break; }
      usleep(10000);
    }
  } else if (!on && grabbed) { XUngrabKeyboard(d, CurrentTime); grabbed = 0; }
}
static void begin_capture(int target) {
  open_overlay(M_CAPTURE); cap_target = target; capmods[0] = 0;
  grab(1);   /* while waiting for the new keys, no other key reader may take them */
}

/* ====================================================================== page change (with the dissolve) */
static void draw(float t, int show);
static int CONTENT_Y = 150;
static void set_tab(int nt) {
  if (nt == tab) return;
  sound(S_TAB);
  int use = look_on("fx_transitions");
  static float ax[NK], ay[NK], bx[NK], by[NK]; int na = 0, nb = 0;
  int oy = CONTENT_Y, h = H - CONTENT_Y - 90;
  if (use && h > 50) {
    XImage *im = XGetImage(d, buf, 0, oy, (unsigned)W, (unsigned)h, AllPlanes, ZPixmap);
    if (im) { na = bright_spots(im, oy, ax, ay, NK); XDestroyImage(im); }
  }
  tab = nt; focus = 0;
  if (tab == T_RUNNING) { load_runs(); last_run_load = now(); }
  if (tab == T_STATUS) { load_status(); }
  if (tab == T_TRUTH) { load_truth(); truth_filter(sel[T_TRUTH]); tfollow = 1; }
  if (tab == T_SERVICES) load_services();
  { const PageOps *o = page_ops(tab); if (o && o->load) o->load(); }
  int n = list_len(tab); if (sel[tab] >= n) sel[tab] = n ? n - 1 : 0;
  if (look_on("fx_sigil")) sigil_place(tab);
  if (use && h > 50) {
    draw(0, 0);                            /* the new page, drawn unseen, to find its letters */
    XImage *im = XGetImage(d, buf, 0, oy, (unsigned)W, (unsigned)h, AllPlanes, ZPixmap);
    if (im) { nb = bright_spots(im, oy, bx, by, NK); XDestroyImage(im); }
    sparks_from_to(ax, ay, na, bx, by, nb);
    trans_t0 = now();
  }
}

static int ROW = 34, LX, LW, RX, RW, TOPY, LISTH;
#include "pages.c"

/* ====================================================================== actions */
static const char *APPROWS[] = { "ZONE", "RAM LIMIT", "CPU LIMIT", "INTERNET", "CAMERA",
                                 "SOUND + MICROPHONE", "USB DRIVES", "FOLDER IT SEES", "REMOVE ITS SETTINGS" };
static const char *KEYROWS[] = { "KEY", "WHAT IT DOES", "COMMAND", "DELETE THIS KEY" };

static void cycle_app(App *a, int row, int dir) {
  char v[16] = "";
  if (row == 0) {
    int z = 0; for (int i = 0; i < 4; i++) if (!strcmp(a->zone, ZONES[i])) z = i;
    z = (z + dir + 4) % 4; cpy(v, ZONES[z], sizeof v);
    if (ok_or_say(ctl(NULL, "app-set", a->name, "zone", v, NULL)))
      say(0, "Zone changed. Its other settings went back to that zone's defaults.");
  } else {
    const char *f = row == 3 ? "internet" : row == 4 ? "camera" : row == 5 ? "sound" : "usb";
    const char *cur = row == 3 ? a->net : row == 4 ? a->cam : row == 5 ? a->snd : a->usb;
    if (row == 5) cpy(v, strcmp(cur, "on") ? "on" : "off", sizeof v);
    else cpy(v, strcmp(cur, "allowed") ? "allowed" : "never", sizeof v);
    ok_or_say(ctl(NULL, "app-set", a->name, f, v, NULL));
  }
  sound(S_MOVE);
  load_apps(); after_change();
}

static void conf_set(const char *k, const char *v) {
  if (ok_or_say(ctl(NULL, "conf-set", tab == T_ALERT ? "alerts" : "look", k, v, NULL))) sound(S_MOVE);
  if (tab == T_ALERT) nalert = load_conf("alerts", alertc, 16); else reload_look();
  after_change();
}

/* Left/Right on a field: next choice, or a step up/down */
static void field_step(const Field *f, int dir) {
  const char *cur = conf_get(f->key);
  char v[64];
  if (f->type == F_CHOICE || f->type == F_FONT) {
    char o[200]; cpy(o, f->opts, sizeof o);
    char *opt[12]; int n = 0, at = -1;
    for (char *p = strtok(o, "|"); p && n < 12; p = strtok(NULL, "|")) { if (!strcasecmp(p, cur)) at = n; opt[n++] = p; }
    if (!n) return;
    at = at < 0 ? 0 : (at + dir + n) % n;
    cpy(v, opt[at], sizeof v);
  } else if (f->type == F_NUM) {
    int x = atoi(cur) + dir * f->step;
    if (x < f->lo) x = f->lo;
    if (x > f->hi) x = f->hi;
    snprintf(v, sizeof v, "%d", x);
    if (!strcmp(v, cur)) return;
  } else return;
  conf_set(f->key, v);
}

static void field_enter(const Field *f) {
  if (f->type == F_PAL) {
    if (ok_or_say(ctl(NULL, "palette", pals[dsel].name, NULL))) {
      char m[80]; snprintf(m, sizeof m, "%s. Apply to keep it.", pals[dsel].label); say(0, m); sound(S_OK);
      flare = 0.6f;
    }
    reload_look(); after_change(); return;
  }
  if (f->type == F_ACT) {
    if (!strcmp(f->key, "test")) { open_overlay(M_CONFIRM); confirm_kind = C_ALERTTEST; }
    else if (!strcmp(f->key, "reset")) { open_overlay(M_CONFIRM); confirm_kind = C_RESETLOOK; }
    else if (!strcmp(f->key, "test-sound")) { sound(S_APPLY); }
    else if (!strcmp(f->key, "hear-alarm")) {
      const char *on = kvget(alertc, nalert, "sound");
      if (strcmp(on, "on")) say(0, "The alarm sound is off.");
      else play(S_ALARM, clampf(atoi(kvget(alertc, nalert, "sound_volume")) / 100.0f, 0, 1) * 0.6f);
    }
    else if (!strcmp(f->key, "preview-face")) { face_neg = !face_neg; set_theme(); sound(S_OK); flare = 0.6f; }
    return;
  }
  if (f->type == F_CHOICE && strcmp(f->key, "key") && strcmp(f->key, "focus_color")) { field_step(f, 1); return; }
  char hint[200], prompt[80]; cpy(prompt, f->label, sizeof prompt);
  if (f->type == F_HEX) cpy(hint, "a colour as #rrggbb, e.g. #8fd0ff", sizeof hint);
  else if (f->type == F_NUM) snprintf(hint, sizeof hint, "a number from %d to %d", f->lo, f->hi);
  else if (f->type == F_FONT) cpy(hint, "the name of an installed font, e.g. Inter or DejaVu Serif", sizeof hint);
  else if (!strcmp(f->key, "key")) cpy(hint, "one key name, e.g. space, Return, Escape, x", sizeof hint);
  else cpy(hint, "pale, text, mist, shade, or a colour as #rrggbb", sizeof hint);
  efield = f;
  begin_edit(E_FIELD, prompt, conf_get(f->key), hint);
}

static void enter_detail_row(void) {
  { const PageOps *o = page_ops(tab); if (o) { if (o->enter) o->enter(); return; } }
  if (tab == T_ZONES) {
    App *a = &apps[item(T_ZONES)];
    switch (dsel) {
      case 0: case 3: case 4: case 5: case 6: cycle_app(a, dsel, 1); break;
      case 1: begin_edit(E_RAM, "RAM LIMIT", a->ram, "e.g. 800M or 2G  (the laptop has 4G)"); break;
      case 2: begin_edit(E_CPU, "CPU LIMIT", a->cpu, "10% to 200%  (100% = one core; the laptop has two)"); break;
      case 7: begin_edit(E_FOLDER, "FOLDER IT SEES", a->folder, "inside your home, e.g. ~/projects/photos.  Empty = the zone's own folder"); break;
      case 8: open_overlay(M_CONFIRM); confirm_kind = C_DELAPP; break;
    }
  } else if (tab == T_KEYS) {
    Key *k = &keys[item(T_KEYS)];
    switch (dsel) {
      case 0: begin_capture(item(T_KEYS)); break;
      case 1: begin_edit(E_KEYDESC, "WHAT IT DOES", k->desc, "a few words, shown in the key list"); break;
      case 2: cap_target = item(T_KEYS); open_overlay(M_PICK); pick_kind = P_ACTION; psel = 0; ptop = 0; break;
      case 3: open_overlay(M_CONFIRM); confirm_kind = C_DELKEY; break;
    }
  } else if (is_settings(tab)) {
    const Section *s = cur_section();
    field_enter(s->f[0].type == F_PAL ? &s->f[0] : &s->f[dsel]);
  } else if (tab == T_SERVICES && nsvis) {
    svc_sel = svis[sel[T_SERVICES]]; svc_act = SVC_ACTS[dsel];
    open_overlay(M_PASSWORD); pwlen = 0; pw[0] = 0; grab(1); leaving = 0; pw_svc = 1;
  }
}

static void enter_list_row(void) {
  int it = item(tab);
  sound(S_OK);
  { const PageOps *o = page_ops(tab);
    if (o) { if (o->dlen && o->dlen() > 0) { focus = 1; dsel = 0; dtop = 0; } else if (o->enter) o->enter(); return; } }
  if (tab == T_ZONES) {
    if (it < 0) begin_edit(E_NEWAPP, "ADD AN APP", "", "its program name, e.g. firefox");
    else { focus = 1; dsel = 0; dtop = 0; }
  } else if (tab == T_RUNNING) {
    if (it >= 0) { open_overlay(M_CONFIRM); confirm_kind = C_STOP; }
  } else if (tab == T_KEYS) {
    if (it == -2) begin_capture(-1);
    else if (it == -1) { open_overlay(M_CONFIRM); confirm_kind = C_RESETKEYS; }
    else { focus = 1; dsel = 0; dtop = 0; }
  } else if (tab == T_TRUTH) { focus = 1;
  } else if (tab == T_SERVICES) { if (nsvis) { focus = 1; dsel = 0; }
  } else if (tab == T_STATUS) {
  } else {
    focus = 1; dsel = 0; dtop = 0;
    if (cur_section()->f[0].type == F_PAL)            /* start on the palette in use */
      for (int i = 0; i < npals; i++) if (!strcmp(look("palette"), pals[i].name)) dsel = i;
  }
}

static void finish_edit(void) {
  mode = M_NORMAL;
  if (edit_kind == E_FIELD) { conf_set(efield->key, ebuf); return; }
  if (edit_kind == E_LOADOUT) { if (ok_or_say(ctl(NULL, "loadout-save", ebuf, NULL))) { say(0, "Loadout saved."); sound(S_OK); } lo_load(); return; }
  if (edit_kind == E_QUEST_NEW || edit_kind == E_QUEST_STEP || edit_kind == E_QUEST_RENAME) {
    char qi[16]; snprintf(qi, sizeof qi, "%d", sel[T_QUESTS] - 1);
    int rc = edit_kind == E_QUEST_NEW ? ctl(NULL, "quest-add", ebuf, NULL)
           : edit_kind == E_QUEST_STEP ? ctl(NULL, "step-add", qi, ebuf, NULL) : ctl(NULL, "quest-rename", qi, ebuf, NULL);
    if (ok_or_say(rc)) sound(S_OK);
    qs_load();
    if (edit_kind == E_QUEST_NEW) { sel[T_QUESTS] = nqs; focus = 1; dsel = 0; }
    return;
  }
  if (edit_kind == E_SEARCH) { cpy(tsearch, ebuf, sizeof tsearch); truth_filter(sel[T_TRUTH]); tfollow = 1; sound(S_OK); return; }
  if (edit_kind == E_NEWAPP) {
    if (!ebuf[0]) return;
    cpy(newapp, ebuf, sizeof newapp);
    open_overlay(M_PICK); pick_kind = P_ZONE_NEWAPP; psel = 0; ptop = 0; return;
  }
  if (edit_kind <= E_FOLDER) {
    App *a = &apps[item(T_ZONES)];
    const char *f = edit_kind == E_RAM ? "ram" : edit_kind == E_CPU ? "cpu" : "folder";
    if (ok_or_say(ctl(NULL, "app-set", a->name, f, ebuf, NULL))) sound(S_OK);
    load_apps(); after_change(); return;
  }
  if (edit_kind == E_KEYDESC) {
    char i[16]; snprintf(i, sizeof i, "%d", item(T_KEYS));
    if (ok_or_say(ctl(NULL, "key-desc", i, ebuf, NULL))) sound(S_OK);
  } else if (edit_kind == E_KEYCMD || edit_kind == E_KEYAPP) {
    char c[220];
    if (!ebuf[0]) return;
    if (edit_kind == E_KEYAPP) snprintf(c, sizeof c, "zone %s", ebuf); else cpy(c, ebuf, sizeof c);
    if (cap_target == -1) {     /* adding a key: next, its words */
      cpy(newkey_cmd, c, sizeof newkey_cmd);
      char dflt[220];
      if (edit_kind == E_KEYAPP) snprintf(dflt, sizeof dflt, "Open %s", ebuf); else cpy(dflt, c, sizeof dflt);
      begin_edit(E_NEWKEYDESC, "WHAT IT DOES", dflt, "a few words, shown in the key list");
      return;
    }
    char i[16]; snprintf(i, sizeof i, "%d", item(T_KEYS));
    if (ok_or_say(ctl(NULL, "key-cmd", i, c, NULL))) sound(S_OK);
  } else if (edit_kind == E_NEWKEYDESC) {
    if (ok_or_say(ctl(NULL, "key-add", newkey_combo, ebuf[0] ? ebuf : newkey_cmd, newkey_cmd, NULL))) {
      load_keys(); sel[T_KEYS] = extra_rows(T_KEYS) + nkeys - 1; focus = 1; dsel = 0;
      say(0, "Key added. It works after you apply."); sound(S_OK);
    }
  }
  load_keys(); after_change();
}

static void finish_pick(void) {
  mode = M_NORMAL;
  if (pick_kind == P_GOV) {
    char w[80]; snprintf(w, sizeof w, "to set the CPU mode to %s", govs[psel]); start_root("governor", govs[psel], w); return;
  }
  if (pick_kind == P_DAY) { tday = psel; load_truth(); truth_filter(sel[T_TRUTH]); tfollow = 1; sound(S_OK); return; }
  if (pick_kind == P_ZONE_NEWAPP) {
    if (ok_or_say(ctl(NULL, "app-add", newapp, ZONES[psel], NULL))) {
      load_apps(); sound(S_OK);
      for (int i = 0; i < napps; i++) if (!strcmp(apps[i].name, newapp)) sel[T_ZONES] = i + 1;
      focus = 1; dsel = 0;
    }
    after_change(); return;
  }
  const char *c = ACTIONS[psel].cmd;
  if (!strcmp(c, "@app")) { begin_edit(E_KEYAPP, "OPEN WHICH APP?", "", "its program name, e.g. firefox. It opens in its own zone."); return; }
  if (!strcmp(c, "@type")) {
    begin_edit(E_KEYCMD, "COMMAND", cap_target >= 0 ? keys[cap_target].cmd : "",
               "runs exactly as typed.  Use  zone <app>  to keep it in a sandbox");
    return;
  }
  if (cap_target == -1) {
    cpy(newkey_cmd, c, sizeof newkey_cmd);
    begin_edit(E_NEWKEYDESC, "WHAT IT DOES", ACTIONS[psel].label, "a few words, shown in the key list");
    return;
  }
  char i[16]; snprintf(i, sizeof i, "%d", item(T_KEYS));
  if (ok_or_say(ctl(NULL, "key-cmd", i, c, NULL))) { ctl(NULL, "key-desc", i, ACTIONS[psel].label, NULL); sound(S_OK); }
  load_keys(); after_change();
}

static void clamp_list(void) {
  int n = list_len(tab);
  if (sel[tab] >= n) sel[tab] = n - 1;
  if (sel[tab] < 0) sel[tab] = 0;
  if (focus && (tab == T_ZONES || tab == T_KEYS || tab == T_RUNNING) && item(tab) < 0) focus = 0;
}

static void finish_confirm(void) {
  mode = M_NORMAL;
  char i[16];
  switch (confirm_kind) {
    case C_DELAPP: ok_or_say(ctl(NULL, "app-del", apps[item(T_ZONES)].name, NULL)); focus = 0; load_apps(); break;
    case C_STOP: if (ok_or_say(ctl(NULL, "stop", runs[item(T_RUNNING)].unit, NULL))) say(0, "Closed."); load_runs(); break;
    case C_DELKEY: snprintf(i, sizeof i, "%d", item(T_KEYS)); ok_or_say(ctl(NULL, "key-del", i, NULL)); focus = 0; load_keys(); break;
    case C_RESETKEYS: ok_or_say(ctl(NULL, "key-reset", NULL)); load_keys(); say(0, "Original keys restored. Apply to keep them."); break;
    case C_DISCARD: ctl(NULL, "discard", NULL); load_apps(); load_keys(); nalert = load_conf("alerts", alertc, 16);
                    reload_look(); say(0, "Changes thrown away."); break;
    case C_RESETLOOK: ok_or_say(ctl(NULL, "look-reset", NULL)); reload_look(); say(0, "The starting look is back. Apply to keep it."); break;
    case C_ALERTTEST: ok_or_say(ctl(NULL, "alert-test", NULL)); break;
    case C_QUICK: quick_do(qask); break;
    case C_KEEPDISP: keep_mode[0] = 0; say(0, "Kept. It stays after a restart too."); break;
    case C_PERFSTOP: if (sel[T_PERF] > 0 && ok_or_say(ctl(NULL, "stop", papp[sel[T_PERF] - 1].unit, NULL))) say(0, "Closed.");
                     perf_load(); focus = 0; break;
    case C_QUESTDEL: { char qi[16]; snprintf(qi, sizeof qi, "%d", sel[T_QUESTS] - 1);
                       ok_or_say(ctl(NULL, "quest-del", qi, NULL)); qs_load(); focus = 0; break; }
  }
  sound(S_OK);
  clamp_list(); after_change();
}

/* ====================================================================== keys pressed */
static const char *key_name(KeySym ks, char *tmp) {
  if (ks >= XK_a && ks <= XK_z) { tmp[0] = (char)('A' + (ks - XK_a)); tmp[1] = 0; return tmp; }
  if (ks >= XK_0 && ks <= XK_9) { tmp[0] = (char)('0' + (ks - XK_0)); tmp[1] = 0; return tmp; }
  if (ks >= XK_F1 && ks <= XK_F12) { snprintf(tmp, 8, "F%d", (int)(ks - XK_F1 + 1)); return tmp; }
  switch (ks) {
    case XK_Return: return "Enter"; case XK_space: return "Space"; case XK_Tab: return "Tab";
    case XK_Escape: return "Esc"; case XK_BackSpace: return "Backspace"; case XK_Delete: return "Delete";
    case XK_Up: return "Up"; case XK_Down: return "Down"; case XK_Left: return "Left"; case XK_Right: return "Right";
    case XK_Home: return "Home"; case XK_End: return "End"; case XK_Prior: return "PageUp"; case XK_Next: return "PageDown";
    case XK_Print: return "Print"; case XK_equal: return "Equal"; case XK_minus: return "Minus";
    case XK_comma: return "Comma"; case XK_period: return "Period"; case XK_slash: return "Slash";
    case XK_semicolon: return "Semicolon"; case XK_apostrophe: return "Apostrophe";
    case XK_bracketleft: return "BracketLeft"; case XK_bracketright: return "BracketRight";
    case XK_backslash: return "Backslash"; case XK_grave: return "Grave";
    case XF86XK_AudioRaiseVolume: return "VolumeUp"; case XF86XK_AudioLowerVolume: return "VolumeDown";
    case XF86XK_AudioMute: return "Mute"; case XF86XK_AudioMicMute: return "MicMute";
    case XF86XK_MonBrightnessUp: return "BrightnessUp"; case XF86XK_MonBrightnessDown: return "BrightnessDown";
  }
  return NULL;
}
static int is_mod(KeySym ks) {
  return ks == XK_Shift_L || ks == XK_Shift_R || ks == XK_Control_L || ks == XK_Control_R ||
         ks == XK_Alt_L || ks == XK_Alt_R || ks == XK_Super_L || ks == XK_Super_R ||
         ks == XK_Meta_L || ks == XK_Meta_R || ks == XK_ISO_Level3_Shift || ks == XK_Caps_Lock ||
         ks == XK_Num_Lock || ks == XK_Hyper_L || ks == XK_Hyper_R;
}
static void mods_str(unsigned st, KeySym held, char *o, size_t n) {
  int sup = (st & Mod4Mask) || held == XK_Super_L || held == XK_Super_R;
  int ctr = (st & ControlMask) || held == XK_Control_L || held == XK_Control_R;
  int alt = (st & Mod1Mask) || held == XK_Alt_L || held == XK_Alt_R;
  int sh = (st & ShiftMask) || held == XK_Shift_L || held == XK_Shift_R;
  snprintf(o, n, "%s%s%s%s", sup ? "Super+" : "", ctr ? "Ctrl+" : "", alt ? "Alt+" : "", sh ? "Shift+" : "");
}

static void on_capture(XKeyEvent *e) {
  KeySym ks = XLookupKeysym(e, 0);
  if (is_mod(ks)) { mods_str(e->state, ks, capmods, sizeof capmods); sound(S_MOVE); return; }
  unsigned st = e->state & (ShiftMask | ControlMask | Mod1Mask | Mod4Mask);
  if (ks == XK_Escape && !st) { mode = M_NORMAL; grab(0); sound(S_BACK); return; }
  char tmp[8], combo[64]; const char *k = key_name(ks, tmp);
  if (!k) { say(1, "That key can't be used. Try another."); return; }
  mods_str(st, 0, combo, sizeof combo);
  strncat(combo, k, sizeof combo - strlen(combo) - 1);
  mode = M_NORMAL; grab(0);
  if (cap_target >= 0) {
    char i[16]; snprintf(i, sizeof i, "%d", cap_target);
    if (ok_or_say(ctl(NULL, "key-set", i, combo, NULL))) { say(0, "Key changed. It works after you apply."); sound(S_OK); }
    load_keys(); after_change();
  } else {
    for (int j = 0; j < nkeys; j++) if (!strcasecmp(keys[j].combo, combo)) {
      char m[200]; snprintf(m, sizeof m, "%s is already used for: %s", combo, keys[j].desc); say(1, m); return;
    }
    cpy(newkey_combo, combo, sizeof newkey_combo); sound(S_OK);
    open_overlay(M_PICK); pick_kind = P_ACTION; psel = 0; ptop = 0;
  }
}

static void start_password(int leave) { open_overlay(M_PASSWORD); pwlen = 0; pw[0] = 0; grab(1); leaving = leave; pw_svc = 0; }

static void on_key(XKeyEvent *e) {
  KeySym ks = XLookupKeysym(e, 0);
  char ch[8] = ""; KeySym dummy; int nch = XLookupString(e, ch, sizeof ch - 1, &dummy, NULL);
  ch[nch > 0 ? nch : 0] = 0;
  int shift = e->state & ShiftMask;

  if (mode == M_CAPTURE) { on_capture(e); return; }

  if (mode == M_PASSWORD) {
    if (ks == XK_Escape) { mode = M_NORMAL; memset(pw, 0, sizeof pw); pwlen = 0; grab(0); leaving = 0; pw_svc = 0; sound(S_BACK); return; }
    if (ks == XK_Return || ks == XK_KP_Enter) {
      char in[300]; snprintf(in, sizeof in, "%s\n", pw);
      memset(pw, 0, sizeof pw); pwlen = 0;
      if (pw_svc == 2) {
        int rc = ctl(in, "root", root_act, root_arg, NULL);
        memset(in, 0, sizeof in); grab(0); mode = M_NORMAL; pw_svc = 0;
        if (rc == 0 && !strncmp(out, "OK", 2)) { say(0, "Done."); sound(S_APPLY); flare = 0.6f; }
        else if (rc == 0) say(1, "Wrong password. Nothing was changed.");
        else ok_or_say(rc);
        { const PageOps *o = page_ops(tab); if (o && o->load) o->load(); }
        clamp_list(); return;
      }
      if (pw_svc) {
        Svc *v = &svc[svc_sel];
        int rc = ctl(in, "svc", svc_act, strcmp(v->scope, "yours") ? "system" : "user", v->unit, NULL);
        memset(in, 0, sizeof in); grab(0); mode = M_NORMAL; pw_svc = 0;
        if (rc == 0 && !strncmp(out, "OK", 2)) {
          char m[200]; snprintf(m, sizeof m, "%s: %s done.", v->unit, svc_act); say(0, m); sound(S_APPLY);
        } else if (rc == 0) say(1, "Wrong password. Nothing was changed.");
        else ok_or_say(rc);
        load_services(); clamp_list();
        return;
      }
      ctl(in, "apply", NULL); memset(in, 0, sizeof in);
      grab(0); mode = M_NORMAL;
      if (!strncmp(out, "OK", 2)) {
        say(0, "Applied. The look and keys change now; app settings from each app's next start.");
        sound(S_APPLY); flare = 0.9f;
        ctl(NULL, "begin", NULL); load_apps(); load_keys(); nalert = load_conf("alerts", alertc, 16);
        reload_look(); after_change();
        if (leaving) running_flag = 0;
      } else { say(1, "Wrong password. Nothing was applied."); leaving = 0; }
      return;
    }
    if (ks == XK_BackSpace) { if (pwlen) pw[--pwlen] = 0; return; }
    if (nch == 1 && (unsigned char)ch[0] >= 32 && pwlen < (int)sizeof pw - 2) { pw[pwlen++] = ch[0]; pw[pwlen] = 0; flare = 0.35f; }
    return;
  }

  if (mode == M_EDIT) {
    size_t n = strlen(ebuf);
    if (ks == XK_Escape) { mode = M_NORMAL; sound(S_BACK); return; }
    if (ks == XK_Return || ks == XK_KP_Enter) { finish_edit(); return; }
    if (ks == XK_BackSpace) { if (n) { do n--; while (n > 0 && (ebuf[n] & 0xC0) == 0x80); ebuf[n] = 0; } return; }
    if ((e->state & ControlMask) && ks == XK_u) { ebuf[0] = 0; return; }
    if (nch == 1 && (unsigned char)ch[0] >= 32 && n + 1 < sizeof ebuf) { ebuf[n] = ch[0]; ebuf[n + 1] = 0; sound(S_MOVE); }
    return;
  }

  if (mode == M_PICK) {
    int n = pick_kind == P_ZONE_NEWAPP ? 4 : pick_kind == P_DAY ? 30 : pick_kind == P_GOV ? ngov : NACT;
    if (ks == XK_Escape) { mode = M_NORMAL; sound(S_BACK); return; }
    if (ks == XK_Up) { psel = (psel + n - 1) % n; sound(S_MOVE); }
    else if (ks == XK_Down) { psel = (psel + 1) % n; sound(S_MOVE); }
    else if (ks == XK_Prior) psel = psel > 8 ? psel - 8 : 0;
    else if (ks == XK_Next) psel = psel + 8 < n ? psel + 8 : n - 1;
    else if (ks == XK_Return || ks == XK_KP_Enter) { sound(S_OK); finish_pick(); }
    return;
  }

  if (mode == M_CONFIRM) {
    if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_y) finish_confirm();
    else if (ks == XK_Escape || ks == XK_n) { mode = M_NORMAL; sound(S_BACK); if (confirm_kind == C_KEEPDISP) disp_revert(); }
    return;
  }

  if (mode == M_FIND) { find_key(e, ks, ch, nch); return; }

  if (mode == M_LEAVE) {
    if (ks == XK_a) start_password(1);
    else if (ks == XK_q) { ctl(NULL, "discard", NULL); running_flag = 0; }
    else if (ks == XK_Escape) { mode = M_NORMAL; sound(S_BACK); }
    return;
  }

  /* normal */
  if (ks == XK_Tab || ks == XK_ISO_Left_Tab) {   /* the next page in this group */
    const Group *gr = &GROUPS[group_of(tab)];
    int k = tab - gr->first; k = (k + ((shift || ks == XK_ISO_Left_Tab) ? gr->n - 1 : 1)) % gr->n;
    set_tab(gr->first + k); clamp_list(); return;
  }
  if (ks == XK_q || ks == XK_e) {
    static int last_in[NGROUPS] = { T_STATUS, T_QUICK, T_LOOK, T_CHAR, T_CODEX };
    int g = group_of(tab); last_in[g] = tab;
    g = (g + (ks == XK_e ? 1 : NGROUPS - 1)) % NGROUPS;
    set_tab(last_in[g]); clamp_list(); return;
  }
  if (ks == XK_f) { find_open(); return; }
  if (!focus && ks >= XK_1 && ks <= XK_9) {
    const Group *gr = &GROUPS[group_of(tab)]; int k = (int)(ks - XK_1);
    if (k < gr->n) { set_tab(gr->first + k); clamp_list(); }
    return;
  }
  { const PageOps *o = page_ops(tab); if (o && o->key && o->key(ks)) return; }
  if (tab == T_TRUTH) {
    if (ks == XK_slash || ks == XK_s) { begin_edit(E_SEARCH, "SEARCH THE TRUTH LOG", tsearch, "a word or a name, e.g. firefox, USB, 14:05.  Empty = show everything"); return; }
    if (ks == XK_d) { open_overlay(M_PICK); pick_kind = P_DAY; psel = tday; ptop = 0; return; }
    if (ks == XK_c && tsearch[0]) { tsearch[0] = 0; truth_filter(sel[T_TRUTH]); tfollow = 1; sound(S_BACK); return; }
  }
  if (tab == T_SERVICES && ks == XK_h) {
    show_sys = !show_sys; svc_filter(); focus = 0; clamp_list(); sound(S_OK);
    say(0, show_sys ? "System services shown." : "System services hidden."); return;
  }
  if (ks == XK_a) {
    if (pending()) { sound(S_OK); start_password(0); }
    else say(0, "Nothing to apply.");
    return;
  }
  if (ks == XK_x) { if (pending()) { open_overlay(M_CONFIRM); confirm_kind = C_DISCARD; } return; }

  if (!focus) {
    int n = list_len(tab), old = sel[tab];
    if (ks == XK_Escape) { if (pending()) { open_overlay(M_LEAVE); sound(S_BACK); } else running_flag = 0; return; }
    if (!n) return;
    if (ks == XK_Up) sel[tab] = (sel[tab] + n - 1) % n;
    else if (ks == XK_Down) sel[tab] = (sel[tab] + 1) % n;
    else if (ks == XK_Prior) sel[tab] = sel[tab] > 8 ? sel[tab] - 8 : 0;
    else if (ks == XK_Next) sel[tab] = sel[tab] + 8 < n ? sel[tab] + 8 : n - 1;
    else if (ks == XK_Home) sel[tab] = 0;
    else if (ks == XK_End) sel[tab] = n - 1;
    else if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_Right) {
      if (ks != XK_Right || tab >= T_ALERT || item(tab) >= 0) enter_list_row();
    } else if (ks == XK_Delete && (tab == T_ZONES || tab == T_RUNNING || tab == T_KEYS) && item(tab) >= 0) {
      open_overlay(M_CONFIRM);
      confirm_kind = tab == T_ZONES ? C_DELAPP : tab == T_KEYS ? C_DELKEY : C_STOP;
    }
    if (sel[tab] != old) { sound(S_MOVE); if (tab == T_TRUTH) { truth_filter(sel[T_TRUTH]); tfollow = 1; } }
    return;
  }

  /* the truth log, when you are in it: scroll */
  if (tab == T_TRUTH) {
    int page = 12;
    if (ks == XK_Escape || ks == XK_BackSpace || ks == XK_Left) { focus = 0; sound(S_BACK); return; }
    if (ks == XK_Up) { ttop--; tfollow = 0; }
    else if (ks == XK_Down) ttop++;
    else if (ks == XK_Prior) { ttop -= page; tfollow = 0; }
    else if (ks == XK_Next) ttop += page;
    else if (ks == XK_Home) { ttop = 0; tfollow = 0; }
    else if (ks == XK_End) tfollow = 1;
    if (ttop < 0) ttop = 0;
    return;
  }

  /* focus on the right side */
  int n = detail_len(), old = dsel;
  const Field *f = NULL;
  if (is_settings(tab)) {
    const Section *s = cur_section();
    f = s->f[0].type == F_PAL ? NULL : &s->f[dsel];
  }
  int cyc = (tab == T_ZONES && (dsel == 0 || (dsel >= 3 && dsel <= 6))) ||
            (f && (f->type == F_CHOICE || f->type == F_NUM || f->type == F_FONT));
  if (ks == XK_Escape || ks == XK_BackSpace || (ks == XK_Left && !cyc)) { focus = 0; sound(S_BACK); return; }
  if (!n) return;
  if (ks == XK_Up) dsel = (dsel + n - 1) % n;
  else if (ks == XK_Down) dsel = (dsel + 1) % n;
  else if (cyc && (ks == XK_Left || ks == XK_Right)) {
    if (tab == T_ZONES) cycle_app(&apps[item(T_ZONES)], dsel, ks == XK_Left ? -1 : 1);
    else field_step(f, ks == XK_Left ? -1 : 1);
  } else if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_space) enter_detail_row();
  if (dsel != old) sound(S_MOVE);
}

/* ====================================================================== drawing */
static void layout(void) {
  int m = W / 16; if (m < 40) m = 40;
  ROW = fsize_now * 28 / 10; if (ROW < 26) ROW = 26;
  LX = m; LW = (W - 2 * m) * 38 / 100; RX = LX + LW + m; RW = W - RX - m;
  TOPY = 236; LISTH = H - TOPY - 110;
}

static void bar(int x, int y, float t) {   /* the breathing light at the chosen row */
  int h = (int)(ROW * (0.55f + 0.15f * sinf(t * 3.0f)));
  XFillRectangle(d, buf, gPale, x - 14, y - ROW + 10 + (ROW - h) / 2, 2, h);
}
static void row_highlight(int x, int y, int w, float t) {
  XFillRectangle(d, buf, gShade, x - 14, y - ROW + 10, w + 14, ROW);
  bar(x, y, t);
}
static void swatch(int x, int y, const char *hex, int w) {
  unsigned rgb[3]; parse_hex(hex, rgb);
  XSetForeground(d, gTmp, mix(base_rgb[C_VOID], rgb, fade));
  XFillRectangle(d, buf, gTmp, x, y - 13, w, 16);
  XDrawRectangle(d, buf, gMist, x, y - 13, w, 16);
}

static void list_row_text(int r, int y, int s) {
  XftColor *c = s ? &cPale : &cText;
  { const PageOps *o = page_ops(tab); if (o) { if (o->row) o->row(r, y, s); return; } }
  int it = r - extra_rows(tab);
  int ix = look_on("fx_icons") ? 24 : 0, iy = y - fsize_now / 2 - 1;
  char z[16];
  if (tab == T_ZONES) {
    if (it < 0) { text(fBody, s ? &cPale : &cMist, LX, y, "+   ADD AN APP", LW); return; }
    App *a = &apps[it]; cpy(z, a->zone, sizeof z); upper(z);
    zone_icon(LX + 6, iy, a->zone, fade);
    text(fBody, c, LX + ix, y, a->name, LW - 110 - ix);
    text_r(fSmall, s ? &cText : &cMist, LX + LW, y, z);
  } else if (tab == T_RUNNING) {
    Run *u = &runs[it]; char mb[24]; snprintf(mb, sizeof mb, "%s MB", u->mb);
    char nm[200]; cpy(nm, u->desc, sizeof nm); char *b = strchr(nm, '|'); if (b) *b = 0;
    char zl[16]; cpy(zl, nm, sizeof zl); char *sp2 = strchr(zl, ' '); if (sp2) *sp2 = 0;
    for (char *q = zl; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 32;
    zone_icon(LX + 6, iy, zl, fade);
    text(fBody, c, LX + ix, y, nm, LW - 90 - ix);
    text_r(fSmall, s ? &cText : &cMist, LX + LW, y, mb);
  } else if (tab == T_KEYS) {
    if (it == -2) { text(fBody, s ? &cPale : &cMist, LX, y, "+   ADD A KEY", LW); return; }
    if (it == -1) { text(fBody, s ? &cPale : &cMist, LX, y, "\xe2\x86\xba   RESTORE THE ORIGINAL KEYS", LW); return; }
    Key *k = &keys[it];
    int kw = LW * 40 / 100;
    text(fMono, s ? &cPale : &cText, LX, y, k->combo, kw - 12);
    text(fBody, s ? &cText : &cMist, LX + kw, y, k->desc, LW - kw);
  } else if (tab == T_TRUTH) {
    text(fBody, c, LX, y, KINDS[r], LW - 70);
    char n2[16]; snprintf(n2, sizeof n2, "%d", kcount[r]);
    text_r(fSmall, s ? &cText : &cMist, LX + LW, y, n2);
  } else if (tab == T_SERVICES) {
    Svc *v = &svc[svis[r]];
    char nm[100]; cpy(nm, v->unit, sizeof nm); char *dot = strstr(nm, ".service"); if (dot) *dot = 0;
    int on = !strncmp(v->state, "active", 6), bad = !strncmp(v->state, "failed", 6);
    XSetForeground(d, gTmp, mix(base_rgb[C_VOID], base_rgb[bad ? C_BAD : on ? C_PALE : C_MIST], fade));
    if (on || bad) XFillArc(d, buf, gTmp, LX, y - fsize_now / 2 - 5, 9, 9, 0, 360 * 64);
    else XDrawArc(d, buf, gTmp, LX, y - fsize_now / 2 - 5, 8, 8, 0, 360 * 64);
    text(fBody, c, LX + 22, y, nm, LW - 100);
    char sc2[10]; cpy(sc2, v->scope, sizeof sc2); upper(sc2);
    text_r(fSmall, s ? &cText : &cMist, LX + LW, y, sc2);
  } else {
    int n; const Section *sc = sections(tab, &n);
    text(fBody, c, LX, y, sc[r].name, LW);
  }
}

static void draw_list(float t) {
  int n = list_len(tab), vis2 = LISTH / ROW; if (vis2 < 3) vis2 = 3;
  if (sel[tab] < top[tab]) top[tab] = sel[tab];
  if (sel[tab] >= top[tab] + vis2) top[tab] = sel[tab] - vis2 + 1;
  if (top[tab] > n - vis2) top[tab] = n - vis2 > 0 ? n - vis2 : 0;
  float ty = (float)(TOPY + (sel[tab] - top[tab] + 1) * ROW);
  sel_y[tab] = lerp(sel_y[tab] == 0 ? ty : sel_y[tab], ty, 0.35f);
  if (!n) { text(fBody, &cMist, LX, TOPY + ROW, tab == T_RUNNING ? "No apps are running in zones." : "Nothing here.", LW); return; }
  XFillRectangle(d, buf, gShade, LX - 14, (int)sel_y[tab] - ROW + 10, LW + 14, ROW);
  if (!focus) bar(LX, (int)sel_y[tab], t);
  for (int r = top[tab]; r < n && r < top[tab] + vis2; r++)
    list_row_text(r, TOPY + (r - top[tab] + 1) * ROW, r == sel[tab]);
  if (top[tab] > 0) text(fMono, &cMist, LX + LW - 10, TOPY + 4, "\xe2\x96\xb4", 0);
  if (top[tab] + vis2 < n) text(fMono, &cMist, LX + LW - 10, TOPY + vis2 * ROW + 22, "\xe2\x96\xbe", 0);
}

static void detail_row(int i, const char *label, const char *val, int cyc, float t) {
  int y = TOPY + (i + 1) * ROW;
  int s = focus && dsel == i;
  if (s) row_highlight(RX, y, RW, t);
  int lw = RW * 42 / 100;
  text(fSmall, s ? &cPale : &cMist, RX, y, label, lw - 10);
  if (val) {
    char v[240];
    if (cyc && s) snprintf(v, sizeof v, "\xe2\x80\xb9  %s  \xe2\x80\xba", val); else cpy(v, val, sizeof v);
    text(fBody, s ? &cPale : &cText, RX + lw, y, v, RW - lw);
  }
}

static void draw_settings_detail(float t) {
  const Section *s = cur_section();
  text(fTab, &cPale, RX, TOPY - 6, s->name, RW);
  int lw = RW * 42 / 100;
  if (s->f[0].type == F_PAL) {
    int vis2 = (LISTH - ROW) / ROW;
    if (dsel < dtop) dtop = dsel;
    if (dsel >= dtop + vis2) dtop = dsel - vis2 + 1;
    for (int i = dtop; i < npals && i < dtop + vis2; i++) {
      int y = TOPY + (i - dtop + 1) * ROW, sl = focus && dsel == i;
      if (sl) row_highlight(RX, y, RW, t);
      char lab[60];
      snprintf(lab, sizeof lab, "%s%s", pals[i].label, strcmp(look("palette"), pals[i].name) ? "" : "   \xe2\x97\x8f");
      text(fBody, sl ? &cPale : &cText, RX, y, lab, lw - 10);
      int sw = (RW - lw - 30) / 10; if (sw > 26) sw = 26;
      for (int c = 0; c < 10; c++) swatch(RX + lw + c * sw + (c >= 5 ? 14 : 0), y - 2, pals[i].col[c], sw - 4);
    }
    text(fSmall, &cMist, RX, TOPY + (npals + 1) * ROW + 26,
         "SHADOW  \xc2\xb7  NEGATIVE.   ENTER tries it here; A applies it everywhere.", RW);
    return;
  }
  for (int i = 0; i < s->n; i++) {
    const Field *f = &s->f[i];
    char v[120] = "";
    if (f->type == F_ACT) {
      int y = TOPY + (i + 1) * ROW;
      if (focus && dsel == i) row_highlight(RX, y, RW, t);
      text(fSmall, focus && dsel == i ? &cPale : &cMist, RX, y, f->label, RW);
      continue;
    }
    cpy(v, conf_get(f->key), sizeof v);
    if (f->type == F_CHOICE) upper(v);
    detail_row(i, f->label, v, f->type != F_HEX, t);
    if (f->type == F_HEX) swatch(RX + lw + text_w(fBody, v) + 14, TOPY + (i + 1) * ROW - 2, conf_get(f->key), 34);
  }
  int y = TOPY + (s->n + 1) * ROW + 26;
  text(fSmall, &cMist, RX, y, s->about, RW);
  if (s->f == LF_FOCUS) {   /* a pretend window with the focus line */
    int w = look_num("focus_width", 1), bx = RX, by = y + 26, bw = 220, bh = 110;
    const char *fc = look("focus_color");
    unsigned rgb[3];
    if (fc[0] == '#') parse_hex(fc, rgb);
    else memcpy(rgb, base_rgb[!strcmp(fc, "text") ? C_TEXT : !strcmp(fc, "mist") ? C_MIST : !strcmp(fc, "shade") ? C_SHADE : C_PALE], sizeof rgb);
    XFillRectangle(d, buf, gShade, bx, by, bw, bh);
    XSetForeground(d, gTmp, mix(base_rgb[C_VOID], rgb, fade));
    for (int k = 0; k < w; k++) XDrawRectangle(d, buf, gTmp, bx + k, by + k, bw - 2 * k - 1, bh - 2 * k - 1);
    text(fSmall, &cMist, bx + 16, by + 30, "A WINDOW YOU ARE IN", bw);
  } else if (s->f == LF_FONTS) {
    text(fBody, &cText, RX, y + 34, "Menus: the shadow realm keeps its own counsel.", RW);
    if (fTerm) text(fTerm, &cText, RX, y + 70, "terminal: shilpkaar@shilp ~ $ zone red unzip", RW);
  }
}

/* ---- TRUTH: the log lines of the chosen kind and day */
static void draw_truth(float t) {
  (void)t;
  char day[60]; day_str(tday, day, sizeof day, 1);
  text(fTab, &cPale, RX, TOPY - 6, day, RW);
  char info[200];
  snprintf(info, sizeof info, "%s%s%s%s", tsearch[0] ? "SEARCH: " : "", tsearch, tsearch[0] ? "      " : "",
           tday == 0 ? (tfollow ? "\xe2\x97\x8f LIVE" : "\xe2\x97\x8b PAUSED (End = live)") : "");
  text(fSmall, tday == 0 && tfollow ? &cPale : &cMist, RX, TOPY + 16, info, RW);
  int lh = fsize_now + 11, y0 = TOPY + 30, vis2 = (H - 120 - y0) / lh;
  if (vis2 < 3) vis2 = 3;
  if (tfollow || ttop > ntvis - vis2) ttop = ntvis - vis2;
  if (ttop < 0) ttop = 0;
  if (!ntvis) {
    text(fBody, &cMist, RX, y0 + lh, ntl ? "Nothing of this kind on this day." : "Nothing was written on this day.", RW);
    return;
  }
  int tw = text_w(fMono, "00:00") + 18;
  for (int i = ttop; i < ntvis && i < ttop + vis2; i++) {
    TL *e = &tl[tvis[i]];
    int y = y0 + (i - ttop + 1) * lh;
    text(fMono, &cMist, RX, y, e->t, 0);
    XftColor *c = strstr(e->s, "Wrong") || strstr(e->s, "error") || strstr(e->s, "could not") ? &cBad : &cText;
    text(fBody, c, RX + tw, y, e->s, RW - tw);
  }
  char pos[64]; snprintf(pos, sizeof pos, "%d\xe2\x80\x93%d OF %d", ttop + 1, ttop + vis2 < ntvis ? ttop + vis2 : ntvis, ntvis);
  text_r(fSmall, &cMist, RX + RW, TOPY + 16, pos);
}

/* ---- SERVICES: the chosen one, and what you can do with it */
static void draw_service(float t) {
  if (!nsvis) { text(fBody, &cMist, RX, TOPY + ROW, show_sys ? "No services." : "None of yours. H shows the system's.", RW); return; }
  Svc *v = &svc[svis[sel[T_SERVICES]]];
  char nm[100]; cpy(nm, v->unit, sizeof nm); char *dot = strstr(nm, ".service"); if (dot) *dot = 0;
  text(fTab, &cPale, RX, TOPY - 6, nm, RW);
  int lw = RW * 30 / 100;
  const char *kind = !strcmp(v->scope, "yours") ? "yours (runs as you)" : !strcmp(v->scope, "shilp") ? "Shilp's own (system)" : "the system's";
  char st[60]; cpy(st, v->state, sizeof st); char *sl = strchr(st, '/'); if (sl) *sl = ' ';
  const char *lab[3] = { "WHAT IT IS", "KIND", "STATE" }, *val[3] = { v->desc, kind, st };
  for (int i = 0; i < 3; i++) {
    int y = TOPY + (i + 1) * ROW;
    text(fSmall, &cMist, RX, y, lab[i], lw - 10);
    text(fBody, i == 2 && !strncmp(st, "failed", 6) ? &cBad : &cText, RX + lw, y, val[i], RW - lw);
  }
  const char *acts[3] = { "START", "STOP", "RESTART" };
  for (int i = 0; i < 3; i++) {
    int y = TOPY + (i + 5) * ROW, s2 = focus && dsel == i;
    if (s2) row_highlight(RX, y, RW, t);
    text(fSmall, s2 ? &cPale : &cMist, RX, y, acts[i], RW);
  }
  int y = TOPY + 9 * ROW;
  if (core_unit(v->unit)) text(fSmall, &cBad, RX, y, "SHILP NEEDS THIS ONE: stopping it may end your session or lock you out.", RW);
  else text(fSmall, &cMist, RX, y, "Each asks your password. It goes to the truth log.", RW);
}

/* ---- STATUS: a game HUD */
static void meter(int x, int y, int w, const char *label, float k, const char *val, int danger) {
  text(fSmall, &cMist, x, y, label, 0);
  int segs = 24, gap = 3, sw = (w - (segs - 1) * gap) / segs, by = y + 10, on = (int)(clampf(k, 0, 1) * segs + 0.5f);
  for (int i = 0; i < segs; i++) {
    XSetForeground(d, gTmp, mix(base_rgb[C_VOID], base_rgb[i < on ? (danger ? C_BAD : C_PALE) : C_SHADE], fade));
    XFillRectangle(d, buf, gTmp, x + i * (sw + gap), by, sw, 9);
  }
  text(fBody, danger ? &cBad : &cText, x, by + 30, val, w);
}
static void draw_status(float t) {
  (void)t;
  time_t now2 = time(NULL); struct tm tm; localtime_r(&now2, &tm);
  char hm[16], dt[60]; strftime(hm, sizeof hm, "%H:%M", &tm); strftime(dt, sizeof dt, "%A, %d %B %Y", &tm);
  int x = LX, y = TOPY + 40;
  if (fBig) text(fBig, &cPale, x, y + 30, hm, 0);
  text(fBody, &cMist, x, y + 70, dt, 0); upper(dt);
  /* the facts, left */
  const char *lab[6] = { "WI-FI", "NETWORK", "UP FOR", "APPS IN ZONES", "FACE", "CHANGES WAITING" };
  char ch[16]; snprintf(ch, sizeof ch, "%d", nchanges);
  const char *val[6] = { st_get("wifi"), *st_get("network") ? st_get("network") : "none", st_get("uptime"),
                         st_get("zone_apps"), st_get("face"), ch };
  for (int i = 0; i < 6; i++) {
    int yy = y + 130 + i * ROW;
    text(fSmall, &cMist, x, yy, lab[i], 0);
    char v[80]; cpy(v, val[i], sizeof v); if (i == 0 || i == 4) upper(v);
    text(fBody, &cText, x + 190, yy, v, LW - 190);
  }
  /* the meters, right */
  int mx = RX, mw = RW > 520 ? 520 : RW, my = TOPY - 10, gapy = 74;
  char v[200];
  int bat = atoi(st_get("battery"));
  if (*st_get("battery")) {
    snprintf(v, sizeof v, "%d%%   %s   %s", bat, st_get("battery_state"), st_get("battery_left"));
    meter(mx, my, mw, "BATTERY", bat / 100.0f, v, bat <= 15 && strcmp(st_get("battery_state"), "Charging"));
  } else meter(mx, my, mw, "BATTERY", 0, "no battery found", 0);
  int ru = atoi(st_get("ram_used")), rt = atoi(st_get("ram_total")); if (rt <= 0) rt = 1;
  snprintf(v, sizeof v, "%d of %d MB", ru, rt);
  meter(mx, my + gapy, mw, "MEMORY", (float)ru / rt, v, ru * 100 / rt > 88);
  int du = atoi(st_get("disk_used")), dtot = atoi(st_get("disk_total")); if (dtot <= 0) dtot = 1;
  snprintf(v, sizeof v, "%.1f of %.1f GB used", du / 1024.0, dtot / 1024.0);
  meter(mx, my + 2 * gapy, mw, "PENDRIVE", (float)du / dtot, v, du * 100 / dtot > 90);
  float ld = (float)atof(st_get("load")); int cores = atoi(st_get("cores")); if (cores <= 0) cores = 1;
  snprintf(v, sizeof v, "%.2f busy of %d cores", ld, cores);
  meter(mx, my + 3 * gapy, mw, "CPU", ld / cores, v, ld / cores > 0.95f);
  int tc = atoi(st_get("temp"));
  snprintf(v, sizeof v, "%d \xc2\xb0" "C", tc);
  meter(mx, my + 4 * gapy, mw, "HEAT", tc / 95.0f, tc ? v : "not known", tc >= 85);
  int slot = 5;   /* readings this laptop may not have take no space */
  if (*st_get("brightness")) { snprintf(v, sizeof v, "%s%%", st_get("brightness"));
    meter(mx, my + slot++ * gapy, mw, "BRIGHTNESS", atoi(st_get("brightness")) / 100.0f, v, 0); }
  if (*st_get("volume")) { snprintf(v, sizeof v, "%s%%", st_get("volume"));
    meter(mx, my + slot * gapy, mw, "VOLUME", atoi(st_get("volume")) / 100.0f, v, strstr(st_get("volume"), "muted") != NULL); }
}

static void draw_detail(float t) {
  int it = item(tab);
  { const PageOps *o = page_ops(tab); if (o) { if (o->detail) o->detail(t); return; } }
  if (is_settings(tab)) { draw_settings_detail(t); return; }
  if (tab == T_TRUTH) { draw_truth(t); return; }
  if (tab == T_SERVICES) { draw_service(t); return; }
  if (tab == T_STATUS) { draw_status(t); return; }
  if (tab == T_ZONES) {
    if (it < 0) {
      text(fBody, &cMist, RX, TOPY + ROW, "Every app you open goes through its zone.", RW);
      text(fBody, &cMist, RX, TOPY + 2 * ROW, "Its settings here decide what it may touch.", RW);
      text(fBody, &cMist, RX, TOPY + 3 * ROW, "Nothing is asked when it starts.", RW);
      return;
    }
    App *a = &apps[it]; char z[16]; cpy(z, a->zone, sizeof z); upper(z);
    int red = !strcmp(a->zone, "red"), off = !strcmp(a->zone, "offline");
    char fold[220];
    if (red || !strcmp(a->zone, "green")) cpy(fold, red ? "none (wiped on close)" : "all your files", sizeof fold);
    else cpy(fold, a->folder[0] ? a->folder : "its own folder in ~/.zones", sizeof fold);
    const char *vals[9] = { z, a->ram, a->cpu, red || off ? "never (zone)" : a->net,
                            red ? "never (zone)" : a->cam, red ? "off (zone)" : a->snd,
                            red ? "never (zone)" : a->usb, fold, NULL };
    int ix = look_on("fx_icons") ? 28 : 0;
    zone_icon(RX + 8, TOPY - 6 - fsize_now / 2 - 3, a->zone, fade);
    text(fTab, &cPale, RX + ix, TOPY - 6, a->name, RW - ix);
    for (int i = 0; i < 9; i++) {
      if (i == 8) {
        int y = TOPY + 9 * ROW;
        if (focus && dsel == 8) row_highlight(RX, y, RW, t);
        text(fSmall, focus && dsel == 8 ? &cBad : &cMist, RX, y, APPROWS[8], RW); continue;
      }
      detail_row(i, APPROWS[i], vals[i], i == 0 || (i >= 3 && i <= 6), t);
    }
    if (red) text(fSmall, &cMist, RX, TOPY + 11 * ROW, "RED always keeps internet, camera, sound and USB off.", RW);
  } else if (tab == T_RUNNING) {
    if (it < 0 || it >= nruns) return;
    Run *u = &runs[it]; char d2[200]; cpy(d2, u->desc, sizeof d2);
    char *f[4] = { d2, "", "", "" }; int k = 1;
    for (char *c = d2; *c && k < 4; c++) if (*c == '|') { *c = 0; f[k++] = c + 1; }
    for (int i = 0; i < k; i++) while (*f[i] == ' ') f[i]++;
    text(fTab, &cPale, RX, TOPY - 6, f[0], RW);
    char mb[40]; snprintf(mb, sizeof mb, "%s MB now", u->mb);
    detail_row(0, "USING", mb, 0, t);
    detail_row(1, "ALLOWED", f[1], 0, t);
    detail_row(2, "LIMITS", f[2], 0, t);
    text(fSmall, &cMist, RX, TOPY + 5 * ROW, "ENTER closes it (asks first).", RW);
  } else {
    if (it == -2) { text(fBody, &cMist, RX, TOPY + ROW, "Press ENTER, then press the new keys together.", RW); return; }
    if (it == -1) { text(fBody, &cMist, RX, TOPY + ROW, "Puts back the keys Shilp came with.", RW); return; }
    Key *k = &keys[it];
    text(fTab, &cPale, RX, TOPY - 6, k->combo, RW);
    detail_row(0, KEYROWS[0], k->combo, 0, t);
    detail_row(1, KEYROWS[1], k->desc, 0, t);
    detail_row(2, KEYROWS[2], k->cmd, 0, t);
    int y = TOPY + 4 * ROW;
    if (focus && dsel == 3) row_highlight(RX, y, RW, t);
    text(fSmall, focus && dsel == 3 ? &cBad : &cMist, RX, y, KEYROWS[3], RW);
  }
}

/* a dark slab for questions; it opens out of a thin line, like a game dialog */
static int slab(int lines, int *xo, int *wo) {
  int w = W * 56 / 100, h = 70 + lines * ROW, x = (W - w) / 2, y = (H - h) / 2;
  float k = look_on("fx_transitions") ? smooth((float)(now() - overlay_t0) / 0.16f) : 1;
  int hh = (int)(h * k); if (hh < 2) hh = 2;
  XFillRectangle(d, buf, gVoid, x, y + (h - hh) / 2, w, hh);
  XDrawRectangle(d, buf, gMist, x, y + (h - hh) / 2, w, hh);
  XFillRectangle(d, buf, gPale, x, y + (h - hh) / 2, w, 1);
  if (xo) *xo = x;
  if (wo) *wo = w;
  return k < 0.9f ? -1 : y;
}

static void draw_overlay(float t) {
  int y, x, w;
  if (mode == M_FIND) { find_draw(t); return; }
  if (mode == M_EDIT) {
    if ((y = slab(3, NULL, NULL)) < 0) return;
    text_c(fSmall, &cMist, y + 36, eprompt);
    char b[260]; int on = fmodf(t, 1.0f) < 0.6f;
    snprintf(b, sizeof b, "%s%s", ebuf, on ? "\xe2\x96\x8f" : " ");
    text_c(fTab, &cPale, y + 36 + ROW + 8, b);
    if (edit_kind == E_FIELD && efield->type == F_HEX && strlen(ebuf) == 7)
      swatch((W + text_w(fTab, b)) / 2 + 16, y + 36 + ROW + 6, ebuf, 40);
    text_c(fSmall, &cMist, y + 36 + 2 * ROW + 4, ehint);
    text_c(fSmall, &cMist, y + 36 + 3 * ROW, "ENTER = OK      ESC = CANCEL      CTRL+U = CLEAR");
  } else if (mode == M_CAPTURE) {
    if ((y = slab(3, NULL, NULL)) < 0) return;
    text_c(fSmall, &cMist, y + 36, cap_target >= 0 ? "PRESS THE NEW KEYS TOGETHER" : "PRESS THE KEYS FOR THE NEW KEY");
    char b[80]; snprintf(b, sizeof b, "%s\xe2\x80\xa6", capmods);
    float a = 0.5f + 0.5f * sinf(t * 4);
    text_c(fTab, a > 0.5f ? &cPale : &cText, y + 36 + ROW + 8, capmods[0] ? b : "\xe2\x80\xa6");
    text_c(fSmall, &cMist, y + 36 + 2 * ROW + 4, "e.g. hold Super, then press a letter.  Volume and brightness keys work alone.");
    text_c(fSmall, &cMist, y + 36 + 3 * ROW, "ESC = CANCEL");
  } else if (mode == M_PICK) {
    int n = pick_kind == P_ZONE_NEWAPP ? 4 : pick_kind == P_DAY ? 30 : pick_kind == P_GOV ? ngov : NACT;
    int vis2 = pick_kind == P_ZONE_NEWAPP ? 4 : pick_kind == P_GOV ? (ngov < 10 ? ngov : 10) : 10;
    if (psel < ptop) ptop = psel;
    if (psel >= ptop + vis2) ptop = psel - vis2 + 1;
    if ((y = slab(vis2, &x, &w)) < 0) return;
    x += 40;
    char title[120];
    if (pick_kind == P_ZONE_NEWAPP) snprintf(title, sizeof title, "ZONE FOR %s", newapp);
    else if (pick_kind == P_DAY) cpy(title, "WHICH DAY? (the last 30 are kept)", sizeof title);
    else if (pick_kind == P_GOV) cpy(title, "CPU MODE (asks your password)", sizeof title);
    else snprintf(title, sizeof title, "WHAT SHOULD %s DO?", cap_target >= 0 ? keys[cap_target].combo : newkey_combo);
    upper(title);
    text_c(fSmall, &cMist, y + 36, title);
    for (int i = ptop; i < n && i < ptop + vis2; i++) {
      int yy = y + 36 + (i - ptop + 1) * ROW, s = i == psel;
      if (s) row_highlight(x, yy, w - 80, t);
      if (pick_kind == P_GOV) {
        char g[24]; cpy(g, govs[i], sizeof g); upper(g);
        text(fBody, s ? &cPale : &cText, x, yy, g, w - 80);
      } else if (pick_kind == P_DAY) {
        char dl[60]; day_str(i, dl, sizeof dl, 1);
        text(fBody, s ? &cPale : &cText, x, yy, dl, w - 80);
      } else if (pick_kind == P_ZONE_NEWAPP) {
        char z[16]; cpy(z, ZONES[i], sizeof z); upper(z);
        int ix = look_on("fx_icons") ? 24 : 0;
        zone_icon(x + 6, yy - fsize_now / 2 - 1, ZONES[i], 1);
        text(fBody, s ? &cPale : &cText, x + ix, yy, z, 140);
        text(fBody, s ? &cText : &cMist, x + 150 + ix, yy, ZONE_SAY[i], w - 240 - ix);
      } else {
        text(fBody, s ? &cPale : &cText, x, yy, ACTIONS[i].label, (w - 80) / 2);
        if (ACTIONS[i].cmd[0] != '@') text(fMono, s ? &cText : &cMist, x + (w - 80) / 2 + 20, yy, ACTIONS[i].cmd, (w - 80) / 2 - 20);
      }
    }
  } else if (mode == M_CONFIRM) {
    if ((y = slab(2, NULL, NULL)) < 0) return;
    char q[300] = "";
    switch (confirm_kind) {
      case C_DELAPP: snprintf(q, sizeof q, "Remove the settings of %s? It will ask its zone next time.", apps[item(T_ZONES)].name); break;
      case C_STOP: { char nm[200]; cpy(nm, runs[item(T_RUNNING)].desc, sizeof nm); char *b = strchr(nm, '|'); if (b) *b = 0;
                     snprintf(q, sizeof q, "Close %s now?", nm); break; }
      case C_DELKEY: snprintf(q, sizeof q, "Delete %s (%s)?", keys[item(T_KEYS)].combo, keys[item(T_KEYS)].desc); break;
      case C_RESETKEYS: cpy(q, "Throw away all your key changes and restore the original keys?", sizeof q); break;
      case C_DISCARD: cpy(q, "Throw away every change that is waiting?", sizeof q); break;
      case C_RESETLOOK: cpy(q, "Put every look setting back to how Shilp came?", sizeof q); break;
      case C_ALERTTEST: snprintf(q, sizeof q, "Show the red alert now? Press %s %s times to close it.",
                                 kvget(alertc, nalert, "key"), kvget(alertc, nalert, "presses")); break;
      case C_QUICK: snprintf(q, sizeof q, "%s now? Open apps will close.", qask ? qask->label : ""); break;
      case C_KEEPDISP: { int left = 12 - (int)(now() - keep_t0); if (left < 0) left = 0;
                         snprintf(q, sizeof q, "Keep this screen size? It goes back by itself in %d.", left); break; }
      case C_PERFSTOP: cpy(q, "Close this app now?", sizeof q); break;
      case C_QUESTDEL: snprintf(q, sizeof q, "Delete the quest \"%s\"?", sel[T_QUESTS] > 0 ? qs[sel[T_QUESTS] - 1].title : ""); break;
    }
    text_c(fBody, &cPale, y + 36 + 10, q);
    text_c(fSmall, &cMist, y + 36 + ROW + 18, "ENTER = YES      ESC = NO");
  } else if (mode == M_PASSWORD) {
    if ((y = slab(3, NULL, NULL)) < 0) return;
    text_c(fSmall, &cMist, y + 36, "TYPE YOUR PASSWORD");
    text_c(fBody, &cText, y + 36 + ROW + 4, "Nothing is shown while you type.");
    char c2[200];
    if (pw_svc == 2) {
      text_c(fSmall, &cMist, y + 36 + 2 * ROW, root_what);
      text_c(fSmall, &cMist, y + 36 + 3 * ROW, "ENTER = DO IT      ESC = CANCEL");
    } else if (pw_svc) {
      snprintf(c2, sizeof c2, "to %s %s", svc_act, svc[svc_sel].unit);
      text_c(fSmall, core_unit(svc[svc_sel].unit) && strcmp(svc_act, "start") ? &cBad : &cMist, y + 36 + 2 * ROW, c2);
      text_c(fSmall, &cMist, y + 36 + 3 * ROW, "ENTER = DO IT      ESC = CANCEL");
    } else {
      snprintf(c2, sizeof c2, "%d change%s will be applied", nchanges, nchanges == 1 ? "" : "s");
      text_c(fSmall, &cMist, y + 36 + 2 * ROW, c2);
      text_c(fSmall, &cMist, y + 36 + 3 * ROW, "ENTER = APPLY      ESC = CANCEL");
    }
  } else if (mode == M_LEAVE) {
    int shown = nchanges > 6 ? 6 : nchanges;
    if ((y = slab(shown + 2, NULL, NULL)) < 0) return;
    text_c(fSmall, &cMist, y + 36, "CHANGES ARE WAITING");
    for (int i = 0; i < shown; i++) text_c(fBody, &cText, y + 36 + (i + 1) * ROW, changes[i]);
    if (nchanges > shown) { char m[40]; snprintf(m, sizeof m, "and %d more", nchanges - shown); text_c(fSmall, &cMist, y + 36 + (shown + 1) * ROW, m); }
    text_c(fSmall, &cPale, y + 36 + (shown + 2) * ROW + 6, "A = APPLY      Q = LEAVE WITHOUT THEM      ESC = STAY");
  }
}

/* draw a frame; show = put it on the screen (0 = draw the page unseen, fully lit) */
static void draw(float t, int show) {
  float k = 1, since = (float)(now() - trans_t0);
  if (show && nsp && since < T_TRANS) k = smooth((since - T_TRANS * 0.55f) / (T_TRANS * 0.45f));
  if (k != fade || !show) { fade = k; paint_colors(k); }

  XFillRectangle(d, buf, gVoid, 0, 0, W, H);
  if (show) {
    motes_draw(t, mode != M_NORMAL);
    if (look_on("fx_sigil")) sigil_draw(t, mode != M_NORMAL);
    if (nsp) sparks_draw(since / T_TRANS);
    dots_flush();
  }

  XftColor tp, tm; xcol(&tp, base_rgb[C_PALE], 1); xcol(&tm, base_rgb[C_MIST], 1);   /* the frame stays lit */
  text(fSmall, &tm, LX, 74, "SHILP  /  CONTROL PANEL", 0);
  if (pending()) {
    char p[48]; snprintf(p, sizeof p, "%d CHANGE%s WAITING  \xc2\xb7  A = APPLY", nchanges, nchanges == 1 ? "" : "S");
    text_r(fSmall, (fmodf(t, 2.0f) < 1.4f) ? &tp : &tm, W - LX, 74, p);
  }
  int x = LX, ty = 128, g0 = group_of(tab);
  XftColor tt; xcol(&tt, base_rgb[C_TEXT], 1);
  for (int g = 0; g < NGROUPS; g++) {        /* the groups */
    int w = text(fTab, g == g0 ? &tp : &tm, x, ty, GROUPS[g].name, 0);
    if (g == g0) { XSetForeground(d, gTmp, pix(base_rgb[C_PALE][0], base_rgb[C_PALE][1], base_rgb[C_PALE][2]));
                   XFillRectangle(d, buf, gTmp, x - 12, ty - fsize_now - 2, 3, fsize_now + 4); }
    x += w + 54;
  }
  text_r(fSmall, &tm, W - LX, ty, "Q  /  E");
  x = LX; ty += fsize_now + 24;
  const Group *gr = &GROUPS[g0];
  for (int i = gr->first; i < gr->first + gr->n; i++) {   /* its pages */
    char num[64]; snprintf(num, sizeof num, "%d  %s", i - gr->first + 1, TABS[i]);
    int w = text(fBody, i == tab ? &tp : &tm, x, ty, num, 0);
    if (i == tab && show) {
      ul_x = ul_w == 0 ? (float)x : lerp(ul_x, (float)x, 0.3f);
      ul_w = lerp(ul_w == 0 ? (float)w : ul_w, (float)w, 0.3f);
    }
    x += w + 40;
  }
  (void)tt;
  CONTENT_Y = ty + 20;
  XSetForeground(d, gTmp, pix(base_rgb[C_PALE][0], base_rgb[C_PALE][1], base_rgb[C_PALE][2]));
  XFillRectangle(d, buf, gTmp, (int)ul_x, ty + 10, (int)ul_w, 2);
  XSetForeground(d, gTmp, pix(base_rgb[C_SHADE][0], base_rgb[C_SHADE][1], base_rgb[C_SHADE][2]));
  XFillRectangle(d, buf, gTmp, LX, ty + 11, W - 2 * LX, 1);

  if (k > 0.02f) { if (tab != T_STATUS && !(page_ops(tab) && list_len(tab) == 0)) draw_list(t); draw_detail(t); }
  if (!show) return;
  if (k != 1) paint_colors(1);
  draw_overlay(t);

  if (msg[0] && now() - msg_t < 5) text(fBody, msg_bad ? &cBad : &cPale, LX, H - 76, msg, W - 2 * LX);
  int settings = is_settings(tab);
  const char *hint =
    mode != M_NORMAL ? "" :
    (tab == T_STATUS || (page_ops(tab) && list_len(tab) == 0 && tab != T_QUICK)) ? "Q E GROUPS    TAB PAGES    F FIND    ESC LEAVE" :
    tab == T_QUICK ? "ARROWS MOVE    ENTER DO IT    Q E GROUPS    TAB PAGES    F FIND" :
    tab == T_TRUTH ? (focus ? "\xe2\x86\x91\xe2\x86\x93 SCROLL    PGUP PGDN    END LIVE    / SEARCH    D DAY    C CLEAR    ESC BACK"
                            : "\xe2\x86\x91\xe2\x86\x93 KIND    ENTER READ    / SEARCH    D DAY    C CLEAR    TAB NEXT PAGE") :
    tab == T_SERVICES ? (focus ? "\xe2\x86\x91\xe2\x86\x93 MOVE    ENTER DO IT (password)    ESC BACK"
                               : (show_sys ? "\xe2\x86\x91\xe2\x86\x93 MOVE    ENTER OPEN    H HIDE SYSTEM ONES    TAB NEXT PAGE"
                                           : "\xe2\x86\x91\xe2\x86\x93 MOVE    ENTER OPEN    H SHOW SYSTEM ONES    TAB NEXT PAGE")) :
    !focus ? (tab == T_RUNNING ? "\xe2\x86\x91\xe2\x86\x93 MOVE    ENTER CLOSE APP    TAB NEXT PAGE    ESC LEAVE"
              : settings ? "\xe2\x86\x91\xe2\x86\x93 MOVE    ENTER OPEN    Q E GROUPS    TAB PAGES    F FIND    ESC LEAVE"
                         : "\xe2\x86\x91\xe2\x86\x93 MOVE    ENTER OPEN    Q E GROUPS    TAB PAGES    F FIND    ESC LEAVE")
           : (tab == T_KEYS ? "\xe2\x86\x91\xe2\x86\x93 MOVE    ENTER CHANGE    ESC BACK"
                            : "\xe2\x86\x91\xe2\x86\x93 MOVE    \xe2\x86\x90\xe2\x86\x92 CHANGE    ENTER TYPE / DO    ESC BACK");
  text(fSmall, &cMist, LX, H - 40, hint, 0);
  if (mode == M_NORMAL && pending()) text_r(fSmall, &cMist, W - LX, H - 40, "A APPLY    X THROW AWAY");

  XCopyArea(d, buf, win, gVoid, 0, 0, W, H, 0, 0); XFlush(d);
}

static void on_sig(int s) { (void)s; running_flag = 0; }

int main(int argc, char **argv) {
#ifdef SHILP_TEST
  const char *shot = NULL; double shot_after = 1.5; const char *keyscript = NULL;
  const char *dump = getenv("SHILP_TEST_SOUND_DUMP");
#endif
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--tab") && i + 1 < argc) {
      i++;
      for (int k = 0; k < NTABS; k++) {
        char low[16]; cpy(low, TABS[k], sizeof low);
        for (char *c = low; *c; c++) if (*c >= 'A' && *c <= 'Z') *c += 32;
        if (!strcmp(argv[i], low)) tab = k;
      }
    } else if (!strcmp(argv[i], "--negative")) face_neg = 1;
    else if (!strcmp(argv[i], "--ctl") && i + 1 < argc) CTL = argv[++i];
    else if (!strcmp(argv[i], "--colors") && i + 1 < argc) i++;   /* older wrapper: colours now come from LOOK */
#ifdef SHILP_TEST   /* only in test builds: scripted keys and screenshots */
    else if (!strcmp(argv[i], "--test-exit-after") && i + 1 < argc) { shot = "x"; shot_after = atof(argv[++i]); }
    else if (!strcmp(argv[i], "--test-keys") && i + 1 < argc) keyscript = argv[++i];
#endif
  }
  rng ^= (unsigned long long)time(NULL) * 2654435761ULL;
  signal(SIGTERM, on_sig); signal(SIGINT, on_sig); signal(SIGPIPE, SIG_IGN);

#ifdef SHILP_TEST
  if (dump) {   /* write every sound as raw audio, for checking */
    for (int k = S_MOVE; k <= S_APPLY; k++) {
      char p[300]; snprintf(p, sizeof p, "%s/sound%d.raw", dump, k);
      int n = make_sound(k, 0.3f); FILE *f = fopen(p, "wb");
      if (f) { fwrite(snd_buf, 2, (size_t)n, f); fclose(f); }
    }
    return 0;
  }
#endif

  d = XOpenDisplay(NULL);
  if (!d) { fprintf(stderr, "shilp-control: cannot open display\n"); return 1; }
  scr = DefaultScreen(d); W = DisplayWidth(d, scr); H = DisplayHeight(d, scr);
  vis = DefaultVisual(d, scr); cm = DefaultColormap(d, scr);
  if (vis->class != TrueColor) { fprintf(stderr, "shilp-control: needs a TrueColor screen\n"); return 1; }

  XSetWindowAttributes wa; wa.background_pixel = BlackPixel(d, scr);
  win = XCreateWindow(d, RootWindow(d, scr), 0, 0, W, H, 0, CopyFromParent, InputOutput,
                      CopyFromParent, CWBackPixel, &wa);
  XStoreName(d, win, "Control Panel");
  XClassHint chh = { "shilp-panel", "Shilp-panel" }; XSetClassHint(d, win, &chh);
  Atom st = XInternAtom(d, "_NET_WM_STATE", False), fs = XInternAtom(d, "_NET_WM_STATE_FULLSCREEN", False);
  XChangeProperty(d, win, st, XA_ATOM, 32, PropModeReplace, (unsigned char *)&fs, 1);
  Atom del = XInternAtom(d, "WM_DELETE_WINDOW", False); XSetWMProtocols(d, win, &del, 1);
  XSelectInput(d, win, KeyPressMask | StructureNotifyMask | ExposureMask | FocusChangeMask);
  XMapRaised(d, win);
  { XEvent e; memset(&e, 0, sizeof e); e.xclient.type = ClientMessage; e.xclient.window = win; e.xclient.message_type = st;
    e.xclient.format = 32; e.xclient.data.l[0] = 1; e.xclient.data.l[1] = (long)fs; e.xclient.data.l[3] = 1;
    XSendEvent(d, RootWindow(d, scr), False, SubstructureRedirectMask | SubstructureNotifyMask, &e); }

  buf = XCreatePixmap(d, win, W, H, DefaultDepth(d, scr));
  xd = XftDrawCreate(d, buf, vis, cm);
  gVoid = mkgc(); gShade = mkgc(); gMist = mkgc(); gPale = mkgc(); gTmp = mkgc();
  for (int l = 0; l < LV; l++) gLv[l] = mkgc();

  if (ctl(NULL, "begin", NULL) != 0) { fprintf(stderr, "shilp-control: %s cannot start: %s\n", CTL, out); return 1; }
  nlook = load_conf("look", lookc, 64);
  if (!nlook) { fprintf(stderr, "shilp-control: no look settings\n"); return 1; }
  set_fonts();
  if (!fBody || !fSmall || !fTab || !fMono) { fprintf(stderr, "shilp-control: fonts missing\n"); return 1; }
  set_theme();
  load_apps(); load_runs(); load_keys(); load_pals(); load_changes();
  load_status();
  if (tab == T_TRUTH) { load_truth(); truth_filter(0); }
  if (tab == T_SERVICES) load_services();
  nalert = load_conf("alerts", alertc, 16);
  { const PageOps *o = page_ops(tab); if (o && o->load) o->load(); }
  last_run_load = now();
  layout(); motes_init(); sigil_init(tab);
  XSetInputFocus(d, win, RevertToParent, CurrentTime);
  sound(S_TAB);

  double t0 = now(), frame = 1.0 / 20;
#ifdef SHILP_TEST
  FILE *ksf = keyscript ? fopen(keyscript, "r") : NULL; double next_key = t0 + 0.8;
#endif
  int last_fs = fsize_now;
  while (running_flag) {
    double tf = now();
    while (XPending(d)) {
      XEvent e; XNextEvent(d, &e);
      if (e.type == KeyPress) on_key(&e.xkey);
      else if (e.type == ConfigureNotify && (e.xconfigure.width != W || e.xconfigure.height != H)) {
        W = e.xconfigure.width; H = e.xconfigure.height;
        XftDrawDestroy(xd); XFreePixmap(d, buf);
        buf = XCreatePixmap(d, win, W, H, DefaultDepth(d, scr)); xd = XftDrawCreate(d, buf, vis, cm);
        layout(); sigil_place(tab);
      } else if (e.type == ClientMessage && (Atom)e.xclient.data.l[0] == del) {
        if (pending()) open_overlay(M_LEAVE); else running_flag = 0;
      }
    }
    if (fsize_now != last_fs) { last_fs = fsize_now; layout(); }
#ifdef SHILP_TEST
    if (ksf && tf >= next_key) {
      char line[300];
      next_key = tf + 0.30;
      if (fgets(line, sizeof line, ksf)) {
        line[strcspn(line, "\n")] = 0;
        if (!strncmp(line, "shot ", 5)) {
          XCopyArea(d, buf, win, gVoid, 0, 0, W, H, 0, 0); XSync(d, False);
          char cmd[400]; snprintf(cmd, sizeof cmd, "import -window root %s", line + 5);
          if (system(cmd)) {}
        } else if (!strncmp(line, "wait ", 5)) {
          next_key = tf + atof(line + 5);
        } else if (line[0]) {
          XKeyEvent k; memset(&k, 0, sizeof k); k.type = KeyPress; k.display = d; k.window = win;
          char *plus = strrchr(line, '+'); char *name = plus && plus[1] ? plus + 1 : line;
          if (plus && plus[1]) {
            if (strstr(line, "Super")) k.state |= Mod4Mask;
            if (strstr(line, "Shift")) k.state |= ShiftMask;
            if (strstr(line, "Ctrl")) k.state |= ControlMask;
            if (strstr(line, "Alt+")) k.state |= Mod1Mask;
          }
          k.keycode = XKeysymToKeycode(d, XStringToKeysym(name));
          on_key(&k);
        }
      } else { fclose(ksf); ksf = NULL; running_flag = 0; }
    }
    if (shot && tf - t0 > shot_after) running_flag = 0;
#endif
    if (tab == T_RUNNING && mode == M_NORMAL && tf - last_run_load > 3) {
      load_runs(); last_run_load = tf; clamp_list();
    }
    if (tab == T_STATUS && tf - last_stat_load > 2) { load_status(); }
    { static double ops_t; static int ops_tab = -1; const PageOps *o = page_ops(tab);
      if (ops_tab != tab) { ops_tab = tab; ops_t = tf; }
      if (o && o->load && o->refresh > 0 && mode == M_NORMAL && tf - ops_t > o->refresh) { o->load(); ops_t = tf; clamp_list(); } }
    if (mode == M_CONFIRM && confirm_kind == C_KEEPDISP && tf - keep_t0 > 12) { mode = M_NORMAL; disp_revert(); }
    if (tab == T_TRUTH && tday == 0 && mode == M_NORMAL && tf - last_truth_load > 3) {
      int keep = ntl; load_truth(); truth_filter(sel[T_TRUTH]);
      if (ntl > keep && keep) flare = 0.25f;   /* something new happened */
    }
    while (waitpid(-1, NULL, WNOHANG) > 0) {}   /* finished sounds */
    draw((float)(tf - t0), 1);
    double el = now() - tf;
    if (el < frame) usleep((useconds_t)((frame - el) * 1e6));
  }
  grab(0);
  XCloseDisplay(d);
  return 0;
}
