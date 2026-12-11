/* tierra-observe - headless client of the observer interface (Phase 4)
 *
 *   tierra-observe [-s SOCKET | -p PID] MODE [options]
 *
 * Modes:
 *   --dump            print every message received, one summary line each
 *   --record FILE     write every packet received to FILE, unchanged (the
 *                     replay recording format: packets back to back, each
 *                     with its own header); also asks once for the genome
 *                     of every genotype and parent it sees, so that a
 *                     replay can show them
 *   --stall           request snapshots and never read anything (gate G5)
 *   --cmd pause|resume|save|quit|step N
 *                     send one command, print the reply, exit (quit: the
 *                     simulator saves and stops)
 *   --set "Name = value"   change a soup_in variable while running
 *   --get Name        print a soup_in variable
 *   --genome SIZE LABEL
 *                     print the genome of a genotype, one mnemonic a line
 * Options for --dump, --record and --stall:
 *   -w LIST           what to request each round, from soupmap, cells,
 *                     genotypes, stats (default: these four), world and
 *                     emap (world W and ecology E), agora (a multi-soup
 *                     run's agora), soup (the opcodes of the whole
 *                     soup); sizepop and events
 *                     also subscribe to the size-population and ecology
 *                     event frames that the simulator sends at each poll
 *   -n ROUNDS         stop after ROUNDS rounds (default: until the run ends)
 *   -i MS             wait MS milliseconds between rounds (default 0)
 *
 * --dump and --record request the next round when the last one has been
 * received, so they read as fast as the simulator answers. Without -s or
 * -p, the only socket in $XDG_RUNTIME_DIR/tierra/ is used.
 * See docs/observer.md.
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */
#include "observer_proto.h"

#include <dirent.h>
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

static int fd = -1;
static uint32_t reqid;
static uint64_t *asked;          /* genomes requested, as genome keys */
static size_t nasked, capasked;
static char **mnem;              /* mnemonics from OBS_HELLO */
static uint32_t nmnem;

[[noreturn]] static void die(const char *msg)
{   fprintf(stderr, "tierra-observe: %s\n", msg);
    exit(1);
}

static bool stall;               /* --stall: never wait for the socket */

/* send a request: true when it was sent; false when the simulator has
 * gone (the run ended) or, with --stall, the socket is full */
