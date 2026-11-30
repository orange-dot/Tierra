#define XDRBUFMAXSIZE 200000
#define MAXOFNLEN 255

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif /* HAVE_UNISTD_H */

#include "tierra.h"
#define EXTERN
#include "globals.h"
#undef   EXTERN
#include "soup_in.h"
#include "stralign.h"

typedef struct
{   FILE   *gasd_fp;
    head_t  gasd_head;
    indx_t *gasd_indx;
    Pgl     gasd_g;
    int     n;
} GenAlignSide;

typedef struct
{   char   *arg_prgnam;
    char   *(arg_files[NUMSTRINGS]);
    char   *(arg_genlbls[NUMSTRINGS]);
    int     arg_doall;
    double  arg_mtchwgt;
    double  arg_mismtchwgt;
    double  arg_gapopn;
    double  arg_gapext;
    double  arg_threshfact;
    int     arg_prtalign;
    int     arg_prtunalign;
    int     arg_useglist;
} args;

typedef struct
{   int            bktrc_execnt;
    GenAlignSide  *bktrc_UnknownSide;
    int            bktrc_useglist;
} BkTrcDat;

typedef struct
{   int            prald_dupgen;
    int            prald_execnt;
    GeneDefArr    *prald_unkgendef;
    int           *prald_fstlinprtd;
    int            prald_nancgenmtch;
    FILE          *prald_ofp;
    int            prald_prtalign;
    int            prald_prtunalign;
    GenDef        *prald_gdfelm;
    double         prald_mtchwgt;
    Instruction  **prald_bufs;
} PrtAlignDat;

int main (int argc,char **argv);
static GenAlignSide *OpenGenAlignSide (char *file,char *genlbl);
static void CloseGenAlignSide (GenAlignSide *GenAlignSideBuf);
static int8_t GetGbits (Pgl g,int idx,int trk,int useglist);
static void usage (args *argbuf);
static int getargs (int argc,char **argv,args *argbuf);
static void argdefaults (char **argv,args *argbuf);
static int PrintNewGenes (int trk,int16_t *genelkup,
    args *argbuf,GenAlignSide *UnknownSide,
    GeneDefArr *unkgendef,FILE *ofp);
static int FindGenDef (GeneDefArr *gendef,int genstrt,int genend);
static int newgensizcatcmp (const void *el1,const void *el2);
static void AddNewGeneSizeCat (GeneDefArr
    *newgensizcat,int genstrt,int genend);
static int NewGeneSizeCat (GeneDefArr *newgensizcat,
    int size,int trk,int useglist,int16_t *genelkup,
    GenAlignSide *UnknownSide);
static int GeneSetAlign (GeneDefArr *knwgendef,
    args *argbuf,int trk,int *fstlinprtd,
    GenAlignSide *UnknownSide,GenAlignSide *KnownSide,
    GeneDefArr *unkgendef,FILE *ofp);
static int FndIntUnkGenCorrLoc (
    match *F,int *ix,int *dims,
    int *genstrt,int *genend,GeneDefArr *unkgendef);
static int ChkPrtAlign (int nancgenmtch,
    match *F,int *ix,int *dims,GeneDefArr *gendef);
static int NextGenAlignSide (GenAlignSide *GenAlignSideBuf);
static void gdftitle (FILE *ofp,
    GenAlignSide *UnknownSide,GenAlignSide *KnownSide,
    args *argbuf);
static FILE *cretmpfil (char *filnam,char *prgnam);
static int mtchcompar (const void *a1,const void *a2);
static void bk_trc_init        (
    void *userdat,match *F,int *ix,
    int *dims,int inalign,int trk);
static void bk_trc_enter_align (
    void *userdat,match *F,int *ix,
    int *dims,int inalign,int trk);
static void bk_trc_leave_align (
    void *userdat,match *F,int *ix,
    int *dims,int inalign,int trk);
static void bk_trc_iteration   (
    void *userdat,match *F,int *ix,
    int *dims,int inalign,int trk);
static void prt_align_enteralign (
    void *userdat,match *F,int *ix,
    int *dims,int mtch_type);
static void prt_align_aligndtl (
    void *userdat,match *F,int *ix,
    int *dims, int mtch_type);
static void prt_align_exitalign (
    void *userdat,match *F,int *ix,
    int *dims,int mtch_type);

