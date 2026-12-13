/* ------------------------------------------------------------------------
 * hrscpUTIL.h
 *
 * [EN] Function prototypes for the RSCP (Railway/Roster Scheduling Crew
 * Problem) solver that minimizes the number of active machinists AND
 * maximizes machinist satisfaction regarding requested vacation days
 * (instance set B). Implemented across rscpUTIL.c, model.c and
 * modelFerias.c.
 * ------------------------------------------------------------------------ */



///rscpUTIL.c

// [EN] Appends one line to the vacation-aware report file, including the
// requested/granted/denied vacation-day counters.
void imprimRel(double fostar, char nameINST[30], char nameFORM[30], double gap,
                double nodect, int status, double runtime, int ndrivers, int p, int sm, int pm,
                int nfolga_prevista, int nfolga_atendida, int nfolga_not_atendida, int nfolga_atend_err);
// [EN] Entry point that builds and solves the vacation-aware Gurobi model
// (modelGRB_vac) and writes the summary report line.
int solverGRB(int p, int *vac, int n, int m, int *start, char nameINST[50], int* vacd, int sm, int pm);
//read input
// [EN] Reads the vacation matrix file for instance set "inst" (A or B) and
// computes, for each machinist, the number of vacation days requested.
int readArqVac(int p, int *vac, int n, int pm, int* vacd);
// [EN] Reads the initial-task ("start") vector for instance set "inst".
int readArqStart(int sm, int *start, int n);
//imprime solucao em txt
// [EN] Writes the full solution (y, z and task-sequence per machinist) to
// a human-readable "sol/<instance>.sol" text file.
void imprimeSOL(double* sol, int n, int m, char *inst, int vy, int vz, int p, int pm, int sm);

/* Cria vetor inteiro*/
/* [EN] Allocates an int array of size tam. */
int *criaVetor(int tam);

/* Cria vetor double*/
/* [EN] Allocates a double array of size tam. */
double *criaVetorDouble(int tam);

/* Inicializa o vetor int com o valor v*/
/* [EN] Fills an int vector of length tam with value v. */
void iniciaVetor(int *vetor, int tam, int v);

/* Inicializa o vetor double com o valor v*/
/* [EN] Fills a double vector of length tam with value v. */
void iniciaVetorDouble(double *vetor, int tam, double v);

/* ------------------------------------------------------------------------ */
///modelFerias.c
// [EN] Vacation-aware model: minimizes the number of machinists used while
// maximizing satisfaction of requested vacation days (see modelFerias.c).
double modelGRB_vac(int p, int *vac, int n, int *start, int m, double *nodect, char *inst,
                      int *stat, double *rtime, double *fos, int *vacd, int* ndrivers,
                      double *gap, int pm, int sm, int* nfolga_prevista, int* nfolga_atendida,
                      int* nfolga_not_atendida, int* nfolga_atend_err);

//tentativa de implementar o RSCP as VRP
// [EN] (Abandoned attempt to reformulate RSCP as a VRP; left commented out
// in the original source.)
//double modelGRBvVRP(int p, int *vac, int n, int *start, int m, double *nodect, char *inst, int *stat, double *rtime, double *fos, int *vacd, int* ndrivers, double *gap);

