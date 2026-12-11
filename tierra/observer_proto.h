/* observer_proto.h - the wire format of the observer interface (Phase 4)
 *
 * Shared by the simulator (observer.c) and the clients (tierra-observe.c,
 * the GUI). docs/observer.md describes the protocol; this file is its
 * reference.
 *
 * Transport: a Unix-domain SOCK_SEQPACKET socket, one message per packet.
 * Every message starts with a 12-byte header, all fields little-endian:
 *
 *   offset 0  4 bytes  magic "TOBS"
 *   offset 4  u16      protocol version (OBS_VERSION)
 *   offset 6  u16      message type (enum ObsType)
 *   offset 8  u32      payload length in bytes, after the header
 *
 * Integers are little-endian, strings are counted (u16 length, then the
 * bytes, no terminator). Nothing is sent as a C structure.
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */
#ifndef OBSERVER_PROTO_H
#define OBSERVER_PROTO_H

#include <stdint.h>
#include <string.h>

#define OBS_MAGIC "TOBS"
#define OBS_VERSION 1
#define OBS_HDRSIZE 12
#define OBS_CHUNK 16384          /* frame payload bytes per chunk */
#define OBS_MAXMSG (OBS_HDRSIZE + 64 + OBS_CHUNK)

enum ObsType : uint16_t
{   /* client to simulator; every request starts with a u32 request id */
    OBS_REQ_SOUPMAP = 0x01,      /* frame of kind OBS_FRAME_SOUPMAP */
    OBS_REQ_CELLS = 0x02,        /* frame of kind OBS_FRAME_CELLS */
    OBS_REQ_GENOTYPES = 0x03,    /* frame of kind OBS_FRAME_GENOTYPES */
    OBS_REQ_STATS = 0x04,        /* frame of kind OBS_FRAME_STATS */
    OBS_REQ_GENOME = 0x05,       /* + u32 size, 3 label bytes, 1 pad */
    OBS_SUB_SIZEPOP = 0x06,      /* subscribe to SIZEPOP frames; ACK */
    OBS_REQ_VAR = 0x07,          /* + string name; VALUE, or ERROR 4 */
    OBS_REQ_MIGRATION = 0x08,    /* frame of kind OBS_FRAME_MIGRATION */
    OBS_SUB_BIRTHS = 0x09,       /* subscribe to BIRTHS frames; ACK */
    OBS_REQ_EXP = 0x0a,          /* frame of kind OBS_FRAME_EXP */
    OBS_REQ_WORLD = 0x0b,        /* frame of kind OBS_FRAME_WORLD */
    OBS_REQ_EMAP = 0x0c,         /* frame of kind OBS_FRAME_EMAP */
    OBS_SUB_EVENTS = 0x0d,       /* subscribe to EVENTS frames; ACK */
    OBS_REQ_ARTIFACT = 0x0e,     /* + u32 slot: frame ARTIFACT, or ERROR 2 */
    OBS_REQ_SOUP = 0x0f,         /* u32 address, u32 n: frame OBS_FRAME_SOUP */
    OBS_CMD_PAUSE = 0x10,
    OBS_CMD_RESUME = 0x11,
    OBS_CMD_STEP = 0x12,         /* + u64 instructions */
    OBS_CMD_SAVE = 0x13,         /* WriteSoup(0), as the menu's "s" */
    OBS_CMD_SET = 0x14,          /* + string "Name = value"; ACK or ERROR 4 */
    OBS_CMD_QUIT = 0x15,         /* save and stop, as at the end of a run */
    OBS_REQ_AGORA = 0x16,        /* frame of kind OBS_FRAME_AGORA */

    /* simulator to client */
    OBS_HELLO = 0x80,            /* sent once, on connect */
    OBS_FRAME_BEGIN = 0x81,
    OBS_FRAME_CHUNK = 0x82,
    OBS_FRAME_END = 0x83,
    OBS_ACK = 0x90,              /* u32 request id, u32 state, u64 InstExe */
    OBS_ERROR = 0x91,            /* u32 request id, u32 code, string */
    OBS_VALUE = 0x92,            /* u32 request id, string name, string value */
    OBS_STEP_DONE = 0x93,        /* u32 request id of the step, u64 InstExe */
};