int main(int argc, char **argv)
{
    args argbuf;
    GenAlignSide *UnknownSide,*KnownSide;
    int trk,fstlinprtd=0,errflag=0;
    GeneDefArr gendef[NUMSTRINGS];
    int16_t *(genelkup[NUMSTRINGS]);
    FILE *ofp;
    char ofn[MAXOFNLEN],tmpn[MAXOFNLEN],*gendir;


    XDRBufMaxSize=XDRBUFMAXSIZE;

    enc_size_precomp();
    if(!getargs(argc,argv,&argbuf))
    {   GetAMap((int8_t *)"opcode.map");

        if((KnownSide=OpenGenAlignSide(
            (argbuf.arg_files)[KNOWNSIDE],
            (argbuf.arg_genlbls)[KNOWNSIDE])))
        {
            ReadGenDef(&(gendef[KNOWNSIDE]),
                &(genelkup[KNOWNSIDE]),
                KnownSide->gasd_head.size,&(KnownSide->
                gasd_g->gen.label[0]),(int8_t *)"");

            if((UnknownSide=OpenGenAlignSide(
                (argbuf.arg_files)[UNKNOWNSIDE],
                (argbuf.arg_genlbls)[UNKNOWNSIDE])))
            {   for(;;)
                {   if((ofp=cretmpfil(&(tmpn[0]),argbuf.arg_prgnam)))
                    {   gdftitle(ofp,UnknownSide,KnownSide,&argbuf);
                        for(trk=0;trk<PLOIDY;trk++)
                        {   InitDynArr((DynArr *)(&gendef[UNKNOWNSIDE]),
                                sizeof(GenDef),0);
            
                            if(!(errflag=GeneSetAlign(
                                &(gendef[KNOWNSIDE]),
                                &argbuf,trk,&fstlinprtd,
                                UnknownSide,KnownSide,
                                &(gendef[UNKNOWNSIDE]),ofp)))
                            {   BldGenLkup(&(gendef[UNKNOWNSIDE]),
                                    &(genelkup[UNKNOWNSIDE]),
                                    UnknownSide->gasd_head.size);
                
                                /* print new genes */
                                errflag=PrintNewGenes(trk,genelkup[
                                    UNKNOWNSIDE],&argbuf,UnknownSide,
                                    &(gendef[UNKNOWNSIDE]),ofp);
                
                                FreeGenDef(&(gendef[UNKNOWNSIDE]),
                                    &(genelkup[UNKNOWNSIDE]),
                                    UnknownSide->gasd_head.size);
                            }
                            if(errflag)
                                break;
                        }
                        fclose(ofp);
                        if(!errflag)
                        {   if((gendir=(char *)getdirnam((int8_t *)(argbuf.
                                arg_files)[UNKNOWNSIDE])))
                            {   snprintf(&(ofn[0]), TARRAYSIZE(ofn),"%s%.4d%s.gdf",gendir,
                                    UnknownSide->gasd_g->gen.size,
                                    UnknownSide->gasd_g->gen.label);
                                rename(&(tmpn[0]),&(ofn[0]));
                                free(gendir);
                            }
                            else
                            {   unlink(&(tmpn[0]));
                                errflag=1;
                            }
                        }
                        else
                            unlink(&(tmpn[0]));
                    }
                    else
                    {   perror(argv[0]);
                        errflag=1;
                    }
                    if(errflag)
                        break;
                    else if(!(argbuf.arg_doall))
                        break;
                    else if((errflag=NextGenAlignSide(UnknownSide)))
                        break;
                }
                CloseGenAlignSide(UnknownSide);
            }
            else
                errflag=1;

            FreeGenDef(&(gendef[KNOWNSIDE]),
                &(genelkup[KNOWNSIDE]),
                KnownSide->gasd_head.size);
            CloseGenAlignSide(KnownSide);
        }
        else
            errflag=1;
    }
    return 0;
}

static GenAlignSide *OpenGenAlignSide(char *file, char *genlbl)
{   int errflag=0;
    GenAlignSide *GenAlignSideBuf;
    if((GenAlignSideBuf=(GenAlignSide *)
        malloc(sizeof(GenAlignSide))))
    {   if((GenAlignSideBuf->gasd_fp=fopen(file,"rb")))
        {   GenAlignSideBuf->gasd_head=
                read_head(GenAlignSideBuf->gasd_fp);
            GenAlignSideBuf->gasd_indx=
                read_indx(GenAlignSideBuf->gasd_fp,
                &(GenAlignSideBuf->gasd_head));
            if(((GenAlignSideBuf->n)=(
                strlen(genlbl))?find_gen(
                GenAlignSideBuf->gasd_indx,
                (int8_t *)genlbl,GenAlignSideBuf->
                gasd_head.n):0)<(GenAlignSideBuf->
                gasd_head.n))
            {   if(!(GenAlignSideBuf->gasd_g=
                    get_gen(GenAlignSideBuf->gasd_fp,
                    &(GenAlignSideBuf->gasd_head),
                    &((GenAlignSideBuf->gasd_indx)[
                    GenAlignSideBuf->n]),GenAlignSideBuf->n)))
                    errflag=1;
            }
            else
                errflag=1;
            if(errflag)
            {   free(GenAlignSideBuf->gasd_indx);
                fclose(GenAlignSideBuf->gasd_fp);
            }
        }
        else
        {   perror("OpenGenAlignSide");
            errflag=1;
        }
        if(errflag)
        {   free(GenAlignSideBuf);
            GenAlignSideBuf=NULL;
        }
    }
    else
    {   perror("OpenGenAlignSide");
        errflag=1;
    }
    return GenAlignSideBuf;
}

