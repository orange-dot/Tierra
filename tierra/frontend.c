/* @(#)frontend.c    1.2 11/25/94 */
/* frontend.c 30-3-98 Tierra Simulator frontend routines */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #05XX, in use: none */
/* FEError labels: #05XX, in use: 0500-0505 */

/* frontend rationale:  to have a common set of functions for passing info
   from Tierra to the front end.  Any particular front end will likely
   use only a subset of all frontend functions.  Those functions that a
   particular front end does not use, will either have to be implemented
   here as dummy functions, or they will have to be ifdef'ed where they
   are called from Tierra */

#include "license.h"
#include "tierra.h"


#include "globals.h"




typedef struct
{   int32_t x;                     /* x position (column) */
    int32_t y;                     /* y position (row) */
}
Spos;                           /* last x,y position of cursor on screen */

Spos spos;

static void CalcEntropy (double *gtypentrp, double *szclsentrp);

/*
 * FEClear - clear display
 *
 */
void FEClear(void)
{
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "\n");
    FEPrintf(0, 0, 0, 0, (char *)(&(Fbuf[0])));
    spos.x = spos.y = 0;




}

/*
 * FEExit - close files and exit Tierra
 * ENO - exit code
 *
 */
void FEExit(int32_t ENO)
{   static bool exiting;
    static int32_t first;

    /* An error during the exit itself (FreeGB in TierraExit, ...) comes
     * back here. V6.02 then closed sgfile a second time and crashed; this
     * exits at once, with the status of the first error (Phase 3, step
     * 6b). */
    if (exiting)
        exit(first);
    exiting = true;
    first = ENO;
    if (sgfile)
    {   fclose(sgfile);
        sgfile = nullptr;
    }
    TierraExit(ENO);
}

/*
 * FEGetch - position cursor and get character from keyboard
 *    x,y - cursor position
 *
 * returns: character as int32_t integer
 */
int32_t FEGetch(int32_t x, int32_t y)
{

char getchrtn;

    tfgets(&(Fbuf[0]), 84, stdin);
    getchrtn=Fbuf[0];

    tiestrtme=tietime(NULL);
    return (int32_t)getchrtn;
}

/*
 * FEBanner - blank and highlight lines 0 and 1 (top two display lines)
 *            and bottom line
 */
void FEBanner(void)
{

}

/*
 * FEStartup - initialize display parameters, clear screen,
 *             display startup screen and credits
 */
