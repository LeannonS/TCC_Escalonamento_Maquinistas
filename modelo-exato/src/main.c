#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <time.h>
//#include <sys/times.h>


//#include <sstream>


#include "../include/gurobi_c.h"
#include "../include/hrscpUTIL.h"



//using namespace std;

/* ============================================================================
 * [EN] rscp_VACATION_GRB - main program
 *
 * Solves the RSCP (Railway/Roster Scheduling Crew Problem) for a fixed
 * planning horizon and a given instance set (A or B; instance B, with 20
 * machinists, is the one that actually carries vacation-request data),
 * building a Gurobi model that BOTH minimizes the number of machinists
 * used AND maximizes their satisfaction regarding requested vacation
 * days (see modelFerias.c / modelGRB_vac).
 *
 * Command line arguments:
 *   argv[1] (sm)   - start-vector number: which "start<sm>" file to read
 *                    for the initial task of each machinist.
 *   argv[2] (p)    - planning horizon length in days (e.g. 15, 30, 45,
 *                    60, 90, 180, 360).
 *   argv[3] (pm)   - vacation-instance index used to pick the "vac_<p>_
 *                    <pm>" data file.
 * ========================================================================= */
int main(int argc, char *argv[])
{

   srand(time(NULL));

   int sm = atoi(argv[1]);  //start vecctor number: number of the instance
   int p = atoi(argv[2]);   //planning horizon: 30, 180, 360 days
   int pm = atoi(argv[3]);   //vacation preference
   int n = 20;  //driver number
   int m = 12;
   int error = 0;


   char iname[50]; //full instance name
   sprintf(iname,"Instance_B_%d_%d_%d", sm, p, pm);
   //printf("\n Instance Name: %s", iname);
   printf("\n-----------------------------------------------------------\n");
   printf(" -Prob inst.:  %s  \n",iname);

   int *start = criaVetor(n); //dia inicial do periodo, ultimo dia do periodo anterior
   error = readArqStart(sm, start, n);

   int* vacd = criaVetor(n);
   for(int i = 0; i < n; ++i) vacd[i] = 0;
   int* vac = criaVetor(n*p) ;
   error = readArqVac(p, vac, n, pm, vacd);

   //Gurobi
   /**MINIMIZE DRIVERS AND CONSIDER VACATION)*/
   // [EN] Active solver call: minimizes number of machinists AND accounts
   // for vacation-day satisfaction (the model this project is about).
   error = solverGRB(p, vac,  n, m, start, iname, vacd, sm, pm);



   free(start);
   free(vacd);
   free(vac);

   printf("\n\n -FIM \n-----------------------------------------------------------\n" );
   return 0;
}