static void CloseGenAlignSide(GenAlignSide *GenAlignSideBuf)
{   FreeGen(GenAlignSideBuf->gasd_g);
    free(GenAlignSideBuf->gasd_indx);
    fclose(GenAlignSideBuf->gasd_fp);
    free(GenAlignSideBuf);
}

static int8_t GetGbits(Pgl g, int idx, int trk, int useglist)
{   int8_t gbits=0;

    if(idx>=0)
    {   if(g->glst_thrdanadat.mtad_codsegbti.mgda_segbti)
        {   if(idx<((int)(g->glst_thrdanadat.
                mtad_codsegbti.mgda_ctrl.dync_elmaloc)))
                if(g->glst_thrdanadat.
                    mtad_codsegbti.mgda_segbti[idx])
                {   gbits=g->glst_thrdanadat.
                        mtad_codsegbti.mgda_segbti[idx][trk].
                        mgdt_gbdt.gdt_gbits;
                }
        }
        else if(useglist)
        {
            gbits=g->gbits[idx];
        }
    }
    return gbits;
}

static void usage(args *argbuf)
{   printf("%s <unknown genebank archive>\n",argbuf->arg_prgnam);
    printf("         [-ul  <unknown genome label   (%8s) ]\n",
        (!strlen(&((argbuf->arg_genlbls)
        [UNKNOWNSIDE][0])))?("do all"):
        &((argbuf->arg_genlbls)[UNKNOWNSIDE][0]));
    printf("         [-kg  <known genebank archive (%8s)>]\n",
        &((argbuf->arg_files)[KNOWNSIDE][0]));
    printf("         [-kl  <known genome label     (%8s) ]\n",
        (!strlen(&((argbuf->arg_genlbls)
        [KNOWNSIDE][0])))?("use 1st"):
        &((argbuf->arg_genlbls)[KNOWNSIDE][0]));
    printf("         [-tf  <threshold factor       (%8.3f)>]\n",
        argbuf->arg_threshfact);
    printf("         [-maw <match weight           (%8.3f)>]\n",
        argbuf->arg_mtchwgt);
    printf("         [-miw <mismatch weight        (%8.3f)>]\n",
        argbuf->arg_mismtchwgt);
    printf("         [-go  <gap open               (%8.3f)>]\n",
        argbuf->arg_gapopn);
    printf("         [-ge  <gap ext                (%8.3f)>]\n",
        argbuf->arg_gapext);
    printf("         [-pa                          (%8s)>]\n",
        (argbuf->arg_prtalign)?"yes":"no");
    printf("         [-ug                          (%8s)>]\n",
        (argbuf->arg_useglist)?"yes":"no");
    printf("\n");
    printf("-pa = print alignment\n");
    printf("-ug = use Glist gbits if no thread analysis data\n");
    printf("\n");
}

static void argdefaults(char **argv, args *argbuf)
{   argbuf->arg_prgnam=argv[0];
    argbuf->arg_files[UNKNOWNSIDE]="";
    argbuf->arg_files[KNOWNSIDE]="0960.gen";
    argbuf->arg_genlbls[UNKNOWNSIDE]="";
    (argbuf->arg_doall)=(strlen((argbuf->
        arg_genlbls)[UNKNOWNSIDE]))?0:1;
    argbuf->arg_genlbls[KNOWNSIDE]="";
    argbuf->arg_threshfact=0.5;
    argbuf->arg_mtchwgt=1.0;
    argbuf->arg_mismtchwgt=-1.0;
    argbuf->arg_gapopn=-1.0;
    argbuf->arg_gapext=-0.2;
    argbuf->arg_prtalign=0;
    argbuf->arg_prtunalign=0;
    argbuf->arg_useglist=0;
}