/* called immediately after the soup_in file is read */
/* an opportunity to interactively set soup_in vars */
void FEStartup(void)
{


    SetDispVars();
    if ((LINES < 20) || (COLS < 80))
    {   tfprintf(stderr, "\nTIERRA: not enough space on screen ... \n");
        FEExit(-666);
    }

    system("clear");



IMode = PLN_STATS;


    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "\n\n");  /* Title screen */
    FEPrintf(0, 3, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Tierra\n\n");
    FEPrintf(37, 5, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "April 2003  VER %5.2f\n\n", VER);
    FEPrintf(32, 7, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Information Wants To Be Alive!\n\n");
    FEPrintf(25, 9, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "By\n\n");
    FEPrintf(39, 11, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Thomas S. Ray\n\n");
    FEPrintf(31, 13, 0, 0, (char *)(&(Fbuf[0])));

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Matt Jones, Walter Tackett, Tooru Yoshikawa, Joseph Hart\n\n");
    FEPrintf(14, 15, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Kurt Thearling, Tsukasa Kimezawa, Agnes Charrel\n\n");
    FEPrintf(16, 17, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Daniel Pirone, Tom Uffner, Marc Cygnus\n\n");
    FEPrintf(20, 19, 0, 0, (char *)(&(Fbuf[0])));

    FEClear();


    FEBanner();

}

void SetDispVars(void)
{
    LINES=24;
    COLS=80;
    fe_lines=LINES-1;
    fe_width=COLS-23;
}

/*
 * FEPrintf - Tierra frontend string print function
 *
 * scr_x, scr_y - cursor position
 * scr_a - 0   - no highlight
 *       - <>0 - highlighted
 * sleep - < 0 - pause time in seconds after printing
 *         <>0 - pause time in seconds after printing
 *               if histogram is in effect
 * str   - string to display
 */
void FEPrintf(int32_t scr_x, int32_t scr_y, int32_t scr_a, int32_t slee, char *str)
{
    int32_t len = strlen((const char *)str);



    if (str[0] == 0)
        return;


    if (scr_x < spos.x)
    {   tfprintf(stdout,"\n");
        spos.x = 0;
    }
    if (scr_x > spos.x)
    {   while (spos.x < scr_x)
        {   tfprintf(stdout," ");
            spos.x++;
        }
    }
    tfprintf(stdout,str);
    tfflush(stdout);
    if (str[len - 1] == '\n')
    {   spos.x = 0;
    }
    else
        spos.x += len;





}

/*
 * CtrBufStr - center string in buffer
 *
 * buf - string buffer
 * buflen - string buffer length
 * bufstr   - string to be centered
 */
void CtrBufStr(char *buf, size_t bufsiz, int buflen, char *bufstr)
{   tsnprintf((char *)buf, bufsiz,"%*s%s\n",
        (int)((buflen-strlen((const char *)
        bufstr))/2)," ",bufstr);
}

/*
 * FEGetStr - position cursor and get character from keyboard
 *    x,y - cursor position
 *
 * returns: string in global FGSbuf buffer
 */
void FEGetStr(int32_t x, int32_t y)
{




    tfgets(FGSbuf, 84, stdin);
    tiestrtme=tietime(NULL);
    if (FGSbuf[strlen((const char *)(&(FGSbuf[0])))-1]=='\n')
        FGSbuf[strlen((const char *)(&(FGSbuf[0])))-1]='\0';
}

/*
 * FEStats - update top two lines of Tierra display
 */
void FEStats(void)
{   int32_t bfpsn;

    bfpsn=0;
    if (InstExe.m)
        bfpsn+=tsnprintf((char *)(&(Fbuf[bfpsn])), TARRAYSIZE(Fbuf) - (size_t)(bfpsn),
            "InstExec  = %d,%.6d",
            InstExe.m, InstExe.i);
    else
        bfpsn+=tsnprintf((char *)(&(Fbuf[bfpsn])), TARRAYSIZE(Fbuf) - (size_t)(bfpsn),
            "InstExec  = %6d", InstExe.i);

    bfpsn+=tsnprintf((char *)(&(Fbuf[bfpsn])), TARRAYSIZE(Fbuf) - (size_t)(bfpsn),
        "  Cells = %4d", NumCells);

    if(GeneBnker)
        bfpsn+=tsnprintf((char *)(&(Fbuf[bfpsn])), TARRAYSIZE(Fbuf) - (size_t)(bfpsn),
            "  Genotypes = %4d  Sizes =%4d",
            NumGenotypes, NumSizes);

    bfpsn+=tsnprintf((char *)(&(Fbuf[bfpsn])), TARRAYSIZE(Fbuf) - (size_t)(bfpsn),"\n");
    FEPrintf(0, 0, 1, 0, (char *)(&(Fbuf[0])));

    bfpsn=0;
    if (GeneBnker)
        bfpsn+=tsnprintf((char *)(&(Fbuf[bfpsn])), TARRAYSIZE(Fbuf) - (size_t)(bfpsn),
            "Extracted = %-20.20s  ", ExtrG);
    bfpsn+=tsnprintf((char *)(&(Fbuf[bfpsn])), TARRAYSIZE(Fbuf) - (size_t)(bfpsn), "%s\n",
        (MC_step == (-1)) ? "normal" :
        (MC_step == 1) ? "step" : "delay");
    FEPrintf(0, 1, 1, 0, (char *)(&(Fbuf[0])));

}

/*
 * T_sig_int - SIGINT signal handler
 */
#ifdef SIGBLOCK



void T_sig_int(int sig)
{   sigset_t SigSaveSet;

    if(tisatty(0))
    {   SigSaveSet=TSigBlock(SigSet);

        TC_Menu = 1;

        TieSignal(SIGINT, T_sig_int);

        TSigRelease(SigSaveSet);
    }
    return;
}
#endif /* SIGBLOCK */

/*
 * FEPrVQ - print "<parameter name> = <parameter value>"
 *          on Tierra display
 *
 * data - parameter name
 *
 */
void FEPrVQ(int8_t *data)
{   int8_t found = 1;

    if (vqu.type == 's')
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s = %s\n", data, vqu.s);
    else if (vqu.type == 'h')
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s = %hu\n", data, vqu.h);
    else if (vqu.type == 'i')
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s = %d\n", data, vqu.i);
    else if (vqu.type == 'f')
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s = %f\n", data, vqu.f);
    else if (vqu.type == 'd')
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s = %f\n", data, vqu.d);
    else
        found = 0;
    if (found)
        FEPrintf(MSG_X, MSG_Y + 5, 0, 0, (char *)(&(Fbuf[0])));
}

/*
 * FEMenu - Tierra main menu
 */
void FEMenu(void)
{   int8_t answer;




    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "\n==========================================================\n");
    FEPrintf(0, 0, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),"TIERRA: Main Menu");
    FEPrintf(0, 0, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "VER=%5.2f PLOIDY=%d  %s %s %s %s %s \n", VER, PLOIDY

#ifdef ERRORTIE
        ,"ERROR"
#else /* ERRORTIE */
        ,""
#endif /* ERRORTIE */

#ifdef MEM_PROF
        ,"MEM_PROF"
#else /* MEM_PROF */
        ,""
#endif /* MEM_PROF */

#ifdef MICRO
        ,"MICRO"
#else /* MICRO */
        ,""
#endif /* MICRO */

        ,""

        ,""
        );
    FEPrintf(0, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "---------------------------------------------------------\n");
    FEPrintf(0, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "InstExe.m    = %6d  InstExec.i = %6d  NumCells = %4d ",
        InstExe.m, InstExe.i, NumCells);
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    if (GeneBnker)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "NumGenotypes =   %4d  NumSizes   =   %4d",
            NumGenotypes, NumSizes);
        FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    }

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "---------------------------------------------------------\n");
    FEPrintf(0, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "        Key      Function\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "        i        Information on simulation\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "        v        Change or examine a soup_in variable\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "        m        Misc. commands\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "        S        Execute a system Shell\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "        s        Save the soup\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "        q        Save the soup & quit\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "        Q        Quit/Abort simulation\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "        c        To Continue simulation\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "---------------------------------------------------------\n");
    FEPrintf(1, 1, 1, 0, (char *)(&(Fbuf[0])));

    while (1)
    {   FEVidInit((int32_t)0);
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),"%s%s",
            "i-info  v-var  s-save  S-shell  q-save&quit",
            "  Q-quit  m-misc  c-continue |->");

        FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
        answer=(int8_t)FEGetch(HLP_X+strlen(
            (const char *)(&(Fbuf[0]))), HLP_Y);
        if (answer == 'c')
            break;
        else if (answer == 's')
            GoSave();
        else if (answer == 'S')
            GoShell();
        else if (answer == 'q')
            GoSaveQuit();
        else if (answer == 'Q')
            GoQuit();
        else if (answer == 'v')
            GoVariable();
        else if (answer == 'i')
            GoInfo();
        else if (answer == 'm')
            GoMisc();
        answer = ' ';
    }           /* end while loop */
#ifdef TIERRA
    if ((FRONTEND == STDIO)||(!HistoInEffect()))
#endif /* TIERRA */
        FEClrmsg(MSG_Y,
            ((OPSYS == BCDOS) || (OPSYS == DJGPPDOS) ||
            ((OPSYS == AMIGADOS) && (FRONTEND == BASIC))
            || (OPSYS == MACTIE) || (OPSYS == WIN32TIE) ?(int8_t *)
"                       Press Any Key for Menu ...                           "
            :(int8_t *)
"                    Press Interrupt Key for Menu ...                        "
        ));
    TC_Menu = 0;
}   /* end of FEMenu */

/*
 * GoSave - confirm soup save selection and save soup
 */
