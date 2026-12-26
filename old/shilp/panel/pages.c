/*
 * pages.c: the Control Panel's newer pages (included by panel.c; one program).
 *   CONTROLS  QUICK (tiles), VOLUME, DISPLAY
 *   SYSTEM    PERFORMANCE, SAVE SLOTS
 *   LOOK      LOADOUTS
 *   YOU       CHARACTER, STATS, QUESTS
 *   CODEX     the built-in manual
 *   and FIND: press F anywhere to jump to any page, setting, key, app or service.
 * Each page is a small table of functions (PageOps); panel.c asks it what to draw and do.
 */

static void row_highlight(int x, int y, int w, float t);
static void detail_row(int i, const char *label, const char *val, int cyc, float t);
static void meter(int x, int y, int w, const char *label, float k, const char *val, int danger);
static void clamp_list(void);
static int sel_n(int t) { return sel[t]; }
static void row_dot(int x, int y, int on, int bad) {
  XSetForeground(d, gTmp, mix(base_rgb[C_VOID], base_rgb[bad ? C_BAD : on ? C_PALE : C_MIST], fade));
  if (on || bad) XFillArc(d, buf, gTmp, x, y - fsize_now / 2 - 5, 9, 9, 0, 360 * 64);
  else XDrawArc(d, buf, gTmp, x, y - fsize_now / 2 - 5, 8, 8, 0, 360 * 64);
}
/* word-wrap s into width w, drawing from y; returns the y after the last line */
static int wrap(XftFont *f, XftColor *c, int x, int y, int w, const char *s, int lh) {
  char line[600] = "", word[200]; const char *p = s;
  while (*p) {
    int n = 0; while (*p == ' ') p++;
    while (*p && *p != ' ' && n < 199) word[n++] = *p++;
    word[n] = 0; if (!n) break;
    char tryl[800]; snprintf(tryl, sizeof tryl, "%s%s%s", line, line[0] ? " " : "", word);
    if (line[0] && text_w(f, tryl) > w) { text(f, c, x, y, line, 0); y += lh; cpy(line, word, sizeof line); }
    else cpy(line, tryl, sizeof line);
  }
  if (line[0]) { text(f, c, x, y, line, 0); y += lh; }
  return y;
}
/* ====================================================================== QUICK */
typedef struct { const char *label, *act, *note; int ask; } Tile;
static const Tile TILES[] = {
  { "WI-FI", "wifi-toggle", "on / off", 0 }, { "LOCK", "lock", "the screen", 0 },
  { "SLEEP", "sleep", "close the lid works too", 0 }, { "SHADOW / NEGATIVE", "mode-toggle", "switch the face", 0 },
  { "VOLUME \xe2\x88\x92", "volume-down", "5% quieter", 0 }, { "VOLUME +", "volume-up", "5% louder", 0 },
  { "MUTE", "mute", "speakers on / off", 0 }, { "MICROPHONE", "mic", "on / off", 0 },
  { "DIMMER", "bright-down", "10% darker", 0 }, { "BRIGHTER", "bright-up", "10% brighter", 0 },
  { "RESTART", "restart", "asks first", 1 }, { "SHUT DOWN", "poweroff", "asks first", 1 },
  { "LOG OUT", "logout", "asks first", 1 },
};
#define NTILE NF(TILES)
static int qsel; static const Tile *qask;
static int quick_len(void) { return 0; }
static void quick_do(const Tile *q) {
  if (ok_or_say(ctl(NULL, "quick", q->act, NULL))) { sound(S_OK); flare = 0.4f; }
  if (!strcmp(q->act, "mode-toggle")) { face_neg = !face_neg; set_theme(); }
}
static void quick_draw(float t) {
  int cols = 4, gap = 18, tw = (W - 2 * LX - (cols - 1) * gap) / cols, th = ROW * 2 + 18;
  for (int i = 0; i < NTILE; i++) {
    int x = LX + (i % cols) * (tw + gap), y = TOPY - 20 + (i / cols) * (th + gap), s = i == qsel;
    XFillRectangle(d, buf, s ? gShade : gVoid, x, y, tw, th);
    XDrawRectangle(d, buf, s ? gPale : gMist, x, y, tw, th);
    if (s) { int h = (int)(th * (0.5f + 0.15f * sinf(t * 3))); XFillRectangle(d, buf, gPale, x, y + (th - h) / 2, 3, h); }
    text(fBody, s ? &cPale : &cText, x + 18, y + th / 2 - 2, TILES[i].label, tw - 30);
    text(fSmall, &cMist, x + 18, y + th / 2 + fsize_now + 6, TILES[i].note, tw - 30);
  }
}
static int quick_key(KeySym ks) {
  int cols = 4, old = qsel;
  if (ks == XK_Left) qsel = qsel > 0 ? qsel - 1 : NTILE - 1;
  else if (ks == XK_Right) qsel = (qsel + 1) % NTILE;
  else if (ks == XK_Up) qsel = qsel - cols >= 0 ? qsel - cols : qsel;
  else if (ks == XK_Down) qsel = qsel + cols < NTILE ? qsel + cols : qsel;
  else if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_space) {
    if (TILES[qsel].ask) { qask = &TILES[qsel]; open_overlay(M_CONFIRM); confirm_kind = C_QUICK; }
    else quick_do(&TILES[qsel]);
    return 1;
  } else return 0;
  if (qsel != old) sound(S_MOVE);
  return 1;
}

