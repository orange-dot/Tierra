/* tierra-midi - play a Tierra run on a MIDI synthesizer (Phase 8, first
 * proposal)
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 *
 *   tierra-midi [-s SOCKET | -p PID] [-o CLIENT:PORT] [-c CHANNEL]
 *               [--profile patchlab|ma3] [--dry-run]
 *
 * Reads a running simulator through the observer interface (tierra si
 * --observe; docs/observer.md) and sends MIDI through an ALSA sequencer
 * port named "tierra-midi", connected to CLIENT:PORT if given (for
 * example tonewheel91's patchlab, started with -m). --dry-run prints the
 * events instead, one a line, and needs no sequencer. docs/sound.md
 * describes the mapping; it is a first proposal, meant to be changed by
 * ear. The bridge speaks MIDI only and links no tonewheel91 code.
 *
 * Once per poll of the simulator (every 100,000 instructions, at most ten
 * times a second here):
 *   host size H     the size class with the most cells
 *   note            one held note, 12 semitones per doubling of H around
 *                   C3 at H = 80, changed legato; velocity from fullness
 *   pitch bend      the fraction of a semitone left over
 *   pressure        activity: births and deaths since the last poll, per
 *                   cell
 *   mod wheel, M1   parasite share: cells smaller than 3/4 of H
 *   M2              diversity: size classes alive
 *   M3              fullness: cells times mean size over the soup size
 *   M4              activity, as pressure
 *   M5              takeover: jumps to 127 when the most common genotype
 *                   changes, then decays
 * M1-M5 are CC16-20 (patchlab's Mamut macros) or CC109-113 (MA3 hosted
 * renderer). Values are sent only when they change. On exit: all notes
 * off (CC123).
 */
#include "observer_proto.h"

#include <alsa/asoundlib.h>
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

static int fd = -1;
static uint32_t reqid;
static bool dry;
static snd_seq_t *seq;
static int port;
static int chan;
static int macro0 = 16;          /* CC of M1; 109 with --profile ma3 */
static volatile sig_atomic_t stop;

/* the latest population of each size class, from SIZEPOP frames */
static uint32_t *pop;
static uint32_t npop;

[[noreturn]] static void die(const char *msg)
{   fprintf(stderr, "tierra-midi: %s\n", msg);
    exit(1);
}

static void on_signal(int s)
{   (void)s;
    stop = 1;
}

/* ---- MIDI out ---- */

static void ev_send(snd_seq_event_t *ev)
{   snd_seq_ev_set_source(ev, port);
    snd_seq_ev_set_subs(ev);
    snd_seq_ev_set_direct(ev);
    snd_seq_event_output_direct(seq, ev);
}

static void note(int on, int n, int vel)
{   if (dry)
    {   printf("note%s %d %d\n", on ? "on" : "off", n, vel);
        return;
    }
    snd_seq_event_t ev;
    snd_seq_ev_clear(&ev);
    if (on)
        snd_seq_ev_set_noteon(&ev, chan, n, vel);
    else
        snd_seq_ev_set_noteoff(&ev, chan, n, 0);
    ev_send(&ev);
}

static int last_cc[128];

static void cc(int num, int val)
{   if (val < 0)
        val = 0;
    if (val > 127)
        val = 127;
    if (last_cc[num] == val + 1)
        return;
    last_cc[num] = val + 1;
    if (dry)
    {   printf("cc %d %d\n", num, val);
        return;
    }
    snd_seq_event_t ev;
    snd_seq_ev_clear(&ev);
    snd_seq_ev_set_controller(&ev, chan, num, val);
    ev_send(&ev);
}

static int last_bend = 1 << 20, last_press = -1;

static void bend(int v)
{   if (v == last_bend)
        return;
    last_bend = v;
    if (dry)
    {   printf("bend %d\n", v);
        return;
    }
    snd_seq_event_t ev;
    snd_seq_ev_clear(&ev);
    snd_seq_ev_set_pitchbend(&ev, chan, v);
    ev_send(&ev);
}

static void pressure(int v)
{   if (v == last_press)
        return;
    last_press = v;
    if (dry)
    {   printf("pressure %d\n", v);
        return;
    }
    snd_seq_event_t ev;
    snd_seq_ev_clear(&ev);
    snd_seq_ev_set_chanpress(&ev, chan, v);
    ev_send(&ev);
}