void GoSave(void)
{   int8_t answer;

    FEVidInit((int32_t)0);
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Are you sure ? (y/n)->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    if ((answer == 'y') || (answer == 'Y'))
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),"Writing soup ...\n");
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
        WriteSoup(0);
    }
}

/*
 * GoShell - invoke system shell
 */
void GoShell(void)
{   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "TIERRA: shell (%s), type exit to return ... \n", TIESHELL);
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));


    system(TIESHELL);
}

/*
 * GoSaveQuit - save soup and quit on confirmation
 */
void GoSaveQuit(void)
{   int8_t answer;

    FEVidInit((int32_t)0);
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Are you sure ? (y/n)->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    if ((answer == 'y') || (answer == 'Y'))
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Writing soup ...\n");
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
        WriteSoup(1);
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Tierra going down ...\n");
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));


        FEExit(0);
    }
}


/*
 * GoQuit - quit without soup save on confirmation
 */
void GoQuit(void)
{   int8_t answer;

    FEVidInit((int32_t)0);
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Are you sure ? (y/n)->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer = (int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    if ((answer == 'y') || (answer == 'Y'))
        FEExit(0);
}

/*
 * GoVariable - Tierra parameter inquiry and alteration menu
 */
void GoVariable(void)
{   int8_t answer;

    FEVidInit((int32_t)0);
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "VAR |  a-alter variable  e-examine variable->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    if (answer == 'a')
        GoAlter();
    else if (answer == 'e')
        GoExamine();
    answer = ' ';
}

/*
 * GoAlter - Tierra parameter alteration
 */
/*
 * AlterVar - set a soup_in variable from a line "Name = value", where it
 *            may change while running, as the menu does; 1 on success.
 *            Also used by the observer (observer.c).
 */
int AlterVar(int8_t *line, int32_t buflen)
{   int32_t TThreadAnalysis;
    int ok;

    TGeneBnker = GeneBnker;
    TThreadAnalysis=ThreadAnalysis;
    if (!(ok=GetAVar(line, 1, 0, buflen)))
        return 0;
    ToggleLog(TierraLog, &tfp_log, (int8_t *)TIERRALOGNAME, &tielogpos);
    if(TGeneBnker!=GeneBnker)
    {   if((TGeneBnker)&&(!GeneBnker))
        {   GeneBnkerOvrd=0;
            CloseGeneBanker();
        }
        else
            if((!TGeneBnker)&&(GeneBnker))
            {   GeneBnkerOvrd=1;
                OpenGeneBanker();
            }
    }
    if(TThreadAnalysis!=ThreadAnalysis)
    {   if((TThreadAnalysis)&&(!ThreadAnalysis))
        {   CloseGeneBanker();
            ThrdAnaDatDump();
        }
        else
        {   if((!TThreadAnalysis)&&(ThreadAnalysis))
            {   OpenGeneBanker();
                ThrdAnaTimeLastOn=(int32_t)tietime(NULL);
            }
        }
    }
#ifdef TIERRA
    if(TierraSleep)
    {   CpuLoadLimitRunTime=(int32_t)(CpuLoadLimitProp*
            ((double)CpuLoadLimitPeriod));
        CpuLoadLimitSleepTime=(int32_t)((1.0-CpuLoadLimitProp)*
            ((double)CpuLoadLimitPeriod));
    }
#endif /* TIERRA */
    return ok;
}

void GoAlter(void)
{
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "To alter any global variable from soup_in, type\n");
    FEPrintf(PLN_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "the variable name (using proper case), a space,\n");
    FEPrintf(PLN_X, PLN_Y + 1, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "an equal sign, a space, and the new value.\n");
    FEPrintf(PLN_X, PLN_Y + 2, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Use no space at start of line.  Some examples:\n");
    FEPrintf(PLN_X, PLN_Y + 3, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "alive = 0\n");
    FEPrintf(PLN_X, PLN_Y + 4, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "DistProp = .6\n");
    FEPrintf(PLN_X, PLN_Y + 5, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "GenebankPath = newpath/\n");
    FEPrintf(PLN_X, PLN_Y + 6, 0, 0, (char *)(&(Fbuf[0])));
    FEGetStr(HLP_X, HLP_Y - 3);
    if (!AlterVar(FGSbuf, sizeof(FGSbuf)))
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra T_sig_int() Not a valid soup_in variable: %s\n",
            FGSbuf);
        FEError(-500, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
    }
    else
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "FE: Var change @ %d,%.5d - %.30s\n",
            InstExe.m, InstExe.i, FGSbuf);
        FEPrintf(PLN_X, PLN_Y + 8, 0, 0, (char *)(&(Fbuf[0])));
        FEBanner();
        FEStats();
        CtrBufStr((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), COLS, "hit any key to continue");
        FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
        (void)FEGetch(HLP_X+strlen(
            (const char *)(&(Fbuf[0]))), HLP_Y);
    }
}

/*
 * GoExamine - Tierra parameter inquiry
 */
void GoExamine(void)
{


    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "To examine any global variable from soup_in,\n");
    FEPrintf(PLN_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "the name of the variable:\n");
    FEPrintf(PLN_X, PLN_Y + 1, 0, 0, (char *)(&(Fbuf[0])));
    FEGetStr(HLP_X, HLP_Y - 3);
    if (!GetAVar(FGSbuf, 0, 0, sizeof(FGSbuf)))
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra T_sig_int() Not a valid soup_in variable: %s\n",
            FGSbuf);
        FEError(-501, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
        FEBanner();
        FEStats();
    }
    else
    {   FEPrVQ(FGSbuf);
        FEBanner();
        FEStats();
        CtrBufStr((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), COLS, "hit any key to continue");
        FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
        (void)FEGetch(HLP_X+strlen(
            (const char *)(&(Fbuf[0]))), HLP_Y);
    }
}

/*
 * GoInfo - Tierra histogram mode menu
 */
