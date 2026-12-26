/*
 * trick: Golem 5's store and builder. Part of Mask -> Simple Trick.
 *
 * ============================================================================================
 * THE IDEA, IN PLAIN WORDS (Nix's design, our own code)
 * ============================================================================================
 * Every program on Golem 5 has a RECIPE: one small text file saying what it is, where its source code
 * comes from, what other programs it needs, and the steps that build it. (Many are copied from nixpkgs.)
 *
 * Building a recipe makes one folder in the STORE, for example
 *      /store/3fa91c0d22be71aa-toybox-0.8.12/
 * The strange code at the front is the FINGERPRINT. It is worked out from the recipe's own text plus the
 * fingerprints of everything it needs. So:
 *   - same recipe + same needs  = same fingerprint = same folder: already built, nothing to do;
 *   - change one letter of a recipe (or of anything it needs) = new fingerprint = a new folder.
 * That is how the builder knows what is built and what isn't, without keeping any other list.
 *
 * The SYSTEM LIST (system.list) names the programs you want. "trick link" takes them, plus everything
 * they need, and makes the system: /bin/curl becomes a link to /store/…-curl-8.17.0/bin/curl.
 * Two programs may never own the same path: that stops the link with an error.
 * Recipes + store + system list together are the MAP: what is here, where it came from, who needs whom.
 *
 * COMMANDS
 *   trick build NAME …        build these recipes (and what they need first), each into its own folder
 *   trick folder NAME         print the store folder a recipe builds into (works without building it)
 *   trick list FILE           print every recipe FILE asks for, plus what they need, needs first
 *   trick link FILE ROOT      make the system in folder ROOT from the system list FILE
 *   trick map                 on Golem: list what's in the store, and any link that points nowhere
 *   trick sources FILE        (on GitHub) download every listed program's source into its own store folder,
 *                             NAME's built folder + "-source", so it can be packed onto the pendrive
 *   trick source NAME|all     on Golem: unpack a program's source from the pendrive (or wherever TRICK_SOURCES
 *                             points) into /store, and show it at /src/NAME, to read and edit
 *
 * SETTINGS (environment variables; the defaults are where things live on Golem itself)
 *   TRICK_RECIPES  where the recipes are            (default /etc/golem/recipes)
 *   TRICK_STORE    the store folder, while building (default /store)
 *   TRICK_WORK     scratch space for building        (default /tmp/trick)
 *   TRICK_REPO     the Golem5 repo, for "local" sources (default .)
 *   Folders are always linked as /store/…, because that's where they sit on the running Golem.
 *
 * MAP OF THIS FILE (top to bottom)
 *   small helpers -> SHA-256 (the fingerprint maths) -> reading a recipe -> fingerprints
 *   -> fetching source -> building -> link -> map -> main
 */

#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <ftw.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_RECIPES 256        /* at most this many recipes known at once */
#define MAX_NEEDS   32         /* at most this many needs per recipe */

/* ------------------------------------------------------------------------------------------
 * Small helpers
 * ------------------------------------------------------------------------------------------ */

/* die(): print a message starting with "trick: " and stop with an error. Works like printf. */
static void die(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    fprintf(stderr, "trick: "); vfprintf(stderr, fmt, ap); fputc('\n', stderr);
    va_end(ap); exit(1);
}

/* setting(): an environment variable, or its default when it isn't set. */
static const char *setting(const char *name, const char *fallback)
{
    const char *v = getenv(name);
    return (v && *v) ? v : fallback;
}

/* read_file(): the whole file as one text (ends with a 0). NULL if it can't be read. */
static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    size_t cap = 4096, n = 0; char *buf = malloc(cap);
    size_t got;
    while ((got = fread(buf + n, 1, cap - n - 1, f)) > 0) {
        n += got;
        if (n + 1 >= cap) { cap *= 2; buf = realloc(buf, cap); }
    }
    fclose(f); buf[n] = 0;
    if (len) *len = n;
    return buf;
}

