#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <time.h>


#include "../include/gurobi_c.h"
#include "../include/hrscpUTIL.h"

//=========================================================================================================
// [EN] Builds and solves the vacation-aware model (modelGRB_vac, the main
// model of this project), then appends the resulting summary line -
// including vacation-satisfaction counters - to the report file.
int solverGRB(int p, int *vac, int n, int m, int *start, char nameINST[50], int* vacd, int sm, int pm)
{
    double fostar = -1;             //melhor fo encontrado
    double gap = 0; //gap
    double nodect = 0;
    int status = 0;
    double runtime = 0;
    int ndrivers = 0;
    int nfolga_prevista;
    int nfolga_atendida;
    int nfolga_not_atendida;
    int nfolga_atend_err;

    modelGRB_vac(p, vac, n, start, m, &nodect, nameINST, &status, &runtime, &fostar, vacd,  &ndrivers, &gap, pm, sm, &nfolga_prevista, &nfolga_atendida, &nfolga_not_atendida, &nfolga_atend_err);

    double parcela_maquinistas = (double)ndrivers * 0.05;

    double satisfacao = (-10.0 * (double)nfolga_atendida) + (10.0 * (double)nfolga_not_atendida);
    double satisfacao_max = (double)nfolga_prevista * 10.0;

    double indice_satisfacao = 0.0;
    if (satisfacao_max > 0) {
        indice_satisfacao = ((double)satisfacao + (double)satisfacao_max) / (double)(satisfacao_max * 2.0);
    }

    double fo_relatorio = parcela_maquinistas + indice_satisfacao;

    imprimRelAux(fo_relatorio, nameINST, "GRB_Ferias", gap, nodect, status, runtime, ndrivers, p, sm, pm, nfolga_prevista, nfolga_atendida, nfolga_not_atendida, nfolga_atend_err);



/* */

    return 0;

}

//=========================================================================================================
// [EN] Appends one results line (vacation-aware model) to
// "result/report_VACATION.rel", including: number of machinists used,
// number of vacation days originally requested (nfolga_prevista), number
// granted on the requested day (nfolga_atendida), number NOT granted on
// the requested day (nfolga_not_atendida), and number of vacation days
// granted on a day that was not requested (nfolga_atend_err).
 void imprimRel(double fostar, char nameINST[30], char nameFORM[30], double gap,
                double nodect, int status, double runtime, int ndrivers, int p, int sm, int pm,
                int nfolga_prevista, int nfolga_atendida, int nfolga_not_atendida, int nfolga_atend_err)
{
   char *cond;

   switch(status){
       case 1: cond = "LOADED";
       break;
       case 2: cond = "OPTIMAL";
       break;
       case 3: cond = "INFEASIBLE";
       break;
       case 4: cond = "INF_OR_UNBD";
       break;
       case 5: cond = "UNBOUNDED";
       break;
       case 7: cond = "ITERATION_LIMIT";
       break;
       case 8: cond = "NODE_LIMIT";
       break;
       case 9: cond = "TIME_LIMIT";
       break;
       case 11: cond = "INTERRUPTED";
       break;
       case 12: cond = "NUMERIC";
       break;
       case 13: cond = "SUBOPTIMAL";
       break;
       case 10001: cond = "OUT_OF_MEMORY";
       break;
       case 20003: cond = "Internal_Gurobi_error";
       break;
       default: cond = "ERROR_UNKNOW";
       break;
   }



   FILE *arquivo;

    arquivo = fopen("result/report_VACATION.rel","a+");
    if (!arquivo) printf("O Arquivo rel %s nao pode ser aberto.\n","report_VACATION.rel");

    fprintf(arquivo,"%15s, %15s, %2s, %d, %d, %d, %6.2f, %3.2f, %10.0f, %s, %5.1f, %d, %d, %d, %d, %d \n",
        nameINST, nameFORM, "B", p, pm, sm, fostar, gap, nodect, cond, runtime,
        ndrivers, nfolga_prevista, nfolga_atendida, nfolga_not_atendida, nfolga_atend_err);

    fclose(arquivo);
}

void imprimRelAux(double fostar, char nameINST[30], char nameFORM[30], double gap,
                double nodect, int status, double runtime, int ndrivers, int p, int sm, int pm,
                int nfolga_prevista, int nfolga_atendida, int nfolga_not_atendida, int nfolga_atend_err)
{
    FILE *arquivo;

    arquivo = fopen("result/report_VACATION.rel","a+");
    if (!arquivo) {
        printf("O Arquivo rel report_VACATION.rel nao pode ser aberto.\n");
        return;
    }

    fseek(arquivo, 0, SEEK_END);
    if (ftell(arquivo) == 0) {
        fprintf(arquivo, "%-10s | %-15s | %-12s | %-13s | %-12s | %-12s |\n",
        "start#", "vac_#_#", "tempo (ms)", "Maquinistas", "Gap (%)", "FO");
        fprintf(arquivo, "-------------------------------------------------------------------\n");
    }

    char vac_str[20];
    sprintf(vac_str, "vac_%d_%d", p, pm);

    double runtime_ms = runtime * 1000.0;

    fprintf(arquivo, "start%-5d | %-15s | %-12.1f | %-13d | Gap = %-7.2f%% | FO = %-6.2f |\n",
        sm, vac_str, runtime_ms, ndrivers, gap * 100.0, fostar);

    fclose(arquivo);
}


//=========================================================================================================