void GoInfo(void)
{   int8_t answer;

    FEVidInit((int32_t)0);
#ifdef MEM_PROF
    tsnprintf((char *)(&(Buf85[0])), TARRAYSIZE(Buf85),
        "TotNumAloc: %8d DynMemUse: %8d seed: %d",
        MemStat.TotNumAloc, MemStat.DynMemUse, seed);
#else /* MEM_PROF */
    tsnprintf((char *)(&(Buf85[0])), TARRAYSIZE(Buf85), "seed: %d", seed);
#endif /* MEM_PROF */

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s\n", (char *)(&(Buf85[0])));
    FEPrintf(0, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "INFO | p-plan s-size g-gen m-mem z-size_query e-reprod_eff >");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    switch (answer)
    {   case 'p':
            histostrtidx = 0;
            GoPlan();
            break;
        case 's':
            histostrtidx = 0;
            GoSizeHist();
            break;
        case 'm':
            histostrtidx = 0;
            GoMem();
            break;
        case 'g':
            histostrtidx = 0;
            GoGene();
            break;
        case 'z':
            histostrtidx = 0;
            GoSizeQuery();
            break;
        case 'e':
            GoReprodEff();
            break;
        default:
            break;
    }
    answer = ' ';
}

/*
 * GoPlan - turn off histogram display (default)
 */
void GoPlan(void)
{   if((IMode!=PLN_STATS)&&(IMode!=SCRN_DEBUG))
        CloseGeneBanker();
    if (Hist)
    {   thfree((void *) Hist, HistAlocSiz, 2101);
        Hist = (HistType *) NULL;
        HistAlocSiz = 0;
    }
    IMode = PLN_STATS;
}

/*
 * GoSizeQuery - size class inquiry menu
 */

void GoSizeQuery(void)
{   int32_t abortflag, num_spec;
    int32_t size_class;
    size_buf *buf;

    OpenGeneBanker();


    /* enter size class */
    size_class = EnterLongVal(PLN_Y+1,
        "Enter a size class ( eg: 80 ) to examine -> ",
        &abortflag);
    if (!abortflag)
    {   if ((size_class > 0) && (size_class < siz_sl))
        {   if (sl[size_class])
            {   num_spec = sl[size_class]->num_g;
                /* initialize size query buffer */
                if ( (buf = InitSizeQuery(size_class, num_spec)) != 0 )
                {   /* display size query buffer */
                    DispSizeQuery(buf, num_spec, size_class);
                    thfree((void *) buf, num_spec * sizeof(size_buf), 2100);
                }
            }
        }
    }
    /* query termination screen handling */
    CloseGeneBanker();
}

/*
 * GoSizeHist - set size histogram display mode
 */
void GoSizeHist(void)
{   int abortflag;
    SizeSortOrder(&abortflag, SIZ_HIST);
    if (!abortflag)
    {   if(!HistoInEffect())
            OpenGeneBanker();
        IMode = SIZ_HIST;
    }
}

/*
 * GoMem - set memory histogram display mode
 */
void GoMem(void)
{   int abortflag;
    SizeSortOrder(&abortflag, SIZM_HIST);
    if (!abortflag)
    {   if(!HistoInEffect())
            OpenGeneBanker();
        IMode = SIZM_HIST;
    }
}

/*
 * GoGene - set gene histogram display mode
 */
void GoGene(void)
{   int abortflag;
    GenSortOrder(&abortflag, GEN_HIST);
    if (!abortflag)
    {   if(!HistoInEffect())
            OpenGeneBanker();
        IMode = GEN_HIST;
    }
}

/*
 * GoMisc - misc menu
 *          histogram logging control
 *          genome injection
 *          normal/delay/step run mode
 *          break trap menu
 *          histogram paging/scrolling controls
 *          on/off line control
 *    
 */
void GoMisc(void)
{   int8_t  answer;

    FEVidInit((int32_t)0);
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "VER=%5.2f PLOIDY=%d  %s %s %s %s %s\n", VER,PLOIDY,
#ifdef ERRORTIE
        "ERROR",
#else /* ERRORTIE */
        "",
#endif /* ERRORTIE */
#ifdef MEM_PROF
        "MEM_PROF",
#else /* MEM_PROF */
        "",
#endif /* MEM_PROF */
#ifdef MICRO
        "MICRO",
#else /* MICRO */
        "",
#endif /* MICRO */
        "",
        ""
        );


    FEPrintf(0, 1, 1, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "H-Histo Log  I-Inj Gene  %s  %s  %s  %s  %s->\n",

#ifdef MICRO
        "M-Micro Tog",
#else /* MICRO */
        "",
#endif /* MICRO */

        "",

        "",


#ifdef MICRO
        "B-Brk Menu",
#else /* MICRO */
        "",
#endif /* MICRO */
        "m-more"
        );
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))),HLP_Y);
    switch(answer)
    {   case 'H':                  /* Histo Logging */
           GoHistoLog();
           break;
       case 'I':                  /* Inject Gene */
           GoInject();
           break;
       case 'M':                  /* Micro Toggle */
           GoMicroToggle();
           break;
#ifdef MICRO
       case 'B':                  /* Break Menu */
           GoBrkMenu();
           break;
#endif /* MICRO */
       case 'm':                  /* more */
           GoMiscMore();
           break;
       default:
           break;
    }
    answer = ' ';
}

/*
 * GoHistoLog - histogram logging toggle - uses tierra.log
 */
void GoHistoLog(void)
{   HistPrint = (TierraLog && !HistPrint) ? 1 : 0;
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "%s \n", (TierraLog) ? (HistPrint) ? "Logging Histograms \n" :
        "NOT Logging Histograms \n" : "Log NOT on ! \n");
    FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */

/*
 * GoInject - manual genome injection function
 */
