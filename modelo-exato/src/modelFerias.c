#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <time.h>

#include "../include/hrscpUTIL.h"
#include "../include/gurobi_c.h"


/* ============================================================================
 * [EN] modelGRB_vac - RSCP network-flow model with vacation satisfaction
 *
 * This is the core model of the rscp_VACATION_GRB project (instance set
 * B, n = 20 machinists). Extends the driver-only model (see model.c) by
 * adding an explicit "vacation" task (12) and a z[d,k] variable, and by
 * changing the objective so that it BOTH minimizes the number of
 * machinists used AND rewards granting vacation on the day it was
 * requested (bonus) while penalizing vacation granted on a day that was
 * NOT requested (penalty). This matches the mathematical formulation in
 * texto/rscp_modelo_ferias.tex:
 *
 *     min  sum_d y[d]  +  sum_d sum_k v[d,k] * z[d,k]
 *
 * where v[d,k] = -10 if machinist d requested vacation on day k (reward
 * when z[d,k] = 1, i.e. cost -10), and v[d,k] = 10 otherwise (penalty
 * when vacation ends up granted on a day that was not requested).
 *
 * Decision variables:
 *   x[d,k,i,j] (binary) - machinist d performs task i on day k and task j
 *                          on day k+1 (m = 13 tasks; index layout:
 *                          d*p*m*m + k*m*m + i*m + j).
 *   y[d]       (binary) - machinist d is used in the roster at all
 *                          (objective coefficient 1).
 *   z[d,k]     (binary) - machinist d is on vacation on day k (objective
 *                          coefficient v[d,k], i.e. -10/+10 as above).
 *
 * Tasks 0..7  = mandatory tasks that must be covered exactly once/day.
 * Tasks 8..9  = other effective-work tasks.
 * Task 10     = rest/day-off placeholder (first day of rest, does not activate y).
 * Task 11     = rest/day-off placeholder (second day, does not activate y).
 * Task 12     = vacation (activates z[d,k]).
 * The nt0..nt12 arrays encode, for each task i, which tasks CANNOT be its
 * immediate successor on the following day (precedence/forbidden-
 * succession rules).
 * ========================================================================= */
