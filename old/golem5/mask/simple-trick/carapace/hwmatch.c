/*
 * hwmatch: which drivers does this PC's hardware need? Part of Mask -> Simple Trick -> Carapace.
 *
 * THE IDEA, IN PLAIN WORDS
 * Every chip in a PC tells the kernel an ID string, its "modalias", for example
 *     pci:v00008086d0000095Asv00008086sd00005010bc02sc80i00     (the Dell's Intel 7265 Wi-Fi card)
 * The kernel can read these for every device: they sit in files called "modalias" under /sys/devices.
 * Each driver says which IDs it handles, as patterns with * in them, and the kernel build collects them all
 * into one list, modules.alias:
 *     alias pci:v00008086d0000095Asv*sd*bc*sc*i* iwlwifi
 * So: read every device's ID, compare it with every pattern, and the matches are the drivers needed.
 * (This is what udev and modprobe do on other systems; this is our own small version.)
 *
 * A driver can need other drivers first (snd_hda_intel needs snd_hda_codec …). modules.dep says which:
 *     kernel/sound/pci/hda/snd-hda-intel.ko: kernel/sound/pci/hda/snd-hda-codec.ko kernel/sound/core/snd.ko …
 * The list after the colon is already complete; load it from the END first, then the driver itself.
 * Drivers built into the kernel (modules.builtin) are already there, so they're left out.
 *
 *   hwmatch /lib/modules/VERSION      prints the drivers to load, in loading order, one path per line
 *                                     (paths as in modules.dep, e.g. kernel/sound/pci/hda/snd-hda-intel.ko)
 */
#define _GNU_SOURCE
#include <fnmatch.h>
#include <ftw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 65536

static char *aliases[MAX], *alias_mod[MAX]; static int alias_count;   /* pattern -> driver name */
static char *dep_path[MAX], *dep_list[MAX]; static int dep_count;     /* driver file -> what it needs */
static char *builtin[MAX]; static int builtin_count;                  /* drivers inside the kernel */
static char *devices[MAX]; static int device_count;                   /* the IDs of this PC's chips */
static char *printed[MAX]; static int printed_count;                  /* drivers already printed */

/* A driver's name, made from its file path the way the kernel does it:
 * kernel/sound/pci/hda/snd-hda-intel.ko -> snd_hda_intel  ( - and _ count as the same ). */
static void name_of(const char *path, char *out, size_t size)
{
    const char *base = strrchr(path, '/'); base = base ? base + 1 : path;
    snprintf(out, size, "%s", base);
    char *dot = strstr(out, ".ko"); if (dot) *dot = 0;
    for (char *p = out; *p; p++) if (*p == '-') *p = '_';
}

/* Read a whole file into lines (each line becomes its own text). Returns how many lines. */
static int lines_of(const char *path, char ***out)
{
    FILE *f = fopen(path, "r"); if (!f) return -1;
    static char *buf[MAX]; int n = 0; char *line = NULL; size_t cap = 0;
    while (n < MAX && getline(&line, &cap, f) > 0) { line[strcspn(line, "\n")] = 0; buf[n++] = strdup(line); }
    fclose(f); free(line); *out = buf; return n;
}

/* Called for every file under /sys/devices: keep the content of the ones called "modalias". */
static int look(const char *path, const struct stat *st, int type, struct FTW *ftw)
{
    (void)st; (void)type;
    if (strcmp(path + ftw->base, "modalias") || device_count == MAX) return 0;
    FILE *f = fopen(path, "r"); if (!f) return 0;
    char id[512] = "";
    if (fgets(id, sizeof id, f)) { id[strcspn(id, "\n")] = 0; if (id[0]) devices[device_count++] = strdup(id); }
    fclose(f);
    return 0;
}

static int was_printed(const char *p) { for (int i = 0; i < printed_count; i++) if (!strcmp(printed[i], p)) return 1; return 0; }
static void print_once(const char *p) { if (!was_printed(p) && printed_count < MAX) { printed[printed_count++] = strdup(p); puts(p); } }

static int is_builtin(const char *name)
{
    char n[256];
    for (int i = 0; i < builtin_count; i++) { name_of(builtin[i], n, sizeof n); if (!strcmp(n, name)) return 1; }
    return 0;
}

/* Print a driver (by name) and everything it needs, the needed ones first. */
static void need(const char *name)
{
    char n[256];
    for (int i = 0; i < dep_count; i++) {
        name_of(dep_path[i], n, sizeof n);
        if (strcmp(n, name)) continue;
        /* Its list of needs, loaded from the end first (that's the order modules.dep promises). */
        char *copy = strdup(dep_list[i]), *words[256]; int w = 0;
        for (char *t = strtok(copy, " "); t && w < 256; t = strtok(NULL, " ")) words[w++] = t;
        for (int j = w - 1; j >= 0; j--) print_once(words[j]);
        print_once(dep_path[i]);
        free(copy);
        return;
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "hwmatch /lib/modules/VERSION: the drivers this PC's hardware needs, in loading order\n"); return 1; }
    char path[4096], **lines; int n;

    /* 1. modules.alias: "alias PATTERN DRIVER" */
    snprintf(path, sizeof path, "%s/modules.alias", argv[1]);
    if ((n = lines_of(path, &lines)) < 0) { fprintf(stderr, "hwmatch: can't read %s\n", path); return 1; }
    for (int i = 0; i < n; i++) {
        char pattern[1024], mod[256];
        if (sscanf(lines[i], "alias %1023s %255s", pattern, mod) == 2 && alias_count < MAX) {
            aliases[alias_count] = strdup(pattern); alias_mod[alias_count++] = strdup(mod);
        }
        free(lines[i]);
    }
    /* 2. modules.dep: "PATH: NEED NEED …" */
    snprintf(path, sizeof path, "%s/modules.dep", argv[1]);
    if ((n = lines_of(path, &lines)) < 0) { fprintf(stderr, "hwmatch: can't read %s\n", path); return 1; }
    for (int i = 0; i < n && dep_count < MAX; i++) {
        char *colon = strchr(lines[i], ':'); if (!colon) continue;
        *colon = 0; dep_path[dep_count] = lines[i];
        char *rest = colon + 1; while (*rest == ' ') rest++;
        dep_list[dep_count++] = rest;
    }
    /* 3. modules.builtin: the drivers inside the kernel (one path per line). Missing is fine. */
    snprintf(path, sizeof path, "%s/modules.builtin", argv[1]);
    if ((n = lines_of(path, &lines)) > 0) for (int i = 0; i < n && builtin_count < MAX; i++) builtin[builtin_count++] = lines[i];

    /* 4. Every chip's ID. */
    nftw("/sys/devices", look, 64, FTW_PHYS);

    /* 5. Match every ID against every pattern; each driver that matches is printed with its needs. */
    for (int d = 0; d < device_count; d++)
        for (int a = 0; a < alias_count; a++)
            if (fnmatch(aliases[a], devices[d], 0) == 0 && !is_builtin(alias_mod[a])) need(alias_mod[a]);
    return 0;
}
