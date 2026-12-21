#include "integrators/numericslib_integrators.h"

void free_ode_result(ODEResult r) {
	if(r.t) data_array1_free(r.t);
	if(r.x) data_arrayn_free(r.x);
}