/* quote(): wrap a text in single quotes for the shell, so spaces and odd signs are passed as they are.
 * (A ' inside becomes '\'' : close the quote, a quoted ', open again.) Returns a new text. */
static char *quote(const char *s)
{
    char *out = malloc(strlen(s) * 4 + 3), *o = out;
    *o++ = '\'';
    for (; *s; s++) {
        if (*s == '\'') { memcpy(o, "'\\''", 4); o += 4; } else *o++ = *s;
    }
    *o++ = '\''; *o = 0;
    return out;
}

/* run(): run one shell command (built like printf). Returns 1 if it worked, 0 if it failed. */
static int run(const char *fmt, ...)
{
    char *cmd; va_list ap; va_start(ap, fmt);
    if (vasprintf(&cmd, fmt, ap) < 0) die("out of memory");
    va_end(ap);
    int status = system(cmd);
    free(cmd);
    return status == 0;
}

/* exists(): is there anything at this path? */
static int exists(const char *path) { struct stat st; return lstat(path, &st) == 0; }

/* ------------------------------------------------------------------------------------------
 * SHA-256: the maths that turns any text into a 64-letter fingerprint. A tiny change in the text gives
 * a completely different fingerprint, and nobody can make two texts with the same one. This is the
 * standard method (FIPS 180-4), written out so nothing outside this file is needed.
 * ------------------------------------------------------------------------------------------ */
typedef struct { uint32_t h[8]; uint8_t block[64]; size_t used; uint64_t total; } sha256;

static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };

#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

/* Mix one 64-byte block into the running state h. */
static void sha_block(sha256 *s, const uint8_t *p)
{
    uint32_t w[64], a, b, c, d, e, f, g, h;
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i*4] << 24 | p[i*4+1] << 16 | p[i*4+2] << 8 | p[i*4+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i-15], 7) ^ ROR(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = ROR(w[i-2], 17) ^ ROR(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3]; e = s->h[4]; f = s->h[5]; g = s->h[6]; h = s->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}

static void sha_start(sha256 *s)
{
    static const uint32_t start[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
    memcpy(s->h, start, sizeof start); s->used = 0; s->total = 0;
}

static void sha_add(sha256 *s, const void *data, size_t n)
{
    const uint8_t *p = data;
    s->total += n;
    while (n--) { s->block[s->used++] = *p++; if (s->used == 64) { sha_block(s, s->block); s->used = 0; } }
}

/* Finish: pad the last block (a 1 bit, zeros, then the length) and write 64 hex letters into out. */
static void sha_end(sha256 *s, char out[65])
{
    uint64_t bits = s->total * 8;
    uint8_t one = 0x80, zero = 0;
    sha_add(s, &one, 1);
    while (s->used != 56) sha_add(s, &zero, 1);
    for (int i = 7; i >= 0; i--) { uint8_t b = bits >> (i * 8); sha_add(s, &b, 1); }
    for (int i = 0; i < 8; i++) sprintf(out + i * 8, "%08x", s->h[i]);
}

/* The fingerprint of a whole file (for checking downloads). 0 if it can't be read. */
static int sha_file(const char *path, char out[65])
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    sha256 s; sha_start(&s);
    uint8_t buf[65536]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) sha_add(&s, buf, n);
    fclose(f); sha_end(&s, out);
    return 1;
}

/* ------------------------------------------------------------------------------------------
 * Reading a recipe: recipes/NAME/recipe. It looks like this:
 *
 *     name: toybox
 *     version: 0.8.12
 *     what: the commands (ls, cp, mount, vi …)
 *     licence: 0BSD
 *     source: git https://github.com/landley/toybox 0.8.12
 *     needs: musl
 *     build:
 *     make defconfig
 *     …every line after "build:" is the shell script that builds it…
 *
 * In the build script, DEST is the store folder to install into. "source:" can be:
 *     URL SHA256          download, and refuse it if its fingerprint isn't SHA256
 *     URL unpinned        download, no check yet (its fingerprint is printed as  PIN: NAME SUM)
 *     git URL TAG         clone that tag or branch
 *     latest FOLDER-URL PREFIX   the newest PREFIX….tar.xz/gz in a download folder (unpinned)
 *     local PATH          a folder of the Golem5 repo itself (our own programs)
 *     none                nothing to download (the build script makes everything)
 * ------------------------------------------------------------------------------------------ */