static bool sendreq(uint16_t type, const uint8_t *extra, uint32_t n)
{   uint8_t m[OBS_HDRSIZE + 4 + 128];

    if (n > 128)
        die("request too long");

    obs_header(m, type, 4 + n);
    obs_put32(m + OBS_HDRSIZE, ++reqid);
    if (n)
        memcpy(m + OBS_HDRSIZE + 4, extra, n);
    if (send(fd, m, OBS_HDRSIZE + 4 + n,
        MSG_NOSIGNAL | (stall ? MSG_DONTWAIT : 0)) < 0)
    {   if (errno == EPIPE || errno == ECONNRESET)
            return false;
        if (stall && (errno == EAGAIN || errno == EWOULDBLOCK))
            return true;             /* never read: keep asking */
        die("send failed");
    }
    return true;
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

/* receive one packet into m; its type, or 0 at the end of the stream */
static uint16_t recvmsg1(uint8_t *m, size_t *n)
{   ssize_t r = recv(fd, m, OBS_MAXMSG, 0);
    uint16_t t;

    if (r <= 0)
        return 0;
    if (!(t = obs_check(m, (size_t)r)))
        die("malformed message from the simulator");
    *n = (size_t)r;
    return t;
}

static void hello(const uint8_t *p, size_t n, bool print)
{   uint32_t i, off = 24;

    if (n < 24)
        die("short hello");
    nmnem = obs_get32(p + 20);
    mnem = calloc(nmnem, sizeof *mnem);
    for (i = 0; i < nmnem && off + 2 <= n; i++)
    {   uint16_t l = obs_get16(p + off);

        mnem[i] = strndup((const char *)p + off + 2, l);
        off += 2u + l;
    }
    if (print)
        printf("hello pid %u soup %u state %s instexe %llu insts %u\n",
            obs_get32(p), obs_get32(p + 4),
            obs_get32(p + 8) == OBS_PAUSED ? "paused" : "running",
            (unsigned long long)obs_get64(p + 12), nmnem);
}

static const char *kindname(uint32_t k)
{   static const char *names[] = { "?", "soupmap", "cells", "genotypes",
        "stats", "genome", "sizepop", "migration", "births", "exp",
        "world", "emap", "events", "?", "soup", "agora" };

    return k < sizeof names / sizeof names[0] ? names[k] : "?";
}

static void label3(char out[4], const uint8_t *p)
{   memcpy(out, p, 3);
    out[3] = 0;
}

/* one line about a completed frame payload */
static void summary(uint32_t kind, const uint8_t *f, uint32_t n)
{   char l[4];
    double d;
    uint64_t v;

    switch (kind)
    {   case OBS_FRAME_SOUPMAP:
        {   uint32_t ng = obs_get32(f), ns, used = 0, dau = 0, i;
            const uint8_t *s = f + 4 + 8 * ng;

            ns = obs_get32(s);
            for (i = 0; i < ns; i++)
            {   uint32_t e = obs_get32(s + 4 + 4 * i);
                used += e != 0;
                dau += (e & OBS_MAP_DAUGHTER) != 0;
            }
            printf("  genotypes %u slots %u used %u daughter %u\n",
                ng, ns, used, dau);
            break;
        }
        case OBS_FRAME_CELLS:
            printf("  cells %u\n", obs_get32(f));
            break;
        case OBS_FRAME_GENOTYPES:
        {   uint32_t ng = obs_get32(f), i, best = 0, bi = 0;

            for (i = 0; i < ng; i++)        /* 36 bytes a genotype */
                if (obs_get32(f + 4 + 36 * i + 8) > best)
                {   best = obs_get32(f + 4 + 36 * i + 8);
                    bi = i;
                }
            if (ng)
            {   label3(l, f + 4 + 36 * bi + 4);
                printf("  genotypes %u most common %04u%s pop %u\n", ng,
                    obs_get32(f + 4 + 36 * bi), l, best);
            }
            else
                printf("  genotypes 0\n");
            break;
        }
        case OBS_FRAME_STATS:
            v = obs_get64(f + 8);
            memcpy(&d, &v, sizeof d);
            label3(l, f + 92);
            printf("  instexe %llu generation %.0f cells %u genotypes %u "
                "sizes %u births %u deaths %u maxgenpop %u (%04u%s)\n",
                (unsigned long long)obs_get64(f), d, obs_get32(f + 16),
                obs_get32(f + 20), obs_get32(f + 24), obs_get32(f + 76),
                obs_get32(f + 80), obs_get32(f + 84), obs_get32(f + 88), l);
            break;
        case OBS_FRAME_WORLD:
            if (n >= 112 && obs_get32(f))
                printf("  world phase %llu rewarded 0x%03x cells %u "
                    "colonies %u members %u artifacts %u\n",
                    (unsigned long long)obs_get64(f + 8), obs_get32(f + 36),
                    obs_get32(f + 40), obs_get32(f + 80), obs_get32(f + 84),
                    obs_get32(f + 88));
            else
                printf("  world off\n");
            break;
        case OBS_FRAME_EMAP:
            if (n >= 8 && obs_get32(f))
                printf("  emap cells %u\n", obs_get32(f + 4));
            else
                printf("  world off\n");
            break;
        case OBS_FRAME_AGORA:
            if (n >= 68 && obs_get32(f))
            {   uint32_t ns = obs_get32(f + 28);

                printf("  agora size %u soup %u barrier %u entries %u "
                    "promoted %u evicted %u\n", obs_get32(f + 4),
                    obs_get32(f + 32), obs_get32(f + 36),
                    ns <= 16 && n >= 72 + 16 * ns ?
                    obs_get32(f + 68 + 16 * ns) : 0, obs_get32(f + 44),
                    obs_get32(f + 60));
            }
            else
                printf("  agora off\n");
            break;
        case OBS_FRAME_SOUP:
            if (n >= 8)
                printf("  soup at %u instructions %u\n", obs_get32(f),
                    obs_get32(f + 4));
            break;
        case OBS_FRAME_EVENTS:
            if (n >= 8)
                printf("  events %u dropped %u\n", obs_get32(f + 4),
                    obs_get32(f));
            break;
        case OBS_FRAME_SIZEPOP:
        {   uint32_t k = obs_get32(f), i;

            printf("  sizes changed %u:", k);
            for (i = 0; i < k && i < 12; i++)
                printf(" %u=%u", obs_get32(f + 4 + 8 * i),
                    obs_get32(f + 8 + 8 * i));
            printf("%s\n", k > 12 ? " ..." : "");
            break;
        }
        case OBS_FRAME_GENOME:
        {   uint32_t sz = obs_get32(f + 8), i;

            label3(l, f + 4);
            printf("  genome %04u%s, %u instructions\n", obs_get32(f), l, sz);
            for (i = 0; i < sz; i++)
            {   uint8_t op = f[12 + i];
                printf("%s\n", op < nmnem ? mnem[op] : "?");
            }
            break;
        }
    }
}

static uint32_t parsewhat(const char *s)
{   uint32_t w = 0;

    if (strstr(s, "soupmap"))
        w |= 1u << OBS_REQ_SOUPMAP;
    if (strstr(s, "cells"))
        w |= 1u << OBS_REQ_CELLS;
    if (strstr(s, "genotypes"))
        w |= 1u << OBS_REQ_GENOTYPES;
    if (strstr(s, "stats"))
        w |= 1u << OBS_REQ_STATS;
    if (strstr(s, "sizepop"))
        w |= 1u << OBS_SUB_SIZEPOP;
    if (strstr(s, "world"))
        w |= 1u << OBS_REQ_WORLD;
    if (strstr(s, "emap"))
        w |= 1u << OBS_REQ_EMAP;
    if (strstr(s, "agora"))
        w |= 1u << OBS_REQ_AGORA;
    for (const char *q = s; (q = strstr(q, "soup")); q += 4)
        if (strncmp(q, "soupmap", 7))    /* "soup", not "soupmap" */
        {   w |= 1u << OBS_REQ_SOUP;
            break;
        }
    if (strstr(s, "events"))
        w |= 1u << OBS_SUB_EVENTS;
    return w;
}

/* request one round; the number of frames asked for, 0 if the simulator
 * has gone */
static uint32_t round1(uint32_t what)
{   static const uint16_t req[] = { OBS_REQ_SOUPMAP, OBS_REQ_CELLS,
        OBS_REQ_GENOTYPES, OBS_REQ_STATS, OBS_REQ_WORLD, OBS_REQ_EMAP,
        OBS_REQ_AGORA };
    uint32_t n = 0;
    size_t k;

    for (k = 0; k < sizeof req / sizeof req[0]; k++)
        if (what & (1u << req[k]))
        {   if (!sendreq(req[k], nullptr, 0))
                return 0;
            n++;
        }
    if (what & (1u << OBS_REQ_SOUP))
    {   uint8_t x[8];

        obs_put32(x, 0);
        obs_put32(x + 4, UINT32_MAX);    /* the whole soup */
        if (!sendreq(OBS_REQ_SOUP, x, 8))
            return 0;
        n++;
    }
    return n;
}

/* ask for the genome of (size, label) unless asked before; 1 if asked now */
static uint32_t ask_genome(uint32_t size, const uint8_t *label)
{   uint64_t k = ((uint64_t)size << 24) | ((uint64_t)label[0] << 16) |
        ((uint64_t)label[1] << 8) | label[2];
    uint8_t x[8] = { 0 };
    size_t i;

    if (!size || label[0] == '-')
        return 0;
    for (i = 0; i < nasked; i++)
        if (asked[i] == k)
            return 0;
    if (nasked == capasked)
    {   uint64_t *a = realloc(asked, (capasked ? capasked * 2 : 256) *
            sizeof *asked);
        if (!a)
            return 0;
        asked = a;
        capasked = capasked ? capasked * 2 : 256;
    }
    asked[nasked++] = k;
    obs_put32(x, size);
    memcpy(x + 4, label, 3);
    return sendreq(OBS_REQ_GENOME, x, 8) ? 1 : 0;
}

/* the genomes of new genotypes and parents in a genotype table, at most
 * 32 a time: the rest are asked with a later table */
static uint32_t ask_genomes(const uint8_t *f, uint32_t n)
{   uint32_t ng, i, k = 0;

    if (n < 4 || (ng = obs_get32(f)) > (n - 4) / 36)
        return 0;
    for (i = 0; i < ng && k < 32; i++)
    {   const uint8_t *g = f + 4 + 36 * i;
        k += ask_genome(obs_get32(g), g + 4);
        k += ask_genome(obs_get32(g + 24), g + 28);
    }
    return k;
}

static void sleepms(long ms)
{   struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };

    if (ms > 0)
        nanosleep(&ts, nullptr);
}