static int getargs(int argc, char **argv, args *argbuf)
{   int i,exitflag=0;
    argdefaults(argv,argbuf);
    if(argc>1)
    {   for(i=1;i<argc;i++)
        {   if(argv[i][0]=='-')
            {   if(!strcmp(&(argv[i][1]),"ul"))
                {   (argbuf->arg_genlbls)[UNKNOWNSIDE]=argv[++i];
                    (argbuf->arg_doall)=(strlen((argbuf->
                        arg_genlbls)[UNKNOWNSIDE]))?0:1;
                }
                else if(!strcmp(&(argv[i][1]),"kg"))
                    (argbuf->arg_files)[KNOWNSIDE]=argv[++i];
                else if(!strcmp(&(argv[i][1]),"kl"))
                    (argbuf->arg_genlbls)[KNOWNSIDE]=argv[++i];
                else if(!strcmp(&(argv[i][1]),"tf"))
                    (argbuf->arg_threshfact)=atof(argv[++i]);
                else if(!strcmp(&(argv[i][1]),"maw"))
                    (argbuf->arg_mtchwgt)=atof(argv[++i]);
                else if(!strcmp(&(argv[i][1]),"miw"))
                    (argbuf->arg_mismtchwgt)=atof(argv[++i]);
                else if(!strcmp(&(argv[i][1]),"go"))
                    (argbuf->arg_gapopn)=atof(argv[++i]);
                else if(!strcmp(&(argv[i][1]),"ge"))
                    (argbuf->arg_gapext)=atof(argv[++i]);
                else if(!strcmp(&(argv[i][1]),"pa"))
                    (argbuf->arg_prtalign)=1;
                else if(!strcmp(&(argv[i][1]),"ug"))
                    (argbuf->arg_useglist)=1;
                else
                {   usage(argbuf);
                    exitflag=1;
                    break;
                }
            }
            else
                (argbuf->arg_files)[UNKNOWNSIDE]=argv[i];
        }
    }
    else
    {   usage(argbuf);
        exitflag=1;
    }
    return exitflag;
}

static int PrintNewGenes(int trk, int16_t *genelkup, args *argbuf,
    GenAlignSide *UnknownSide, GeneDefArr *unkgendef, FILE *ofp)
{   GeneDefArr newgensizcat;
    int fstlinprtd=0,errflag=0;

    if(!(errflag=NewGeneSizeCat(&newgensizcat,UnknownSide->gasd_head.size,
        trk,argbuf->arg_useglist,genelkup,UnknownSide)))
    {   errflag=GeneSetAlign(&newgensizcat,
            argbuf,trk,&fstlinprtd,UnknownSide,
            UnknownSide,unkgendef,ofp);

        FreeGenDef(&newgensizcat,NULL,0);
    }
    return errflag;
}

static int FindGenDef(GeneDefArr *gendef, int genstrt, int genend)
{   int i;
    GenDef *gdfelm;
    for(i=0;i<(gendef->gdf_ctrl.dync_elmused);i++)
    {   gdfelm=&(gendef->gdf_array[i]);
        if((genend>=(gdfelm->gdf_start))&&
            (genstrt<=(gdfelm->gdf_end)))
            break;
    }
    return((i<(gendef->gdf_ctrl.dync_elmused))?i:-1);
}

static int NewGeneSizeCat(GeneDefArr *newgensizcat, int size, int trk,
    int useglist, int16_t *genelkup, GenAlignSide *UnknownSide)
{   int i,fstgen=0,genstrt=0,genend=0,gencnt=0,errflag=0;
    char gdfnam[MAXGENDEFLINLEN];

    InitDynArr((DynArr *)newgensizcat,sizeof(GenDef),0);
    for(i=0;i<size;i++)
        if(GetGbits(UnknownSide->gasd_g,i,trk,useglist)&0x1)
            if(genelkup[i]<0)
            {   if(!fstgen)
                {  genend=genstrt=i;
                   fstgen=1;
                }
                else if(i==(genend+1))
                    genend=i;
                else
                {   AddNewGeneSizeCat(newgensizcat,genstrt,genend);
                    genend=genstrt=i;
                }
            }
    if(fstgen)
        AddNewGeneSizeCat(newgensizcat,genstrt,genend);
    qsort(newgensizcat->gdf_array,newgensizcat->
        gdf_ctrl.dync_elmused,sizeof(GenDef),newgensizcatcmp);
    for(i=0;i<(newgensizcat->gdf_ctrl.dync_elmused);i++)
    {   snprintf(&(gdfnam[0]), TARRAYSIZE(gdfnam),"%s%d","gene",++gencnt);
        if(!(newgensizcat->gdf_array[i].gdf_name=
            calloc(strlen(&(gdfnam[0]))+1,sizeof(int8_t))))
        {   perror("NewGeneSizeCat");
            errflag=1;
            break;
        }
    }
    if(errflag)
        FreeGenDef(newgensizcat,NULL,0);
    return errflag;
}