struct recipe {
    char name[64], version[64], what[256], licence[128], source[512];
    char needs[MAX_NEEDS][64]; int need_count;
    char *text;                 /* the whole recipe file (fingerprinted) */
    char *build;                /* points into text: the build script */
    char folder[160];           /* fingerprint-name-version, filled in by fingerprint() */
    int state;                  /* 0 = not looked at, 1 = being worked out, 2 = done (catches loops) */
};

static struct recipe recipes[MAX_RECIPES];
static int recipe_count = 0;

/* Copy the value after "key: " into dst when the line starts with that key. */
static int header(const char *line, const char *key, char *dst, size_t size)
{
    size_t k = strlen(key);
    if (strncmp(line, key, k) || line[k] != ':') return 0;
    const char *v = line + k + 1;
    while (*v == ' ' || *v == '\t') v++;
    snprintf(dst, size, "%.*s", (int)strcspn(v, "\n"), v);
    return 1;
}

/* Find a recipe by name, reading it from disk the first time it's asked for. */
static struct recipe *recipe(const char *name)
{
    for (int i = 0; i < recipe_count; i++) if (!strcmp(recipes[i].name, name)) return &recipes[i];
    if (recipe_count == MAX_RECIPES) die("too many recipes");

    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/%s/recipe", setting("TRICK_RECIPES", "/etc/golem/recipes"), name);
    struct recipe *r = &recipes[recipe_count];
    memset(r, 0, sizeof *r);
    if (!(r->text = read_file(path, NULL))) die("no recipe for %s (looked in %s)", name, path);

    /* Read the header lines one by one, until "build:". */
    char needs[512] = "";
    for (char *line = r->text; line && *line; ) {
        char *next = strchr(line, '\n');
        if (!strncmp(line, "build:", 6)) { r->build = next ? next + 1 : line + strlen(line); break; }
        header(line, "name", r->name, sizeof r->name);
        header(line, "version", r->version, sizeof r->version);
        header(line, "what", r->what, sizeof r->what);
        header(line, "licence", r->licence, sizeof r->licence);
        header(line, "source", r->source, sizeof r->source);
        header(line, "needs", needs, sizeof needs);
        line = next ? next + 1 : NULL;
    }
    if (strcmp(r->name, name)) die("recipes/%s/recipe says its name is \"%s\"", name, r->name);
    if (!r->build) die("recipe %s has no build: line", name);
    if (!r->version[0]) strcpy(r->version, "0");
    char *save;    /* strtok_r keeps its own place, so splitting here can't upset another split going on */
    for (char *w = strtok_r(needs, " \t", &save); w; w = strtok_r(NULL, " \t", &save)) {
        if (r->need_count == MAX_NEEDS) die("%s needs too many things", name);
        snprintf(r->needs[r->need_count++], 64, "%s", w);
    }
    recipe_count++;
    return r;
}

/* ------------------------------------------------------------------------------------------
 * Fingerprints. fingerprint(r) = SHA-256 of: the recipe's own text, then each need's fingerprint.
 * The store folder is the first 16 letters of it, then the name and version:  3fa91c0d22be71aa-curl-8.17.0
 * Working out a need's fingerprint first is what makes "change anything below, and everything above
 * changes too" true. state catches loops (a needs b, b needs a), which can never be built.
 * ------------------------------------------------------------------------------------------ */
