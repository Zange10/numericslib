#ifndef NUMERICSLIB_NUMERICSLIB_INTEGRATORS_H
#define NUMERICSLIB_NUMERICSLIB_INTEGRATORS_H

typedef void (*ODEFunction)(double *x, double *dxdt, size_t num_states, void *params);

typedef struct {
	size_t num_states;
	ODEFunction dxdt_func;
	void *params;
} ODEParams;


#include "numericslib_integrators_euler.h"

#endif //NUMERICSLIB_NUMERICSLIB_INTEGRATORS_H