void GoInject(void)
{   int32_t injectnum, prefinjaddr, actnuminject;
    int32_t abortflag;
    GlIndex injgen;
    char injgennam[8];
    GList *g;


    abortflag = 0;

    /* enter genome to be injected */
    for(;;)
    {   injgen = EnterGenotype(PLN_Y,
            "Enter genome to be injected (eg 0080aaa) (enter to abort)->",
            &abortflag, 0);
        if (!abortflag)
        {   tsnprintf(&(injgennam[0]), TARRAYSIZE(injgennam), "%.4d%-3s",
                injgen.si, Int2Lbl(injgen.gi));
            if((g=GetAGen((int8_t *)(&(injgennam[0])))) != 0 )
            {   FreeGen(g);
                break;
            }
        }
        else
            break;
    }
    if (!abortflag)
    {   for(;;)
        {   /* enter number of creatures to be injected */
            injectnum = EnterLongVal(PLN_Y + 1,
                "Enter number of creatures to inject (enter to abort)->",
                &abortflag);
            if (!abortflag)
            {   if (injectnum < 1)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "invalid entry");
                    FEError(-502, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
                }
                else
                    break;
            }
            else
                break;
        }
        if (!abortflag)
        {   /* display soup limits */
            tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "soup address limits = 0 - %d\n", SoupSize-1);
            FEPrintf(PLN_X, PLN_Y + 2, 0, 0, (char *)(&(Fbuf[0])));

            for(;;)
            {   /* enter preferred injection address */
                prefinjaddr = EnterLongVal(PLN_Y + 3,
       "Enter preferred address, (Enter to abort, or -1 for no preference)->",
                    &abortflag);
                if (!abortflag)
                {   if ((prefinjaddr >= 0) && (prefinjaddr < SoupSize))
                        break;
                    else
                    {   if (prefinjaddr == (-1))
                            break;
                        else
                        {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                                "invalid soup address");
                            FEError(-503, NOEXIT, NOWRITE,
                                (char *)(&(Fbuf[0])));
                        }
                    }
                }
                else
                    break;
            }
            if (!abortflag)
            {   actnuminject=InjectFromBank(
                    (int8_t *)(&(injgennam[0])),
                    prefinjaddr,0,injectnum);
                if (actnuminject != injectnum)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                        "only %d actually injected",actnuminject);
                    FEError(-505, NOEXIT, NOWRITE,
                        (char *)(&(Fbuf[0])));
                }
            }
        }
    }
}

/*
 * FEClrmsg - clear Tierra display message area
 */
void FEClrmsg(int32_t n, int8_t *buf)
{


    if (n < 0)
        return;




    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)buf);
}

/*
 * FEVidInit - initialize display for selected display/histogram mode
 * mode - display mode
 */
void FEVidInit(int32_t mode)
{




#ifdef TIERRA
    if(HistoInEffect())
        query_species(fe_lines);
#else /* TIERRA */
    srvrFEPlan(0);
#endif /* TIERRA */
}

/*
 * KeyHit - returns 1 if key is hit
 */
#if (OPSYS == BCDOS) || (OPSYS == DJGPPDOS) || (OPSYS == WIN32TIE)
int8_t KeyHit()
{   if(!TC_Menu)
    {
        if(kbhit())
        {   getch();
            TC_Menu=1;
        }
    }
    return (int8_t)TC_Menu;
}
#endif /* (OPSYS == BCDOS) || (OPSYS == DJGPPDOS) || (OPSYS == WIN32TIE) */

/*
 * FEError - display error code and message
 * errno1  - error code to be displayed
 * exit    - 0    - do not exit Tierra 
 *         - <> 0 - exit Tierra
 * write   - 0    - do not save soup on error
 *         - 1    - save soup on error
 * buff    - message to display
 *
 */
void FEError(int32_t errno1, int32_t exit, int32_t write, char *buff)
{

    if (buff[0] != 0)
    {   FEPrintf(ERR_X, ERR_Y, 1, 0, buff);

        FEPrintf(ERR_X, ERR_Y, 0, 0, "\n");


        if (TierraLog && tfp_log)
            tfprintf(tfp_log, "%s\n", buff);
    }

    if (write == WRITE)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Writing soup ...");
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
        WriteSoup(exit);
    }

    if (exit == EXIT)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "going down ... ");
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));

        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
"                      Tierra exiting  (PRESS ANY KEY)                   \n");
        FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));

        if (hangup)
            FEMenu();

        (void)FEGetch(-1, -1);

        FEExit(errno1);
    }
    if (TierraLog && tfp_log)
    {
        tfflush(tfp_log);
    }
}

/*
 * FEPlan - display Plan mode display screen
 *          tielog - 0 - do not add entries to tierra.log
 *                   1 - add entries to tierra.log
 */
void FEPlan(int32_t tielog)
{   time_t tp;
    double gtypentrp, szclsentrp;

    tp = tietime(NULL);
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "InstExeC  %8d  Generation%8.0f  %11d   %s",
        InstExe.m, Generations, (int)tp, ctime(&tp));    /* %d: V6.02 printed the low 32 bits */

    FEPrintf(PLN_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    if (GeneBnker)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "NumCells  %8d  NumGen    %8d  NumSizes  %8d  Speed     %8d\n",
            NumCells, NumGenotypes,
            NumSizes, Speed);
        FEPrintf(PLN_X,PLN_Y+1,0,0,(char *)(&(Fbuf[0])));
    }
    else /* (GeneBnker) */
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "NumCells  %8d  Speed     %8d\n",
            NumCells, Speed);
        FEPrintf(PLN_X,PLN_Y+1,0,0,(char *)(&(Fbuf[0])));
    }
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "RateMut   %8d  RatMovMut %8d  RateFlaw  %8d  AgeAvg    %8d\n",
        RateMut, RateMovMut, RateFlaw, AgeAvg);
    FEPrintf(PLN_X, PLN_Y + 2, 0, 0, (char *)(&(Fbuf[0])));

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
"AvgSize   %8d  AvgPop    %8.0f  FecundAvg %8.1f  RepInstEf %8.1f\n",
        AverageSize, AvgPop, FecundityAvg, RepInstEff);
    FEPrintf(PLN_X, PLN_Y + 3, 0, 0, (char *)(&(Fbuf[0])));


    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Births    %8d\n"

        , FEBirthNum
    );
    FEPrintf(PLN_X, PLN_Y + 4, 0, 0, (char *)(&(Fbuf[0])));

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Deaths    %8d\n"
        , FEDeathNum
    );
    FEPrintf(PLN_X, PLN_Y + 5, 0, 0, (char *)(&(Fbuf[0])));

    if (GeneBnker)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
"MaxGenPop %8d  (%.4d%3.3s) MaxGenMem %8d (%.4d%3.3s)  NumGenDG  %8d\n",
            MaxPop, MaxGenPop.size, MaxGenPop.label,
            MaxMemry, MaxGenMem.size, MaxGenMem.label,
            NumGenDG);
        FEPrintf(PLN_X, PLN_Y + 6, 0, 0, (char *)(&(Fbuf[0])));
    }