static const char *fingerprint(struct recipe *r)
{
    if (r->state == 2) return r->folder;
    if (r->state == 1) die("%s needs itself (through its needs): a loop can't be built", r->name);
    r->state = 1;
    sha256 s; sha_start(&s);
    sha_add(&s, r->text, strlen(r->text));
    /* Our own code ("source: local PATH") lives in the repo, not in the recipe, so its files (names and
       contents, in a fixed order) go into the fingerprint too: change our code, get a new folder. */
    char kind[16] = "", path[512] = "";
    sscanf(r->source, "%15s %511s", kind, path);
    if (!strcmp(kind, "local")) {
        char cmd[PATH_MAX * 2];
        snprintf(cmd, sizeof cmd, "cd %s/%s 2>/dev/null && find . -type f | LC_ALL=C sort | "
                 "while read -r f; do echo \"$f\"; cat \"$f\"; done", quote(setting("TRICK_REPO", ".")), quote(path));
        FILE *p = popen(cmd, "r");
        if (p) { char buf[65536]; size_t n; while ((n = fread(buf, 1, sizeof buf, p)) > 0) sha_add(&s, buf, n); pclose(p); }
    }
    for (int i = 0; i < r->need_count; i++) {
        const char *f = fingerprint(recipe(r->needs[i]));
        sha_add(&s, f, strlen(f));
    }
    char hex[65]; sha_end(&s, hex);
    snprintf(r->folder, sizeof r->folder, "%.16s-%s-%s", hex, r->name, r->version);
    r->state = 2;
    return r->folder;
}

/* ------------------------------------------------------------------------------------------
 * Fetching source code into WORK/NAME/src. *from and *sum are filled in for the recipe's note.
 * ------------------------------------------------------------------------------------------ */
static void fetch(struct recipe *r, const char *dir, char *from, char *sum, size_t size)
{
    char kind[512] = "", a[512] = "", b[512] = "";
    sscanf(r->source, "%511s %511s %511s", kind, a, b);
    char src[PATH_MAX]; snprintf(src, sizeof src, "%s/src", dir);
    run("rm -rf %s && mkdir -p %s", quote(dir), quote(src));
    snprintf(sum, size, "-");

    if (!strcmp(kind, "none") || !kind[0]) { snprintf(from, size, "nothing downloaded (the recipe makes it)"); return; }

    if (!strcmp(kind, "local")) {               /* our own code, from this repo */
        char path[PATH_MAX]; snprintf(path, sizeof path, "%s/%s", setting("TRICK_REPO", "."), a);
        if (!run("cp -a %s/. %s", quote(path), quote(src))) die("%s: can't copy %s", r->name, path);
        snprintf(from, size, "Golem5 repo: %s", a);
        return;
    }

    if (!strcmp(kind, "git")) {                 /* a tag or branch of a git repo */
        if (!run("git -c advice.detachedHead=false clone -q --depth 1 --branch %s %s %s", quote(b), quote(a), quote(src)))
            die("%s: couldn't clone %s (%s)", r->name, a, b);
        /* Note which exact commit we got: a tag could be moved later, a commit can't. */
        char cmd[PATH_MAX + 64], commit[64] = "";
        snprintf(cmd, sizeof cmd, "git -C %s rev-parse HEAD", quote(src));
        FILE *p;
        if ((p = popen(cmd, "r"))) { if (fgets(commit, sizeof commit, p)) commit[strcspn(commit, "\n")] = 0; pclose(p); }
        snprintf(from, size, "%s (%s)", a, b);
        snprintf(sum, size, "git %s", commit);
        return;
    }

    /* A download. "latest FOLDER PREFIX" first looks up the newest file in that folder. */
    char url[1024], check[512];
    if (!strcmp(kind, "latest")) {
        /* Read the folder's web page and keep the highest-numbered PREFIX….tar.xz/.tar.gz in it. */
        char cmd[2048], pattern[600]; snprintf(pattern, sizeof pattern, "%s[0-9.]*\\.tar\\.(xz|gz)", b);
        snprintf(cmd, sizeof cmd, "curl -fsSL %s | grep -oE %s | sort -uV | tail -1", quote(a), quote(pattern));
        FILE *p = popen(cmd, "r"); char file[512] = "";
        if (p) { if (fgets(file, sizeof file, p)) file[strcspn(file, "\n")] = 0; pclose(p); }
        if (!file[0]) die("%s: couldn't find the newest %s in %s", r->name, b, a);
        snprintf(url, sizeof url, "%s%s", a, file);
        snprintf(check, sizeof check, "unpinned");
    } else {
        snprintf(url, sizeof url, "%s", kind);
        snprintf(check, sizeof check, "%s", a[0] ? a : "unpinned");
    }

    /* "URL1|URL2|…": the same file from several places (mirrors). Each is tried in turn; the fingerprint check
       below makes sure that whichever answered gave exactly the right file. */
    char archive[PATH_MAX]; snprintf(archive, sizeof archive, "%s/archive", dir);
    int got_it = 0;
    for (char *save, *one = strtok_r(url, "|", &save); one && !got_it; one = strtok_r(NULL, "|", &save)) {
        if (run("curl -fsSL --retry 4 --retry-all-errors --retry-delay 10 --connect-timeout 20 -o %s %s", quote(archive), quote(one))) {
            got_it = 1; memmove(url, one, strlen(one) + 1);
        }
    }
    if (!got_it) die("%s: couldn't download it from anywhere (%s)", r->name, r->source);
    char got[65];
    if (!sha_file(archive, got)) die("%s: the download can't be read", r->name);
    if (!strcmp(check, "unpinned")) printf("PIN: %s %s\n", r->name, got);
    else if (strcmp(check, got)) die("%s: the download's fingerprint doesn't match the recipe: refusing it\n  recipe: %s\n  got:    %s", r->name, check, got);
    if (!run("tar -xf %s -C %s --strip-components=1", quote(archive), quote(src))) die("%s: couldn't unpack %s", r->name, url);
    unlink(archive);
    snprintf(from, size, "%s", url);
    snprintf(sum, size, "sha256 %s%s", got, strcmp(check, "unpinned") ? "" : " (unpinned)");
}

