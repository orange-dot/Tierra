/* experiment.c - the shared experiment infrastructure (self-improvement
 *                sketch, X2, X3, X4, X8)
 *
 * An experiment is active when the opcode map names one of its
 * instructions (SI-Q9). Maps that name none, which are all the maps of the
 * reference cases, leave the simulator as it was: nothing here draws from
 * the simulator's RNG, writes to soup_out or adds to the checkpoint.
 *
 * X2, shams. A map entry with the flag N is the sham of an experiment
 * instruction: same opcode, mnemonic, cost and draws from the experiment
 * stream, but no function. The genome and its disassembly are the same in
 * the sham and treatment maps; only the map differs. ExpInit binds each
 * sham to its function from the table below. N on any other instruction
 * is an error.
 *
 * X3, work units. Every executed instruction adds its cost (the cycle
 * field of the map, already charged to the time slice by TimeSlice) to
 * ExpWork. With an experiment active, "alive" counts millions of work
 * units instead of millions of instructions, and so does SaveFreq (since
 * step E6 of docs/ecology-plan.md, decision ED33: the save is taken at
 * the end of the slice that crosses the mark, where such a run stops;
 * tierra.c, SaveSoup). With cost 1 everywhere the two counts are equal.
 *
 * X4, the experiment stream. SplitMix64 (Steele, Lea and Flood 2014;
 * Vigna's reference constants), its state seeded as the run seed (as a
 * 32-bit unsigned value) XOR EXP_STREAM_KEY. One draw advances the state
 * by the golden-ratio increment and returns the mixed value. Each
 * instruction documents its draws; its sham makes the same draws.
 *
 * X8, checkpoint. With an experiment active the checkpoint ends with
 * the experiment section (checkpoint.c): ExpWork, the stream state and the
 * use counters. soup_out does not change.
 *
 * Use counters (measure U of exp/S1-SI1): ExpCount[EXP_MOVIX] counts movix
 * executions, ExpCount[EXP_MOVIXNZ] those with dx & mask != 0, and
 * ExpCount[EXP_RNDD] rndD executions. The shams count the same, so that
 * in sham-64 EXP_MOVIXNZ is the number of copies a working movix would
 * have changed. The observer reports them (OBS_REQ_EXP).
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"

#define EXP_STREAM_KEY UINT64_C(0x5449455252415831)    /* "TIERRAX1" */

bool ExpOn;                 /* an experiment instruction is in the map */
uint64_t ExpWork;           /* work units executed (X3) */
uint64_t ExpCount[EXP_NCOUNT];   /* use counters */
static uint64_t xstate;     /* the experiment stream (X4) */

/* the experiment instructions and their shams (X2) */
static const struct
{   enum MnId mnid;
    void (*sham) (void);
} exptab[] =
{   { MN_movix, movixsham },    /* s1a.c: movii, with movix's counters */
    { MN_rndD, rndDsham },
    { MN_nnx, nnxsham },        /* s1nn.c: the same search, copies faithfully */
    { MN_out, outsham },        /* world.c: checked, never rewarded */
    { MN_divc, divcsham },      /* ecology.c (docs/ecology-sketch.md, 12) */
    { MN_lay, laysham },
    { MN_take, takesham },
    { MN_try, trysham },
};

/*
 * ExpInit - after the opcode map is read: find the experiment
 *           instructions and bind the shams
 */
void ExpInit(void)
{   int32_t i;
    size_t k;
    bool exp;

    ExpOn = false;
    if (!id)
        return;
    for (i = 0; i < InstNum; i++)
    {   exp = false;
        for (k = 0; k < sizeof(exptab) / sizeof(exptab[0]); k++)
            if (id[i].mnid == exptab[k].mnid)
            {   exp = ExpOn = true;
                if (id[i].idf.N)
                    id[i].execute = exptab[k].sham;
            }
        if (id[i].idf.N && !exp)
        {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra ExpInit() flag N on %s, which has no sham",
                (char *)(&(id[i].mn[0])));
            porterrmsg(622, (char *)(&(Fbuf[0])), 1);
        }
    }
    NnxInit();      /* s1nn.c: S1a, on if the map names nnx */
    WorldInit();    /* world.c: world W, on if the map names inp or out */
    if (WorldOn)
        ExpOn = true;
    EcoInit();      /* ecology.c: E, on if the map names divc, lay, take
                     * or try (they are in exptab, so ExpOn is set) */
}

/*
 * ExpSeed - a new soup: seed the experiment stream from the run seed and
 *           clear the work-unit counter
 */
void ExpSeed(int32_t seed)
{   int i;

    xstate = (uint64_t)(uint32_t)seed ^ EXP_STREAM_KEY;
    ExpWork = 0;
    for (i = 0; i < EXP_NCOUNT; i++)
        ExpCount[i] = 0;
}

/*
 * ExpDraw - the next value of the experiment stream (SplitMix64)
 */
uint64_t ExpDraw(void)
{   uint64_t z;

    z = (xstate += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

/*
 * ExpRunM - the run length that "alive" is compared with, in millions:
 *           work units with an experiment active, instructions otherwise
 */
int32_t ExpRunM(void)
{   return ExpOn ? (int32_t)(ExpWork / 1000000u) : InstExe.m;
}

/* the state the checkpoint saves (X8) */
uint64_t ExpStreamState(void)
{   return xstate;
}

void ExpSetState(uint64_t work, uint64_t stream)
{   ExpWork = work;
    xstate = stream;
}