#ifdef MEM_PROF
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "DynMemUse %8d  TotNumAlo %8d\n",
        MemStat.DynMemUse, MemStat.TotNumAloc);
    FEPrintf(PLN_X, PLN_Y+6+
        +((GeneBnker)?1:0), 0, 0, (char *)(&(Fbuf[0])));
#endif /* MEM_PROF */

    if (TierraLog && tielog)
    {   tfprintf(tfp_log, "\nie%d gn%.0f ti%d %s",
            InstExe.m, Generations, (int)tp, ctime(&tp));    /* %d: V6.02 printed the low 32 bits */
        if (GeneBnker)
            tfprintf(tfp_log, "nc%d ng%d ns%d sp%d\n",
                NumCells, NumGenotypes,
                NumSizes, Speed);
        else
            tfprintf(tfp_log, "nc%d ns%d sp%d\n",
                NumCells, NumSizes, Speed);
        tfprintf(tfp_log, "rm%d mm%d rf%d aa%d\n",
            RateMut, RateMovMut, RateFlaw, AgeAvg);
        tfprintf(tfp_log, "as%d ap%.0f fa%.1f re%.1f\n",
            AverageSize, AvgPop, FecundityAvg, RepInstEff);

        tfprintf(tfp_log, "bn%d", FEBirthNum);
        tfprintf(tfp_log, "\n");

        tfprintf(tfp_log, "dn%d", FEDeathNum);
        tfprintf(tfp_log, "\n");

        if (GeneBnker)
        {   CalcEntropy(&gtypentrp, &szclsentrp);
            tfprintf(tfp_log,
            "mp%d @ %.4d%3.3s mg%d @ %.4d%3s dg%d gten %f szen %f\n",
                MaxPop, MaxGenPop.size, MaxGenPop.label,
                MaxMemry, MaxGenMem.size, MaxGenMem.label,
                NumGenDG, gtypentrp, szclsentrp);
        }


#ifdef MEM_PROF
        if (TierraLog && InstExe.m)
        {   tfprintf(tfp_log, "du%d ta%d",
                MemStat.DynMemUse, MemStat.TotNumAloc);
            tfprintf(tfp_log, "\n");
            tfprintf(tfp_log, "\n");
            MemStatReport();
        }
#endif /* MEM_PROF */

        tfflush(tfp_log);

    }
}

/*
 * Log code:

 * ie = InstExeC
 * gn = Generation
 * ti = time

 * nc = NumCells
 * ng = NumGen
 * ns = NumSizes
 * sp = Speed

 * rm = RateMut
 * mm = RateMovMut
 * rf = RateFlaw
 * aa = AgeAvg

 * as = AvgSize
 * ap = AvgPop
 * fa = FecundAvg
 * re = RepInstEf

 * bn = BirthNum
 * bl = BirthLoca
 * bi = BirthInje
 * be = BirthEjec

 * dn = DeathNum
 * dy = DeathFecY
 * dz = DeathFecZ
 * de = DeathEjec

 * mp = MaxGenPop
 * mg = MaxGenMem 
 * dg = NumGenDG
 * gten = genotype entropy
 * szen = size class entropy

 * sim = SImmigMs = FEMonCom[EMIGRATETAG].SNumMess
 * sip = SImmigPk = FEMonCom[EMIGRATETAG].SNumPack
 * sib = SImmigBt = FEMonCom[EMIGRATETAG].SNumByte
 * nn  = NumNodes

 * spqm = SPingQMs = FEMonCom[TPINGREQTAG].SNumMess
 * spqp = SPingQPk = FEMonCom[TPINGREQTAG].SNumPack
 * spqb = SPingQBt = FEMonCom[TPINGREQTAG].SNumByte
 * es   = EjeToSelf

 * sppm = SPingPMs = FEMonCom[TPINGREPTAG].SNumMess
 * sppp = SPingPPk = FEMonCom[TPINGREPTAG].SNumPack
 * sppb = SPingPBt = FEMonCom[TPINGREPTAG].SNumByte
 * sams = SAllMs/S = FEMonCom[0].SNumMess / FESpeed

 * rim  = RImmigMs = FEMonCom[EMIGRATETAG].RNumMess
 * rpqm = RPingQMs = FEMonCom[TPINGREQTAG].RNumMess
 * rppm = RPingPMs = FEMonCom[TPINGREPTAG].RNumMess
 * saps = SAllPk/S = FEMonCom[0].SNumPack / FESpeed

 * sam  = SAllMesg = FEMonCom[0].SNumMess
 * sap  = SAllPack = FEMonCom[0].SNumPack
 * sab  = SAllByte = FEMonCom[0].SNumByte
 * sabs = SAllBt/S = FEMonCom[0].SNumByte / FESpeed

 * ram  = RAllMesg = FEMonCom[0].RNumMess
 * rap  = RAllPack = FEMonCom[0].RNumPack
 * rab  = RAllByte = FEMonCom[0].RNumByte
 * rabs = RAllBt/S = FEMonCom[0].RNumByte / FESpeed

 * du = DynMemUse
 * ta = TotNumAloc
 * co = coreleft
 */

/*
 * ChangeGeneBnker - turn gene banker on or off
 *    gb - 0 - turn gene banker off and free gene bank
 *         1 - turn gene banker on and build gene bank
 *
 */
void ChangeGeneBnker(int32_t gb)
{   int32_t ar, ci, flag;
    Pcells cp;

    if (gb)
    {   flag=(DiskBank)?25:0;
            flag = 0;
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Please wait while I create a Genebank ...\n");
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
        sl = MkGBFromSoup(&siz_sl, &sl, flag);
#ifdef ERRORTIE
        VerifyGB(1,1);
#endif /* ERRORTIE */
    }
    else
    {   FreeGB(&sl, &siz_sl);
        for (ar = 0; ar < NumCelAr; ar++)
            for (ci = 0; ci < CelArSiz; ci++)
            {   if (ar == 0 && ci < 2)
                    continue;
                cp = &cells[ar][ci];
                if (cp->ld && !EcoIsArt(cp))    /* ecology E */
                {   FreeThrdAnaDatCell(cp);
                    tsnprintf((char *)(&((cp->d.
                        gen.label)[0])), TARRAYSIZE(cp->d.gen.label), "---");
                    tsnprintf((char *)(&((cp->d.
                        parent.label)[0])), TARRAYSIZE(cp->d.parent.label), "---");
                    cp->d.gi = -1;
                    cp->d.origgi=-1;
                }
            }
    }
}