/* ------------------------------------------------------------------------------------------
 * Building one recipe (its needs first). Already in the store = nothing to do.
 * The build script runs in the source folder with "sh -e" (stop at the first failing line), and all its
 * output goes into a log. If it fails, the end of the log is shown and the half-made folder is removed,
 * so a broken folder can never look built.
 * ------------------------------------------------------------------------------------------ */
static void build(const char *name)
{
    struct recipe *r = recipe(name);
    const char *folder = fingerprint(r);
    for (int i = 0; i < r->need_count; i++) build(r->needs[i]);

    const char *store = setting("TRICK_STORE", "/store");
    char dest[PATH_MAX], note[PATH_MAX];
    snprintf(dest, sizeof dest, "%s/%s", store, folder);
    snprintf(note, sizeof note, "%s/note", dest);
    if (exists(note)) { printf("have  %s\n", folder); return; }

    printf("build %s\n", folder); fflush(stdout);
    char dir[PATH_MAX], log[PATH_MAX], script[PATH_MAX], from[1024], sum[256];
    snprintf(dir, sizeof dir, "%s/%s", setting("TRICK_WORK", "/tmp/trick"), name);
    fetch(r, dir, from, sum, sizeof from < sizeof sum ? sizeof from : sizeof sum);

    /* The build script goes into a file of its own, and runs from inside the source folder. */
    snprintf(script, sizeof script, "%s/build.sh", dir);
    FILE *f = fopen(script, "w"); if (!f) die("can't write %s", script);
    fputs(r->build, f); fclose(f);
    snprintf(log, sizeof log, "%s/build.log", dir);
    run("rm -rf %s && mkdir -p %s", quote(dest), quote(dest));
    setenv("DEST", dest, 1); setenv("NAME", r->name, 1); setenv("VERSION", r->version, 1);
    setenv("TRICK_REPO", setting("TRICK_REPO", "."), 1);
    char *repo = realpath(setting("TRICK_REPO", "."), NULL); if (repo) setenv("REPO", repo, 1);
    if (!run("cd %s/src && sh -e %s > %s 2>&1", quote(dir), quote(script), quote(log))) {
        run("tail -80 %s", quote(log));
        run("rm -rf %s", quote(dest));
        die("%s failed (above: the end of its build log, %s)", name, log);
    }
    run("grep '^PIN:' %s || true", quote(log));

    /* Keep the licence files that came with the source: they say who wrote it and on what terms. */
    run("cd %s/src && for f in COPYING* LICENSE* LICENCE* COPYRIGHT* NOTICE* LICENSES; do [ -e \"$f\" ] && "
        "mkdir -p %s/share/licences/%s && cp -r \"$f\" %s/share/licences/%s/; done; true",
        quote(dir), quote(dest), quote(name), quote(dest), quote(name));

    /* The note: what this folder is. Mask, "trick map" and you can read it. */
    if (!(f = fopen(note, "w"))) die("can't write %s", note);
    fprintf(f, "name: %s\nversion: %s\nwhat: %s\nlicence: %s\nsource: %s\ndownload: %s\nneeds:",
            r->name, r->version, r->what, r->licence, from, sum);
    for (int i = 0; i < r->need_count; i++) fprintf(f, " %s", fingerprint(recipe(r->needs[i])));
    fprintf(f, "\n");
    fclose(f);
    run("rm -rf %s", quote(dir));          /* the source isn't needed once it's built */
}

