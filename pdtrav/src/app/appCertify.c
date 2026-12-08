/**CFile***********************************************************************

  FileName    [appCertify.c]

  PackageName [app]

  Synopsis    [Functions to handle a proof certification]

  Description []

  SeeAlso     []

  Author      [Gianpiero Cabodi]

  Copyright [  Copyright (c) 2001 by Politecnico di Torino.
    All Rights Reserved. This software is for educational purposes only.
    Permission is given to academic institutions to use, copy, and modify
    this software and its documentation provided that this introductory
    message is not removed, that this software and its documentation is
    used for the institutions' internal research and educational purposes,
    and that no monies are exchanged. No guarantee is expressed or implied
    by the distribution of this code.
    Send bug-reports and/or questions to: cabodi@polito.it. ]

  Revision    []

******************************************************************************/

#include "appInt.h"

/*---------------------------------------------------------------------------*/
/* Constant declarations                                                     */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* Stucture declarations                                                     */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* Type declarations                                                         */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* Variable declarations                                                     */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* Macro declarations                                                        */
/*---------------------------------------------------------------------------*/

/**AutomaticStart*************************************************************/

/*---------------------------------------------------------------------------*/
/* Static function prototypes                                                */
/*---------------------------------------------------------------------------*/

/**AutomaticEnd***************************************************************/

/*---------------------------------------------------------------------------*/
/* Definition of internal functions                                          */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* Definition of exported functions                                          */
/*---------------------------------------------------------------------------*/

/**Function********************************************************************
  Synopsis    [Main program of certify app.]
  Description [Main program of certify app.]
  SideEffects []
  SeeAlso     []
******************************************************************************/
int App_Certify (
  int argc,
  char *argv[]
) {
  App_Mgr_t *appMgr;
  
  char *fsmName = NULL;
  char *invarName = NULL;
  char *invarStoreName = NULL;
  char *simpInvarName = NULL;
  int frameK = 1;
  int tDecompK = 0;
  int itpK = 0;
  int effort=0;
  int coi=0;
  
  Pdtutil_OptList_t *certOpt = Pdtutil_OptListCreate(Pdt_OptTrav_c);

  printf("certify app:");
  for (int i=0; i<argc; i++) {
    printf(" %s", argv[i]);
    if (strcmp(argv[i],"-s")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing file name for simplification invariant (-s)\n");
        return 0;
      }
      simpInvarName = argv[i];
      Pdtutil_OptListIns(certOpt, eTravOpt, Pdt_TravCertSimpInvar_c, pchar,
			 simpInvarName);
    }
    else if (strcmp(argv[i],"-e")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing effort value (-f)\n");
        return 0;
      }
      effort = atoi(argv[i]);
      Pdtutil_OptListIns(certOpt, eTravOpt, Pdt_TravCertEffort_c, inum, effort);
    }
    else if (strcmp(argv[i],"-c")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing coi value (-c)\n");
        return 0;
      }
      coi = atoi(argv[i]);
    }
    else if (strcmp(argv[i],"-f")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing phase/frame k value (-f)\n");
        return 0;
      }
      frameK = atoi(argv[i]);
      Pdtutil_OptListIns(certOpt, eTravOpt, Pdt_TravCertFramesK_c, inum, frameK);
    }
    else if (strcmp(argv[i],"-t")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing temporal decomp k value (-t)\n");
        return 0;
      }
      tDecompK = atoi(argv[i]);
      Pdtutil_OptListIns(certOpt, eTravOpt, Pdt_TravCertTDecompK_c, inum, tDecompK);
    }
    else if (strcmp(argv[i],"-i")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing interpolation k value (-i)\n");
        return 0;
      }
      itpK = atoi(argv[i]);
      Pdtutil_OptListIns(certOpt, eTravOpt, Pdt_TravCertItpK_c, inum, itpK);
    }
    else if (strcmp(argv[i],"-w")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing write invar file name\n");
        return 0;
      }
      invarStoreName = argv[i];
      Pdtutil_OptListIns(certOpt, eTravOpt, Pdt_TravCertInvarOut_c, inum, 1);
    }
    else if (strcmp(argv[i],"-r")==0) {
      i++;
      if (i>=argc) {
        printf("\nmissing retime file name\n");
        return 0;
      }
      Pdtutil_OptListIns(certOpt, eTravOpt, Pdt_TravCertRetimeName_c, pchar, argv[i]);
    }
    else if (fsmName==NULL) {
      fsmName = argv[i];
    }
    else if (invarName==NULL) {
      invarName = argv[i];
    }
    else {
      printf("\nunknown argument/option: %s\n", argv[i]);
    }
  }
  printf("\n");

  if (argc<2) {
    printf("missing arguments - certify app needs at least two parameters\n");
    printf("<model (aiger)> <invar (aiger)>\n");
    return 0;
  }

  appMgr = App_MgrInit("certify", App_TaskCertify_c);
  if (Fsm_MgrLoadAiger(&appMgr->fsmMgr, appMgr->ddiMgr, fsmName, NULL, NULL,
                       Pdtutil_VariableOrderDefault_c) == 1) {
    fprintf(stderr, "-- FSM Loading Error.\n");
    exit(EXIT_FAILURE);
  }
  Ddi_Bdd_t *invarspec = Ddi_BddarrayRead(Fsm_MgrReadLambdaBDD(appMgr->fsmMgr),0); 
  Ddi_BddNotAcc(invarspec);

  Ddi_Bddarray_t *invarArray = Ddi_AigarrayNetLoadAiger(appMgr->ddiMgr,
                           NULL, invarName);
  if (simpInvarName != NULL) {
    Ddi_Vararray_t *vars = Ddi_VararrayDup(Fsm_MgrReadVarI(appMgr->fsmMgr));
    Ddi_VararrayAppend(vars,Fsm_MgrReadVarPS(appMgr->fsmMgr));
    Ddi_Bddarray_t *extraInvarArray = Ddi_AigarrayNetLoadAigerMapVars(
      appMgr->ddiMgr, NULL, vars, simpInvarName);
    Ddi_BddarrayAppend(invarArray,extraInvarArray);
    Ddi_Free(extraInvarArray);
    Ddi_Free(vars);
  }

  Pdtutil_Assert(Ddi_BddarrayNum(invarArray)>=1,"problem with invar");
  Ddi_Bdd_t *myInvar = Ddi_BddMakePartConjFromArray(invarArray);
  Ddi_BddSetAig(myInvar);
  Ddi_Free(invarArray);

  if (coi) {
    Ddi_Varset_t *invarSupp = Ddi_BddSupp(myInvar);
    // to implement
    Fsm_MgrCoiReduction(appMgr->fsmMgr,invarSupp);
    Ddi_Free(invarSupp);
  }
  
  appMgr->travMgr = Trav_MgrInit(fsmName, appMgr->ddiMgr);
  //  FbvSetTravMgrOpt(travMgr, opt);
  //  FbvSetTravMgrFsmData(appMgr->travMgr, appMgr->fsmMgr);

  int chk, fp;
  fp = Trav_TravSatCheckInvar(appMgr->travMgr,appMgr->fsmMgr,
			       myInvar,&chk,certOpt);
  if (chk&&fp&&(invarStoreName!=NULL)) {
    printf("Writing invar of size %d to %s\n", Ddi_BddSize(myInvar), invarStoreName);
    Ddi_AigNetStoreAiger(myInvar,0,invarStoreName);
  }
  
  Ddi_Free(myInvar);

  Pdtutil_OptListFree(certOpt);
  App_MgrQuit(appMgr);
  
  return chk&&fp;
}
