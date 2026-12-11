/* tierra-multi - run several soups on one machine (Phase 7, model 7a)
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 *
 *   tierra-multi [-t TIERRA] CONFIG
 *
 * CONFIG, one statement a line, # starts a comment:
 *   seed N              run seed (each soup mixes in its index)
 *   epochs N            epochs in the run
 *   budget N            default instructions per epoch (10000)
 *   migrate N           default: 1 in N daughters emigrates (0: never)
 *   topology ring|full|list
 *   link A B            with "list": soup A sends to soup B
 *   netdivide           divide takes a node address, as in V6.02's network
 *                       version (model 7b; for network ancestors)
 *   observe             every soup gets an observer socket
 *   agora size=N [entries=N] [promote=N] [halflife=N] [floor=N] [sham]
 *                       the agora (docs/agora-sketch.md): the last N
 *                       slots of every soup hold the code the soups
 *                       share; defaults entries 128, promote 10,
 *                       halflife 50 epochs, floor N / (4 x soups)
 *   agora-seed NAME     a genotype of each soup's genebank enters the
 *                       agora at the start (for tests; up to 8 lines)
 *   tournament every=N [top=K] [copies=C] [sham]
 *                       the tournament (docs/tournament-sketch.md): every
 *                       N epochs the soup with the lowest score is
 *                       reseeded from the K most numerous genotypes of
 *                       the one with the highest, C cells of each
 *                       (defaults 8 and 4); sham: all but the reseed.
 *                       Needs the agora and two soups or more
 *   soup DIR [budget=N] [migrate=N] [cpu=N] [offset=N] [observe]
 *            [netdivide]
 * Soups are numbered from 0 in the order of their "soup" lines. DIR is
 * relative to the CONFIG file and holds the soup's si file and genebank,
 * as for a single tierra; its output goes to DIR/run.out. "observe" adds
 * --observe=DIR/observe.sock. cpu=N pins the soup to that CPU: only for
 * throughput, the results do not depend on it (gate G7). offset=N sets
 * the soup's WorldOffset (world W's phase shift, in work units) in place
 * of the value in its si file; a soup without world W ignores it.
 *
 * tierra-multi writes soups.list next to CONFIG: one line per soup, index,
 * directory and observer socket (or "-"), for tierra-gui --multi. It
 * creates the shared memory (multisoup.h), starts one tierra
 * per soup with --soup=I --shm=NAME, waits for all of them, and reports
 * each soup's exit status and migrants. If one soup ends early, the others
 * would wait at the barrier for ever: they are stopped and the run fails.
 * TIERRA defaults to the tierra next to this program.
 */
#define _GNU_SOURCE              /* sched_setaffinity, CPU_SET */
#include "multisoup.h"

#include <errno.h>
#include <fcntl.h>
#include <libgen.h>
#include <limits.h>
#include <sched.h>
#include <stddef.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct
{   char dir[PATH_MAX];
    int cpu;
    bool observe;
    pid_t pid;
    int status;
    bool ended;
} Soup;

static Soup soup[MS_MAXSOUPS];
static unsigned nsoups;

[[noreturn]] static void die(const char *fmt, const char *arg)
{   fprintf(stderr, "tierra-multi: ");
    fprintf(stderr, fmt, arg);
    fputc('\n', stderr);
    exit(2);
}

/* SIGTERM, SIGINT, SIGHUP: the soups are stopped too, not left running */
static volatile sig_atomic_t stopsig;

static void on_stop_signal(int s)
{   stopsig = s;
}

