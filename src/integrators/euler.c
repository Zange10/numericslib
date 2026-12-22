#include <time.h>

#include "integrators/numericslib_integrators_euler.h"

void advance_step_euler(double *x, ODEParams ode, double step) {
	double dxdt[ode.num_states];
	ode.dxdt_func(x, dxdt, ode.num_states, ode.params);
	for(int i = 0; i < ode.num_states; i++) x[i] += dxdt[i] * step;
}

ODEResult run_euler_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states) {
	double prop_time = 0;
	ODEResult r = {.t = NULL, .x = NULL, .success = ODE_PROP_FAIL, .calc_time = 0, .num_steps = 0};

	struct timespec start, end;
	clock_gettime(CLOCK_MONOTONIC, &start);

	if(store_intermediate_states) {
		r.t = data_array1_create();
		r.x = data_arrayn_create(ode.num_states);
		data_array1_append_new(r.t, t);
		data_arrayn_append_new_from_values(r.x, x);
	}


	while(prop_time < total_prop_time - 1e-12) {
		if(prop_time+step > total_prop_time) step = total_prop_time - prop_time;
		advance_step_euler(x, ode, step);
		r.num_steps++;
		t += step; prop_time += step;
		if(store_intermediate_states) {
			data_array1_append_new(r.t, t);
			data_arrayn_append_new_from_values(r.x, x);
		}

	}

	clock_gettime(CLOCK_MONOTONIC, &end);
	double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;
	r.calc_time = elapsed;
	r.success = ODE_PROP_SUCCESS;

	return r;
}