static void AddNewGeneSizeCat(GeneDefArr *newgensizcat, int genstrt,
    int genend)
{   int genlen;
    char cmnt[MAXGENDEFLINLEN];
    genlen=(genend-genstrt)+1;
    snprintf(&(cmnt[0]), TARRAYSIZE(cmnt),"; primary is %d instr",genlen);
    AddGenDef(newgensizcat,NULL,(int8_t *)(&(cmnt[0])),genstrt,genend,0);
}

static int newgensizcatcmp(const void *el1, const void *el2)
{   int gdfstart1=((GenDef *)el1)->gdf_start;
    int gdfstart2=((GenDef *)el2)->gdf_start;

    int gensize1=((((GenDef *)el1)->gdf_end)-gdfstart1)+1;
    int gensize2=((((GenDef *)el2)->gdf_end)-gdfstart2)+1;
    return((gensize1<gensize2)?1:
        ((gensize1==gensize2)?
        ((gdfstart1<gdfstart2)?-1:
        ((gdfstart1==gdfstart2)?0:1)):-1));
}

static int GeneSetAlign(GeneDefArr *knwgendef, args *argbuf, int trk,
    int *fstlinprtd, GenAlignSide *UnknownSide, GenAlignSide *KnownSide,
    GeneDefArr *unkgendef, FILE *ofp)
{   int geneidx,dims[NUMSTRINGS],errflag=0,
        domatch,nancgenmtch,gencnt=0;
    GenDef *gdfelm;
    Instruction *(bufs[NUMSTRINGS]);
    match *F;
    char gdfnam[MAXGENDEFLINLEN];
    BkTrcDat stralnusrdat;
    PrtAlignDat prtalnusrdat;

    bufs[UNKNOWNSIDE]=UnknownSide->gasd_g->genome;
    dims[UNKNOWNSIDE]=UnknownSide->gasd_head.size;
    nancgenmtch=(UnknownSide==KnownSide)?1:0;

    for(geneidx=0;geneidx<(knwgendef->
        gdf_ctrl.dync_elmused);geneidx++)
    {   gdfelm=&(knwgendef->gdf_array[geneidx]);
        gdfelm->gdf_cnt=0;
        bufs[KNOWNSIDE]=&((KnownSide->gasd_g->
            genome)[gdfelm->gdf_start]);
        dims[KNOWNSIDE]=((gdfelm->gdf_end)-
            (gdfelm->gdf_start))+1;

        domatch=1;
        if(nancgenmtch)
        {   if(FindGenDef(unkgendef,gdfelm->
                gdf_start,gdfelm->gdf_end)>=0)
                domatch=0;
            else
            {   snprintf(&(gdfnam[0]), TARRAYSIZE(gdfnam),"%s%d","gene",++gencnt);
                if((gdfelm->gdf_name=calloc(
                    strlen(&(gdfnam[0]))+1,1)))
                    tstrcpy((char *)(gdfelm->gdf_name),
                        (const char *)(&(gdfnam[0])), strlen(&(gdfnam[0]))+1);
                else
                {   perror("GeneSetAlign");
                    errflag=1;
                    break;
                }
            }
        }

        if(domatch)
        {   stralnusrdat.bktrc_UnknownSide=UnknownSide;
            stralnusrdat.bktrc_useglist=argbuf->arg_useglist;
            if((F=(match *)stralign((void **)(&(bufs[0])),
                &(dims[0]),&mtchcompar,
                argbuf->arg_threshfact,argbuf->arg_mtchwgt,
                argbuf->arg_mismtchwgt,argbuf->arg_gapopn,
                argbuf->arg_gapext,trk,sizeof(Inst),&stralnusrdat,
                &bk_trc_init,&bk_trc_enter_align,
                &bk_trc_leave_align,&bk_trc_iteration)))
            {
                /* print alignment */
                prtalnusrdat.prald_unkgendef=unkgendef;
                prtalnusrdat.prald_nancgenmtch=nancgenmtch;
                prtalnusrdat.prald_ofp=ofp;
                prtalnusrdat.prald_prtalign=argbuf->arg_prtalign;
                prtalnusrdat.prald_prtunalign=argbuf->arg_prtunalign;
                prtalnusrdat.prald_gdfelm=gdfelm;
                prtalnusrdat.prald_mtchwgt=argbuf->arg_mtchwgt;
                prtalnusrdat.prald_bufs=&(bufs[0]);
                prtalnusrdat.prald_fstlinprtd=fstlinprtd;
                PrtStrAlign(F,&(dims[0]),&prtalnusrdat,
                    &prt_align_enteralign,&prt_align_aligndtl,
                    &prt_align_exitalign);
                free(F);
            }
            else
            {   perror("GeneSetAlign");
                errflag=1;
                break;
            }
        }
    }
    return errflag;
}