int main(int argc, char **argv)
{   char path[sizeof(((struct sockaddr_un *)0)->sun_path)] = "";
    const char *mode = nullptr, *recfile = nullptr, *cmd = nullptr;
    const char *gsize = nullptr, *glabel = nullptr;
    uint32_t what = parsewhat("soupmap cells genotypes stats");
    long rounds = -1, interval = 0, stepn = 0;
    struct sockaddr_un sa = { .sun_family = AF_UNIX };
    static uint8_t m[OBS_MAXMSG];
    uint8_t *frame = nullptr;
    uint32_t fkind = 0, flen = 0, pending = 0, freq = 0;
    FILE *rec = nullptr;
    size_t n;
    uint16_t t;
    int i;

    for (i = 1; i < argc; i++)
    {   if (!strcmp(argv[i], "-s") && i + 1 < argc)
            snprintf(path, sizeof path, "%s", argv[++i]);
        else if (!strcmp(argv[i], "-p") && i + 1 < argc)
            snprintf(path, sizeof path, "%s/tierra/%s.sock",
                getenv("XDG_RUNTIME_DIR") ? getenv("XDG_RUNTIME_DIR") : "",
                argv[++i]);
        else if (!strcmp(argv[i], "-w") && i + 1 < argc)
            what = parsewhat(argv[++i]);
        else if (!strcmp(argv[i], "-n") && i + 1 < argc)
            rounds = atol(argv[++i]);
        else if (!strcmp(argv[i], "-i") && i + 1 < argc)
            interval = atol(argv[++i]);
        else if (!strcmp(argv[i], "--dump") || !strcmp(argv[i], "--stall"))
        {   mode = argv[i] + 2;
            stall = !strcmp(mode, "stall");
        }
        else if (!strcmp(argv[i], "--record") && i + 1 < argc)
        {   mode = "record";
            recfile = argv[++i];
        }
        else if (!strcmp(argv[i], "--cmd") && i + 1 < argc)
        {   mode = "cmd";
            cmd = argv[++i];
            if (!strcmp(cmd, "step"))
            {   if (i + 1 >= argc)
                    die("step needs a count");
                stepn = atol(argv[++i]);
            }
        }
        else if ((!strcmp(argv[i], "--set") || !strcmp(argv[i], "--get")) &&
            i + 1 < argc)
        {   mode = argv[i] + 2;
            cmd = argv[++i];
        }
        else if (!strcmp(argv[i], "--genome") && i + 2 < argc)
        {   mode = "genome";
            gsize = argv[++i];
            glabel = argv[++i];
        }
        else
        {   fprintf(stderr, "usage: see the comment at the top of "
                "tierra/tierra-observe.c\n");
            return 2;
        }
    }
    if (!mode)
        die("no mode: --dump, --record, --stall, --cmd, --set, --get or "
            "--genome");
    if (!path[0])
        findsocket(path, sizeof path);
    memcpy(sa.sun_path, path, strlen(path) + 1);
    if ((fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0)) < 0 ||
        connect(fd, (struct sockaddr *)&sa, sizeof sa))
        die("cannot connect to the simulator");
    if (recfile && !(rec = fopen(recfile, "wb")))
        die("cannot open the recording file");

    if (!strcmp(mode, "stall"))
    {   /* ask, never read: the simulator must drop frames, not wait */
        for (long r = 0; rounds < 0 || r < rounds; r++)
        {   if (!round1(what))
                break;
            sleepms(interval > 0 ? interval : 10);
        }
        return 0;
    }
    if ((t = recvmsg1(m, &n)) != OBS_HELLO)
        die("no hello from the simulator");
    if (rec)
        fwrite(m, 1, n, rec);
    hello(m + OBS_HDRSIZE, n - OBS_HDRSIZE, !strcmp(mode, "dump"));

    if (!strcmp(mode, "set") || !strcmp(mode, "get"))
    {   uint8_t x[130];
        size_t sl = strlen(cmd);

        if (sl > 120)
            die("too long");
        obs_put16(x, (uint16_t)sl);
        memcpy(x + 2, cmd, sl);
        if (!sendreq(!strcmp(mode, "set") ? OBS_CMD_SET : OBS_REQ_VAR, x,
            (uint32_t)(2 + sl)))
            die("the simulator has gone");
        while ((t = recvmsg1(m, &n)))
        {   const uint8_t *p = m + OBS_HDRSIZE;

            if (t == OBS_ACK)
            {   printf("ack: set %s\n", cmd);
                return 0;
            }
            if (t == OBS_VALUE)
            {   uint16_t l1 = obs_get16(p + 4), l2 = obs_get16(p + 6 + l1);

                printf("%.*s = %.*s\n", (int)l1, (const char *)p + 6,
                    (int)l2, (const char *)p + 8 + l1);
                return 0;
            }
            if (t == OBS_ERROR)
            {   printf("error %u: %.*s\n", obs_get32(p + 4),
                    (int)obs_get16(p + 8), (const char *)p + 10);
                return 1;
            }
        }
        die("no reply");
    }
    if (!strcmp(mode, "cmd"))
    {   uint8_t x[8];
        uint16_t ct = !strcmp(cmd, "pause") ? OBS_CMD_PAUSE :
            !strcmp(cmd, "resume") ? OBS_CMD_RESUME :
            !strcmp(cmd, "save") ? OBS_CMD_SAVE :
            !strcmp(cmd, "quit") ? OBS_CMD_QUIT :
            !strcmp(cmd, "step") ? OBS_CMD_STEP : 0;

        if (!ct)
            die("unknown command");
        obs_put64(x, (uint64_t)stepn);
        if (!sendreq(ct, x, ct == OBS_CMD_STEP ? 8 : 0))
            die("the simulator has gone");
        while ((t = recvmsg1(m, &n)))
            if (t == OBS_ACK)
            {   printf("ack %s at %llu\n",
                    obs_get32(m + OBS_HDRSIZE + 4) == OBS_PAUSED ?
                    "paused" : "running",
                    (unsigned long long)obs_get64(m + OBS_HDRSIZE + 8));
                return 0;
            }
            else if (t == OBS_ERROR)
                die("the simulator refused the command");
        die("no reply");
    }
    if (!strcmp(mode, "genome"))
    {   uint8_t x[8] = { 0 };

        obs_put32(x, (uint32_t)atol(gsize));
        memcpy(x + 4, glabel, strlen(glabel) < 3 ? strlen(glabel) : 3);
        if (!sendreq(OBS_REQ_GENOME, x, 8))
            die("the simulator has gone");
        what = 0;
        pending = 1;
    }
    else
    {   if (what & (1u << OBS_SUB_SIZEPOP))
            sendreq(OBS_SUB_SIZEPOP, nullptr, 0);
        if (what & (1u << OBS_SUB_EVENTS))
            sendreq(OBS_SUB_EVENTS, nullptr, 0);
        what &= ~((1u << OBS_SUB_SIZEPOP) | (1u << OBS_SUB_EVENTS));
        pending = round1(what);
    }

    while ((t = recvmsg1(m, &n)))
    {   const uint8_t *p = m + OBS_HDRSIZE;

        if (rec)
            fwrite(m, 1, n, rec);
        switch (t)
        {   case OBS_FRAME_BEGIN:
                fkind = obs_get32(p + 8);
                freq = obs_get32(p + 4);     /* 0: not asked for */
                flen = obs_get32(p + 24);
                /* dropped frames were answers too; this one, if asked
                 * for, is one more */
                {   uint32_t d = obs_get32(p + 20);

                    while (d-- && pending > (freq ? 1u : 0u))
                        pending--;
                    if (!freq && !pending && what)
                    {   if (--rounds == 0)
                            goto done;
                        sleepms(interval);
                        pending = round1(what);
                    }
                }
                free(frame);
                frame = malloc(flen ? flen : 1);
                if (!rec)
                    printf("frame %u %s instexe %llu dropped %u bytes %u\n",
                        obs_get32(p), kindname(fkind),
                        (unsigned long long)obs_get64(p + 12),
                        obs_get32(p + 20), flen);
                break;
            case OBS_FRAME_CHUNK:
            {   uint32_t off = obs_get32(p + 4), len = (uint32_t)n -
                    OBS_HDRSIZE - 8;

                if (frame && off + len <= flen)
                    memcpy(frame + off, p + 8, len);
                break;
            }
            case OBS_FRAME_END:
                if (!rec && frame)
                    summary(fkind, frame, flen);
                if (rec && frame && fkind == OBS_FRAME_GENOTYPES)
                    pending += ask_genomes(frame, flen);
                if (freq && pending && --pending == 0)
                {   if (!what || --rounds == 0)
                        goto done;
                    sleepms(interval);
                    pending = round1(what);
                }
                break;
            case OBS_ERROR:
                printf("error %u: %.*s\n", obs_get32(p + 4),
                    (int)obs_get16(p + 8), (const char *)p + 10);
                if (pending && --pending == 0)
                {   if (!what || --rounds == 0)
                        goto done;
                    pending = round1(what);
                }
                break;
            default:
                break;
        }
        fflush(stdout);
    }
done:
    if (rec)
        fclose(rec);
    free(frame);
    return 0;
}