/* ====================================================================== VOLUME */
typedef struct { char kind[4], id[12], name[120], vol[8]; int mute, def; } Aud;
static Aud aud[48]; static int naud;
static void vol_load(void) {
  naud = 0; ctl(NULL, "audio", NULL);
  for (char *l = strtok(out, "\n"); l && naud < 48; l = strtok(NULL, "\n")) {
    char *f[7]; if (fields(l, f, 7) < 6) continue;
    Aud *a = &aud[naud++];
    cpy(a->kind, f[0], 4); cpy(a->id, f[1], 12); cpy(a->name, f[2], 120); cpy(a->vol, f[3], 8);
    a->mute = f[4][0] == '1'; a->def = f[5][0] == '1';
  }
}
static int vol_len(void) { return naud; }
static const char *aud_kind(const Aud *a) { return !strcmp(a->kind, "out") ? "OUTPUT" : !strcmp(a->kind, "in") ? "MICROPHONE" : "APP"; }
static void vol_row(int r, int y, int s) {
  Aud *a = &aud[r];
  row_dot(LX, y, !a->mute, 0);
  char nm[160]; snprintf(nm, sizeof nm, "%s%s", a->name, a->def ? "   \xe2\x97\x8f" : "");
  text(fBody, s ? &cPale : &cText, LX + 22, y, nm, LW - 140);
  text_r(fSmall, s ? &cText : &cMist, LX + LW, y, aud_kind(a));
}
static int vol_dlen(void) { return naud ? (strcmp(aud[sel_n(tab)].kind, "app") ? 3 : 2) : 0; }
static void vol_detail(float t) {
  if (!naud) { text(fBody, &cMist, RX, TOPY + ROW, "No sound devices found.", RW); return; }
  Aud *a = &aud[sel_n(tab)];
  text(fTab, &cPale, RX, TOPY - 6, a->name, RW);
  char v[40]; snprintf(v, sizeof v, "%s%%%s", a->vol, a->mute ? "   (muted)" : "");
  int y = TOPY + ROW;
  if (focus && dsel == 0) row_highlight(RX, y + 26, RW, t);
  meter(RX, y - 8, RW > 520 ? 520 : RW, focus && dsel == 0 ? "VOLUME   \xe2\x80\xb9 \xe2\x80\xba" : "VOLUME", atoi(a->vol) / 100.0f, v, a->mute);
  const char *rows[2] = { a->mute ? "UNMUTE" : "MUTE", a->def ? "THE DEFAULT ONE" : "MAKE IT THE DEFAULT" };
  for (int i = 0; i < vol_dlen() - 1; i++) {
    int yy = TOPY + (i + 4) * ROW, s = focus && dsel == i + 1;
    if (s) row_highlight(RX, yy, RW, t);
    text(fSmall, s ? &cPale : &cMist, RX, yy, rows[i], RW);
  }
  text(fSmall, &cMist, RX, TOPY + 7 * ROW, "Changes happen at once.", RW);
}
static void vol_set(const char *what, const char *v) {
  Aud *a = &aud[sel_n(tab)];
  if (ok_or_say(ctl(NULL, "audio-set", a->kind, a->id, what, v, NULL))) sound(S_MOVE);
  vol_load();
}
static void vol_enter(void) {
  if (dsel == 1) vol_set("mute", "");
  else if (dsel == 2) vol_set("default", "");
}
static int vol_key(KeySym ks) {
  if (!focus || dsel != 0 || !naud || (ks != XK_Left && ks != XK_Right)) return 0;
  int v = atoi(aud[sel_n(tab)].vol) + (ks == XK_Left ? -5 : 5);
  if (v < 0) v = 0;
  if (v > 100) v = 100;
  char b[8]; snprintf(b, sizeof b, "%d", v); vol_set("volume", b);
  return 1;
}

/* ====================================================================== DISPLAY */
typedef struct { char name[24], cur[16]; int connected, primary; char modes[24][16]; int nmodes; } Out;
static Out outs[6]; static int nouts, bright = -1, night;
static char keep_out[24], keep_mode[16]; static double keep_t0;
static void disp_load(void) {
  nouts = 0; bright = -1; night = 0; ctl(NULL, "display", NULL);
  for (char *l = strtok(out, "\n"); l; l = strtok(NULL, "\n")) {
    char *f[5]; int n = fields(l, f, 5);
    if (!strcmp(f[0], "out") && n >= 5 && nouts < 6) {
      Out *o = &outs[nouts++]; memset(o, 0, sizeof *o);
      cpy(o->name, f[1], 24); o->connected = !strcmp(f[2], "connected"); cpy(o->cur, f[3], 16); o->primary = f[4][0] == '1';
    } else if (!strcmp(f[0], "mode") && n >= 4) {
      for (int i = 0; i < nouts; i++) if (!strcmp(outs[i].name, f[1]) && outs[i].nmodes < 24) cpy(outs[i].modes[outs[i].nmodes++], f[2], 16);
    } else if (!strcmp(f[0], "brightness") && n >= 2 && f[1][0]) bright = atoi(f[1]);
    else if (!strcmp(f[0], "night") && n >= 2) night = atoi(f[1]);
  }
  int k = 0; for (int i = 0; i < nouts; i++) if (outs[i].connected) outs[k++] = outs[i];   /* only screens that are there */
  nouts = k;
}
static int disp_len(void) { return nouts + 2; }
static void disp_row(int r, int y, int s) {
  XftColor *c = s ? &cPale : &cText;
  if (r < nouts) {
    text(fBody, c, LX, y, outs[r].name, LW - 140);
    text_r(fSmall, s ? &cText : &cMist, LX + LW, y, outs[r].primary || r == 0 ? "THIS LAPTOP" : "ANOTHER SCREEN");
  } else text(fBody, c, LX, y, r == nouts ? "BRIGHTNESS" : "NIGHT LIGHT", LW);
}
static int disp_dlen(void) { int r = sel_n(tab); return r < nouts ? (r == 0 ? 1 : 2) : 1; }
static const char *PLACES[5] = { "mirror", "left", "right", "above", "off" };
static int place_i;
static void disp_detail(float t) {
  int r = sel_n(tab), mw = RW > 520 ? 520 : RW;
  char v[60];
  if (r == nouts) {
    text(fTab, &cPale, RX, TOPY - 6, "BRIGHTNESS", RW);
    if (bright < 0) { text(fBody, &cMist, RX, TOPY + ROW, "This screen's brightness can't be read here.", RW); return; }
    if (focus) row_highlight(RX, TOPY + ROW + 26, RW, t);
    snprintf(v, sizeof v, "%d%%", bright); meter(RX, TOPY + ROW - 8, mw, focus ? "BRIGHTNESS   \xe2\x80\xb9 \xe2\x80\xba" : "BRIGHTNESS", bright / 100.0f, v, 0);
    return;
  }
  if (r == nouts + 1) {
    text(fTab, &cPale, RX, TOPY - 6, "NIGHT LIGHT", RW);
    if (focus) row_highlight(RX, TOPY + ROW + 26, RW, t);
    snprintf(v, sizeof v, night ? "%d%% warmer" : "off", night);
    meter(RX, TOPY + ROW - 8, mw, focus ? "WARMTH   \xe2\x80\xb9 \xe2\x80\xba" : "WARMTH", night / 100.0f, v, 0);
    text(fSmall, &cMist, RX, TOPY + 4 * ROW, "Less blue light at night. Kept for next time.", RW);
    return;
  }
  Out *o = &outs[r];
  text(fTab, &cPale, RX, TOPY - 6, o->name, RW);
  detail_row(0, "SIZE", o->cur[0] ? o->cur : "off", 1, t);
  if (r > 0) detail_row(1, "PLACE", PLACES[place_i], 1, t);
  text(fSmall, &cMist, RX, TOPY + 4 * ROW, "A new size asks to be kept; if you don't answer it goes back by itself.", RW);
}
static int disp_key(KeySym ks) {
  if (!focus || (ks != XK_Left && ks != XK_Right && ks != XK_Return && ks != XK_KP_Enter)) return 0;
  int r = sel_n(tab), dir = ks == XK_Left ? -1 : 1;
  char b[16];
  if (r == nouts) {
    if (bright < 0) return 1;
    int v = bright + dir * 5; if (v < 5) v = 5; if (v > 100) v = 100;
    snprintf(b, sizeof b, "%d", v); if (ok_or_say(ctl(NULL, "brightness", b, NULL))) sound(S_MOVE);
    disp_load(); return 1;
  }
  if (r == nouts + 1) {
    int v = night + dir * 10; if (v < 0) v = 0; if (v > 100) v = 100;
    snprintf(b, sizeof b, "%d", v); if (ok_or_say(ctl(NULL, "night", b, NULL))) sound(S_MOVE);
    disp_load(); return 1;
  }
  Out *o = &outs[r];
  if (dsel == 0 && o->nmodes) {
    int at = 0; for (int i = 0; i < o->nmodes; i++) if (!strcmp(o->modes[i], o->cur)) at = i;
    at = (at - dir + o->nmodes) % o->nmodes;   /* modes are listed biggest first */
    cpy(keep_out, o->name, sizeof keep_out); cpy(keep_mode, o->cur, sizeof keep_mode);
    if (ok_or_say(ctl(NULL, "display-mode", o->name, o->modes[at], NULL))) {
      keep_t0 = now(); open_overlay(M_CONFIRM); confirm_kind = C_KEEPDISP; sound(S_OK);
    }
    disp_load(); return 1;
  }
  if (dsel == 1) {
    place_i = (place_i + dir + 5) % 5;
    if (ks == XK_Return || ks == XK_KP_Enter) { if (ok_or_say(ctl(NULL, "display-place", o->name, PLACES[place_i], NULL))) sound(S_OK); disp_load(); }
    return 1;
  }
  return 1;
}
static void disp_revert(void) {
  if (keep_mode[0]) ctl(NULL, "display-mode", keep_out, keep_mode, NULL);
  keep_mode[0] = 0; disp_load(); say(0, "Back to the old size.");
}

