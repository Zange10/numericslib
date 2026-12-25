#ifndef NUMERICSLIB_NUMERICSLIB_INTEGRATORS_H
#define NUMERICSLIB_NUMERICSLIB_INTEGRATORS_H

#include "data/numericslib_datatool.h"

typedef void (*ODEFunction)(double t, double *x, double *dxdt, size_t num_states, void *params);
typedef double (*ODEAccFunction)(double *dp, double *dq, size_t num_states, void *params);
typedef enum {ODE_PROP_SUCCESS, ODE_PROP_FAIL} ODEPropSuccess;

typedef struct {
	size_t num_states;
	ODEFunction dxdt_func;
	ODEAccFunction acc_func;
	void *params;
} ODEParams;

typedef struct {
	DataArray1 *t;
	DataArrayN *x;
	DataArrayN *dxdt;
	ODEPropSuccess success;
	double calc_time;
	int num_steps;
} ODEResult;

ODEResult create_ode_result_struct();
void free_ode_result(ODEResult r);

#include "numericslib_integrators_euler.h"
#include "numericslib_integrators_rk.h"

#endif //NUMERICSLIB_NUMERICSLIB_INTEGRATORS_H