static int FndIntUnkGenCorrLoc(match *F, int *ix, int *dims, int *genstrt,
    int *genend, GeneDefArr *unkgendef)
{   int locfnd=0;
    (*genstrt)=(ix[UNKNOWNSIDE]>0)?ix[UNKNOWNSIDE]-1:0;
    (*genend)=((F[sb(ix[UNKNOWNSIDE],
        ix[KNOWNSIDE])].mtch_endix)>0)?
        (F[sb(ix[UNKNOWNSIDE],ix[KNOWNSIDE])].
        mtch_endix-1):0;
    if(FindGenDef(unkgendef,*genstrt,*genend)>=0)
       locfnd=1;
    return locfnd;
}

static int ChkPrtAlign(int nancgenmtch, match *F, int *ix, int *dims,
    GeneDefArr *gendef)
{   int prtalign,genstrt,genend;
    prtalign=1;
    if(nancgenmtch)
        if(FndIntUnkGenCorrLoc(
            F,&(ix[0]),dims,
            &genstrt,&genend,gendef))
            if(((ix[UNKNOWNSIDE]-1)<genstrt)||
                ((ix[UNKNOWNSIDE]-1)>genend))
                if(FindGenDef(gendef,ix[UNKNOWNSIDE]-1,
                    ix[UNKNOWNSIDE]-1)>=0)
                    prtalign=0;
    return prtalign;
}

static int NextGenAlignSide(GenAlignSide *GenAlignSideBuf)
{   int errflag=0;
    if(((GenAlignSideBuf->n))<
        ((GenAlignSideBuf->gasd_head.n)-1))
    {   (GenAlignSideBuf->n)++;
        FreeGen(GenAlignSideBuf->gasd_g);
        if(!((GenAlignSideBuf->gasd_g)=
            get_gen(GenAlignSideBuf->gasd_fp,
            &(GenAlignSideBuf->gasd_head),
            &((GenAlignSideBuf->gasd_indx)[
            GenAlignSideBuf->n]),
            GenAlignSideBuf->n)))
            errflag=1;
    }
    else
        errflag=1;
    return errflag;
}

static void gdftitle(FILE *ofp, GenAlignSide *UnknownSide,
    GenAlignSide *KnownSide, args *argbuf)
{
    printf("%.4d%s\n",
        UnknownSide->gasd_g->gen.size,
        UnknownSide->gasd_g->gen.label);

    fprintf(ofp,"; gene definitions for %.4d%s\n",
        UnknownSide->gasd_g->gen.size,
        UnknownSide->gasd_g->gen.label);

    fprintf(ofp,"; file name : %s\n",
        (argbuf->arg_files)[UNKNOWNSIDE]);

    fprintf(ofp,
        "; standard genotype used : %.4d%s\n",
        KnownSide->gasd_g->gen.size,
        KnownSide->gasd_g->gen.label);
    fprintf(ofp,
        "; threshold factor       = %8.3f\n",
        argbuf->arg_threshfact);
    fprintf(ofp,
        "; match weight           = %8.3f\n",
        argbuf->arg_mtchwgt);
    fprintf(ofp,
        "; mismatch weight        = %8.3f\n",
        argbuf->arg_mismtchwgt);
    fprintf(ofp,
        "; gap open               = %8.3f\n",
        argbuf->arg_gapopn);
    fprintf(ofp,
        "; gap ext                = %8.3f\n",
        argbuf->arg_gapext);
    if(UnknownSide->gasd_g->glst_thrdanadat.
        mtad_codsegbti.mgda_segbti)
        fprintf(ofp,"; note: thread analysis data used\n");
    else
    {   fprintf(ofp,"; note: thread analysis data not used,");
        fprintf(ofp," table may be incomplete\n");
    }
}

static FILE *cretmpfil(char *filnam, char *prgnam)
{   FILE *filptr=NULL;
    int fd;

        snprintf(filnam, MAXOFNLEN,"%s.XXXXXX",prgnam);    /* tmpn[MAXOFNLEN] */
        if((fd=mkstemp(filnam))>=0)
        {   if(!(filptr=fdopen(fd,"w")))
            {   close(fd);
                unlink(filnam);
            }
        }
    return filptr;
}

static int mtchcompar(const void *a1,const void *a2)
{   return(((*((Inst *)a1))==(*((Inst *)a2)))?1:0);
}

static void bk_trc_init(void *userdat, match *F, int *ix, int *dims,
    int inalign, int trk)
{   ((BkTrcDat *)userdat)->bktrc_execnt=0;
}

static void bk_trc_iteration(void *userdat, match *F, int *ix, int *dims,
    int inalign, int trk)
{   if(inalign)
        if(GetGbits(((BkTrcDat *)userdat)->
            bktrc_UnknownSide->gasd_g,ix[UNKNOWNSIDE]-1,trk,
            ((BkTrcDat *)userdat)->bktrc_useglist)&0x1)
            (((BkTrcDat *)userdat)->bktrc_execnt)++;
}