/* ====================================================================== PERFORMANCE */
typedef struct { char unit[128], desc[200]; long mem; long long cpu, cpu_prev; float pct; } PApp;
static PApp papp[64]; static int npapp; static KV perfc[16]; static int nperf; static double perf_t;
static char govs[8][20]; static int ngov;
static void perf_load(void) {
  PApp old[64]; int nold = npapp; memcpy(old, papp, sizeof old);
  double tn = now(), dt = tn - perf_t; perf_t = tn;
  npapp = 0; nperf = 0; ctl(NULL, "perf", NULL);
  for (char *l = strtok(out, "\n"); l; l = strtok(NULL, "\n")) {
    char *f[5]; int n = fields(l, f, 5);
    if (!strcmp(f[0], "app") && n >= 5 && npapp < 64) {
      PApp *p = &papp[npapp++]; cpy(p->unit, f[1], 128); cpy(p->desc, f[2], 200);
      p->mem = atol(f[3]) / 1048576; p->cpu = atoll(f[4]); p->pct = 0;
      for (int i = 0; i < nold; i++) if (!strcmp(old[i].unit, p->unit) && dt > 0.5 && dt < 30)
        p->pct = (float)((p->cpu - old[i].cpu) / 1e9 / dt * 100);
    } else if (n >= 2 && nperf < 16) { cpy(perfc[nperf].k, f[0], 32); cpy(perfc[nperf].v, f[1], 64); nperf++; }
  }
  ngov = 0; char g[128]; cpy(g, kvget(perfc, nperf, "governors"), sizeof g);
  for (char *p = strtok(g, " "); p && ngov < 8; p = strtok(NULL, " ")) cpy(govs[ngov++], p, 20);
}
static int perf_len(void) { return 1 + npapp; }
static void perf_row(int r, int y, int s) {
  if (r == 0) {
    text(fBody, s ? &cPale : &cText, LX, y, "CPU MODE", LW);
    char g[40]; cpy(g, kvget(perfc, nperf, "governor"), sizeof g); upper(g);
    text_r(fSmall, s ? &cText : &cMist, LX + LW, y, g); return;
  }
  PApp *p = &papp[r - 1];
  char nm[200]; cpy(nm, p->desc, sizeof nm); char *b = strchr(nm, '|'); if (b) *b = 0;
  char zl[16]; cpy(zl, nm, sizeof zl); char *sp2 = strchr(zl, ' '); if (sp2) *sp2 = 0;
  for (char *q = zl; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 32;
  zone_icon(LX + 6, y - fsize_now / 2 - 1, zl, fade);
  text(fBody, s ? &cPale : &cText, LX + 24, y, nm, LW - 170);
  char v[40]; snprintf(v, sizeof v, "%3.0f%%   %ld MB", p->pct, p->mem);
  text_r(fSmall, s ? &cText : &cMist, LX + LW, y, v);
}
static int perf_dlen(void) { return sel_n(tab) == 0 ? (ngov ? 1 : 0) : 1; }
static void perf_detail(float t) {
  int r = sel_n(tab), mw = RW > 520 ? 520 : RW;
  char v[80];
  if (r == 0) {
    text(fTab, &cPale, RX, TOPY - 6, "CPU MODE", RW);
    int f = atoi(kvget(perfc, nperf, "freq")), fm = atoi(kvget(perfc, nperf, "freq_max"));
    snprintf(v, sizeof v, "%d of %d MHz", f, fm);
    meter(RX, TOPY + ROW - 4, mw, "SPEED NOW", fm ? (float)f / fm : 0, f ? v : "not known", 0);
    detail_row(2, "MODE", kvget(perfc, nperf, "governor"), 0, t);
    if (focus) row_highlight(RX, TOPY + 4 * ROW, RW, t);
    text(fSmall, focus ? &cPale : &cMist, RX, TOPY + 4 * ROW, ngov ? "CHANGE THE MODE (password)" : "THIS CPU HAS ONE MODE", RW);
    text(fSmall, &cMist, RX, TOPY + 5 * ROW + 10, "powersave = cool and long battery;  performance = fastest, hottest.", RW);
    int su = atoi(kvget(perfc, nperf, "swap_used")), st2 = atoi(kvget(perfc, nperf, "swap_total"));
    snprintf(v, sizeof v, "%d of %d MB", su, st2);
    meter(RX, TOPY + 6 * ROW + 6, mw, "SWAP (memory spilled to disk)", st2 ? (float)su / st2 : 0, st2 ? v : "none", st2 && su * 100 / st2 > 60);
    return;
  }
  PApp *p = &papp[r - 1];
  char d2[200]; cpy(d2, p->desc, sizeof d2);
  char *f[3] = { d2, "", "" }; int k = 1;
  for (char *c = d2; *c && k < 3; c++) if (*c == '|') { *c = 0; f[k++] = c + 1; }
  text(fTab, &cPale, RX, TOPY - 6, f[0], RW);
  snprintf(v, sizeof v, "%.0f%% of one core", p->pct);
  meter(RX, TOPY + ROW - 4, mw, "CPU", p->pct / 100.0f, v, p->pct > 90);
  snprintf(v, sizeof v, "%ld MB", p->mem);
  meter(RX, TOPY + ROW + 66, mw, "MEMORY", p->mem / 4096.0f, v, 0);
  while (*f[1] == ' ') f[1]++;
  detail_row(5, "ALLOWED", f[1], 0, t);
  if (focus) row_highlight(RX, TOPY + 7 * ROW, RW, t);
  text(fSmall, focus ? &cBad : &cMist, RX, TOPY + 7 * ROW, "CLOSE IT", RW);
}
static void perf_enter(void) {
  if (sel_n(tab) == 0) { if (ngov) { open_overlay(M_PICK); pick_kind = P_GOV; psel = 0; ptop = 0; } return; }
  open_overlay(M_CONFIRM); confirm_kind = C_PERFSTOP;
}

/* ====================================================================== SAVE SLOTS */
typedef struct { int n; char when[20], label[80], flags[40]; } Slot;
static Slot slots[64]; static int nslots, slot_free;
static void slots_load(void) {
  nslots = 0; slot_free = -1; ctl(NULL, "slots", NULL);
  for (char *l = strtok(out, "\n"); l; l = strtok(NULL, "\n")) {
    char *f[4]; int n = fields(l, f, 4);
    if (!strcmp(f[0], "free") && n >= 2) { slot_free = atoi(f[1]); continue; }
    if (n < 3 || nslots >= 64) continue;
    Slot *s = &slots[nslots++]; s->n = atoi(f[0]); cpy(s->when, f[1], 20); cpy(s->label, f[2], 80); cpy(s->flags, n > 3 ? f[3] : "", 40);
  }
  for (int i = 0; i < nslots / 2; i++) { Slot x = slots[i]; slots[i] = slots[nslots - 1 - i]; slots[nslots - 1 - i] = x; }   /* newest first */
}
static int slots_len(void) { return 1 + nslots; }
static void slots_row(int r, int y, int s) {
  if (r == 0) {
    text(fBody, s ? &cPale : &cMist, LX, y, "FREE SPACE NOW", LW - 120);
    char v[40]; if (slot_free >= 0) snprintf(v, sizeof v, "%.1f GB free", slot_free / 1024.0); else cpy(v, "", sizeof v);
    text_r(fSmall, &cMist, LX + LW, y, v); return;
  }
  Slot *sl = &slots[r - 1];
  char nm[60]; snprintf(nm, sizeof nm, "SLOT %d", sl->n);
  text(fBody, s ? &cPale : &cText, LX, y, nm, 120);
  text(fSmall, s ? &cText : &cMist, LX + 120, y, sl->when, LW - 260);
  char fl[40]; cpy(fl, sl->flags, sizeof fl); upper(fl);
  text_r(fSmall, strstr(sl->flags, "now") ? &cPale : &cMist, LX + LW, y, fl);
}
static int slot_protected(int idx) { return idx < 3 || strstr(slots[idx].flags, "now") || strstr(slots[idx].flags, "started") || strstr(slots[idx].flags, "next"); }
static int slots_dlen(void) { return sel_n(tab) == 0 ? 0 : 2; }
static void slots_detail(float t) {
  int r = sel_n(tab);
  if (r == 0) {
    text(fTab, &cPale, RX, TOPY - 6, "FREE SPACE NOW", RW);
    wrap(fBody, &cMist, RX, TOPY + ROW, RW, "Removes what no save slot uses any more. It runs in the background and can take a few minutes. Asks your password.", fsize_now + 12);
    return;
  }
  Slot *sl = &slots[r - 1];
  char nm[40]; snprintf(nm, sizeof nm, "SLOT %d", sl->n);
  text(fTab, &cPale, RX, TOPY - 6, nm, RW);
  detail_row(0, "MADE", sl->when, 0, t);
  detail_row(1, "VERSION", sl->label, 0, t);
  char fl[80];
  snprintf(fl, sizeof fl, "%s%s%s", strstr(sl->flags, "now") ? "running now  " : "", strstr(sl->flags, "next") ? "starts next time  " : "",
           strstr(sl->flags, "started") ? "started this time" : "");
  detail_row(2, "STATE", fl[0] ? fl : "kept", 0, t);
  const char *acts[2] = { "START FROM THIS ONE NEXT TIME", slot_protected(r - 1) ? "DELETE (not this one: newest three and those in use stay)" : "DELETE IT" };
  for (int i = 0; i < 2; i++) {
    int y = TOPY + (i + 5) * ROW, s2 = focus && dsel == i;
    if (s2) row_highlight(RX, y, RW, t);
    text(fSmall, s2 ? (i == 1 && !slot_protected(r - 1) ? &cBad : &cPale) : &cMist, RX, y, acts[i], RW);
  }
}
static char root_act[24], root_arg[24], root_what[160];
static void start_root(const char *act, const char *arg, const char *what) {
  cpy(root_act, act, sizeof root_act); cpy(root_arg, arg, sizeof root_arg); cpy(root_what, what, sizeof root_what);
  open_overlay(M_PASSWORD); pwlen = 0; pw[0] = 0; grab(1); leaving = 0; pw_svc = 2;
}
static void slots_enter(void) {
  int r = sel_n(tab); char a[16], w[160];
  if (r == 0) { start_root("gc", "x", "to free space (removes what no slot uses)"); return; }
  Slot *sl = &slots[r - 1]; snprintf(a, sizeof a, "%d", sl->n);
  if (dsel == 0) { snprintf(w, sizeof w, "to start from slot %d next time", sl->n); start_root("slot-boot", a, w); }
  else if (!slot_protected(r - 1)) { snprintf(w, sizeof w, "to delete slot %d for good", sl->n); start_root("slot-delete", a, w); }
  else say(1, "The newest three slots, and the ones in use, always stay.");
}

/* ====================================================================== LOADOUTS */
typedef struct { char name[40], label[60], kind[12], about[120]; } Lo;
static Lo los[40]; static int nlos;
static void lo_load(void) {
  nlos = 0; ctl(NULL, "loadouts", NULL);
  for (char *l = strtok(out, "\n"); l && nlos < 40; l = strtok(NULL, "\n")) {
    char *f[4]; if (fields(l, f, 4) < 4) continue;
    Lo *o = &los[nlos++]; cpy(o->name, f[0], 40); cpy(o->label, f[1], 60); cpy(o->kind, f[2], 12); cpy(o->about, f[3], 120);
  }
}
static int lo_len(void) { return nlos + 1; }
static void lo_row(int r, int y, int s) {
  if (r == nlos) { text(fBody, s ? &cPale : &cMist, LX, y, "+   SAVE WHAT I HAVE NOW AS\xe2\x80\xa6", LW); return; }
  text(fBody, s ? &cPale : &cText, LX, y, los[r].label, LW - 110);
  char k[12]; cpy(k, los[r].kind, sizeof k); upper(k);
  text_r(fSmall, s ? &cText : &cMist, LX + LW, y, k);
}
static int lo_dlen(void) { int r = sel_n(tab); return r == nlos ? 0 : (strcmp(los[r].kind, "yours") ? 1 : 2); }
static void lo_detail(float t) {
  int r = sel_n(tab);
  if (r == nlos) {
    text(fTab, &cPale, RX, TOPY - 6, "SAVE A LOADOUT", RW);
    wrap(fBody, &cMist, RX, TOPY + ROW, RW, "Keeps your look (colours, veil, wallpaper, effects, fonts, focus line) and the alarm sound as one set you can put back with one key.", fsize_now + 12);
    return;
  }
  text(fTab, &cPale, RX, TOPY - 6, los[r].label, RW);
  detail_row(0, "IT GIVES", los[r].about, 0, t);
  const char *acts[2] = { "USE IT (then A to apply)", "DELETE IT" };
  for (int i = 0; i < lo_dlen(); i++) {
    int y = TOPY + (i + 3) * ROW, s2 = focus && dsel == i;
    if (s2) row_highlight(RX, y, RW, t);
    text(fSmall, s2 ? (i ? &cBad : &cPale) : &cMist, RX, y, acts[i], RW);
  }
}
static void lo_enter(void) {
  int r = sel_n(tab);
  if (r == nlos) { begin_edit(E_LOADOUT, "NAME FOR THIS LOADOUT", "", "letters, digits, - or _  (e.g. night-work)"); return; }
  if (dsel == 0) {
    if (ok_or_say(ctl(NULL, "loadout", los[r].name, NULL))) {
      char m[120]; snprintf(m, sizeof m, "%s is ready. A applies it everywhere.", los[r].label); say(0, m); sound(S_OK); flare = 0.5f;
    }
    reload_look(); nalert = load_conf("alerts", alertc, 16); after_change();
  } else { if (ok_or_say(ctl(NULL, "loadout-del", los[r].name, NULL))) sound(S_BACK); lo_load(); clamp_list(); focus = 0; }
}

/* ====================================================================== CHARACTER */
static KV chc[20]; static int nch;
static void ch_load(void) {
  nch = 0; ctl(NULL, "character", NULL);
  for (char *l = strtok(out, "\n"); l && nch < 20; l = strtok(NULL, "\n")) {
    char *f[2]; int n = fields(l, f, 2);
    cpy(chc[nch].k, f[0], 32); cpy(chc[nch].v, n > 1 ? f[1] : "", 64); nch++;
  }
}
static const char *ch(const char *k) { return kvget(chc, nch, k); }
static int none_len(void) { return 0; }
static void ch_draw(float t) {
  (void)t;
  int days = atoi(ch("days"));
  const char *rank = days < 7 ? "INITIATE OF THE VOID" : days < 30 ? "SEEKER" : days < 90 ? "SHADOW ADEPT" :
                     days < 365 ? "SHADOW MASTER" : "SOVEREIGN OF THE REALM";
  char nm[64]; cpy(nm, *ch("name") ? ch("name") : "shilpkaar", sizeof nm); upper(nm);
  int x = LX, y = TOPY + 30;
  if (fBig) text(fBig, &cPale, x, y + 20, nm, LW + 200);
  text(fBody, &cText, x, y + 60, rank, 0);
  char v[120]; snprintf(v, sizeof v, "In the realm since %s  \xc2\xb7  day %d", ch("since"), days);
  text(fSmall, &cMist, x, y + 60 + ROW, v, 0);
  const char *zl[4] = { "red", "offline", "yellow", "green" };
  text(fSmall, &cMist, x, y + 60 + 3 * ROW, "APPS BY ZONE", 0);
  for (int i = 0; i < 4; i++) {
    char k[16]; snprintf(k, sizeof k, "apps_%s", zl[i]);
    int xx = x + i * 120, yy = y + 60 + 4 * ROW + 6;
    zone_icon(xx + 7, yy - fsize_now / 2 - 1, zl[i], fade);
    char z[12]; cpy(z, zl[i], sizeof z); upper(z);
    snprintf(v, sizeof v, "%s %s", ch(k), z);
    text(fBody, &cText, xx + 22, yy, v, 100);
  }
  const char *lab[5] = { "KEYS", "SAVE SLOTS", "PALETTE", "QUESTS DONE", "QUESTS OPEN" };
  const char *key[5] = { "keys", "slots", "palette", "quests_done", "quests_open" };
  for (int i = 0; i < 5; i++) {
    int yy = TOPY + 10 + i * (ROW + 10);
    text(fSmall, &cMist, RX + 80, yy, lab[i], 0);
    text(fTab, &cPale, RX + 280, yy + 2, ch(key[i]), RW - 200);
  }
}

/* ====================================================================== STATS */
typedef struct { char app[64], zone[12]; int sec; } StApp;
typedef struct { char day[12]; int conn, wrong, opened; } StDay;
static StApp sta[16]; static int nsta; static StDay std[7]; static int nstd;
static void st_load(void) {
  nsta = nstd = 0; ctl(NULL, "stats", NULL);
  for (char *l = strtok(out, "\n"); l; l = strtok(NULL, "\n")) {
    char *f[5]; int n = fields(l, f, 5);
    if (!strcmp(f[0], "app") && n >= 4 && nsta < 16) { cpy(sta[nsta].app, f[1], 64); cpy(sta[nsta].zone, f[2], 12); sta[nsta].sec = atoi(f[3]); nsta++; }
    else if (!strcmp(f[0], "day") && n >= 5 && nstd < 7) { cpy(std[nstd].day, f[1], 12); std[nstd].conn = atoi(f[2]); std[nstd].wrong = atoi(f[3]); std[nstd].opened = atoi(f[4]); nstd++; }
  }
}
static void st_draw(float t) {
  (void)t;
  text(fSmall, &cMist, LX, TOPY - 10, "TIME IN APPS  \xc2\xb7  LAST 7 DAYS", 0);
  int maxs = 1; for (int i = 0; i < nsta; i++) if (sta[i].sec > maxs) maxs = sta[i].sec;
  int bw = LW - 170;
  if (!nsta) text(fBody, &cMist, LX, TOPY + ROW, "No apps opened in zones this week.", LW);
  for (int i = 0; i < nsta && i < 10; i++) {
    int y = TOPY + 20 + i * (ROW - 4);
    char z[12]; cpy(z, sta[i].zone, sizeof z); for (char *q = z; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 32;
    zone_icon(LX + 6, y - 6, z, fade);
    text(fBody, &cText, LX + 22, y, sta[i].app, 120);
    int w = (int)((float)sta[i].sec / maxs * bw); if (w < 2) w = 2;
    XFillRectangle(d, buf, gPale, LX + 150, y - 12, w, 10);
    char v[32]; int s = sta[i].sec;
    if (s >= 3600) snprintf(v, sizeof v, "%dh %02dm", s / 3600, s / 60 % 60); else snprintf(v, sizeof v, "%dm", s / 60);
    text_r(fSmall, &cMist, LX + LW + 20, y, v);
  }
  /* the week, day by day */
  const char *lab[3] = { "INTERNET CONNECTIONS", "APPS OPENED", "WRONG PASSWORDS" };
  int ch2 = 70;
  for (int g = 0; g < 3; g++) {
    int y0 = TOPY - 10 + g * (ch2 + 56), mx = 1;
    text(fSmall, &cMist, RX, y0, lab[g], 0);
    for (int i = 0; i < nstd; i++) { int v = g == 0 ? std[i].conn : g == 1 ? std[i].opened : std[i].wrong; if (v > mx) mx = v; }
    int cw = (RW - 20) / 7;
    for (int i = 0; i < nstd; i++) {
      int v = g == 0 ? std[i].conn : g == 1 ? std[i].opened : std[i].wrong;
      int h = v ? 3 + (int)((float)v / mx * (ch2 - 3)) : 1, x = RX + i * cw;
      XSetForeground(d, gTmp, mix(base_rgb[C_VOID], base_rgb[g == 2 && v ? C_BAD : i == nstd - 1 ? C_PALE : C_TEXT], fade));
      XFillRectangle(d, buf, gTmp, x, y0 + 12 + ch2 - h, cw - 10, h);
      char n[12]; snprintf(n, sizeof n, "%d", v);
      text(fSmall, &cMist, x, y0 + 12 + ch2 - h - 4, v ? n : "", 0);
      if (g == 2) { struct tm tm; memset(&tm, 0, sizeof tm); char dl[8] = "";
        if (strptime(std[i].day, "%Y-%m-%d", &tm)) strftime(dl, sizeof dl, "%a", &tm);
        text(fSmall, &cMist, x, y0 + 12 + ch2 + 18, dl, 0); }
    }
  }
  text(fSmall, &cMist, LX, H - 110, "From the truth log. Internet is counted for all apps together: the log doesn't know which app made each connection.", W - 2 * LX);
}

/* ====================================================================== QUESTS */
typedef struct { char title[124]; int nsteps, done; char step[16][124]; int sdone[16]; } Quest;
static Quest qs[40]; static int nqs;
static void qs_load(void) {
  nqs = 0; ctl(NULL, "quests", NULL);
  for (char *l = strtok(out, "\n"); l; l = strtok(NULL, "\n")) {
    char *f[5]; int n = fields(l, f, 5);
    if (!strcmp(f[0], "Q") && n >= 3 && nqs < 40) { Quest *q = &qs[nqs++]; memset(q, 0, sizeof *q); cpy(q->title, f[2], 124); }
    else if (!strcmp(f[0], "S") && n >= 5 && nqs) {
      Quest *q = &qs[nqs - 1]; if (q->nsteps >= 16) continue;
      q->sdone[q->nsteps] = f[3][0] == '1'; cpy(q->step[q->nsteps], f[4], 124); q->done += q->sdone[q->nsteps]; q->nsteps++;
    }
  }
}
static int qs_len(void) { return nqs + 1; }
static void qs_row(int r, int y, int s) {
  if (r == 0) { text(fBody, s ? &cPale : &cMist, LX, y, "+   NEW QUEST", LW); return; }
  Quest *q = &qs[r - 1];
  int fin = q->nsteps && q->done == q->nsteps;
  row_dot(LX, y, fin, 0);
  text(fBody, s ? &cPale : fin ? &cMist : &cText, LX + 22, y, q->title, LW - 90);
  char v[16]; snprintf(v, sizeof v, "%d / %d", q->done, q->nsteps);
  text_r(fSmall, s ? &cText : &cMist, LX + LW, y, v);
}
static int qs_dlen(void) { int r = sel_n(tab); return r == 0 ? 0 : qs[r - 1].nsteps + 3; }
static void qs_detail(float t) {
  int r = sel_n(tab);
  if (r == 0) {
    text(fTab, &cPale, RX, TOPY - 6, "QUESTS", RW);
    wrap(fBody, &cMist, RX, TOPY + ROW, RW, "Your own quests: anything you mean to do, in steps. They live in ~/shilp/quests.conf and change at once, no password.", fsize_now + 12);
    return;
  }
  Quest *q = &qs[r - 1];
  text(fTab, &cPale, RX, TOPY - 6, q->title, RW);
  int mw = RW > 520 ? 520 : RW; char v[40]; snprintf(v, sizeof v, "%d of %d steps", q->done, q->nsteps);
  meter(RX, TOPY + ROW - 4, mw, "PROGRESS", q->nsteps ? (float)q->done / q->nsteps : 0, v, 0);
  int y0 = TOPY + 3 * ROW + 6;
  for (int i = 0; i < q->nsteps + 3; i++) {
    int y = y0 + (i + 1) * (ROW - 4), s2 = focus && dsel == i;
    if (s2) row_highlight(RX, y, RW, t);
    if (i < q->nsteps) {
      text(fBody, q->sdone[i] ? &cMist : &cText, RX + 26, y, q->step[i], RW - 30);
      XDrawRectangle(d, buf, s2 ? gPale : gMist, RX, y - fsize_now, fsize_now, fsize_now);
      if (q->sdone[i]) { XFillRectangle(d, buf, gPale, RX + 3, y - fsize_now + 3, fsize_now - 5, fsize_now - 5); }
    } else {
      const char *a[3] = { "+  ADD A STEP", "RENAME", "DELETE THIS QUEST" };
      text(fSmall, s2 ? (i == q->nsteps + 2 ? &cBad : &cPale) : &cMist, RX, y, a[i - q->nsteps], RW);
    }
  }
}
static void qs_enter(void) {
  int r = sel_n(tab); char qi[16], si[16];
  if (r == 0) { begin_edit(E_QUEST_NEW, "NEW QUEST", "", "a name, e.g. Move Shilp to the SSD"); return; }
  Quest *q = &qs[r - 1]; snprintf(qi, sizeof qi, "%d", r - 1);
  if (dsel < q->nsteps) {
    snprintf(si, sizeof si, "%d", dsel);
    int was = q->sdone[dsel];
    if (ok_or_say(ctl(NULL, "step-toggle", qi, si, NULL))) sound(was ? S_BACK : S_OK);
    qs_load();
    if (!was && q->nsteps && qs[r - 1].done == qs[r - 1].nsteps) {
      char m[200]; snprintf(m, sizeof m, "QUEST COMPLETE: %s", q->title); say(0, m); sound(S_APPLY); flare = 1.0f;
    }
  } else if (dsel == q->nsteps) begin_edit(E_QUEST_STEP, "A NEW STEP", "", "what to do next");
  else if (dsel == q->nsteps + 1) begin_edit(E_QUEST_RENAME, "RENAME THE QUEST", q->title, "");
  else { open_overlay(M_CONFIRM); confirm_kind = C_QUESTDEL; }
}
static int qs_key(KeySym ks) {
  int r = sel_n(tab);
  if (!focus || r == 0 || ks != XK_Delete || dsel >= qs[r - 1].nsteps) return 0;
  char qi[16], si[16]; snprintf(qi, sizeof qi, "%d", r - 1); snprintf(si, sizeof si, "%d", dsel);
  if (ok_or_say(ctl(NULL, "step-del", qi, si, NULL))) sound(S_BACK);
  qs_load(); if (dsel >= qs_dlen()) dsel = qs_dlen() - 1;
  return 1;
}

/* ====================================================================== CODEX */
static char codex_t[24][60]; static char *codex_b[24]; static int ncodex; static char codex_buf[32768];
static void codex_load(void) {
  if (ncodex) return;
  ctl(NULL, "codex", NULL); cpy(codex_buf, out, sizeof codex_buf);
  char *p = codex_buf;
  while (p && *p && ncodex < 24) {
    char *nl = strchr(p, '\n'); if (nl) *nl = 0;
    if (!strncmp(p, "# ", 2)) { cpy(codex_t[ncodex], p + 2, 60); codex_b[ncodex] = nl ? nl + 1 : NULL; ncodex++; if (ncodex > 1 && codex_b[ncodex - 2]) {} }
    else if (nl) *nl = '\n';
    p = nl ? nl + 1 : NULL;
  }
}
static int codex_len(void) { return ncodex; }
static void codex_row(int r, int y, int s) { text(fBody, s ? &cPale : &cText, LX, y, codex_t[r], LW); }
static void codex_detail(float t) {
  (void)t;
  int r = sel_n(tab); if (r >= ncodex) return;
  text(fTab, &cPale, RX, TOPY - 6, codex_t[r], RW);
  int y = TOPY + ROW; char para[2000];
  const char *p = codex_b[r];
  while (p && *p && strncmp(p, "# ", 2)) {
    const char *nl = strchr(p, '\n'); size_t n = nl ? (size_t)(nl - p) : strlen(p);
    if (n >= sizeof para) n = sizeof para - 1;
    memcpy(para, p, n); para[n] = 0;
    if (para[0]) { y = wrap(fBody, &cText, RX, y, RW, para, fsize_now + 10); y += 8; }
    p = nl ? nl + 1 : NULL;
  }
  if (!strcmp(codex_t[r], "KEYS")) {   /* the keys as they are now */
    y += 10; text(fSmall, &cMist, RX, y, "YOUR KEYS NOW", 0); y += fsize_now + 10;
    for (int i = 0; i < nkeys && y < H - 110; i++, y += fsize_now + 8) {
      text(fMono, &cPale, RX, y, keys[i].combo, 170); text(fBody, &cText, RX + 180, y, keys[i].desc, RW - 180);
    }
  }
}

/* ====================================================================== the table */
static const PageOps OPS_QUICK = { NULL, quick_len, NULL, quick_draw, NULL, NULL, quick_key, 0 };
static const PageOps OPS_VOL = { vol_load, vol_len, vol_row, vol_detail, vol_dlen, vol_enter, vol_key, 2 };
static const PageOps OPS_DISP = { disp_load, disp_len, disp_row, disp_detail, disp_dlen, NULL, disp_key, 0 };
static const PageOps OPS_PERF = { perf_load, perf_len, perf_row, perf_detail, perf_dlen, perf_enter, NULL, 2 };
static const PageOps OPS_SLOTS = { slots_load, slots_len, slots_row, slots_detail, slots_dlen, slots_enter, NULL, 0 };
static const PageOps OPS_LO = { lo_load, lo_len, lo_row, lo_detail, lo_dlen, lo_enter, NULL, 0 };
static const PageOps OPS_CHAR = { ch_load, none_len, NULL, ch_draw, NULL, NULL, NULL, 0 };
static const PageOps OPS_STATS = { st_load, none_len, NULL, st_draw, NULL, NULL, NULL, 0 };
static const PageOps OPS_QUESTS = { qs_load, qs_len, qs_row, qs_detail, qs_dlen, qs_enter, qs_key, 0 };
static const PageOps OPS_CODEX = { codex_load, codex_len, codex_row, codex_detail, NULL, NULL, NULL, 0 };
static const PageOps *page_ops(int t) {
  switch (t) {
    case T_QUICK: return &OPS_QUICK; case T_VOLUME: return &OPS_VOL; case T_DISPLAY: return &OPS_DISP;
    case T_PERF: return &OPS_PERF; case T_SLOTS: return &OPS_SLOTS; case T_LOADOUTS: return &OPS_LO;
    case T_CHAR: return &OPS_CHAR; case T_STATS: return &OPS_STATS; case T_QUESTS: return &OPS_QUESTS;
    case T_CODEX: return &OPS_CODEX;
  }
  return NULL;
}

/* ====================================================================== FIND (F) */
typedef struct { char label[140], where[60]; int page, row, dfocus, drow; } Hit;
static Hit hits[400]; static int nhits, fsel, ftop; static char fbuf[80];
static void hit(const char *label, const char *where, int page, int row, int df, int dr) {
  if (nhits >= 400) return;
  if (fbuf[0] && !strcasestr(label, fbuf) && !strcasestr(where, fbuf)) return;
  Hit *h = &hits[nhits++]; cpy(h->label, label, sizeof h->label); cpy(h->where, where, sizeof h->where);
  h->page = page; h->row = row; h->dfocus = df; h->drow = dr;
}
static void find_build(void) {
  nhits = 0; char l[160];
  for (int p = 0; p < NTABS; p++) hit(TABS[p], "page", p, 0, 0, 0);
  for (int t2 = T_ALERT; t2 <= T_LOOK; t2++) {
    int n; const Section *s = sections(t2, &n);
    for (int i = 0; i < n; i++) {
      hit(s[i].name, TABS[t2], t2, i, 0, 0);
      for (int j = 0; j < s[i].n; j++) if (s[i].f[j].label[0]) {
        snprintf(l, sizeof l, "%.70s  \xc2\xb7  %.70s", s[i].f[j].label, s[i].name); hit(l, TABS[t2], t2, i, 1, j);
      }
    }
  }
  for (int i = 0; i < nkeys; i++) { snprintf(l, sizeof l, "%.40s  \xc2\xb7  %.100s", keys[i].combo, keys[i].desc); hit(l, "KEYS", T_KEYS, i + 2, 0, 0); }
  for (int i = 0; i < napps; i++) { snprintf(l, sizeof l, "%.60s  \xc2\xb7  %.11s", apps[i].name, apps[i].zone); hit(l, "ZONES", T_ZONES, i + 1, 0, 0); }
  for (int i = 0; i < NTILE; i++) hit(TILES[i].label, "QUICK", T_QUICK, -100 - i, 0, 0);
  for (int i = 0; i < npals; i++) hit(pals[i].label, "LOOK \xc2\xb7 PALETTES", T_LOOK, 0, 1, i);
  for (int i = 0; i < ncodex; i++) hit(codex_t[i], "CODEX", T_CODEX, i, 0, 0);
  for (int i = 0; i < nlos; i++) hit(los[i].label, "LOADOUTS", T_LOADOUTS, i, 0, 0);
  for (int i = 0; i < nsvc; i++) {
    int vis = -1; for (int j = 0; j < nsvis; j++) if (svis[j] == i) vis = j;
    if (vis >= 0) { snprintf(l, sizeof l, "%.60s  \xc2\xb7  %.80s", svc[i].unit, svc[i].desc); hit(l, "SERVICES", T_SERVICES, vis, 0, 0); }
  }
  for (int i = 0; i < NKIND; i++) hit(KINDS[i], "TRUTH", T_TRUTH, i, 0, 0);
  if (fsel >= nhits) fsel = nhits ? nhits - 1 : 0;
}
static void find_open(void) {
  fbuf[0] = 0; fsel = 0; ftop = 0;
  if (!nsvc) load_services();
  if (!ncodex) codex_load();
  if (!nlos) lo_load();
  find_build(); open_overlay(M_FIND);
}
static void find_go(void) {
  if (!nhits) return;
  Hit *h = &hits[fsel]; mode = M_NORMAL; set_tab(h->page);
  if (h->row <= -100) qsel = -100 - h->row; else { sel[h->page] = h->row; clamp_list(); }
  if (h->dfocus) { focus = 1; dsel = h->drow; dtop = 0; }
  sound(S_OK);
}
static void find_key(XKeyEvent *e, KeySym ks, const char *ch, int nch) {
  size_t n = strlen(fbuf);
  if (ks == XK_Escape) { mode = M_NORMAL; sound(S_BACK); return; }
  if (ks == XK_Return || ks == XK_KP_Enter) { find_go(); return; }
  if (ks == XK_Up) { if (fsel > 0) fsel--; sound(S_MOVE); return; }
  if (ks == XK_Down) { if (fsel + 1 < nhits) fsel++; sound(S_MOVE); return; }
  if (ks == XK_BackSpace) { if (n) fbuf[n - 1] = 0; }
  else if ((e->state & ControlMask) && ks == XK_u) fbuf[0] = 0;
  else if (nch == 1 && (unsigned char)ch[0] >= 32 && n + 1 < sizeof fbuf) { fbuf[n] = ch[0]; fbuf[n + 1] = 0; }
  else return;
  fsel = 0; ftop = 0; find_build();
}
static int slab(int lines, int *xo, int *wo);
static void find_draw(float t) {
  int vis2 = 9, x, w, y;
  if ((y = slab(vis2 + 2, &x, &w)) < 0) return;
  x += 40;
  char b[120]; snprintf(b, sizeof b, "%s%s", fbuf, fmodf(t, 1.0f) < 0.6f ? "\xe2\x96\x8f" : " ");
  text(fSmall, &cMist, x, y + 36, "FIND", 0);
  text(fTab, &cPale, x + 70, y + 40, b, w - 140);
  if (fsel < ftop) ftop = fsel;
  if (fsel >= ftop + vis2) ftop = fsel - vis2 + 1;
  if (!nhits) text(fBody, &cMist, x, y + 40 + ROW + 10, "Nothing found.", w - 80);
  for (int i = ftop; i < nhits && i < ftop + vis2; i++) {
    int yy = y + 40 + (i - ftop + 1) * ROW + 10, s = i == fsel;
    if (s) row_highlight(x, yy, w - 80, t);
    text(fBody, s ? &cPale : &cText, x, yy, hits[i].label, w - 80 - 190);
    text_r(fSmall, &cMist, x + w - 80, yy, hits[i].where);
  }
}