/* ------------------------------------------------------------------------------------------
 * The system list: read the names, then add everything they need (needs first, each once).
 * ------------------------------------------------------------------------------------------ */
static struct recipe *wanted[MAX_RECIPES];
static int wanted_count = 0;

static void want(const char *name)
{
    struct recipe *r = recipe(name);
    for (int i = 0; i < wanted_count; i++) if (wanted[i] == r) return;
    for (int i = 0; i < r->need_count; i++) want(r->needs[i]);
    fingerprint(r);
    wanted[wanted_count++] = r;
}

static void read_list(const char *file)
{
    char *text = read_file(file, NULL);
    if (!text) die("can't read the system list %s", file);
    /* Line by line; on each line, "#" starts a note that runs to the end of the line. */
    char *line_save, *word_save;
    for (char *line = strtok_r(text, "\n", &line_save); line; line = strtok_r(NULL, "\n", &line_save)) {
        char *hash = strchr(line, '#'); if (hash) *hash = 0;
        for (char *w = strtok_r(line, " \t", &word_save); w; w = strtok_r(NULL, " \t", &word_save)) want(w);
    }
}

/* ------------------------------------------------------------------------------------------
 * trick link LIST ROOT: every file of every wanted folder gets a link at the same place in ROOT.
 *   STORE/3fa9…-curl-8.17.0/bin/curl   ->   ROOT/bin/curl -> /store/3fa9…-curl-8.17.0/bin/curl
 * The note file isn't linked. A path two folders both want stops everything (says which two).
 * nftw() walks every file in a folder for us and calls link_one() for each.
 * ------------------------------------------------------------------------------------------ */
static const char *link_root, *link_folder;
static size_t link_base;

static int link_one(const char *path, const struct stat *st, int type, struct FTW *ftw)
{
    (void)st; (void)ftw;
    if (type == FTW_D || type == FTW_DP) return 0;            /* folders are made as needed */
    const char *rel = path + link_base;                       /* the part after STORE/FOLDER/ */
    if (!strcmp(rel, "note")) return 0;
    char at[PATH_MAX], target[PATH_MAX];
    snprintf(at, sizeof at, "%s/%s", link_root, rel);
    snprintf(target, sizeof target, "/store/%s/%s", link_folder, rel);
    if (exists(at)) {
        char owner[PATH_MAX] = "?"; ssize_t n = readlink(at, owner, sizeof owner - 1); if (n > 0) owner[n] = 0;
        die("two programs want /%s: %s and %s", rel, link_folder, owner);
    }
    run("mkdir -p \"$(dirname %s)\"", quote(at));
    if (symlink(target, at)) die("can't link %s (%s)", at, strerror(errno));
    return 0;
}