static void bk_trc_enter_align(void *userdat, match *F, int *ix, int *dims,
    int inalign, int trk)
{   ((BkTrcDat *)userdat)->bktrc_execnt=0;
}

static void bk_trc_leave_align(void *userdat, match *F, int *ix, int *dims,
    int inalign, int trk)
{   F[sb(ix[UNKNOWNSIDE],ix[KNOWNSIDE])].
        mtch_execnt=((BkTrcDat *)userdat)->bktrc_execnt;
}

static void prt_align_enteralign(void *userdat, match *F, int *ix, int *dims,
    int mtch_type)
{   int genstrt,genend;
    char gdfnam[MAXGENDEFLINLEN],cmnt[MAXGENDEFLINLEN];
    double matchratio;

    ((PrtAlignDat *)userdat)->prald_dupgen=0;
    if(((((PrtAlignDat *)userdat)->
        prald_execnt)=F[sb(ix[UNKNOWNSIDE],
        ix[KNOWNSIDE])].mtch_execnt))
    {   if(!((((PrtAlignDat *)userdat)->
            prald_dupgen)=FndIntUnkGenCorrLoc(
            F,ix,dims,&genstrt,&genend,
            ((PrtAlignDat *)userdat)->
            prald_unkgendef)))
        {
            if(!(*(((PrtAlignDat *)userdat)->
                prald_fstlinprtd)))
            {   (*(((PrtAlignDat *)userdat)->
                    prald_fstlinprtd))=1;
                if(((PrtAlignDat *)userdat)->
                    prald_nancgenmtch)
                    fprintf(((PrtAlignDat *)userdat)->prald_ofp,
                        "\n; unmatched executed fragments\n");
            }
            else
            {   if(((PrtAlignDat *)userdat)->
                    prald_prtalign)
                    fprintf(((PrtAlignDat *)userdat)->
                        prald_ofp,"\n\n");
            }
            if(!(((PrtAlignDat *)userdat)->
                prald_gdfelm->gdf_cnt))
                snprintf(&(gdfnam[0]), TARRAYSIZE(gdfnam),"%s",
                    ((PrtAlignDat *)userdat)->
                    prald_gdfelm->gdf_name);
            else
                snprintf(&(gdfnam[0]), TARRAYSIZE(gdfnam),"%s_%d",
                    ((PrtAlignDat *)userdat)->
                    prald_gdfelm->gdf_name,
                    ((PrtAlignDat *)userdat)->
                    prald_gdfelm->gdf_cnt);
            (((PrtAlignDat *)userdat)->
                prald_gdfelm->gdf_cnt)++;
            fprintf(((PrtAlignDat *)userdat)->
                prald_ofp,"%-15s %6d %6d %1d",
                &(gdfnam[0]),genstrt,genend,
                ((PrtAlignDat *)userdat)->
                prald_gdfelm->gdf_typ);
        
            matchratio=(F[sb(ix[UNKNOWNSIDE],
                ix[KNOWNSIDE])].mtch_alignscore)/
                (((double)(dims[KNOWNSIDE]))*
                (((PrtAlignDat *)userdat)->
                prald_mtchwgt));
        
            if(((PrtAlignDat *)userdat)->
                prald_prtalign&&(!(((
                PrtAlignDat *)userdat)->
                prald_nancgenmtch)))
                fprintf(((PrtAlignDat *)userdat)->
                    prald_ofp," %6.2f",matchratio);
        
            if(((PrtAlignDat *)userdat)->prald_nancgenmtch)
            {   snprintf(&(cmnt[0]), TARRAYSIZE(cmnt),
                    "; match=%6.2f  len=%d",
                    matchratio,(genend-genstrt)+1);
                fprintf(((PrtAlignDat *)userdat)->
                    prald_ofp," %s\n",&(cmnt[0]));
            }
            else
                fprintf(((PrtAlignDat *)userdat)->
                    prald_ofp," %s\n",
                    ((PrtAlignDat *)userdat)->
                    prald_gdfelm->gdf_cmnt);
        
            if(((PrtAlignDat *)userdat)->prald_prtalign)
                fprintf(((PrtAlignDat *)userdat)->prald_ofp,
                    "-------------------------------------\n");
            AddGenDef(((PrtAlignDat *)userdat)->
                prald_unkgendef,(int8_t *)(&(gdfnam[0])),
                (((PrtAlignDat *)userdat)->
                prald_nancgenmtch)?((int8_t *)&(cmnt[0])):
                ((int8_t *)(((PrtAlignDat *)userdat)->
                prald_gdfelm->gdf_cmnt)),
                genstrt,genend,((PrtAlignDat *)userdat)->
                prald_gdfelm->gdf_typ);
        }
    }
}

