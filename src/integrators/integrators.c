#include "integrators/numericslib_integrators.h"

ODEResult create_ode_result_struct() {
	return (ODEResult) {.t = NULL, .x = NULL, .dxdt = NULL, .success = ODE_PROP_FAIL, .calc_time = 0, .num_steps = 0};
}

void free_ode_result(ODEResult r) {
	if(r.t) data_array1_free(r.t);
	if(r.x) data_arrayn_free(r.x);
	if(r.dxdt) data_arrayn_free(r.dxdt);
}