int main(int argc, char **argv)
{   char tierra[PATH_MAX] = "", line[1024], base[PATH_MAX], name[64];
    unsigned budget = 10000, migrate = 0, epochs = 0, seed = 1, i, j;
    unsigned lineno = 0, running;
    unsigned budgets[MS_MAXSOUPS], migrates[MS_MAXSOUPS];
    int setb[MS_MAXSOUPS] = { 0 }, setm[MS_MAXSOUPS] = { 0 };
    int64_t woffsets[MS_MAXSOUPS] = { 0 };
    int setw[MS_MAXSOUPS] = { 0 };
    char topology[16] = "ring";
    bool netdiv = false, netdivs[MS_MAXSOUPS] = { false }, observe = false;
    MsAgora agora = { .entries = 128, .promote = 10, .halflife = 50 };
    MsTourney tourney = { .top = 8, .copies = 4 };
    bool tset = false;
    uint8_t links[MS_MAXSOUPS][MS_MAXSOUPS] = { { 0 } };
    pthread_barrierattr_t ba;
    const char *config;
    MsShm *shm;
    FILE *f;
    int fd, opt, fail = 0;

    while ((opt = getopt(argc, argv, "t:")) != -1)
        if (opt == 't')
            snprintf(tierra, sizeof tierra, "%s", optarg);
        else
            return 2;
    if (optind + 1 != argc)
    {   fprintf(stderr, "usage: tierra-multi [-t TIERRA] CONFIG "
            "(see tierra/tierra-multi.c)\n");
        return 2;
    }
    config = argv[optind];
    if (tierra[0])
    {   char abs[PATH_MAX];     /* the soups run in their own directories */

        if (!realpath(tierra, abs))
            die("cannot find %s", tierra);
        snprintf(tierra, sizeof tierra, "%s", abs);
    }
    if (!tierra[0])
    {   char self[PATH_MAX];
        ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);

        if (n <= 0)
            die("cannot find tierra; use -t%s", "");
        self[n] = 0;
        snprintf(tierra, sizeof tierra, "%s/tierra", dirname(self));
    }
    {   char full[PATH_MAX];

        if (!realpath(config, full))
            die("cannot read %s", config);
        snprintf(base, sizeof base, "%s", dirname(full));
    }

    if (!(f = fopen(config, "r")))
        die("cannot read %s", config);
    while (fgets(line, sizeof line, f))
    {   char *s = line, *w, *save;
        unsigned a, b;

        lineno++;
        if ((w = strchr(s, '#')))
            *w = 0;
        if (!(w = strtok_r(s, " \t\r\n", &save)))
            continue;
        if (!strcmp(w, "seed") && (w = strtok_r(nullptr, " \t\r\n", &save)))
            seed = (unsigned)strtoul(w, nullptr, 10);
        else if (!strcmp(w, "epochs") &&
            (w = strtok_r(nullptr, " \t\r\n", &save)))
            epochs = (unsigned)strtoul(w, nullptr, 10);
        else if (!strcmp(w, "budget") &&
            (w = strtok_r(nullptr, " \t\r\n", &save)))
            budget = (unsigned)strtoul(w, nullptr, 10);
        else if (!strcmp(w, "migrate") &&
            (w = strtok_r(nullptr, " \t\r\n", &save)))
            migrate = (unsigned)strtoul(w, nullptr, 10);
        else if (!strcmp(w, "netdivide"))
            netdiv = true;
        else if (!strcmp(w, "observe"))
            observe = true;
        else if (!strcmp(w, "agora"))
        {   while ((w = strtok_r(nullptr, " \t\r\n", &save)))
                if (sscanf(w, "size=%u", &a) == 1)
                    agora.size = a;
                else if (sscanf(w, "entries=%u", &a) == 1)
                    agora.entries = a;
                else if (sscanf(w, "promote=%u", &a) == 1)
                    agora.promote = a;
                else if (sscanf(w, "halflife=%u", &a) == 1)
                    agora.halflife = a;
                else if (sscanf(w, "floor=%u", &a) == 1)
                    agora.floor = a;
                else if (!strcmp(w, "sham"))
                    agora.sham = 1;
                else
                    die("unknown agora option %s", w);
            if (!agora.size || !agora.entries || !agora.promote ||
                !agora.halflife)
                die("the agora needs size, entries, promote and halflife "
                    "of at least 1%s", "");
            if (agora.entries > MS_AGMAX)
                die("the agora holds at most 1024 entries%s", "");
        }
        else if (!strcmp(w, "tournament"))
        {   tset = true;
            while ((w = strtok_r(nullptr, " \t\r\n", &save)))
                if (sscanf(w, "every=%u", &a) == 1)
                    tourney.every = a;
                else if (sscanf(w, "top=%u", &a) == 1)
                    tourney.top = a;
                else if (sscanf(w, "copies=%u", &a) == 1)
                    tourney.copies = a;
                else if (!strcmp(w, "sham"))
                    tourney.sham = 1;
                else
                    die("unknown tournament option %s", w);
            if (!tourney.every || !tourney.top || !tourney.copies ||
                tourney.top > 256 || tourney.copies > 256)
                die("the tournament needs every of at least 1, top and "
                    "copies in 1..256%s", "");
        }
        else if (!strcmp(w, "agora-seed") &&
            (w = strtok_r(nullptr, " \t\r\n", &save)))
        {   if (agora.nseed == MS_AGSEEDS)
                die("at most 8 agora-seed lines%s", "");
            if (strlen(w) >= sizeof agora.seed[0])
                die("genotype name too long: %s", w);
            snprintf(agora.seed[agora.nseed++], sizeof agora.seed[0], "%s",
                w);
        }
        else if (!strcmp(w, "topology") &&
            (w = strtok_r(nullptr, " \t\r\n", &save)))
            snprintf(topology, sizeof topology, "%s", w);
        else if (!strcmp(w, "link") &&
            (w = strtok_r(nullptr, " \t\r\n", &save)) &&
            sscanf(w, "%u", &a) == 1 &&
            (w = strtok_r(nullptr, " \t\r\n", &save)) &&
            sscanf(w, "%u", &b) == 1 && a < MS_MAXSOUPS && b < MS_MAXSOUPS)
            links[a][b] = 1;
        else if (!strcmp(w, "soup") &&
            (w = strtok_r(nullptr, " \t\r\n", &save)))
        {   Soup *x;

            if (nsoups == MS_MAXSOUPS)
                die("at most 16 soups%s", "");
            x = &soup[nsoups];
            if (w[0] == '/')
                snprintf(x->dir, sizeof x->dir, "%s", w);
            else if ((size_t)snprintf(x->dir, sizeof x->dir, "%s/%s", base,
                w) >= sizeof x->dir)
                die("path too long: %s", w);
            x->cpu = -1;
            while ((w = strtok_r(nullptr, " \t\r\n", &save)))
                if (sscanf(w, "budget=%u", &a) == 1)
                {   budgets[nsoups] = a;
                    setb[nsoups] = 1;
                }
                else if (sscanf(w, "migrate=%u", &a) == 1)
                {   migrates[nsoups] = a;
                    setm[nsoups] = 1;
                }
                else if (sscanf(w, "cpu=%u", &a) == 1)
                    x->cpu = (int)a;
                else if (!strncmp(w, "offset=", 7))
                {   char *e;
                    long long o;

                    errno = 0;
                    o = strtoll(w + 7, &e, 10);
                    if (errno || e == w + 7 || *e || o < 0)
                        die("offset must be a whole number >= 0: %s", w);
                    woffsets[nsoups] = (int64_t)o;
                    setw[nsoups] = 1;
                }
                else if (!strcmp(w, "observe"))
                    x->observe = true;
                else if (!strcmp(w, "netdivide"))
                    netdivs[nsoups] = true;
                else
                    die("unknown soup option %s", w);
            nsoups++;
        }
        else
        {   fprintf(stderr, "tierra-multi: %s:%u: cannot read this line\n",
                config, lineno);
            return 2;
        }
    }
    fclose(f);
    if (!nsoups || !epochs)
        die("the configuration needs soups and epochs%s", "");

    /* the soup list, for tierra-gui --multi */
    {   char lp[PATH_MAX + 16];
        FILE *lf;

        if (observe)
            for (i = 0; i < nsoups; i++)
                soup[i].observe = true;
        snprintf(lp, sizeof lp, "%s/soups.list", base);
        if ((lf = fopen(lp, "w")))
        {   for (i = 0; i < nsoups; i++)
                fprintf(lf, "%u\t%s\t%s%s\n", i, soup[i].dir,
                    soup[i].observe ? soup[i].dir : "-",
                    soup[i].observe ? "/observe.sock" : "");
            fclose(lf);
        }
    }

    /* the shared memory */
    snprintf(name, sizeof name, "/tierra-multi-%d", (int)getpid());
    if ((fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600)) < 0 ||
        ftruncate(fd, sizeof(MsShm)))
        die("cannot create the shared memory %s", name);
    shm = mmap(nullptr, sizeof(MsShm), PROT_READ | PROT_WRITE, MAP_SHARED,
        fd, 0);
    close(fd);
    if (shm == MAP_FAILED)
    {   shm_unlink(name);
        die("cannot map %s", name);
    }
    memset(shm, 0, offsetof(MsShm, box));
    shm->nsoups = nsoups;
    shm->epochs = epochs;
    if (agora.nseed && !agora.size)
        die("agora-seed without an agora line%s", "");
    shm->agora = agora;
    if (tset && (!agora.size || nsoups < 2))
        die("the tournament needs the agora and two soups or more%s", "");
    shm->tourney = tourney;
    shm->seed = seed;
    for (i = 0; i < nsoups; i++)
    {   shm->budget[i] = setb[i] ? budgets[i] : budget;
        shm->migrate[i] = setm[i] ? migrates[i] : migrate;
        shm->netdivide[i] = netdiv || netdivs[i];
        shm->woffset[i] = woffsets[i];
        shm->setwoffset[i] = (uint8_t)setw[i];
        if (!shm->budget[i])
            shm->budget[i] = 1;
        for (j = 0; j < nsoups; j++)
            if (i != j)
            {   if (!strcmp(topology, "full"))
                    shm->link[i][j] = 1;
                else if (!strcmp(topology, "list"))
                    shm->link[i][j] = links[i][j];
                else            /* ring: to the next soup */
                    shm->link[i][j] = j == (i + 1) % nsoups;
            }
    }
    pthread_barrierattr_init(&ba);
    pthread_barrierattr_setpshared(&ba, PTHREAD_PROCESS_SHARED);
    if (pthread_barrier_init(&shm->barrier, &ba, nsoups))
    {   shm_unlink(name);
        die("cannot set up the barrier%s", "");
    }
    shm->magic = MS_MAGIC;

    /* the soups */
    for (i = 0; i < nsoups; i++)
    {   Soup *x = &soup[i];

        if ((x->pid = fork()) < 0)
            die("fork failed%s", "");
        if (!x->pid)
        {   char a1[32], a2[96], a3[PATH_MAX + 32], out[PATH_MAX + 16];
            int o;

            if (chdir(x->dir))
            {   perror(x->dir);
                _exit(2);
            }
            if (x->cpu >= 0)
            {   cpu_set_t cs;

                CPU_ZERO(&cs);
                CPU_SET(x->cpu, &cs);
                if (sched_setaffinity(0, sizeof cs, &cs))
                    perror("sched_setaffinity");
            }
            snprintf(out, sizeof out, "%s/run.out", x->dir);
            if ((o = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644)) >= 0)
            {   dup2(o, 1);
                dup2(o, 2);
                close(o);
            }
            if ((o = open("/dev/null", O_RDONLY)) >= 0)
            {   dup2(o, 0);
                close(o);
            }
            setenv("HOSTNAME", "localhost", 1);
            snprintf(a1, sizeof a1, "--soup=%u", i);
            snprintf(a2, sizeof a2, "--shm=%s", name);
            if ((size_t)snprintf(a3, sizeof a3, "--observe=%s/observe.sock",
                x->dir) >= sizeof a3)
                _exit(2);
            if (x->observe)
                execl(tierra, tierra, "si", a1, a2, a3, (char *)nullptr);
            else
                execl(tierra, tierra, "si", a1, a2, (char *)nullptr);
            perror(tierra);
            _exit(127);
        }
    }

    /* wait; one soup ending badly stops the run */
    {   struct sigaction sa = { 0 };

        sa.sa_handler = on_stop_signal;     /* no SA_RESTART: wait returns */
        sigemptyset(&sa.sa_mask);
        sigaction(SIGTERM, &sa, nullptr);
        sigaction(SIGINT, &sa, nullptr);
        sigaction(SIGHUP, &sa, nullptr);
    }
    for (running = nsoups; running; )
    {   int st;
        pid_t p = wait(&st);

        if (p < 0)
        {   if (errno == EINTR)
            {   if (stopsig)
                {   for (j = 0; j < nsoups; j++)
                        if (!soup[j].ended)
                            kill(soup[j].pid, SIGTERM);
                    stopsig = 0;
                }
                continue;
            }
            break;
        }
        for (i = 0; i < nsoups; i++)
            if (soup[i].pid == p && !soup[i].ended)
            {   soup[i].ended = true;
                soup[i].status = st;
                running--;
                if (!WIFEXITED(st) || WEXITSTATUS(st) ||
                    !shm->state[i].done)
                {   fail = 1;
                    for (j = 0; j < nsoups; j++)
                        if (!soup[j].ended)
                            kill(soup[j].pid, SIGTERM);
                }
            }
    }
    for (i = 0; i < nsoups; i++)
    {   const MsState *s = &shm->state[i];

        printf("soup %u %s: %s, %u epochs, %llu instructions, %d cells, "
            "emigrants %llu (lost %llu), immigrants %llu\n", i, soup[i].dir,
            WIFEXITED(soup[i].status) ? (WEXITSTATUS(soup[i].status) ?
            "failed" : s->done ? "done" : "ended early") : "killed",
            s->epoch, (unsigned long long)s->inst, s->ncells,
            (unsigned long long)s->emigrants, (unsigned long long)s->lost,
            (unsigned long long)s->immigrants);
    }
    /* no pthread_barrier_destroy: after a soup ended inside the barrier it
     * waits for ever; removing the segment frees the barrier */
    munmap(shm, sizeof(MsShm));
    shm_unlink(name);
    return fail;
}