static void link_system(const char *list, const char *root)
{
    read_list(list);
    const char *store = setting("TRICK_STORE", "/store");
    link_root = root;
    for (int i = 0; i < wanted_count; i++) {
        char dir[PATH_MAX]; snprintf(dir, sizeof dir, "%s/%s", store, wanted[i]->folder);
        if (!exists(dir)) die("%s isn't built yet (trick build %s)", wanted[i]->folder, wanted[i]->name);
        link_folder = wanted[i]->folder; link_base = strlen(dir) + 1;
        if (nftw(dir, link_one, 32, FTW_PHYS)) die("couldn't walk %s", dir);
    }
    printf("linked %d programs into %s\n", wanted_count, root);
}


/* ------------------------------------------------------------------------------------------
 * Sources: every program's source code, kept so you can read and edit it on Golem itself.
 * trick sources LIST: for each program, download its source (the same way a build does) into
 *     STORE/FOLDER-source      e.g. /store/3fa91c0d22be71aa-toybox-0.8.12-source
 * with a small .source-note saying what it is. Programs with "source: none" have nothing to keep.
 * The GitHub build packs each of these onto the pendrive (src/), not into memory: Linux's alone is ~1.5 GB.
 * ------------------------------------------------------------------------------------------ */
static void sources(const char *list)
{
    read_list(list);
    const char *store = setting("TRICK_STORE", "/store");
    for (int i = 0; i < wanted_count; i++) {
        struct recipe *r = wanted[i];
        if (!strncmp(r->source, "none", 4) || !r->source[0]) continue;
        char dest[PATH_MAX], dir[PATH_MAX], from[1024], sum[256];
        snprintf(dest, sizeof dest, "%s/%s-source", store, r->folder);
        if (exists(dest)) { printf("have  %s-source\n", r->folder); continue; }
        printf("source %s\n", r->name); fflush(stdout);
        snprintf(dir, sizeof dir, "%s/%s-source", setting("TRICK_WORK", "/tmp/trick"), r->name);
        fetch(r, dir, from, sum, sizeof sum);
        run("mkdir -p %s && rm -rf %s/src/.git && mv %s/src %s && rm -rf %s", quote(store), quote(dir), quote(dir), quote(dest), quote(dir));
        char note[PATH_MAX]; snprintf(note, sizeof note, "%s/.source-note", dest);
        FILE *f = fopen(note, "w");
        if (f) { fprintf(f, "source of: %s %s\nfrom: %s\ndownload: %s\nbuilt into: %s\n", r->name, r->version, from, sum, r->folder); fclose(f); }
    }
}

/* trick source NAME|all: on Golem. The pendrive's src/index says, per program: NAME ARCHIVE FOLDER.
 * Unpack the archive into the store (if it isn't there yet) and link /src/NAME to it. */
