#ifndef TIEAUDIO_H
#define TIEAUDIO_H

#ifdef TIEAUDIO

#ifndef EXTERN
#define EXTERN extern
#endif

extern int32_t AudioPopThresh;
extern int32_t AudioPort; /* audio socket port */
extern int32_t AudConnProcFreq; /* audio socket port */
EXTERN int audlstnskt,audcnctskt;
EXTERN int32_t LastAudConnProc;
/* set by the SIGIO handler; life() accepts the client (Phase 8) */
EXTERN volatile sig_atomic_t TieAudPending;

extern void OpnTieAud (void);
extern void SndTieAudDat (int32_t sizcls);
extern void ClsTieAud (void);
extern void AcceptClient (void);

#ifdef TIEAUDMP
#define MAXAUDMPFILNAMLEN 255
#define AUDMPFILNAM "audio.log"
EXTERN FILE *audmptr;
extern void OpnTieAudDmp (void);
extern void ClsTieAudDmp (void);
#endif /* TIEAUDMP */

#endif /* TIEAUDIO */
#endif /* TIEAUDIO_H */