static void prt_align_aligndtl(void *userdat, match *F, int *ix, int *dims,
    int mtch_type)
{   char *(mne[NUMSTRINGS]);
    if(mtch_type==ALIGN)
    {   if((((PrtAlignDat *)userdat)->
            prald_execnt)&&(((PrtAlignDat *)userdat)->
            prald_prtalign)&&
            (!(((PrtAlignDat *)userdat)->
            prald_dupgen))&&(ChkPrtAlign(
            (((PrtAlignDat *)userdat)->prald_nancgenmtch),F,
            &(ix[0]),dims,((PrtAlignDat *)userdat)->
            prald_unkgendef)))
        {   mne[UNKNOWNSIDE]=(char *)&(id[(unsigned int)
                (((((PrtAlignDat *)userdat)->
                prald_bufs)[UNKNOWNSIDE][ix[UNKNOWNSIDE]-1]
                )%InstNum)].mn[0]);
    
            mne[KNOWNSIDE]=(char *)&(id[(unsigned int)
                (((((PrtAlignDat *)userdat)->
                prald_bufs)[KNOWNSIDE][ix[KNOWNSIDE]-1]
                )%InstNum)].mn[0]);
            fprintf(((PrtAlignDat *)userdat)->
                prald_ofp,"%6d:%-10s %c %6d:%-10s\n",
                ix[UNKNOWNSIDE]-1,mne[UNKNOWNSIDE],
                (strcmp(mne[0],mne[1]))?'*':' ',
                ix[KNOWNSIDE]-1,mne[KNOWNSIDE]);
        }
    }
    else if(mtch_type==GAP1)
    {   if((((PrtAlignDat *)userdat)->
            prald_execnt)&&(((PrtAlignDat *)
            userdat)->prald_prtalign)&&
            (!(((PrtAlignDat *)userdat)->
            prald_dupgen))&&(ChkPrtAlign(
            ((PrtAlignDat *)userdat)->
            prald_nancgenmtch,F,&(ix[0]),dims,
            ((PrtAlignDat *)userdat)->prald_unkgendef)))
            fprintf(((PrtAlignDat *)userdat)->
                prald_ofp,"%6d:%-10s   %6s:%-10c\n",
                ix[UNKNOWNSIDE]-1,
                &(id[(unsigned int)(((((
                PrtAlignDat *)userdat)->
                prald_bufs)[UNKNOWNSIDE]
                [ix[UNKNOWNSIDE]-1]
                )%InstNum)].mn[0])," ",'-');

    }
    else if((mtch_type==GAP0)&&(ix[KNOWNSIDE]!=0))
        if((((PrtAlignDat *)userdat)->
            prald_execnt)&&(((PrtAlignDat *)
            userdat)->prald_prtalign)&&
            (!(((PrtAlignDat *)userdat)->
            prald_dupgen))&&(ChkPrtAlign(
            ((PrtAlignDat *)userdat)->
            prald_nancgenmtch,F,&(ix[0]),dims,
            ((PrtAlignDat *)userdat)->prald_unkgendef)))
            fprintf(((PrtAlignDat *)userdat)->
                prald_ofp,"%6s:%-10c   %6d:%-10s\n",
                " ",'-',ix[KNOWNSIDE]-1 ,
                &(id[(unsigned int)(((((
                PrtAlignDat *)userdat)->
                prald_bufs)[KNOWNSIDE][ix[KNOWNSIDE]-1]
                )%InstNum)].mn[0]));
}

static void prt_align_exitalign(void *userdat, match *F, int *ix, int *dims,
    int mtch_type)
{   (((PrtAlignDat *)userdat)->prald_execnt)=0;
    if((((PrtAlignDat *)userdat)->
        prald_prtalign)&&(((PrtAlignDat *)userdat)->
        prald_prtunalign))
    {   fprintf(((PrtAlignDat *)userdat)->prald_ofp,
            "\nunaligned\n");
        fprintf(((PrtAlignDat *)userdat)->prald_ofp,
            "-------------------------------------\n");
    }
    if((((PrtAlignDat *)userdat)->prald_prtalign)&&
        (((PrtAlignDat *)userdat)->prald_prtunalign))
        fprintf(((PrtAlignDat *)userdat)->prald_ofp,
            "%6d:%-10s   %6s:%-10c\n",
            ix[UNKNOWNSIDE]-1,
            &(id[(unsigned int)(((((PrtAlignDat *)
            userdat)->prald_bufs)[UNKNOWNSIDE]
            [ix[UNKNOWNSIDE]-1]
            )%InstNum)].mn[0])," ",'.');
}