// [EN] Reads the initial-task ("start") vector from
// "../rscpDATA/instance<inst>/start<sm>" (format "<machinist> <task>"
// per line) for the given instance set (A or B). Path updated for the
// current layout, where this project's src/ sits directly under
// rscp_VACATION_GRB/ (one level up reaches RSCP/, alongside rscpDATA/).
int readArqStart(int sm, int *start, int n)
{

   int i = 0;
   int val = 0;

   char fname[40];
   sprintf(fname,"../rscpDATA/instanceB/start%d",sm);
   //printf("\n %s", fname);

   FILE *f = NULL;
   f = fopen(fname, "r");
   if (!f) {
      printf("Failure to open file: %s\n ", fname);
      abort();
   }

   for(int j = 0; j < n ; ++j){
      fscanf(f,"%d  %d",&i, &val);
      start[i] = val;
   }

   //for(int d = 0; d < n ; ++d)  printf("\n start[%d] %d",d,start[d]); getchar();


   fclose(f);

   return 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// [EN] Reads the vacation matrix "../rscpDATA/instance<inst>/vac_<p>_
// <pm>" (n rows x p days, format "<machinist> <day> <value>") into
// vac[]. In this vacation-aware variant a value of -10 means the
// machinist requested vacation on that day; anything else (10) means an
// ordinary day. vacd[d] is set to the number of days requested (value
// == -10) for machinist d, which becomes the minimum number of vacation
// days the model must grant to d.
int readArqVac(int p, int *vac, int n, int pm, int* vacd)
{

   //for(int i = 0; i < )
   int i = 0;
   int j = 0;
   int val = 0;

   char fname[50];
   sprintf(fname,"../rscpDATA/instanceB/vac_%d_%d", p, pm);
   //printf("\n Arquivo: %s", fname);

   FILE *f = NULL;
   f = fopen(fname, "r");
   if (!f) {
      printf("Failure to open file: %s\n ", fname);
      abort();
   }

   for(int k = 0; k < n; ++k){
      for(int kk = 0; kk < p; ++kk){
          fscanf(f,"%d  %d  %d",&i, &j, &val);
          vac[i*p+j] = val;
      }

   }
   fclose(f);

   //Confere quem tem férias previstas no período
   //NUmero de dias de ferias programadas para o maquinista d
   // [EN] Count, per machinist d, how many days in the horizon were
   // requested as vacation (value -10).
   for(int d = 0; d < n; ++d){
       for(int k = 0; k < p; ++k){
	   //printf("vac[%d %d] %d \n", d,k, vac[d*p+k]);
	   if( vac[d*p+k] == -10) {
	       vacd[d] += 1 ;
	   }
	}
	//printf("\n Maq %d : %d", d, vacd[d]);
    }

   return 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// [EN] Writes the full solution to "sol/<instance>.sol": the y[d] usage
// flags, the z[d,k] vacation-day flags (only nonzero entries), and the
// per-machinist, per-day task sequence.
void imprimeSOL(double* sol, int n, int m, char *inst, int vy, int vz, int p, int pm, int sm)
{
    char name[40];

    sprintf(name, "sol/%s.sol",inst, p, pm, sm);
    FILE *arquivo;
    arquivo = fopen(name,"w");
    if (!arquivo) printf("O Arquivo rel %s nao pode ser aberto.\n",name);
    for(int d = 0; d < n; ++d) fprintf(arquivo,"y[%d]= %1.1f \n",d,sol[vy+d] );

    fprintf(arquivo,"\n");
    for(int d = 0; d < n; ++d) for(int k = 0; k < p; ++k)
    	if(sol[vz+d*p+k]) fprintf(arquivo,"z[%d %d]=%.0f \n",d,k,sol[vz+d*p+k]);

    fprintf(arquivo,"\n");
    for(int d = 0; d < n; ++d){
    	fprintf(arquivo,"\n Driver %d: ",d);
    	//int k = 0;
    	for(int k = 0; k < p; ++k){
    	   //printf(" (Day %d) ",k);
    	   for(int i = 0; i < m; ++i) for(int j = 0; j < m; ++j) {
      	         //if(sol[d*p*m*m + k*m*m + i*m+j]) printf(" %d ->",i);
      	         if(sol[d*p*m*m + k*m*m + i*m+j]) fprintf(arquivo," %d ->",i);
      	         //break;
      	   }
      	      //break;
      	}
    	  //getchar();
    }
    fclose(arquivo);

}
//
/*-------------------------------------------------------------------------------------------*/
/* Cria vetor inteiro*/
// [EN] Allocates an int array of size tam.
int *criaVetor(int tam)
{
        int *vetor;
        vetor = (int *) malloc(tam*sizeof(int));
        if (!vetor) printf("Falta memoria para alocar o vetor de ponteiros");
        return vetor;
}
/*-------------------------------------------------------------------------------------------*/
/* Cria vetor double*/
// [EN] Allocates a double array of size tam.
double *criaVetorDouble(int tam)
{
        double *vetor;
        vetor = (double*) malloc(tam*sizeof(double));
        if (!vetor) printf("Falta memoria para alocar o vetor de ponteiros");
        return vetor;
}
/*-------------------------------------------------------------------------------------------*/
/* Inicializa o vetor int com o valor v*/
// [EN] Fills an int vector of length tam with value v.
void iniciaVetor(int *vetor, int tam, int v)
{
    int j;
    for (j=0; j<tam; j++) vetor[j] = v;
}

/*-------------------------------------------------------------------------------------------*/
/* Inicializa o vetor double com o valor v*/
// [EN] Fills a double vector of length tam with value v.
void iniciaVetorDouble(double *vetor, int tam, double v)
{
    int j;
    for (j=0; j<tam; j++) vetor[j] = v;
}
/*-------------------------------------------------------------------------------------------*/

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