double modelGRB_vac(int p, int *vac, int n, int *start, int m, double *nodect, char *inst,
                      int *stat, double *rtime, double *fos, int *vacd, int* ndrivers,
                      double *gap, int pm, int sm, int* nfolga_prevista, int* nfolga_atendida,
                      int* nfolga_not_atendida, int* nfolga_atend_err)
{
    //int fo = -1;
    GRBenv *env = NULL;  //ecr mbiente
    GRBmodel *model = NULL;
    int error = 0;
    //double sol[3];
    int *ind;       //vetor de ponteiros com os indices das vars; x: 0 a nn-1; y: nn a nn+n-1
    double *val;    //vetor de coeficientes das vars
    double fo = -1; //valor da fo
    double node = 0;
    double nodecount = -1;
    double runtime = -1;
    int status = -1;
    char name[30] = "RSCP";
    int l = 0;


    //numero de tarefas: 0 a 7, 8, 9, 10, 11 (10l), 12 (ferias)
    m = 13;

    /// NTi: Conjunto de tarefas que NÂO podem ser executadas depois de i.
    // [EN] NT_i: set of tasks that CANNOT be executed the day right after
    // task i (forbidden immediate successor of i); 1 = forbidden. Task 12
    // (vacation) is now part of the successor matrix as well.
         //       0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12
    int nt0[]  = {1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0};
    int nt1[]  = {1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0};
    int nt2[]  = {1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1};
    int nt3[]  = {1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1};
    int nt4[]  = {1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0};
    int nt5[]  = {1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0};
    int nt6[]  = {1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1};
    int nt7[]  = {1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1};
    int nt8[]  = {0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1};
    int nt9[]  = {1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1};
    int nt10[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0};
    int nt11[] = {1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 0};
    int nt12[] = {1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 0};



    int f = 10; //folga em GV
    const int t = 2;
    const int tam = n*p*m*m+n+p+n*p;

    //printf("\n MODEL inst %s  name %s",inst, name); getchar();

    //saida();
    sprintf(name, "log/%s.log",inst);
    error = GRBloadenv(&env, name);
    if (error) goto QUIT;

    // Cria modelo vazio
    // [EN] Create an empty Gurobi model.
    error = GRBnewmodel(env, &model, name, 0, NULL, NULL, NULL, NULL, NULL);
    if (error) goto QUIT;

    //cria variáveis x
    // [EN] Create the x[d,k,i,j] binary variables (objective coefficient 0;
    // they do not directly contribute to the objective function).
    int vy = 0;
    for (int d = 0; d < n; ++d) for (int k = 0; k < p; ++k){
       for(int i = 0; i < m; ++i) for(int j = 0; j < m; ++j) {
          error = GRBaddvar(model, 0, NULL, NULL, 0.0, 0.0, 1.0, GRB_BINARY, NULL);
          if (error) goto QUIT;
          ++vy;
        }
    }
    //acrescenta as variaveis ao modelo
    error = GRBupdatemodel(model);
    if (error) goto QUIT;

   int vz = vy;
     //cria as variaveis y: se o maquinista (1) útilizado ou (0) caso contrário
     // [EN] Create the y[d] binary variables (objective coefficient 1: the
     // first term of the objective, i.e. the count of machinists used).
    for (int d = 0; d < n; ++d) {
        //sprintf(name, "y_%d", i);
        error = GRBaddvar(model, 0, NULL, NULL, 10000.0, 0.0, 1.0, GRB_BINARY, NULL);
        if (error) goto QUIT;
        ++vz;

    }
    //acrescenta as variaveis ao modelo
    error = GRBupdatemodel(model);
    if (error) goto QUIT;



    //ajustar para ficar igual a heuristica
    // [EN] Create the z[d,k] binary variables (vacation-satisfaction term
    // of the objective). Its coefficient w is taken from the vacation
    // request matrix vac[d,k]: -10 when vacation was requested for that
    // day (reward if granted), or 10 otherwise (penalty if granted on a
    // day that was not requested). 
    // NOTE: a value of -1 in vac (originally meaning a simple day-off request)
    // is remapped here to 10, i.e. it is
    // NOT treated as a vacation request by this model.
    for (int d = 0; d < n; ++d) for (int k = 0; k < p; ++k){
        //sprintf(name, "y_%d", i);
        double w = vac[d*p+k];
        if(w == -1) w = 10; //desconsiderar folga simples; w = -10 ferias; w = 10 penalização
        error = GRBaddvar(model, 0, NULL, NULL, w, 0.0, 1.0, GRB_BINARY, NULL);
        if (error) goto QUIT;
    }


    //acrescenta as variaveis ao modelo
    error = GRBupdatemodel(model);
    if (error) goto QUIT;


    ind = criaVetor(tam);
    iniciaVetor(ind, tam, 0); //n*n+n
    val = criaVetorDouble(tam);
    iniciaVetorDouble(val, tam, 0);

/**/
//Restrição de ativação: somente a tarefa 11  não ativa o maquinista
// [EN] Activation constraint: if machinist d performs any task i (other
// than the rest tasks 10/11) on day k, then y[d] must be 1. Note that
// task 12 (vacation) DOES activate y here, since it is not excluded from
// this loop - only tasks 10 and 11 are excluded.
    for (int d = 0; d < n; ++d) for (int k = 1; k < p; ++k) for(int i = 0; i < m; ++i) if(i != 11) if(i != 10){
       l = 0;
       for(int j = 0; j < m; ++j) {
          ind[l] =  d*p*m*m + k*m*m + i*m+j;
          val[l++] = 1.0;
       }
       ind[l] = vy + d;
       val[l++] = -1;
       error = GRBaddconstr(model, l, ind, val, GRB_LESS_EQUAL, 0, "r1");
       if (error) goto QUIT;
    }


/**/
//REstrição da posição inicial (tarefa inicial) no dia fictício 0 que representa o ultimo dia do planejamento anterior
// [EN] Initial-condition constraint: on the fictitious day 0 (representing
// the last day of the previous planning period), machinist d must depart
// from the task recorded in start[d].
    for (int d = 0; d < n; ++d) for (int i = 0; i < m; ++i) if(start[d] == i) {
       l = 0;
       for(int j = 0; j < m; ++j) {
          ind[l] =  d*p*m*m + 0*m*m + i*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 1.0, "r9");
       if (error) goto QUIT;
    }
 /**/
 //As tarefas obrigatporias (0 a 7) devem ser executadas uma única vez por dia e por apenas um maquinista
 // [EN] Mandatory-task coverage: each mandatory task i in {0..7} must be
 // performed exactly once per day, by exactly one machinist.
    for (int k = 1; k < (p); ++k) for(int i = 0; i < 8; ++i){
       l = 0;
       for (int d = 0; d < n; ++d) for(int j = 0; j < m; ++j){
          ind[l] =  d*p*m*m + k*m*m + i*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 1, "r2");
       if (error) goto QUIT;
    }
/**/
//Todo maquinista deve executar exatamente uma tarefa por dia
// [EN] Every machinist must perform exactly one task per day (single
// assignment); vacation (task 12) counts as a valid daily assignment.
    for (int d = 0; d < n; ++d) for (int k = 1; k < (p); ++k){
       l = 0;
       for (int i = 0; i < m; ++i) for(int j = 0; j < m; ++j){
          ind[l] =  d*p*m*m + k*m*m + i*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 1, "rx");
       if (error) goto QUIT;
    }
/**/
//O fluxo que entra é igual ao que sai
// [EN] Flow-conservation between consecutive days: the destination task of
// day k's arc must equal the origin task of day k+1's arc, for every
// machinist (keeps the individual daily schedule continuous).
    for (int d = 0; d < n; ++d) for (int k = 0; k < (p - 1); ++k)  for(int j = 0; j < m; ++j){
       l = 0;
       for(int i = 0; i < m; ++i) {
          ind[l] =  d*p*m*m + k*m*m + i*m+j;
          val[l++] = 1.0;
          ind[l] =  d*p*m*m + (k+1)*m*m + j*m+i;
          val[l++] = -1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r2");
       if (error) goto QUIT;
    }

/**/
//Conjunto de restrições que proíbem a ascedencia de tarefas
// [EN] Forbidden-succession constraints: for each task i, no arc may lead
// to a task j that is listed as forbidden (nt_i[j] == 1). One block per
// task 0..12, using the corresponding nt* array above (now including task
// 12, vacation).
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt0[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 0*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r30");
       if (error) goto QUIT;
    }

    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt1[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 1*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r31");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt2[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 2*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r32");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt3[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 3*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r33");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt4[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 4*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r34");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt5[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 5*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r35");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt6[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 6*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r36");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt7[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 7*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r37");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt8[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 8*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r38");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt9[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 9*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r39");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt10[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 10*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r310");
       if (error) goto QUIT;
    }
//11
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt11[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 11*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r311");
       if (error) goto QUIT;
    }
    for (int d = 0; d < n; ++d)  for (int k = 0; k < (p); ++k) {
       l = 0;
       for(int j = 0; j < m; ++j) if(nt12[j] == 1){
          ind[l] =  d*p*m*m + k*m*m + 12*m+j;
          val[l++] = 1.0;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, "r311");
       if (error) goto QUIT;
    }


/**/
////P/ cada motorista ativo, a cada periodo de 8 dias: no máximo 6 dias devem ser de tarefas efetivas (tarefa f < 10)
// [EN] 6x2 work-cycle rule: for each active machinist, within any rolling
// window of 8 consecutive days, at most 6 days may correspond to
// effective-work task transitions (i,j both < 10); enforced as
// sum <= 5*y[d].
	for (int d = 0; d < n; ++d) for (int u = 8; u < p+1; ++u)   {
        l = 0;
        for(int k = (u - 8); k < u; ++k) for(int i = 0; i < 10; ++i) for(int j = 0; j < 10; ++j) {
           ind[l] =  d*p*m*m + k*m*m + i*m+j;
           val[l++] = 1.0;

        }
        ind[l] = vy + d;
        val[l++] = -5;
        error = GRBaddconstr(model, l, ind, val, GRB_LESS_EQUAL, 0, NULL);
        if (error) goto QUIT;
    }

//Restrição de ativação da var z: somente a tarefa 12 ativa as ferias do maquinista
// [EN] z-activation constraint: z[d,k] is coupled 1:1 to whether machinist
// d performs the vacation task (12) on day k: sum_j x[d,k,12,j] = z[d,k].
    for (int d = 0; d < n; ++d) for (int k = 0; k < p; ++k) {
       l = 0;
       for(int j = 0; j < m; ++j){
          ind[l] =  d*p*m*m + k*m*m + 12*m+j;
          val[l++] = 1.0;
       }
       ind[l] = vz + d*p+k;
       val[l++] = -1;
       error = GRBaddconstr(model, l, ind, val, GRB_EQUAL, 0, NULL);
       if (error) goto QUIT;
    }

 //Número de dias de ferias programados vacd[p] deve ser respeitado
 // [EN] Vacation-quota constraint: the total number of vacation days
 // granted to machinist d (sum_k z[d,k]) must be at least the number of
 // vacation days originally requested (vacd[d]); the model is free to
 // grant them on days other than requested (paying the +10 penalty), but
 // may never grant fewer than requested.
    for (int d = 0; d < n; ++d){
       l = 0;
       for (int k = 0; k < p; ++k){
          ind[l] = vz + d*p+k;
          val[l++] = 1;
       }
       error = GRBaddconstr(model, l, ind, val, GRB_GREATER_EQUAL, vacd[d], NULL);
       if (error) goto QUIT;
    }




  ////////////////////////////////////////
  // [EN] Solver parameters: suppress console log, cap solve time at 1
  // hour, then optimize.
    error = GRBsetintparam(GRBgetenv(model), "LogToConsole", 0);
    if (error) goto QUIT;
    error = GRBsetdblparam(GRBgetenv(model), "TimeLimit", 3600) ;
    if (error) goto QUIT;

    error = GRBoptimize(model);
    if (error) goto QUIT;


    error = GRBgetintattr(model, "status", &status);
    if (error) goto QUIT;
    error = GRBgetdblattr(model, "ObjVal", &fo);
    if (error) goto QUIT;
    error = GRBgetdblattr(model, "runtime", &runtime);
    if (error) goto QUIT;
    error = GRBgetdblattr(model, GRB_DBL_ATTR_NODECOUNT, &nodecount);
    if (error) goto QUIT;
    double gapGRB = -1;
    error = GRBgetdblattr(model, "MIPGap", &gapGRB);
    if (error) goto QUIT;

    *nodect = nodecount;
    *rtime = runtime;
    *stat = status;
    *fos = fo;
    *gap = gapGRB;

/**/
    //printf("\n FO: %f \n", fo);
    // [EN] Retrieve the solution vector and derive the reporting metrics:
    // number of machinists used, plus the four vacation-satisfaction
    // counters described in imprimRel (requested / granted-on-requested-
    // day / not-granted-on-requested-day / granted-on-a-day-not-
    // requested).
    double *sol; //= NULL;
    sol = (double *) malloc((p*n*m*m + n + n*p)*sizeof(double));
    error = GRBgetdblattrarray(model, GRB_DBL_ATTR_X, 0, p*n*m*m + n + n*p, sol);
    int soma = 0;
    for(int d = 0; d < n; ++d) if(sol[vy+d]) ++soma;
    *ndrivers = soma; //drivers_number_util

	int  nf_prevista = 0; //total de dias de folga previstas para todos os maquinistas
	for(int d =0; d < n; ++d)  for (int k = 0; k < p; ++k)
		if(vac[d*p+k] == -10) ++nf_prevista;
	*nfolga_prevista = nf_prevista;


	int nf_atend = 0;  //numero_dias_ferias_atendida no dia solicitado
	int nf_not_atend = 0; //numero_dias_ferias_atendida FORA do dia solicitado
	int nf_atend_err = 0; //não sei o que é????
	for(int d =0; d < n; ++d) for (int k = 0; k < p; ++k){
		if(sol[vz + d*p+k]==1) if(vac[d*p+k] == -10) ++nf_atend; //numero_dias_ferias_atendida no dia solicitado
		if(sol[vz + d*p+k]==0) if(vac[d*p+k] == -10) ++nf_not_atend;  //numero_dias_ferias_NÃO atendida no dia solicitado
		if(sol[vz + d*p+k]==1) if(vac[d*p+k] == 10) ++nf_atend_err; //numero_dias_ferias_atendida FORA do dia solicitado
	}
	*nfolga_atendida = nf_atend;
	*nfolga_not_atendida = nf_not_atend;
	*nfolga_atend_err=nf_atend_err;

	//imprime sol txt
	imprimeSOL(sol, n, m, inst, vy, vz, p, pm, sm);

    free(sol);

/* */
    /*rotul*/
    QUIT:
    free(ind);
    free(val);

    //mostra msg de erro
    if (error){
        printf("\n ERROR: %s\n", GRBgeterrormsg(env));
        GRBfreemodel(model);
        GRBfreeenv(env);
        //printf("\n fim");getchar();
        return -2;
    }
    /* libera modelo */
    GRBfreemodel(model);

    /* libera environment */
    GRBfreeenv(env);

    return fo;

}
///*-------------------------------------------------------------------------------------------------------*/
///*-------------------------------------------------------------------------------------------------------*/
///*-------------------------------------------------------------------------------------------------------*/
///*-------------------------------------------------------------------------------------------------------*/