static void seq_open(const char *dest)
{   snd_seq_addr_t a;
    int err;

    if ((err = snd_seq_open(&seq, "default", SND_SEQ_OPEN_OUTPUT, 0)) < 0)
    {   fprintf(stderr, "tierra-midi: %s\n", snd_strerror(err));
        exit(1);
    }
    snd_seq_set_client_name(seq, "tierra-midi");
    if ((port = snd_seq_create_simple_port(seq, "tierra-midi",
        SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
        SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION)) < 0)
        die("cannot create a sequencer port");
    if (dest)
    {   if (snd_seq_parse_address(seq, &a, dest) < 0 ||
            snd_seq_connect_to(seq, port, a.client, a.port) < 0)
        {   fprintf(stderr, "tierra-midi: cannot connect to %s\n", dest);
            exit(1);
        }
    }
    printf("tierra-midi: sequencer port %d:%d%s%s\n", snd_seq_client_id(seq),
        port, dest ? " -> " : "", dest ? dest : "");
}

/* ---- the observer ---- */

static void sendreq(uint16_t type)
{   uint8_t m[OBS_HDRSIZE + 4];

    obs_header(m, type, 4);
    obs_put32(m + OBS_HDRSIZE, ++reqid);
    if (send(fd, m, sizeof m, MSG_NOSIGNAL) < 0)
        die("the simulator has gone");
}

static void findsocket(char *path, size_t n)
{   const char *rt = getenv("XDG_RUNTIME_DIR");
    char dir[256];
    struct dirent *e;
    DIR *d;
    int found = 0;

    if (!rt)
        die("XDG_RUNTIME_DIR is not set; use -s or -p");
    snprintf(dir, sizeof dir, "%s/tierra", rt);
    if (!(d = opendir(dir)))
        die("no simulator socket directory");
    while ((e = readdir(d)))
        if (strstr(e->d_name, ".sock"))
        {   int r = snprintf(path, n, "%s/%s", dir, e->d_name);

            if (r < 0 || (size_t)r >= n)
                die("socket path too long");
            found++;
        }
    closedir(d);
    if (found != 1)
        die(found ? "several simulators; use -s or -p" : "no simulator");
}

/* ---- the mapping ---- */

typedef struct
{   uint64_t inst;
    uint32_t ncells, avgsize, births, deaths, soupsize;
    char maxgen[8];
} Sample;

static int held = -1;            /* the note held now */
static double takeover;          /* M5, decays */
static uint32_t soupsize = 60000;

static void play(const Sample *s, const Sample *prev)
{   uint32_t i, host = 0, best = 0, total = 0, small = 0, alive = 0;
    double semis, act, full, para, div;
    int n, vel;

    for (i = 0; i < npop; i++)
    {   total += pop[i];
        if (pop[i])
            alive++;
        if (pop[i] > best)
        {   best = pop[i];
            host = i;
        }
    }
    if (!host)
        host = s->avgsize;      /* no genebank: the mean size */
    if (!host || !s->ncells)
    {   if (held >= 0)
            note(0, held, 0);
        held = -1;
        return;
    }
    for (i = 0; i < npop && i * 4 < host * 3; i++)
        small += pop[i];
    para = total ? (double)small / total : 0;
    div = fmin(alive / 60.0, 1.0);
    full = fmin((double)s->ncells * s->avgsize / (double)soupsize, 1.0);
    act = prev && s->ncells ? fmin((double)((s->births - prev->births) +
        (s->deaths - prev->deaths)) / (double)s->ncells * 4.0, 1.0) : 0;
    if (prev && strcmp(s->maxgen, prev->maxgen))
        takeover = 1.0;
    else
        takeover *= 0.85;

    /* the note: 12 semitones per doubling of the host size, C3 at 80 */
    semis = 12.0 * log2((double)host / 80.0);
    n = 48 + (int)lround(semis);
    n = n < 24 ? 24 : n > 96 ? 96 : n;
    vel = 40 + (int)lround(87.0 * full);
    if (n != held)
    {   note(1, n, vel);          /* legato: the new one first */
        if (held >= 0)
            note(0, held, 0);
        held = n;
    }
    bend((int)lround((semis - lround(semis)) * 8192.0 / 2.0));  /* +-2 */
    pressure((int)lround(127.0 * act));
    cc(1, (int)lround(127.0 * para));
    cc(macro0, (int)lround(127.0 * para));
    cc(macro0 + 1, (int)lround(127.0 * div));
    cc(macro0 + 2, (int)lround(127.0 * full));
    cc(macro0 + 3, (int)lround(127.0 * act));
    cc(macro0 + 4, (int)lround(127.0 * takeover));
    fflush(stdout);
}

static void sizepop(const uint8_t *f, uint32_t n)
{   uint32_t k, i;

    if (n < 4 || (k = obs_get32(f)) > (n - 4) / 8)
        return;
    for (i = 0; i < k; i++)
    {   uint32_t sz = obs_get32(f + 4 + 8 * i), p = obs_get32(f + 8 + 8 * i);

        if (sz >= 1u << 20)
            continue;
        if (sz >= npop)
        {   uint32_t *x = realloc(pop, (sz + 64) * sizeof *pop);

            if (!x)
                continue;
            memset(x + npop, 0, (sz + 64 - npop) * sizeof *pop);
            pop = x;
            npop = sz + 64;
        }
        pop[sz] = p;
    }
}