/**********************************************************************
 * DisplayMenu - display menus for curses or stdio frontends
 * input
 *    ncols - number of columns in menu
 *    menutitles - menu titles
 *    displaywidth - display width
 *    intrvwidth - column interval width
 *    optnowidth - option number width
 *    rmargine - right margin width
 *    promptofst - offset to prompt line
 **********************************************************************/
void DisplayMenu(int ncols, char *menutitles[], int displaywidth,
    int intrvwidth, int optnowidth, int rmargin, int *promptofst)
{   int titleidx, labelwidth, optno, titlecnt, colidx;
    int nrows, colwidth, linebufsub, rowidx;
    char *linebuf;



    linebuf=(char *)tcalloc(displaywidth + 1, sizeof(char), 2190);
    colwidth=((displaywidth - rmargin) - ((ncols - 1) *
            intrvwidth)) / ncols;
    labelwidth = colwidth - (optnowidth + 3);
    for (titlecnt = 0; menutitles[titlecnt]; titlecnt++);
    nrows = (titlecnt) ? ((titlecnt - 1) / ncols) + 1 : 0;
    for (rowidx = 0; rowidx < nrows; rowidx++)
    {   titleidx = rowidx;
        linebufsub = 0;
        for (colidx = 0; colidx < ncols; colidx++)
        {   if (titleidx < titlecnt)
            {   optno = titleidx + 1;
                tsnprintf(&(linebuf[linebufsub]), (size_t)(displaywidth + 1 - linebufsub),
                    "%*d - %-*s", optnowidth, optno,
                    labelwidth, menutitles[titleidx]);
                titleidx += nrows;
                linebufsub += colwidth;
            }
        }
        FEPrintf(PLN_X, PLN_Y + rowidx, 0, 0, linebuf);
    }
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),"q - Quit");
    FEPrintf(PLN_X, PLN_Y + (rowidx++), 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf)," ");
    FEPrintf(PLN_X, PLN_Y + (rowidx++), 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Menu Option->");
    FEPrintf(PLN_X, PLN_Y + rowidx, 0, 0, (char *)(&(Fbuf[0])));
    (*promptofst) = rowidx;
    tfree(linebuf, (displaywidth+1)*sizeof(char), 2190);
}

/*
 * GoHistoCtrl - call histogram paging/scrolling menu if histogram
 *               is in effect, otherwise print error message
 */
void GoHistoCtrl(void)
{   if(HistoInEffect())
        PageHist();
    else
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "no histogram active");
        FEError(-504, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
    }
}

/*
 * PageHist - histogram paging/scrolling menu
 *            scroll up/down one line
 *            move up/down one page
 */
void PageHist(void)
{   int8_t answer;
    int32_t maxhistostrt, loopflag;

    loopflag=1;
    while(loopflag)
    {   FEVidInit((int32_t)0);
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "U-pg up  D-pg dwn  u-scroll up  d-scroll dwn  q-quit->");
        FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
        answer=(int8_t)FEGetch(HLP_X+strlen(
            (const char *)(&(Fbuf[0]))), HLP_Y);
        switch (answer)
        {   case 'U':
            histostrtidx += histodsplnct;
            break;
        case 'D':
            histostrtidx -= histodsplnct;
            break;
        case 'u':
            histostrtidx++;
            break;
        case 'd':
            histostrtidx--;
            break;
        case 'q':
            loopflag=0;
            break;
        default:
            break;
        }
        maxhistostrt = histoentcnt - histodsplnct;
        histostrtidx = (histostrtidx < 0) ?
            0 : ((histostrtidx > maxhistostrt) ?
            maxhistostrt : histostrtidx);
    }
}

/*
 * GoReprodEff - menu - select reproductive efficiency histograms for
 *                      genotype or size class
 */
void GoReprodEff(void)
{   int8_t answer;

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Reprod Effic | s-size_avg  g-genome->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    switch (answer)
    {   case 's':  /* size class avg reprod eff */
        histostrtidx = 0;
        GoSizRprdEff();
        break;
    case 'g':  /* genotype reprod eff */
        histostrtidx = 0;
        GoGenRprdEff();
        break;
    default:
        break;
    }
}

/*
 * GoSizRprdEff - for size class reproductive efficiency histogram,
 *                select :
 *                   1st or 2nd daughter
 *                   sort order - freq/size or size/freq
 *                open gene banker
 *                set size class reproductive efficiency histogram 
 *                   display mode
 * return : IMode = SIZ_EFF
 *          EffDaught - selected daughter
 *          HistSortOrder - selected sort order
 *             FREQ_SIZE
 *             SIZE_FREQ
 */
void GoSizRprdEff(void)
{   int abortflag;

    abortflag = 0;
    GoRprdEffDaught(&abortflag);
    if (!abortflag)
    {   SizeSortOrder(&abortflag, SIZ_EFF);
        if (!abortflag)
        {   if(!HistoInEffect())
               OpenGeneBanker();
            IMode = SIZ_EFF;
        }
    }
}

/*
 * GoRprdEffDaught - select 1st/2nd daughter for reproductive 
 *                   efficiency histogram
 * return : EffDaught - selected daughter
 */
void GoRprdEffDaught(int *abortflag)
{   int8_t answer;

    (*abortflag) = 0;
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Reprod Effic | 1-1st_daught  2-2nd_daught->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))),HLP_Y);
    switch(answer)
    {   case '1':
        EffDaught = 0;
        break;
    case '2':
        EffDaught = 1;
        break;
    default:
        (*abortflag) = 1;
        break;
    }
}