/* frame kinds (OBS_FRAME_BEGIN) */
enum ObsFrameKind : uint32_t
{   OBS_FRAME_SOUPMAP = 1,
    OBS_FRAME_CELLS = 2,
    OBS_FRAME_GENOTYPES = 3,
    OBS_FRAME_STATS = 4,
    OBS_FRAME_GENOME = 5,
    OBS_FRAME_SIZEPOP = 6,       /* sizes whose population changed */
    OBS_FRAME_MIGRATION = 7,     /* multi-soup: migrants to and from */
    OBS_FRAME_BIRTHS = 8,        /* births and genotype changes, counted */
    OBS_FRAME_EXP = 9,           /* experiment state and use counters */
    OBS_FRAME_WORLD = 10,        /* world W and ecology E summary */
    OBS_FRAME_EMAP = 11,         /* per cell: tasks, colony, CPUs */
    OBS_FRAME_EVENTS = 12,       /* ecology events since the last poll */
    OBS_FRAME_ARTIFACT = 13,     /* an artifact's record and code */
    OBS_FRAME_SOUP = 14,         /* opcodes of a stretch of the soup */
    OBS_FRAME_AGORA = 15,        /* the agora (multi-soup runs) */
};

/* kinds of event in an EVENTS frame (docs/ecology-sketch.md, 14) */
enum ObsEcoKind : uint32_t
{   OBS_ECO_JOINED = 1,          /* a daughter joined her mother's colony */
    OBS_ECO_COLDIED = 2,         /* a colony of two or more died */
    OBS_ECO_LAID = 3,            /* an artifact was laid */
    OBS_ECO_REAPED = 4,          /* an artifact was reaped */
    OBS_ECO_TRANSFER = 5,        /* take copied code */
    OBS_ECO_TRIAL = 6,           /* try ran a trial */
    OBS_ECO_AGORAUSE = 7,        /* an agora entry was used (agora.c) */
};
#define OBS_ECO_MAXEV 4096       /* events kept per poll; more are dropped */

/* kinds of event in a BIRTHS frame */
enum ObsEventKind : uint32_t
{   OBS_EV_DIVIDE = 1,           /* a mother cell divided */
    OBS_EV_MUTATE = 2,           /* a living cell's genome changed */
    OBS_EV_INJECT = 3,           /* a cell was injected (Inject) */
};

/* origin of a genotype not in memory, or of the god parent */
#define OBS_NOORIGIN UINT64_MAX

/* error codes (OBS_ERROR) */
enum ObsError : uint32_t
{   OBS_ERR_BADMSG = 1,          /* malformed or unknown message */
    OBS_ERR_NOGENOME = 2,        /* genome not in memory or not found */
    OBS_ERR_NOGENEBANK = 3,      /* the request needs GeneBnker = 1 */
    OBS_ERR_NOVAR = 4,           /* not a soup_in variable, or not settable */
};

/* run state in OBS_ACK and OBS_HELLO */
enum ObsState : uint32_t
{   OBS_RUNNING = 0,
    OBS_PAUSED = 1,
};

/* soup map entries: 0 = free; else bit 31 = daughter memory, and the low
 * bits are 1 + the index of the genotype in the frame's dictionary */
#define OBS_MAP_DAUGHTER 0x80000000u

/* little-endian put/get on a byte buffer */
static inline void obs_put16(uint8_t *p, uint16_t v)
{   p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
}
static inline void obs_put32(uint8_t *p, uint32_t v)
{   p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
static inline void obs_put64(uint8_t *p, uint64_t v)
{   obs_put32(p, (uint32_t)v); obs_put32(p + 4, (uint32_t)(v >> 32));
}
static inline uint16_t obs_get16(const uint8_t *p)
{   return (uint16_t)(p[0] | (p[1] << 8));
}
static inline uint32_t obs_get32(const uint8_t *p)
{   return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline uint64_t obs_get64(const uint8_t *p)
{   return (uint64_t)obs_get32(p) | ((uint64_t)obs_get32(p + 4) << 32);
}

/* write a header for a payload of len bytes */
static inline void obs_header(uint8_t *p, uint16_t type, uint32_t len)
{   memcpy(p, OBS_MAGIC, 4);
    obs_put16(p + 4, OBS_VERSION);
    obs_put16(p + 6, type);
    obs_put32(p + 8, len);
}

/* check a received packet of n bytes: its type, or 0 if malformed */
static inline uint16_t obs_check(const uint8_t *p, size_t n)
{   if (n < OBS_HDRSIZE || memcmp(p, OBS_MAGIC, 4) ||
        obs_get16(p + 4) != OBS_VERSION ||
        obs_get32(p + 8) != n - OBS_HDRSIZE)
        return 0;
    return obs_get16(p + 6);
}

#endif /* OBSERVER_PROTO_H */