int main(int argc, char **argv)
{   char path[sizeof(((struct sockaddr_un *)0)->sun_path)] = "";
    const char *dest = nullptr;
    struct sockaddr_un sa = { .sun_family = AF_UNIX };
    static uint8_t m[OBS_MAXMSG];
    uint8_t *frame = nullptr;
    uint32_t fkind = 0, flen = 0, fid = 0;
    Sample s = { 0 }, prev = { 0 };
    bool have_prev = false;
    ssize_t r;
    int i;

    for (i = 1; i < argc; i++)
        if (!strcmp(argv[i], "-s") && i + 1 < argc)
            snprintf(path, sizeof path, "%s", argv[++i]);
        else if (!strcmp(argv[i], "-p") && i + 1 < argc)
            snprintf(path, sizeof path, "%s/tierra/%s.sock",
                getenv("XDG_RUNTIME_DIR") ? getenv("XDG_RUNTIME_DIR") : "",
                argv[++i]);
        else if (!strcmp(argv[i], "-o") && i + 1 < argc)
            dest = argv[++i];
        else if (!strcmp(argv[i], "-c") && i + 1 < argc)
            chan = (atoi(argv[++i]) - 1) & 15;
        else if (!strcmp(argv[i], "--profile") && i + 1 < argc)
        {   i++;
            if (!strcmp(argv[i], "ma3"))
                macro0 = 109;
            else if (strcmp(argv[i], "patchlab"))
                die("profile: patchlab or ma3");
        }
        else if (!strcmp(argv[i], "--dry-run"))
            dry = true;
        else
        {   fprintf(stderr, "usage: see the comment at the top of "
                "tierra/tierra-midi.c\n");
            return 2;
        }
    if (!path[0])
        findsocket(path, sizeof path);
    memcpy(sa.sun_path, path, strlen(path) + 1);
    if ((fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0)) < 0 ||
        connect(fd, (struct sockaddr *)&sa, sizeof sa))
        die("cannot connect to the simulator");
    if (!dry)
        seq_open(dest);
    {   /* no SA_RESTART: a signal ends the blocking recv at once, so the
         * notes are released even when the simulator is paused */
        struct sigaction sa = { .sa_handler = on_signal };

        sigemptyset(&sa.sa_mask);
        sigaction(SIGINT, &sa, nullptr);
        sigaction(SIGTERM, &sa, nullptr);
    }

    sendreq(OBS_SUB_SIZEPOP);
    sendreq(OBS_REQ_STATS);
    while (!stop && (r = recv(fd, m, sizeof m, 0)) > 0)
    {   uint16_t t = obs_check(m, (size_t)r);
        const uint8_t *p = m + OBS_HDRSIZE;
        uint32_t len = (uint32_t)r - OBS_HDRSIZE;

        if (t == OBS_HELLO && len >= 8)
            soupsize = obs_get32(p + 4);
        else if (t == OBS_FRAME_BEGIN && len >= 28)
        {   fid = obs_get32(p);
            fkind = obs_get32(p + 8);
            flen = obs_get32(p + 24);
            free(frame);
            frame = calloc(1, flen ? flen : 1);
        }
        else if (t == OBS_FRAME_CHUNK && len >= 8 && frame &&
            obs_get32(p) == fid && obs_get32(p + 4) + (len - 8) <= flen)
            memcpy(frame + obs_get32(p + 4), p + 8, len - 8);
        else if (t == OBS_FRAME_END && frame && obs_get32(p) == fid)
        {   if (fkind == OBS_FRAME_SIZEPOP)
                sizepop(frame, flen);
            else if (fkind == OBS_FRAME_STATS && flen >= 116)
            {   s.inst = obs_get64(frame);
                s.ncells = obs_get32(frame + 16);
                s.avgsize = obs_get32(frame + 48);
                s.births = obs_get32(frame + 76);
                s.deaths = obs_get32(frame + 80);
                snprintf(s.maxgen, sizeof s.maxgen, "%04u%.3s",
                    obs_get32(frame + 88) % 10000, (const char *)frame + 92);
                if (dry)
                    printf("# instexe %llu cells %u\n",
                        (unsigned long long)s.inst, s.ncells);
                play(&s, have_prev ? &prev : nullptr);
                prev = s;
                have_prev = true;
                struct timespec ts = { 0, 100000000L };  /* <= 10 a second */
                nanosleep(&ts, nullptr);
                sendreq(OBS_REQ_STATS);
            }
        }
    }
    if (held >= 0)
        note(0, held, 0);
    cc(123, 0);                  /* all notes off */
    if (seq)
        snd_seq_close(seq);
    free(frame);
    free(pop);
    return 0;
}