/*
 * GoGenRprdEff - for genotype reproductive efficiency histogram,
 *                select :
 *                   1st or 2nd daughter
 *                   sort order - freq/size or size/freq
 *                open gene banker
 *                set genotype reproductive efficiency histogram display mode
 * return : IMode = SIZ_EFF
 *          EffDaught - selected daughter
 *          HistSortOrder - selected sort order
 *             FREQ_SIZE
 *             SIZE_FREQ
 */
void GoGenRprdEff(void)
{   int abortflag;

    abortflag = 0;
    GoRprdEffDaught(&abortflag);
    if (!abortflag)
    {   GenSortOrder(&abortflag, GEN_EFF);
        if (!abortflag)
        {   if(!HistoInEffect())
                OpenGeneBanker();
            IMode = GEN_EFF;
        }
    }
}

/*
 * SizeSortOrder - specify size type histogram sorting order
 * 
 * return : HistSortOrder - selected sort order
 *             FREQ_SIZE
 *             SIZE_FREQ
 */
void SizeSortOrder(int *abortflag, int mode)
{   int8_t answer;

    (*abortflag) = 0;
    if (mode == SIZ_EFF)
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "sort order | f-effic/size  s-size/effic ->");
    else
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "sort order | f-freq/size  s-size/freq ->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    switch(answer)
    {   case 'f':  /* frequency/size */
        HistSortOrder = FREQ_SIZE;
        break;
    case 's':  /* size/frequency */
        HistSortOrder = SIZE_FREQ;
        break;
    default:
        (*abortflag) = 1;
        break;
    }
}

/*
 * GenSortOrder - specify genotype type histogram sorting order
 *
 * return : HistSortOrder - selected sort order
 *             FREQ_SIZE
 *             SIZE_FREQ
 */

/**********************************************************************
 * GenSortOrder - specify genome type histogram sorting order
 **********************************************************************/
void GenSortOrder(int *abortflag, int mode)
{   int8_t answer;

    (*abortflag) = 0;
    if (mode == GEN_EFF)
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "sort order | f-effic/gen  g-gen/effic ->");
    else
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "sort order | f-freq/gen  g-gen/freq ->");
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    switch (answer)
    {   case 'f':  /* frequency/genotype */
        HistSortOrder = FREQ_GEN;
        break;
    case 'g':  /* genotype/frequency */
        HistSortOrder = GEN_FREQ;
        break;
    default:
        (*abortflag) = 1;
        break;
    }
}

/*
 * GoMiscMore - misc menu
 *              access to 
 *                 histogram paging/scrolling menu
 *                 Tierra node on/off line
 */
void GoMiscMore(void)
{   int8_t  answer;

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "O-Histo Ctrl %s %s %s->",
   "", ""
#ifdef MEM_PROF
    ,"m-mem prof"
#else /* MEM_PROF */
    ,""
#endif /* MEM_PROF */
    );
    FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
    answer=(int8_t)FEGetch(HLP_X+strlen(
        (const char *)(&(Fbuf[0]))), HLP_Y);
    switch(answer)
    {   case 'O':                  /* Display Control */
            GoHistoCtrl();
            break;
#ifdef MEM_PROF
        case 'm':
            if (tfp_log)
                MemStatReport();
            break;
#endif /* MEM_PROF */
        default:
            break;
    }
    answer = ' ';
}


/*
 * HistoInEffect - check for histogram in effect
 * return : 0 - histogram not in effect
 *          1 - histogram is in effect
 */
int32_t HistoInEffect(void)
{   int32_t histoflag;

    switch(IMode){
        case SIZ_HIST:
        case SIZM_HIST:
        case GEN_HIST:
        case SIZ_EFF:
        case GEN_EFF:
            histoflag=1;
            break;
        default:
            histoflag=0;
            break;
    }
    return histoflag;
}

/*
 * kbhit - return TRUE if key is hit, otherwise return FALSE
 *
 * description
 *
 * Returns:
 */

/*
 * SetPlanMSG_Y - set message area starting line
 *
 * return : MSG_Y - message area starting line
 */
void SetPlanMSG_Y(void)
{
    MSG_Y=PLN_Y
#ifdef TIERRA
        +((IMode!=PLN_STATS)?0:(6+((GeneBnker)?1:0)
        ))
#endif /* TIERRA */
#ifdef MEM_PROF
        +1
#endif /* MEM_PROF */
        ;
}

/*
 * FECeol - Tierra frontend interface - clear to end of given line
 *
 * n - number of line to clear
 */
void FECeol(int32_t n)
{


}

static void CalcEntropy(double *gtypentrp, double *szclsentrp)
{   int32_t sizclsidx, szclspop, szclstot=0;
    double szclsfrq;

    int32_t gnotypidx, gtyppop, gtyptot=0;
    double gtypfrq;

    double log2=log(2.0);
    SList *slist;
    GList *g;

    (*gtypentrp)=0.0;
    (*szclsentrp)=0.0;

    for(sizclsidx=0;sizclsidx<siz_sl;sizclsidx++)
        if((slist=sl[sizclsidx]))
            if((szclspop=sl[sizclsidx]->num_c))
            {   szclstot+=szclspop;
                for(gnotypidx=0;gnotypidx<slist->a_num;gnotypidx++)
                    if(!TNULL(g=slist->g[gnotypidx]))
                        if((gtyppop=g->pop))
                            gtyptot+=gtyppop;
            }
    if(szclstot)
        for(sizclsidx=0;sizclsidx<siz_sl;sizclsidx++)
            if((slist=sl[sizclsidx]))
                if((szclspop=sl[sizclsidx]->num_c))
                {   szclsfrq=((double)szclspop)/((double)szclstot);
                    (*szclsentrp)+=(szclsfrq*(log(szclsfrq)/log2));
                    for(gnotypidx=0;gnotypidx<slist->a_num;gnotypidx++)
                        if(!TNULL(g=slist->g[gnotypidx]))
                            if((gtyppop=g->pop))
                            {   gtypfrq=((double)gtyppop)/((double)gtyptot);
                                (*gtypentrp)+=gtypfrq*(log(gtypfrq)/log2); 
                            }
                }
    (*gtypentrp)*=(-1.0);
    (*szclsentrp)*=(-1.0);
    return;
}
