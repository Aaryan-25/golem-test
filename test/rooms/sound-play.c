// sound-play.c: the player inside the test Linux (sound.sh): it talks to Linux's sound system itself, without any helper, so it can be one file. It switches the card on, and plays a row of numbers that looks like noise and never repeats: so one missing or doubled moment is seen at the other end (test/rooms/sound-hear.py has the same row). Then it tries to record.
// sound-play           row, and then recording          sound-play tone SECONDS PITCH    a tone, for ears
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sound/asound.h>
static unsigned number(unsigned i) { return (i * 40503u ^ (i >> 7) * 30011u ^ i >> 3) & 0xffff; }
static struct snd_mask *mask(struct snd_pcm_hw_params *p, int n) { return &p->masks[n - SNDRV_PCM_HW_PARAM_FIRST_MASK]; }
static void only(struct snd_pcm_hw_params *p, int n, unsigned v) { memset(mask(p, n), 0, sizeof(struct snd_mask)); mask(p, n)->bits[v / 32] = 1u << v % 32; }
static void exact(struct snd_pcm_hw_params *p, int n, unsigned v) { struct snd_interval *i = &p->intervals[n - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL]; memset(i, 0, sizeof *i); i->min = i->max = v; i->integer = 1; }
static int ready(const char *name, int how, unsigned period, unsigned many)
{
    int f = open(name, how); if (f < 0) { printf("no %s: %s\n", name, strerror(errno)); return -1; }
    fcntl(f, F_SETFL, how & ~O_NONBLOCK); struct snd_pcm_hw_params p; memset(&p, 0, sizeof p);
    for (int i = 0; i < 3; i++) memset(&p.masks[i], 255, sizeof p.masks[i]);
    for (int i = 0; i < 12; i++) { p.intervals[i].min = 0; p.intervals[i].max = ~0u; }
    p.rmask = ~0u; p.info = ~0u; only(&p, SNDRV_PCM_HW_PARAM_ACCESS, SNDRV_PCM_ACCESS_RW_INTERLEAVED); only(&p, SNDRV_PCM_HW_PARAM_FORMAT, SNDRV_PCM_FORMAT_S16_LE); only(&p, SNDRV_PCM_HW_PARAM_SUBFORMAT, SNDRV_PCM_SUBFORMAT_STD);
    exact(&p, SNDRV_PCM_HW_PARAM_SAMPLE_BITS, 16); exact(&p, SNDRV_PCM_HW_PARAM_FRAME_BITS, 32); exact(&p, SNDRV_PCM_HW_PARAM_CHANNELS, 2); exact(&p, SNDRV_PCM_HW_PARAM_RATE, 48000); exact(&p, SNDRV_PCM_HW_PARAM_PERIOD_SIZE, period); exact(&p, SNDRV_PCM_HW_PARAM_PERIODS, many);
    if (ioctl(f, SNDRV_PCM_IOCTL_HW_PARAMS, &p)) { printf("%s doesn't take 48000, 16 bits, 2 ears: %s\n", name, strerror(errno)); return -1; }
    struct snd_pcm_sw_params s; memset(&s, 0, sizeof s); s.tstamp_mode = SNDRV_PCM_TSTAMP_NONE; s.period_step = 1; s.avail_min = 1; s.start_threshold = period * (many - 1); s.stop_threshold = period * many; s.boundary = period * many; while (s.boundary * 2 <= 0x3fffffffffffffff) s.boundary *= 2;
    if (how == O_RDONLY) s.start_threshold = 1;
    if (ioctl(f, SNDRV_PCM_IOCTL_SW_PARAMS, &s) || ioctl(f, SNDRV_PCM_IOCTL_PREPARE)) { printf("%s isn't ready: %s\n", name, strerror(errno)); return -1; }
    return f;
}
static void loud(void)                                     // everything that plays: on, and as it is (never louder)
{
    int f = open("/dev/snd/controlC0", O_RDWR); if (f < 0) { puts("no controls"); return; }
    static struct snd_ctl_elem_id ids[256]; struct snd_ctl_elem_list l; memset(&l, 0, sizeof l); l.space = 256; l.pids = ids; ioctl(f, SNDRV_CTL_IOCTL_ELEM_LIST, &l); printf("controls:");
    for (unsigned i = 0; i < l.used; i++) {
        printf(" [%s]", ids[i].name); struct snd_ctl_elem_info n; memset(&n, 0, sizeof n); n.id = ids[i]; struct snd_ctl_elem_value v; memset(&v, 0, sizeof v); v.id = ids[i]; if (ioctl(f, SNDRV_CTL_IOCTL_ELEM_INFO, &n)) continue; int sw = strstr((char *)ids[i].name, "Playback Switch") != 0, vo = strstr((char *)ids[i].name, "Playback Volume") != 0; if (!sw && !vo) continue;
        long most = sw ? 1 : n.value.integer.max; if (vo && !strncmp((char *)ids[i].name, "PCM", 3)) most = 23;      // (31 is 12 decibels louder than it is, 23 is as it is)
        for (unsigned k = 0; k < n.count; k++) v.value.integer.value[k] = most; if (ioctl(f, SNDRV_CTL_IOCTL_ELEM_WRITE, &v) < 0) printf("(no)");
    }
    puts(""); close(f);
}
// (16 pieces of 1024 moments wait in front of the card: a third of a second. With 8 a slow rented computer came too late itself, and that looked like a fault of the card)
int main(int n, char **v)
{
    setvbuf(stdout, 0, _IONBF, 0); loud(); int f = ready("/dev/snd/pcmC0D0p", O_RDWR, 1024, 16); if (f < 0) return 1; int tone = n > 3; unsigned all = tone ? atoi(v[2]) * 48000 : 144000, gaps = 0; static short b[2048];
    for (unsigned i = 0; i < all;) {
        unsigned k = all - i < 1024 ? all - i : 1024; for (unsigned j = 0; j < k * 2; j++) b[j] = tone ? (short)(8000 * sin(6.283185307 * atoi(v[3]) * (i + j / 2) / 48000)) : (short)number(i * 2 + j);
        struct snd_xferi x = { 0, b, k }; if (ioctl(f, SNDRV_PCM_IOCTL_WRITEI_FRAMES, &x)) { if (errno == EPIPE) { gaps++; ioctl(f, SNDRV_PCM_IOCTL_PREPARE); continue; } printf("writing: %s\n", strerror(errno)); return 1; } i += x.result;
    }
    ioctl(f, SNDRV_PCM_IOCTL_DRAIN); printf("SOUND PLAYED: %u moments, %u times too late\n", all, gaps); close(f); if (tone) return 0;
    f = ready("/dev/snd/pcmC0D0c", O_RDONLY, 1024, 8); if (f < 0) { puts("RECORDING: there's nothing to record with"); return 0; }
    memset(b, 0, sizeof b); ioctl(f, SNDRV_PCM_IOCTL_START); struct pollfd q = { f, POLLIN, 0 }; int r = poll(&q, 1, 3000); printf("RECORDING: after three seconds %s\n", r ? "SOMETHING CAME" : "nothing came"); return 0;
}