static void source(const char *want)
{
    const char *from = setting("TRICK_SOURCES", "/run/pendrive/src"), *store = setting("TRICK_STORE", "/store");
    char index[PATH_MAX]; snprintf(index, sizeof index, "%s/index", from);
    char *text = read_file(index, NULL);
    if (!text) die("no sources at %s (start Golem 5 from its pendrive)", from);
    int found = 0; char *save;
    run("mkdir -p /src");
    for (char *line = strtok_r(text, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        char name[64], archive[256], folder[200];
        if (sscanf(line, "%63s %255s %199s", name, archive, folder) != 3) continue;
        if (strcmp(want, "all") && strcmp(want, name)) continue;
        found = 1;
        char dir[PATH_MAX]; snprintf(dir, sizeof dir, "%s/%s", store, folder);
        if (!exists(dir)) {
            printf("unpacking %s …\n", name); fflush(stdout);
            if (!run("xzcat %s/%s | tar -x -C %s", quote(from), quote(archive), quote(store))) die("couldn't unpack %s", archive);
        }
        char at[PATH_MAX]; snprintf(at, sizeof at, "/src/%s", name);
        unlink(at);
        if (symlink(dir, at)) die("can't link %s", at);
        printf("/src/%s -> %s\n", name, dir);
    }
    if (!found) die("no source called %s (see %s)", want, index);
}

/* ------------------------------------------------------------------------------------------
 * trick map (on Golem): every store folder with what its note says, then every link in the system's
 * folders that points to something missing (a broken map).
 * ------------------------------------------------------------------------------------------ */
static int broken = 0;
static int check_link(const char *path, const struct stat *st, int type, struct FTW *ftw)
{
    (void)ftw;
    if (type == FTW_SL || (type == FTW_F && S_ISLNK(st->st_mode))) {
        struct stat to;
        if (stat(path, &to)) { printf("  BROKEN: %s points to something missing\n", path); broken++; }
    }
    return 0;
}

static void map(void)
{
    const char *store = setting("TRICK_STORE", "/store");
    DIR *d = opendir(store); if (!d) die("no store at %s", store);
    struct dirent *e; int n = 0;
    printf("The store (%s):\n", store);
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char path[PATH_MAX]; snprintf(path, sizeof path, "%s/%s/note", store, e->d_name);
        char *text = read_file(path, NULL), what[256] = "";
        if (text) { for (char *l = text; l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) if (header(l, "what", what, sizeof what)) break; free(text); }
        int is_source = strlen(e->d_name) > 7 && !strcmp(e->d_name + strlen(e->d_name) - 7, "-source");
        printf("  %-48s %s\n", e->d_name, text ? what : is_source ? "(its source code: open it at /src/NAME)" : "(no note: not made by trick)");
        n++;
    }
    closedir(d);
    printf("%d folders.\nChecking the links in /bin /etc /lib /share /usr …\n", n);
    const char *places[] = { "/bin", "/sbin", "/etc", "/lib", "/share", "/usr", "/libexec" };
    for (unsigned i = 0; i < sizeof places / sizeof *places; i++) if (exists(places[i])) nftw(places[i], check_link, 32, FTW_PHYS);
    printf(broken ? "%d broken links.\n" : "Every link points to something that's here.\n", broken);
}

/* ------------------------------------------------------------------------------------------
 * main: pick the command.
 * ------------------------------------------------------------------------------------------ */
int main(int argc, char **argv)
{
    if (argc >= 3 && !strcmp(argv[1], "build")) {
        /* With TRICK_KEEP_GOING set, each name is built in a copy of this program (fork): if one fails, the copy
           stops, and the rest are still built. At the end, the ones that failed are listed. */
        if (!getenv("TRICK_KEEP_GOING")) { for (int i = 2; i < argc; i++) build(argv[i]); return 0; }
        int bad = 0;
        for (int i = 2; i < argc; i++) {
            fflush(stdout);
            pid_t pid = fork();
            if (pid == 0) { build(argv[i]); exit(0); }
            int status = 1;
            waitpid(pid, &status, 0);
            if (status) { printf("FAILED: %s\n", argv[i]); bad++; }
        }
        return bad != 0;
    }
    if (argc == 3 && !strcmp(argv[1], "folder")) { puts(fingerprint(recipe(argv[2]))); return 0; }
    if (argc == 3 && !strcmp(argv[1], "list")) { read_list(argv[2]); for (int i = 0; i < wanted_count; i++) puts(wanted[i]->name); return 0; }
    if (argc == 4 && !strcmp(argv[1], "link")) { link_system(argv[2], argv[3]); return 0; }
    if (argc == 2 && !strcmp(argv[1], "map")) { map(); return broken != 0; }
    if (argc == 3 && !strcmp(argv[1], "sources")) { sources(argv[2]); return 0; }
    if (argc == 3 && !strcmp(argv[1], "source")) { source(argv[2]); return 0; }
    fprintf(stderr, "trick: Golem 5's store and builder\n"
        "  trick build NAME …      build recipes (and what they need) into the store\n"
        "  trick folder NAME       the store folder a recipe builds into\n"
        "  trick list FILE         every recipe a system list asks for, needs first\n"
        "  trick link FILE ROOT    make the system in ROOT from a system list\n"
        "  trick map               what's in the store, and any broken link\n"
        "  trick sources FILE      download every listed program's source into the store (GitHub does this)\n"
        "  trick source NAME|all   unpack a program's source from the pendrive, to /src/NAME\n");
    return 1;
}
